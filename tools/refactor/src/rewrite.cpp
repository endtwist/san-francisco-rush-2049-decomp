// tools/refactor/src/rewrite.cpp -- rush-rewrite: source-to-source passes over
// gamecore-style C on clang's AST.
//
//   rush-rewrite -p compile_commands.json [--passes=stmtexpr,casts,parens,hexfloat]
//                [--rename=map.tsv] [--stdout] [--report=file.tsv] FILE...
//
// Design:
//   * Every file is parsed by clang (libtooling, Homebrew LLVM) with the exact
//     arguments of its compile_commands.json entry. A file whose parse has any
//     error is never rewritten.
//   * A pass only *proposes* edits on whole tokens of the main file (delete a
//     token, or replace a token range with new text). Anything that touches a
//     macro expansion is skipped. The engine sorts edits by (offset, end, pass),
//     fails loudly on any overlap, rebuilds the text from the raw token stream
//     (whitespace and comments between kept tokens are kept verbatim), and
//     re-lexes the result to check that the token stream is exactly the planned
//     one. Output never depends on hash-table order.
//   * Each pass runs in rounds until it proposes nothing (a change whose
//     validity depends on a neighbour that changed in the same round waits for
//     the next round, after a fresh parse). The pipeline repeats until the file
//     no longer changes, so the result is idempotent by construction.
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/ParentMapContext.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Lex/Lexer.h"
#include "clang/Lex/PPCallbacks.h"
#include "clang/Lex/Preprocessor.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/ADT/APFloat.h"
#include "llvm/Support/JSON.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/raw_ostream.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <unordered_set>
#include <sstream>
#include <string>
#include <vector>

using namespace clang;

static std::string g_resource_dir, g_sysroot;

// ---------------------------------------------------------------- edits ----
enum PassId { P_STMTEXPR = 0, P_CASTS = 1, P_PARENS = 2, P_HEXFLOAT = 3, P_RENAME = 4, P_CALLSCAN = 5, P_CALLWRAP = 6, P_FIELDRW = 7 };
static const char *pass_name(int p)
{
    static const char *n[] = {"stmtexpr", "casts", "parens", "hexfloat", "rename", "callscan", "callwrap", "fieldrw"};
    return n[p];
}

struct Edit {
    unsigned begin, end;  // byte offsets in the main file, [begin, end)
    std::string text;     // replacement ("" = delete)
    int pass;
    std::string why;
};

struct FileResult {
    std::string error;            // non-empty: file not rewritten
    std::vector<std::string> notes;  // things the passes saw but left alone
    std::map<std::string, int> counts;  // pass/rule -> applied edits (ordered map)
};

struct Tok {
    unsigned b, e;
};

static LangOptions lang_opts_c()
{
    LangOptions LO;
    LO.C99 = LO.C11 = 1;
    LO.GNUMode = 1;
    LO.LineComment = 1;
    LO.Digraphs = 1;
    LO.Bool = 0;
    return LO;
}

// Raw-lex a buffer (no preprocessing): every token's byte range.
static std::vector<Tok> raw_tokens(const std::string &text)
{
    std::vector<Tok> out;
    LangOptions LO = lang_opts_c();
    Lexer L(SourceLocation::getFromRawEncoding(1), LO, text.data(), text.data(), text.data() + text.size());
    L.SetCommentRetentionState(false);
    Token T;
    while (true) {
        L.LexFromRawLexer(T);
        if (T.is(tok::eof))
            break;
        unsigned b = T.getLocation().getRawEncoding() - 1;
        out.push_back({b, b + T.getLength()});
    }
    return out;
}

// Would token text A followed directly by B lex differently than with a space?
static bool needs_space(const std::string &a, const std::string &b)
{
    if (a.empty() || b.empty())
        return false;
    std::string s = a + b;
    std::vector<Tok> t = raw_tokens(s);
    if (t.size() < 2)
        return true;
    std::vector<Tok> ta = raw_tokens(a), tb = raw_tokens(b);
    if (t.size() != ta.size() + tb.size())
        return true;
    // last token of a must end exactly at a.size()
    for (const Tok &x : t)
        if (x.b < a.size() && x.e > a.size())
            return true;
    return false;
}

// Apply edits to `text`. Deterministic: sorted by (begin, end, pass). Returns ""
// in *err on success.
static std::string apply_edits(const std::string &text, std::vector<Edit> edits, std::string *err)
{
    std::stable_sort(edits.begin(), edits.end(), [](const Edit &x, const Edit &y) {
        if (x.begin != y.begin) return x.begin < y.begin;
        if (x.end != y.end) return x.end < y.end;
        return x.pass < y.pass;
    });
    for (size_t i = 1; i < edits.size(); i++)
        if (edits[i].begin < edits[i - 1].end) {
            char buf[256];
            snprintf(buf, sizeof buf, "overlapping edits at offsets [%u,%u) (%s: %s) and [%u,%u) (%s: %s)",
                     edits[i - 1].begin, edits[i - 1].end, pass_name(edits[i - 1].pass), edits[i - 1].why.c_str(),
                     edits[i].begin, edits[i].end, pass_name(edits[i].pass), edits[i].why.c_str());
            *err = buf;
            return text;
        }
    std::vector<Tok> toks = raw_tokens(text);
    // token index by start offset / end offset
    std::map<unsigned, size_t> by_begin, by_end;
    for (size_t i = 0; i < toks.size(); i++) {
        by_begin[toks[i].b] = i;
        by_end[toks[i].e] = i;
    }
    // per-token state: 0 keep, 1 delete, 2 replaced-by (first token of the range)
    std::vector<int> state(toks.size(), 0);
    std::vector<std::string> repl(toks.size());
    std::vector<std::string> expected;  // expected token texts after the edit
    for (const Edit &e : edits) {
        auto ib = by_begin.find(e.begin), ie = by_end.find(e.end);
        if (ib == by_begin.end() || ie == by_end.end() || ie->second < ib->second) {
            char buf[160];
            snprintf(buf, sizeof buf, "edit [%u,%u) (%s) is not on token boundaries", e.begin, e.end, pass_name(e.pass));
            *err = buf;
            return text;
        }
        for (size_t i = ib->second; i <= ie->second; i++)
            state[i] = e.text.empty() ? 1 : 3;
        if (!e.text.empty()) {
            state[ib->second] = 2;
            repl[ib->second] = e.text;
        }
    }
    std::string out;
    out.reserve(text.size());
    unsigned prev_end = 0;               // end of the previous source token
    std::string last_emitted_tok;        // text of the last emitted token
    std::vector<std::string> trivia;     // trivia segments since the last kept token
    bool pending_deleted = false;
    for (size_t i = 0; i <= toks.size(); i++) {
        unsigned tb = i < toks.size() ? toks[i].b : (unsigned)text.size();
        trivia.push_back(text.substr(prev_end, tb - prev_end));
        if (i < toks.size() && state[i] == 3) {
            // inside a replaced range: its tokens and inner trivia vanish
            trivia.pop_back();
            prev_end = toks[i].e;
            continue;
        }
        if (i < toks.size() && state[i] == 1) {
            pending_deleted = true;
            prev_end = toks[i].e;
            continue;
        }
        // choose the trivia to emit before this token
        std::string tv;
        if (!pending_deleted) {
            tv = trivia.back();
        } else {
            bool keep_all = false;
            for (const std::string &s : trivia)
                if (s.find('\n') != std::string::npos || s.find('/') != std::string::npos || s.find('\\') != std::string::npos)
                    keep_all = true;
            if (keep_all) {
                for (const std::string &s : trivia) tv += s;
            } else if (!trivia.front().empty()) {
                tv = trivia.front();
            } else {
                for (auto it = trivia.rbegin(); it != trivia.rend(); ++it)
                    if (!it->empty()) { tv = *it; break; }
            }
        }
        if (i == toks.size()) {
            out += tv;
            break;
        }
        std::string tt = state[i] == 2 ? repl[i] : text.substr(toks[i].b, toks[i].e - toks[i].b);
        if (tv.empty() && needs_space(last_emitted_tok, tt))
            tv = " ";
        out += tv;
        out += tt;
        // expected tokens
        if (state[i] == 2) {
            for (const Tok &t : raw_tokens(tt)) expected.push_back(tt.substr(t.b, t.e - t.b));
            std::vector<Tok> rt = raw_tokens(tt);
            last_emitted_tok = rt.empty() ? tt : tt.substr(rt.back().b, rt.back().e - rt.back().b);
        } else {
            expected.push_back(tt);
            last_emitted_tok = tt;
        }
        trivia.clear();
        pending_deleted = false;
        prev_end = toks[i].e;
    }
    // verification: re-lex and compare with the planned token stream
    std::vector<Tok> nt = raw_tokens(out);
    bool ok = nt.size() == expected.size();
    for (size_t i = 0; ok && i < nt.size(); i++)
        if (out.compare(nt[i].b, nt[i].e - nt[i].b, expected[i]) != 0)
            ok = false;
    if (!ok) {
        *err = "token verification failed after applying edits";
        return text;
    }
    return out;
}

// ------------------------------------------------------------ AST helpers --
struct Ctx {
    ASTContext &C;
    SourceManager &SM;
    FileID main;
    const std::string &text;
    FileResult &res;
};

static bool in_main_file(Ctx &X, SourceLocation L)
{
    return L.isValid() && L.isFileID() && X.SM.getFileID(L) == X.main;
}
static unsigned off(Ctx &X, SourceLocation L) { return X.SM.getFileOffset(L); }
static unsigned tok_end(Ctx &X, SourceLocation L)
{
    return off(X, L) + Lexer::MeasureTokenLength(L, X.SM, X.C.getLangOpts());
}
static bool range_in_main(Ctx &X, SourceRange R)
{
    return in_main_file(X, R.getBegin()) && in_main_file(X, R.getEnd());
}
// every location inside S is a plain main-file location (no macros anywhere)
static bool all_locs_plain(Ctx &X, const Stmt *S)
{
    if (!S) return true;
    if (!range_in_main(X, S->getSourceRange())) return false;
    if (!in_main_file(X, S->getBeginLoc())) return false;
    for (const Stmt *c : S->children())
        if (c && !all_locs_plain(X, c)) return false;
    return true;
}

static const Stmt *parent_stmt(Ctx &X, const Stmt *S, const Decl **pdecl = nullptr)
{
    auto ps = X.C.getParents(*S);
    if (ps.empty()) return nullptr;
    if (pdecl) *pdecl = ps[0].get<Decl>();
    return ps[0].get<Stmt>();
}

// Walk up through ImplicitCastExpr (and ParenExpr if skip_parens). Returns the
// context node; *slot is the topmost skipped node (the direct child of ctx).
static const Stmt *context_of(Ctx &X, const Stmt *S, bool skip_parens, const Stmt **slot, const Decl **dctx)
{
    const Stmt *cur = S;
    while (true) {
        const Decl *d = nullptr;
        const Stmt *p = parent_stmt(X, cur, &d);
        if (!p) {
            if (slot) *slot = cur;
            if (dctx) *dctx = d;
            return nullptr;
        }
        if (isa<ImplicitCastExpr>(p) || (skip_parens && isa<ParenExpr>(p))) {
            cur = p;
            continue;
        }
        if (slot) *slot = cur;
        if (dctx) *dctx = nullptr;
        return p;
    }
}

static QualType canon(ASTContext &C, QualType T) { return C.getCanonicalType(T).getUnqualifiedType(); }

static bool plain_int(QualType T)
{
    const BuiltinType *B = T->getAs<BuiltinType>();
    return B && B->isInteger() && B->getKind() != BuiltinType::Bool && !T->isEnumeralType();
}
static bool plain_float(QualType T)
{
    const BuiltinType *B = T->getAs<BuiltinType>();
    return B && (B->getKind() == BuiltinType::Float || B->getKind() == BuiltinType::Double);
}

// does integer type D represent every value of integer type S?
static bool int_preserving(ASTContext &C, QualType S, QualType D)
{
    unsigned ws = C.getIntWidth(S), wd = C.getIntWidth(D);
    bool ss = S->isSignedIntegerType(), sd = D->isSignedIntegerType();
    if (ss == sd) return wd >= ws;
    if (!ss && sd) return wd > ws;
    return false;  // signed -> unsigned never preserves negatives
}

// Is the conversion (D)(expr of type S) value-preserving? For an integer
// constant expression the value itself is checked.
static bool value_preserving(ASTContext &C, const Expr *E, QualType S, QualType D)
{
    if (C.hasSameType(S, D)) return true;
    if (plain_int(S) && plain_int(D)) {
        if (int_preserving(C, S, D)) return true;
        Expr::EvalResult R;
        if (!E->isValueDependent() && E->EvaluateAsInt(R, C) && !E->HasSideEffects(C)) {
            llvm::APSInt v = R.Val.getInt();
            unsigned wd = C.getIntWidth(D);
            bool sd = D->isSignedIntegerType();
            llvm::APSInt lo = llvm::APSInt::getMinValue(wd, !sd), hi = llvm::APSInt::getMaxValue(wd, !sd);
            return llvm::APSInt::compareValues(v, lo) >= 0 && llvm::APSInt::compareValues(v, hi) <= 0;
        }
        return false;
    }
    if (plain_float(S) && plain_float(D))
        return C.getFloatingTypeOrder(D, S) >= 0;
    return false;
}

static QualType promote(ASTContext &C, QualType T)
{
    if (plain_int(T) && C.isPromotableIntegerType(T)) return C.getPromotedIntegerType(T);
    return T;
}

// usual arithmetic conversions on two (already promoted) arithmetic types
static QualType uac(ASTContext &C, QualType A, QualType B)
{
    A = canon(C, A);
    B = canon(C, B);
    if (A->isRealFloatingType() || B->isRealFloatingType()) {
        if (!A->isRealFloatingType()) return B;
        if (!B->isRealFloatingType()) return A;
        return C.getFloatingTypeOrder(A, B) >= 0 ? A : B;
    }
    if (C.hasSameType(A, B)) return A;
    bool sa = A->isSignedIntegerType(), sb = B->isSignedIntegerType();
    int ord = C.getIntegerTypeOrder(A, B);
    if (sa == sb) return ord >= 0 ? A : B;
    QualType U = sa ? B : A, S = sa ? A : B;
    int ou = C.getIntegerTypeOrder(U, S);
    if (ou >= 0) return U;
    if (C.getIntWidth(S) > C.getIntWidth(U)) return S;
    return C.getCorrespondingUnsignedType(S);
}

static const Expr *strip(const Expr *E)
{
    while (true) {
        if (auto *P = dyn_cast<ParenExpr>(E)) { E = P->getSubExpr(); continue; }
        if (auto *I = dyn_cast<ImplicitCastExpr>(E)) { E = I->getSubExpr(); continue; }
        return E;
    }
}

// --------------------------------------------------------- pass: casts ----
// Remove an explicit cast (T)E when it is a no-op under C's rules:
//   * the cast is value-preserving for E (identity; widening of the same
//     signedness or unsigned -> wider signed; float -> double; an integer
//     constant whose value fits T), and
//   * the context would convert the uncast operand to exactly the same type
//     the cast result is converted to now (integer promotion / usual arithmetic
//     conversions / assignment-like conversion), so type and value at the
//     context are unchanged.
// Casts that change signedness, narrow a non-constant, or convert between
// integer and floating point are kept on purpose (they carry meaning).
struct CastPass : RecursiveASTVisitor<CastPass> {
    Ctx &X;
    std::vector<Edit> &out;
    std::set<const Stmt *> touched;
    CastPass(Ctx &x, std::vector<Edit> &o) : X(x), out(o) {}

    bool decide(const CStyleCastExpr *CE, const Stmt **ctxp, const char **rule)
    {
        ASTContext &C = X.C;
        const Expr *sub = CE->getSubExprAsWritten();
        if (sub->refersToBitField()) return false;
        QualType D = canon(C, CE->getType());
        QualType S = canon(C, sub->getType());
        if (S->isArrayType() || S->isFunctionType()) return false;
        const Stmt *slot = nullptr;
        const Decl *dctx = nullptr;
        const Stmt *P = context_of(X, CE, true, &slot, &dctx);
        *ctxp = P;
        // the type the context consumes: the topmost implicit cast above CE
        QualType used = canon(C, cast<Expr>(slot)->getType());
        bool identity = C.hasSameType(S, D);
        if (identity && (S->isScalarType())) {
            if (P && isa<UnaryExprOrTypeTraitExpr>(P)) return false;
            *rule = "identity";
            return true;
        }
        if (!((plain_int(S) && plain_int(D)) || (plain_float(S) && plain_float(D)))) return false;
        if (!value_preserving(C, sub, S, D)) return false;
        QualType Sp = promote(C, S);
        if (!P) {
            // VarDecl initializer
            if (dctx && isa<VarDecl>(dctx) && cast<VarDecl>(dctx)->getInit() &&
                strip(cast<VarDecl>(dctx)->getInit()) == CE) {
                QualType T = canon(C, cast<VarDecl>(dctx)->getType());
                if ((plain_int(T) || plain_float(T)) && C.hasSameType(used, T)) { *rule = "init-conversion"; return true; }
            }
            return false;
        }
        if (auto *BO = dyn_cast<BinaryOperator>(P)) {
            BinaryOperatorKind op = BO->getOpcode();
            bool is_lhs = BO->getLHS() == slot;
            if (op == BO_Assign) {
                if (is_lhs) return false;
                QualType T = canon(C, BO->getLHS()->getType());
                if ((plain_int(T) || plain_float(T)) && C.hasSameType(used, T)) { *rule = "assign-conversion"; return true; }
                return false;
            }
            if (BO->isAssignmentOp() || op == BO_Comma) return false;
            if (op == BO_LAnd || op == BO_LOr) { *rule = "truth"; return plain_int(S) || identity; }
            if (op == BO_Shl || op == BO_Shr) {
                if (!plain_int(S)) return false;
                if (is_lhs) { if (C.hasSameType(Sp, used)) { *rule = "shift-promotion"; return true; } return false; }
                *rule = "shift-count";
                return true;
            }
            const Expr *other = is_lhs ? BO->getRHS() : BO->getLHS();
            QualType O = canon(C, strip(other)->getType());
            if (!O->isArithmeticType() || O->isEnumeralType()) return false;
            QualType Op = promote(C, O);
            QualType nct = uac(C, Sp, Op);
            if (C.hasSameType(nct, used)) { *rule = "arith-conversion"; return true; }
            return false;
        }
        if (auto *UO = dyn_cast<UnaryOperator>(P)) {
            UnaryOperatorKind k = UO->getOpcode();
            if (k == UO_LNot) { *rule = "truth"; return true; }
            if ((k == UO_Minus || k == UO_Not || k == UO_Plus) && C.hasSameType(Sp, used)) { *rule = "unary-promotion"; return true; }
            return false;
        }
        if (auto *CO = dyn_cast<ConditionalOperator>(P)) {
            if (CO->getCond() == slot) { *rule = "truth"; return true; }
            return false;
        }
        if (auto *IS = dyn_cast<IfStmt>(P)) { if (IS->getCond() == slot) { *rule = "truth"; return true; } return false; }
        if (auto *WS = dyn_cast<WhileStmt>(P)) { if (WS->getCond() == slot) { *rule = "truth"; return true; } return false; }
        if (auto *DS = dyn_cast<DoStmt>(P)) { if (DS->getCond() == slot) { *rule = "truth"; return true; } return false; }
        if (auto *FS = dyn_cast<ForStmt>(P)) { if (FS->getCond() == slot) { *rule = "truth"; return true; } return false; }
        if (auto *CS = dyn_cast<CStyleCastExpr>(P)) {
            QualType T = canon(C, CS->getType());
            if ((plain_int(T) || plain_float(T)) && C.hasSameType(used, T)) { *rule = "cast-chain"; return true; }
            return false;
        }
        if (auto *CA = dyn_cast<CallExpr>(P)) {
            const FunctionDecl *FD = CA->getDirectCallee();
            if (!FD) return false;
            for (unsigned i = 0; i < CA->getNumArgs(); i++)
                if (CA->getArg(i) == slot) {
                    if (i >= FD->getNumParams()) return false;  // variadic: default promotions
                    QualType T = canon(C, FD->getParamDecl(i)->getType());
                    if ((plain_int(T) || plain_float(T)) && C.hasSameType(used, T)) { *rule = "argument-conversion"; return true; }
                    return false;
                }
            return false;
        }
        if (isa<ReturnStmt>(P)) {
            // `used` is the function's return type (Sema converts to it)
            *rule = "return-conversion";
            return plain_int(used) || plain_float(used);
        }
        return false;
    }

    bool VisitCStyleCastExpr(CStyleCastExpr *CE)
    {
        if (!in_main_file(X, CE->getLParenLoc()) || !in_main_file(X, CE->getRParenLoc())) return true;
        if (!in_main_file(X, CE->getSubExprAsWritten()->getBeginLoc())) return true;
        if (touched.count(CE)) return true;
        const Stmt *P = nullptr;
        const char *rule = "";
        if (!decide(CE, &P, &rule)) return true;
        if (P && touched.count(P)) return true;
        // siblings of a binary operator / members of a cast chain wait a round
        touched.insert(CE);
        if (P) touched.insert(P);
        touched.insert(strip(CE->getSubExprAsWritten()));
        for (const Stmt *c : CE->children()) touched.insert(c);
        out.push_back({off(X, CE->getLParenLoc()), tok_end(X, CE->getRParenLoc()), "", P_CASTS, rule});
        X.res.counts[std::string("casts/") + rule]++;
        return true;
    }
};

// -------------------------------------------------------- pass: parens ----
static int prec_of(const Expr *E)
{
    E = E->IgnoreImplicit();
    if (auto *B = dyn_cast<BinaryOperator>(E)) {
        switch (B->getOpcode()) {
        case BO_Comma: return 1;
        case BO_Assign: case BO_MulAssign: case BO_DivAssign: case BO_RemAssign: case BO_AddAssign:
        case BO_SubAssign: case BO_ShlAssign: case BO_ShrAssign: case BO_AndAssign: case BO_XorAssign:
        case BO_OrAssign: return 2;
        case BO_LOr: return 4;
        case BO_LAnd: return 5;
        case BO_Or: return 6;
        case BO_Xor: return 7;
        case BO_And: return 8;
        case BO_EQ: case BO_NE: return 9;
        case BO_LT: case BO_GT: case BO_LE: case BO_GE: return 10;
        case BO_Shl: case BO_Shr: return 11;
        case BO_Add: case BO_Sub: return 12;
        case BO_Mul: case BO_Div: case BO_Rem: return 13;
        default: return 0;
        }
    }
    if (isa<ConditionalOperator>(E) || isa<BinaryConditionalOperator>(E)) return 3;
    if (isa<CStyleCastExpr>(E)) return 14;
    if (auto *U = dyn_cast<UnaryOperator>(E)) {
        if (U->isPostfix()) return 16;
        if (U->getOpcode() == UO_Extension || U->getOpcode() == UO_Real || U->getOpcode() == UO_Imag) return 0;
        return 15;
    }
    if (isa<UnaryExprOrTypeTraitExpr>(E)) return 15;
    if (isa<CallExpr>(E) || isa<ArraySubscriptExpr>(E) || isa<MemberExpr>(E) || isa<CompoundLiteralExpr>(E)) return 16;
    if (isa<ParenExpr>(E) || isa<DeclRefExpr>(E) || isa<IntegerLiteral>(E) || isa<FloatingLiteral>(E) ||
        isa<StringLiteral>(E) || isa<CharacterLiteral>(E) || isa<StmtExpr>(E) || isa<PredefinedExpr>(E))
        return 17;
    return 0;  // unknown: never unwrap
}

static bool is_arith_op(BinaryOperatorKind k)
{
    return k == BO_Add || k == BO_Sub || k == BO_Mul || k == BO_Div || k == BO_Rem;
}
static bool is_cmp_op(BinaryOperatorKind k)
{
    return k == BO_EQ || k == BO_NE || k == BO_LT || k == BO_GT || k == BO_LE || k == BO_GE;
}

struct ParenPass : RecursiveASTVisitor<ParenPass> {
    Ctx &X;
    std::vector<Edit> &out;
    std::set<const Stmt *> touched;
    ParenPass(Ctx &x, std::vector<Edit> &o) : X(x), out(o) {}

    // minimum precedence the slot accepts; -1: keep the parens
    int required(const ParenExpr *PE, const Expr *child, const char **rule)
    {
        const Stmt *slot = nullptr;
        const Decl *dctx = nullptr;
        const Stmt *P = context_of(X, PE, false, &slot, &dctx);
        int cp = prec_of(child);
        const Expr *cs = child->IgnoreImplicit();
        bool child_assign = isa<BinaryOperator>(cs) && cast<BinaryOperator>(cs)->isAssignmentOp();
        if (!P) {
            if (dctx && isa<VarDecl>(dctx)) { *rule = "initializer"; return 2; }
            return -1;
        }
        if (auto *B = dyn_cast<BinaryOperator>(P)) {
            BinaryOperatorKind k = B->getOpcode();
            bool lhs = B->getLHS() == slot;
            int p = prec_of(B);
            if (B->isAssignmentOp()) { *rule = "assignment"; return lhs ? 15 : 2; }
            if (k == BO_Comma) { *rule = "comma"; return lhs ? 1 : 2; }
            if (auto *CB = dyn_cast<BinaryOperator>(cs)) {
                BinaryOperatorKind ck = CB->getOpcode();
                if (ck != k) {
                    // keep grouping that readers (and -Wparentheses) expect spelled out
                    bool ok = false;
                    if (is_arith_op(ck) && (is_arith_op(k) || is_cmp_op(k) || k == BO_LAnd || k == BO_LOr)) ok = true;
                    if ((is_cmp_op(ck) || ck == BO_Shl || ck == BO_Shr) && (k == BO_LAnd || k == BO_LOr)) ok = true;
                    if (is_cmp_op(ck) && is_cmp_op(k)) ok = false;
                    if (!ok) return -1;
                }
            }
            if (isa<ConditionalOperator>(cs)) return -1;
            // floating point: (a + b) - c spells out the evaluation order the
            // result depends on; keep it visible
            if (auto *CB = dyn_cast<BinaryOperator>(cs))
                if (CB->getType()->isRealFloatingType() && prec_of(CB) == p && (is_arith_op(k)))
                    return -1;
            *rule = "binary-operand";
            return lhs ? p : p + 1;
        }
        if (auto *CO = dyn_cast<ConditionalOperator>(P)) {
            if (isa<ConditionalOperator>(cs)) return -1;
            *rule = "conditional";
            if (CO->getCond() == slot) {
                // `(n & 1) ? a : b`: only comparisons, logic and unary-level
                // operands lose their parens in a condition
                if (auto *CB = dyn_cast<BinaryOperator>(cs))
                    if (!is_cmp_op(CB->getOpcode()) && CB->getOpcode() != BO_LAnd && CB->getOpcode() != BO_LOr)
                        return -1;
                return 4;
            }
            return CO->getTrueExpr() == slot ? 1 : 3;
        }
        if (auto *U = dyn_cast<UnaryOperator>(P)) {
            UnaryOperatorKind k = U->getOpcode();
            *rule = "unary-operand";
            if (U->isPostfix()) return 16;
            if (k == UO_PreInc || k == UO_PreDec) return 15;
            if (k == UO_Extension || k == UO_Real || k == UO_Imag) return -1;
            return 14;
        }
        if (isa<CStyleCastExpr>(P)) { *rule = "cast-operand"; return 14; }
        if (auto *CA = dyn_cast<CallExpr>(P)) {
            if (CA->getCallee() == slot) return -1;
            *rule = "argument";
            return 2;
        }
        if (auto *AS = dyn_cast<ArraySubscriptExpr>(P)) {
            *rule = "subscript";
            return AS->getIdx() == slot ? 1 : 16;
        }
        if (isa<MemberExpr>(P)) { *rule = "member-base"; return 16; }
        if (isa<InitListExpr>(P)) { *rule = "initializer"; return 2; }
        if (isa<ParenExpr>(P)) { *rule = "double-parens"; return 1; }
        auto cond_slot = [&](const Stmt *cond) -> int {
            if (cond != slot) { *rule = "statement"; return 1; }
            if (child_assign) return -1;  // `if ((a = b))`: keep, as -Wparentheses wants
            *rule = "condition";
            return 1;
        };
        if (auto *IS = dyn_cast<IfStmt>(P)) return cond_slot(IS->getCond());
        if (auto *WS = dyn_cast<WhileStmt>(P)) return cond_slot(WS->getCond());
        if (auto *DS = dyn_cast<DoStmt>(P)) return cond_slot(DS->getCond());
        if (auto *FS = dyn_cast<ForStmt>(P)) return cond_slot(FS->getCond());
        if (auto *SS = dyn_cast<SwitchStmt>(P)) return cond_slot(SS->getCond());
        if (isa<ReturnStmt>(P)) { *rule = "return"; return 1; }
        if (isa<CompoundStmt>(P) || isa<LabelStmt>(P) || isa<DefaultStmt>(P)) { *rule = "statement"; return 1; }
        if (auto *CS = dyn_cast<CaseStmt>(P)) { if (CS->getSubStmt() == slot) { *rule = "statement"; return 1; } return -1; }
        return -1;
    }

    bool VisitParenExpr(ParenExpr *PE)
    {
        if (!in_main_file(X, PE->getLParen()) || !in_main_file(X, PE->getRParen())) return true;
        if (touched.count(PE)) return true;
        const Expr *child = PE->getSubExpr();
        if (!in_main_file(X, child->getBeginLoc()) || !in_main_file(X, child->getEndLoc())) return true;
        const char *rule = "";
        int need = required(PE, child, &rule);
        if (need < 0) return true;
        int cp = prec_of(child);
        if (cp == 0 || cp < need) return true;
        touched.insert(PE);
        touched.insert(child->IgnoreImplicit());
        unsigned lb = off(X, PE->getLParen()), rb = off(X, PE->getRParen());
        out.push_back({lb, lb + 1, "", P_PARENS, rule});
        out.push_back({rb, rb + 1, "", P_PARENS, rule});
        X.res.counts[std::string("parens/") + rule]++;
        return true;
    }
};

// ------------------------------------------------------ pass: hexfloat ----
// Hex float literal -> the shortest decimal literal that clang parses to the
// identical bit pattern in the literal's own type (checked with APFloat).
static std::string decimal_for(const llvm::APFloat &V, const llvm::fltSemantics &sem, const std::string &suffix,
                               bool *ok)
{
    *ok = false;
    double d = &sem == &llvm::APFloat::IEEEsingle() ? (double)V.convertToFloat() : V.convertToDouble();
    for (int p = 1; p <= 17; p++) {
        char buf[64];
        snprintf(buf, sizeof buf, "%.*g", p, d);
        std::string s = buf;
        // normalise: exponent without '+' / leading zeros; always a '.' or 'e'
        size_t e = s.find('e');
        std::string mant = e == std::string::npos ? s : s.substr(0, e);
        std::string ex = e == std::string::npos ? "" : s.substr(e + 1);
        if (!ex.empty()) {
            bool neg = ex[0] == '-';
            size_t i = (ex[0] == '-' || ex[0] == '+') ? 1 : 0;
            while (i + 1 < ex.size() && ex[i] == '0') i++;
            ex = (neg ? "-" : "") + ex.substr(i);
        }
        if (mant.find('.') == std::string::npos) mant += ".0";
        std::string lit = mant + (ex.empty() ? "" : "e" + ex);
        llvm::APFloat back(sem);
        auto st = back.convertFromString(lit, llvm::APFloat::rmNearestTiesToEven);
        if (!st) continue;
        if (back.bitcastToAPInt() == V.bitcastToAPInt()) {
            *ok = true;
            return lit + suffix;
        }
    }
    return "";
}

struct HexFloatPass : RecursiveASTVisitor<HexFloatPass> {
    Ctx &X;
    std::vector<Edit> &out;
    HexFloatPass(Ctx &x, std::vector<Edit> &o) : X(x), out(o) {}
    bool VisitFloatingLiteral(FloatingLiteral *FL)
    {
        SourceLocation L = FL->getLocation();
        if (!in_main_file(X, L)) return true;
        unsigned b = off(X, L), e = tok_end(X, L);
        std::string sp = X.text.substr(b, e - b);
        if (sp.size() < 2 || sp[0] != '0' || (sp[1] != 'x' && sp[1] != 'X')) return true;
        const llvm::fltSemantics &sem = FL->getSemantics();
        if (&sem != &llvm::APFloat::IEEEsingle() && &sem != &llvm::APFloat::IEEEdouble()) {
            X.res.notes.push_back("hexfloat: left alone (long double): " + sp);
            return true;
        }
        size_t k = sp.size();
        while (k > 0 && (sp[k - 1] == 'f' || sp[k - 1] == 'F' || sp[k - 1] == 'l' || sp[k - 1] == 'L')) k--;
        std::string suffix = sp.substr(k);
        bool ok;
        std::string lit = decimal_for(FL->getValue(), sem, suffix, &ok);
        if (!ok) {
            X.res.notes.push_back("hexfloat: no round-trip decimal: " + sp);
            return true;
        }
        out.push_back({b, e, lit, P_HEXFLOAT, sp});
        X.res.counts["hexfloat/literal"]++;
        return true;
    }
};

// ------------------------------------------------------ pass: stmtexpr ----
// Inline the generated temporaries of a read-modify-write statement
// expression:
//   ({ u32 _t = A; pp_st_s32(_t, (s32)pp_ld_s32(_t) | (s32)(B)); })
//       -> pp_st_s32(A, (s32)pp_ld_s32(A) | (s32)(B))
//   ({ u32 _t = A; u8 _o = pp_ld_u8(_t); u8 _n = (u8)(_o - 1); pp_st_u8(_t, _n); _o; });
//       -> pp_st_u8(A, (u8)(pp_ld_u8(A) - 1));        (value discarded only)
// Conditions (all checked on the AST):
//   * the body is: declarations of generated temporaries (`_name`, local,
//     scalar, initialised, never written or address-taken), one effect
//     statement that is a call to pp_st_*, and optionally a trailing bare
//     temporary (only when the statement expression's value is discarded);
//   * the effect's arguments, after substitution, contain no side effects and
//     no calls except the pure loads pp_ld_* (so no store or call is reordered
//     against a load, and no load is dropped or duplicated);
//   * a temporary with a load in its initialiser is used exactly once; one
//     used several times (the address `_t`) has an initialiser with no loads,
//     calls or side effects (only constants, locals and arithmetic), so the
//     duplicated text computes the same value with no memory access.
// Every memory access and call therefore happens the same number of times, in
// the same order, as before.
static bool is_pp_ld(const FunctionDecl *FD)
{
    static const std::regex re("^pp_ld_(u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)$");
    return FD && std::regex_match(FD->getNameAsString(), re);
}
static bool is_pp_st(const FunctionDecl *FD)
{
    static const std::regex re("^pp_st_(u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)$");
    return FD && std::regex_match(FD->getNameAsString(), re);
}

// purity: 0 = no memory access/calls/side effects, 1 = loads via pp_ld_* only, 2 = impure
static int purity(const Stmt *S, const std::map<const VarDecl *, int> *temps = nullptr)
{
    if (!S) return 0;
    if (temps)
        if (auto *D = dyn_cast<DeclRefExpr>(S))
            if (auto *V = dyn_cast<VarDecl>(D->getDecl())) {
                auto it = temps->find(V);
                if (it != temps->end()) return it->second;
            }
    int r = 0;
    if (auto *CE = dyn_cast<CallExpr>(S)) {
        if (!is_pp_ld(CE->getDirectCallee())) return 2;
        r = 1;
    } else if (auto *U = dyn_cast<UnaryOperator>(S)) {
        if (U->isIncrementDecrementOp() || U->getOpcode() == UO_AddrOf || U->getOpcode() == UO_Deref) return 2;
    } else if (auto *B = dyn_cast<BinaryOperator>(S)) {
        if (B->isAssignmentOp() || B->getOpcode() == BO_Comma) return 2;
    } else if (auto *D = dyn_cast<DeclRefExpr>(S)) {
        const ValueDecl *V = D->getDecl();
        if (isa<FunctionDecl>(V)) return 0;  // callee
        if (isa<EnumConstantDecl>(V)) return 0;
        auto *VD = dyn_cast<VarDecl>(V);
        if (!VD || !VD->isLocalVarDeclOrParm() || VD->getType().isVolatileQualified()) return 2;
    } else if (isa<IntegerLiteral>(S) || isa<FloatingLiteral>(S) || isa<CharacterLiteral>(S) || isa<ParenExpr>(S) ||
               isa<ImplicitCastExpr>(S) || isa<CStyleCastExpr>(S) || isa<ConditionalOperator>(S) ||
               isa<UnaryExprOrTypeTraitExpr>(S)) {
        // ok
    } else {
        return 2;
    }
    if (auto *CS = dyn_cast<CastExpr>(S))
        if (CS->getType().isVolatileQualified()) return 2;
    for (const Stmt *c : S->children()) r = std::max(r, purity(c, temps));
    return r;
}

static void collect_refs(const Stmt *S, const VarDecl *V, std::vector<const DeclRefExpr *> &out)
{
    if (!S) return;
    if (auto *D = dyn_cast<DeclRefExpr>(S))
        if (D->getDecl() == V) out.push_back(D);
    for (const Stmt *c : S->children()) collect_refs(c, V, out);
}

struct StmtExprPass : RecursiveASTVisitor<StmtExprPass> {
    Ctx &X;
    std::vector<Edit> &out;
    std::vector<std::pair<unsigned, unsigned>> done;  // ranges rewritten this round
    StmtExprPass(Ctx &x, std::vector<Edit> &o) : X(x), out(o) {}

    bool inside_done(unsigned b, unsigned e)
    {
        for (auto &r : done)
            if (b < r.second && r.first < e) return true;
        return false;
    }

    // value of the statement expression is discarded?
    bool discarded(const StmtExpr *SE)
    {
        const Stmt *slot = nullptr;
        const Stmt *P = context_of(X, SE, true, &slot, nullptr);
        if (!P) return false;
        if (isa<CompoundStmt>(P) || isa<LabelStmt>(P) || isa<DefaultStmt>(P)) return true;
        if (auto *C = dyn_cast<CaseStmt>(P)) return C->getSubStmt() == slot;
        if (auto *I = dyn_cast<IfStmt>(P)) return I->getCond() != slot;
        if (auto *W = dyn_cast<WhileStmt>(P)) return W->getCond() != slot;
        if (auto *D = dyn_cast<DoStmt>(P)) return D->getCond() != slot;
        if (auto *F = dyn_cast<ForStmt>(P)) return F->getCond() != slot;
        return false;
    }

    // text of node S with every DeclRefExpr to a key of `sub` replaced
    std::string subst_text(const Stmt *S, const std::map<const VarDecl *, std::string> &sub)
    {
        unsigned b = off(X, S->getBeginLoc()), e = tok_end(X, S->getEndLoc());
        std::vector<std::pair<unsigned, std::pair<unsigned, std::string>>> reps;
        std::vector<const Stmt *> stack{S};
        while (!stack.empty()) {
            const Stmt *c = stack.back();
            stack.pop_back();
            if (!c) continue;
            if (auto *D = dyn_cast<DeclRefExpr>(c)) {
                auto *V = dyn_cast<VarDecl>(D->getDecl());
                auto it = V ? sub.find(V) : sub.end();
                if (it != sub.end()) {
                    unsigned db = off(X, D->getLocation());
                    reps.push_back({db, {tok_end(X, D->getLocation()), it->second}});
                }
            }
            for (const Stmt *ch : c->children()) stack.push_back(ch);
        }
        std::sort(reps.begin(), reps.end());
        std::string r;
        unsigned pos = b;
        for (auto &x : reps) {
            r += X.text.substr(pos, x.first - pos);
            r += x.second.second;
            pos = x.second.first;
        }
        r += X.text.substr(pos, e - pos);
        return r;
    }

    bool VisitStmtExpr(StmtExpr *SE)
    {
        if (!range_in_main(X, SE->getSourceRange()) || !all_locs_plain(X, SE)) return true;
        unsigned sb = off(X, SE->getLParenLoc()), se = tok_end(X, SE->getRParenLoc());
        if (inside_done(sb, se)) return true;
        CompoundStmt *CS = SE->getSubStmt();
        std::vector<const VarDecl *> temps;
        std::map<const VarDecl *, unsigned> semi;  // offset of each declaration's ';'
        std::vector<const Stmt *> rest;
        static const std::regex tmpname("^_[a-z]+[0-9]*$");
        for (Stmt *s : CS->body()) {
            if (auto *DS = dyn_cast<DeclStmt>(s)) {
                if (!rest.empty() || !DS->isSingleDecl()) return true;
                auto *VD = dyn_cast<VarDecl>(DS->getSingleDecl());
                if (!VD || !VD->hasInit() || VD->getStorageClass() != SC_None || !VD->isLocalVarDecl()) return true;
                if (!std::regex_match(VD->getNameAsString(), tmpname)) return true;
                if (!VD->getType()->isScalarType() || VD->getType().isVolatileQualified()) return true;
                temps.push_back(VD);
                semi[VD] = off(X, DS->getEndLoc());
            } else {
                rest.push_back(s);
            }
        }
        if (temps.empty() || rest.empty() || rest.size() > 2) return true;
        auto *effect = dyn_cast<CallExpr>(rest[0]);
        if (!effect || !is_pp_st(effect->getDirectCallee())) return true;
        bool has_trailer = rest.size() == 2;
        if (has_trailer) {
            auto *tr = dyn_cast<Expr>(rest[1]);
            if (!tr) return true;
            auto *dr = dyn_cast<DeclRefExpr>(tr->IgnoreParenImpCasts());
            if (!dr || std::find(temps.begin(), temps.end(), dr->getDecl()) == temps.end()) return true;
            if (!discarded(SE)) return true;
        }
        // every temp: only read (lvalue-to-rvalue), in later statements
        std::map<const VarDecl *, std::string> sub;
        std::map<const VarDecl *, int> eff;  // effective purity of each temp (through earlier temps)
        for (size_t i = 0; i < temps.size(); i++) {
            const VarDecl *V = temps[i];
            std::vector<const DeclRefExpr *> refs;
            for (size_t j = i + 1; j < temps.size(); j++) collect_refs(temps[j]->getInit(), V, refs);
            collect_refs(effect, V, refs);
            for (const DeclRefExpr *r : refs) {
                const Stmt *p = parent_stmt(X, r);
                auto *ic = p ? dyn_cast<ImplicitCastExpr>(p) : nullptr;
                if (!ic || ic->getCastKind() != CK_LValueToRValue) return true;
            }
            int pu = purity(V->getInit(), &eff);
            eff[V] = pu;
            if (pu == 2) return true;
            if (pu == 1 && refs.size() != 1) return true;  // a load is never dropped or duplicated
            if (refs.empty() && pu != 0) return true;
            std::string init = subst_text(V->getInit(), sub);
            {   // a comment between the initialiser and its ';' travels with it
                unsigned ie_end = tok_end(X, V->getInit()->getEndLoc());
                std::string tail = X.text.substr(ie_end, semi[V] - ie_end);
                size_t a = tail.find_first_not_of(" \t"), b = tail.find_last_not_of(" \t");
                if (a != std::string::npos) {
                    std::string t = tail.substr(a, b - a + 1);
                    if (t.size() >= 4 && t.compare(0, 2, "/*") == 0 && t.compare(t.size() - 2, 2, "*/") == 0 &&
                        t.find("*/") == t.size() - 2 && t.find('\n') == std::string::npos)
                        init += " " + t;
                }
            }
            const Expr *ie = V->getInit()->IgnoreImplicit();
            if (!X.C.hasSameType(canon(X.C, ie->getType()), canon(X.C, V->getType()))) {
                std::string tn = V->getType().getAsString(X.C.getPrintingPolicy());
                init = "(" + tn + ")(" + init + ")";
            } else if (prec_of(ie) < 16) {
                init = "(" + init + ")";
            }
            sub[V] = init;
        }
        for (unsigned i = 0; i < effect->getNumArgs(); i++)
            if (purity(effect->getArg(i), &eff) == 2) return true;
        // comments: the initialisers' and the effect's text is carried over
        // (with its comments); a comment anywhere else would be lost: keep
        {
            std::vector<std::pair<unsigned, unsigned>> keep;
            for (const VarDecl *V : temps)
                keep.push_back({off(X, V->getInit()->getBeginLoc()), semi[V]});
            keep.push_back({off(X, effect->getBeginLoc()), tok_end(X, effect->getEndLoc())});
            std::sort(keep.begin(), keep.end());
            unsigned pos = sb;
            std::string rest_text;
            for (auto &k : keep) {
                if (k.first > pos) rest_text += X.text.substr(pos, k.first - pos);
                pos = std::max(pos, k.second);
            }
            rest_text += X.text.substr(pos, se - pos);
            if (rest_text.find("/*") != std::string::npos || rest_text.find("//") != std::string::npos) return true;
        }
        std::string text = subst_text(effect, sub);
        done.push_back({sb, se});
        out.push_back({sb, se, text, P_STMTEXPR, has_trailer ? "rmw-discarded" : "rmw-value"});
        X.res.counts[std::string("stmtexpr/") + (has_trailer ? "rmw-discarded" : "rmw-value")]++;
        return true;
    }
};

// -------------------------------------------------------- pass: rename ----
// TSV: old <TAB> new [<TAB> kind [<TAB> scope]]
//   kind: function | global | static | local | any (default any)
//   scope: for `local`, the enclosing function's name; for `static`, the file
//          basename; empty = everywhere.
struct RenameRule {
    std::string old_name, new_name, kind, scope;
};
static std::vector<RenameRule> g_rename;
// the rules by old name (a table of thousands of rows: looked up, not scanned, for every declaration)
static std::map<std::string, std::vector<const RenameRule *>> g_rename_by_old;
static const std::vector<const RenameRule *> &rules_for(const std::string &old)
{
    static const std::vector<const RenameRule *> none;
    if (g_rename_by_old.empty() && !g_rename.empty())
        for (const RenameRule &R : g_rename) g_rename_by_old[R.old_name].push_back(&R);
    auto it = g_rename_by_old.find(old);
    return it == g_rename_by_old.end() ? none : it->second;
}

struct RenamePass : RecursiveASTVisitor<RenamePass> {
    Ctx &X;
    std::vector<Edit> &out;
    std::map<std::string, std::vector<const NamedDecl *>> decls_by_name;
    std::set<const Decl *> marked;
    std::map<const Decl *, const RenameRule *> rule_of;
    std::set<unsigned> edited;
    RenamePass(Ctx &x, std::vector<Edit> &o) : X(x), out(o) {}

    bool matches(const NamedDecl *D, const RenameRule &R)
    {
        if (D->getNameAsString() != R.old_name) return false;
        std::string base = llvm::sys::path::filename(X.SM.getFileEntryRefForID(X.main)->getName()).str();
        if (auto *FD = dyn_cast<FunctionDecl>(D)) {
            if (R.kind == "function" || R.kind == "any") return true;
            if (R.kind == "static") return FD->getStorageClass() == SC_Static && (R.scope.empty() || R.scope == base);
            return false;
        }
        if (auto *VD = dyn_cast<VarDecl>(D)) {
            if (VD->isLocalVarDeclOrParm()) {
                if (R.kind != "local" && R.kind != "any") return false;
                if (R.scope.empty()) return true;
                auto *FD = dyn_cast_or_null<FunctionDecl>(VD->getParentFunctionOrMethod());
                return FD && FD->getNameAsString() == R.scope;
            }
            if (VD->getStorageClass() == SC_Static)
                return (R.kind == "static" || R.kind == "any") && (R.scope.empty() || R.scope == base);
            return R.kind == "global" || R.kind == "any";
        }
        return false;
    }
    bool VisitNamedDecl(NamedDecl *D)
    {
        if (!D->getIdentifier()) return true;
        decls_by_name[D->getNameAsString()].push_back(D);
        for (const RenameRule *Rp : rules_for(D->getNameAsString()))
            if (matches(D, *Rp)) {
                marked.insert(D->getCanonicalDecl());
                rule_of[D->getCanonicalDecl()] = Rp;
            }
        return true;
    }
    void edit_at(SourceLocation L, const std::string &nn, const char *what)
    {
        if (L.isMacroID()) {
            if (X.SM.isMacroArgExpansion(L)) L = X.SM.getSpellingLoc(L);
            else {
                X.res.notes.push_back(std::string("rename: ") + what + " inside a macro body at " +
                                      X.SM.getSpellingLoc(L).printToString(X.SM) + ": left alone");
                X.res.error = "rename: occurrence inside a macro body (see notes)";
                return;
            }
        }
        if (!in_main_file(X, L)) {
            // declared in a header: report (headers are renamed by running the
            // tool on them as part of the tree; see )
            X.res.notes.push_back(std::string("rename: ") + what + " in another file " + L.printToString(X.SM));
            return;
        }
        unsigned b = off(X, L);
        if (!edited.insert(b).second) return;
        out.push_back({b, tok_end(X, L), nn, P_RENAME, what});
        X.res.counts["rename/occurrence"]++;
    }
    void finish(TranslationUnitDecl *TU)
    {
        TraverseDecl(TU);
        // collision check: the new name must not already name another declaration
        for (const Decl *D : marked) {
            const RenameRule *R = rule_of[D];
            auto it = decls_by_name.find(R->new_name);
            if (it != decls_by_name.end())
                for (const NamedDecl *o : it->second)
                    if (!marked.count(o->getCanonicalDecl())) {
                        X.res.error = "rename: " + R->old_name + " -> " + R->new_name + " collides with an existing declaration";
                        return;
                    }
        }
        Second s(*this);
        s.TraverseDecl(TU);
    }
    struct Second : RecursiveASTVisitor<Second> {
        RenamePass &P;
        Second(RenamePass &p) : P(p) {}
        bool VisitNamedDecl(NamedDecl *D)
        {
            if (P.marked.count(D->getCanonicalDecl()))
                P.edit_at(D->getLocation(), P.rule_of[D->getCanonicalDecl()]->new_name, "declaration");
            return true;
        }
        bool VisitDeclRefExpr(DeclRefExpr *E)
        {
            const Decl *D = E->getDecl()->getCanonicalDecl();
            if (P.marked.count(D)) P.edit_at(E->getLocation(), P.rule_of[D]->new_name, "reference");
            return true;
        }
    };
};

// ------------------------------------------------ pass: callscan / callwrap ----
// Registry calls  pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(a), pp_ai(b), pp_ai(c))  become calls of a
// function-like macro  osRecvMesg(a, b, c)  from game/runtime/rom_calls.h, which expands to exactly the same
// pp_call_i expression (so the object code is the same; the macros are made by tools/refactor/gen_call_wrappers.py
// from a scan of the tree).
//   callscan   writes one row per pp_call_* site (and the identifiers that a wrapper name would clash with) to
//              --callscan-out=FILE. No edits.
//   callwrap   rewrites the sites the table (--callwrap=TSV: addr name kind sig label ret n) covers exactly: same
//              kind, signature, label and argument count. Anything else stays as it is.
// Only whole call expressions at plain (non-macro) locations of the main file are rewritten. A call whose argument
// contains another convertible call waits one round (the inner call becomes a macro call first).
struct WrapRow {
    std::string name, kind, sig, label, ret;
    int n = 0;
};
static std::map<unsigned long long, WrapRow> g_wraps;
static std::string g_scan_out;
static bool g_loose_kind = false;  // --callwrap-loose-kind: a discarded pp_call_v / pp_call_i takes the wrapper of the other kind
static std::unordered_set<std::string> g_cand;  // names a wrapper could clash with

struct MacroTok {
    std::string sp;       // spelling
    tok::TokenKind k;
    unsigned b, e;        // offsets in the main file
};
struct MacroDef {
    std::string name;
    std::vector<MacroTok> body;
};
struct PPInfo {
    std::vector<MacroDef> defs;                 // function-like macros defined in the main file with a body
    std::map<std::string, std::string> alias;   // object-like macros that are one identifier (`#define A pp_ai`)
    struct Inc { unsigned hash; int depth; };
    std::vector<Inc> includes;
    int depth = 0;
    std::set<std::string> macros;
    std::map<std::string, char> passthru;  // file-local call macros: name -> pp_call kind letter
    void clear() { includes.clear(); depth = 0; macros.clear(); passthru.clear(); defs.clear(); alias.clear(); }
};
static PPInfo g_pp;

struct PPObs : PPCallbacks {
    SourceManager &SM;
    Preprocessor &PP;
    PPObs(SourceManager &sm, Preprocessor &pp) : SM(sm), PP(pp) {}
    // `#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)`: a macro that only passes a
    // registry call through. A call of it is rewritten like a written-out pp_call.
    void note_passthrough(const Token &T, const MacroDirective *MD)
    {
        if (!MD || !T.getIdentifierInfo()) return;
        const MacroInfo *MI = MD->getMacroInfo();
        std::string name = T.getIdentifierInfo()->getName().str();
        g_pp.passthru.erase(name);
        if (MI && !MI->isFunctionLike() && MI->getNumTokens() == 1 && MI->tokens()[0].is(tok::identifier))
            g_pp.alias[name] = PP.getSpelling(MI->tokens()[0]);
        if (MI && MI->getNumTokens() > 0 && T.getLocation().isFileID() && SM.isWrittenInMainFile(T.getLocation())) {
            MacroDef d;
            d.name = name;
            bool ok = true;
            for (const Token &k : MI->tokens()) {
                if (!k.getLocation().isFileID() || !SM.isWrittenInMainFile(k.getLocation())) { ok = false; break; }
                unsigned b = SM.getFileOffset(k.getLocation());
                d.body.push_back({PP.getSpelling(k), k.getKind(), b, b + k.getLength()});
            }
            if (ok) g_pp.defs.push_back(d);
        }
        if (!MI || !MI->isFunctionLike() || !MI->isVariadic() || MI->getNumParams() != 5) return;
        std::vector<std::string> t;
        for (const Token &k : MI->tokens()) t.push_back(PP.getSpelling(k));
        std::vector<std::string> want;
        std::string fn = t.empty() ? "" : t[0];
        want.push_back(fn);
        want.push_back("(");
        for (int i = 0; i < 4; i++) { want.push_back(MI->params()[i]->getName().str()); want.push_back(","); }
        if (t.size() == want.size() + 3) { want.push_back("##"); want.push_back("__VA_ARGS__"); want.push_back(")"); }
        else { want.push_back("__VA_ARGS__"); want.push_back(")"); }
        if (fn.size() != 9 || fn.compare(0, 8, "pp_call_") != 0 || !strchr("vifdl", fn[8]) || t != want) return;
        g_pp.passthru[name] = fn[8];
    }
    void InclusionDirective(SourceLocation Hash, const Token &, StringRef, bool, CharSourceRange, OptionalFileEntryRef,
                            StringRef, StringRef, const Module *, bool, SrcMgr::CharacteristicKind) override
    {
        if (Hash.isValid() && Hash.isFileID() && SM.isWrittenInMainFile(Hash))
            g_pp.includes.push_back({SM.getFileOffset(Hash), g_pp.depth});
    }
    void If(SourceLocation, SourceRange, ConditionValueKind) override { g_pp.depth++; }
    void Ifdef(SourceLocation, const Token &, const MacroDefinition &) override { g_pp.depth++; }
    void Ifndef(SourceLocation, const Token &, const MacroDefinition &) override { g_pp.depth++; }
    void Endif(SourceLocation, SourceLocation) override { g_pp.depth--; }
    void MacroDefined(const Token &T, const MacroDirective *MD) override
    {
        note_passthrough(T, MD);
        if (g_cand.empty() || !T.getIdentifierInfo()) return;
        if (llvm::sys::path::filename(SM.getFilename(SM.getSpellingLoc(T.getLocation()))) == "rom_calls.h") return;  // the wrappers themselves
        std::string n = T.getIdentifierInfo()->getName().str();
        if (g_cand.count(n)) g_pp.macros.insert(n);
    }
};

static bool ppcall_kind(const FunctionDecl *FD, char *kind)
{
    if (!FD) return false;
    std::string n = FD->getNameAsString();
    if (n.size() == 9 && n.compare(0, 8, "pp_call_") == 0 && strchr("vifdl", n[8])) {
        *kind = n[8];
        return true;
    }
    return false;
}

struct Site {
    char kind = 0;
    bool have_addr = false;
    unsigned long long addr = 0;
    std::string sig, label, shape;  // shape "" = the usual literal form
    int n = -1;
    std::vector<const CallExpr *> args;  // the pp_a?(...) wrappers
};

static bool parse_site(const CallExpr *CE, Site &S)
{
    if (!ppcall_kind(CE->getDirectCallee(), &S.kind)) return false;
    if (CE->getNumArgs() < 4) { S.shape = "args<4"; return true; }
    auto *A0 = dyn_cast<IntegerLiteral>(strip(CE->getArg(0)));
    auto *A1 = dyn_cast<StringLiteral>(strip(CE->getArg(1)));
    auto *A2 = dyn_cast<StringLiteral>(strip(CE->getArg(2)));
    auto *A3 = dyn_cast<IntegerLiteral>(strip(CE->getArg(3)));
    if (A0) { S.have_addr = true; S.addr = A0->getValue().getZExtValue(); }
    if (!A0 || !A1 || !A2 || !A3) { S.shape = "non-literal"; return true; }
    S.sig = A1->getString().str();
    S.label = A2->getString().str();
    S.n = (int)A3->getValue().getZExtValue();
    if ((int)CE->getNumArgs() != 4 + S.n) { S.shape = "n!=args"; return true; }
    if ((int)S.sig.size() != S.n) { S.shape = "n!=len(sig)"; return true; }
    for (int i = 0; i < S.n; i++) {
        auto *AC = dyn_cast<CallExpr>(strip(CE->getArg(4 + i)));
        const FunctionDecl *F = AC ? AC->getDirectCallee() : nullptr;
        std::string fn = F ? F->getNameAsString() : "";
        if (!AC || AC->getNumArgs() != 1 || fn.size() != 5 || fn.compare(0, 4, "pp_a") != 0 || fn[4] != S.sig[i]) {
            S.shape = "arg kinds";
            return true;
        }
        S.args.push_back(AC);
    }
    return true;
}

struct CallPass : RecursiveASTVisitor<CallPass> {
    Ctx &X;
    std::vector<Edit> &out;
    bool scan;
    std::vector<Tok> toks;
    std::vector<std::string> kept;
    std::set<std::string> clash;
    std::string rows;
    bool postponed = false;
    CallPass(Ctx &x, std::vector<Edit> &o, bool s) : X(x), out(o), scan(s)
    {
        if (!scan) toks = raw_tokens(X.text);
    }

    bool plain(SourceLocation L) { return in_main_file(X, L); }
    // a token written in the main file: a plain location, or a token of a macro argument (its spelling is in the file)
    SourceLocation fl(SourceLocation L)
    {
        if (L.isFileID()) return in_main_file(X, L) ? L : SourceLocation();
        if (X.SM.isMacroBodyExpansion(L)) {
            // the token of an object-like alias (`#define A pp_ai`): its place is where the alias is written
            std::string m = Lexer::getImmediateMacroName(L, X.SM, X.C.getLangOpts()).str();
            auto it = g_pp.alias.find(m);
            if (it == g_pp.alias.end() || it->second.compare(0, 4, "pp_a") != 0) return SourceLocation();
            CharSourceRange r = X.SM.getImmediateExpansionRange(L);
            if (r.getBegin() != r.getEnd()) return SourceLocation();
            return fl(r.getBegin());
        }
        if (!X.SM.isMacroArgExpansion(L)) return SourceLocation();
        SourceLocation S = X.SM.getSpellingLoc(L);
        return in_main_file(X, S) ? S : SourceLocation();
    }
    // the source range of node [b, e] in the main file: plain tokens, or the whole call of a pass-through call macro
    bool node_range(SourceLocation B, SourceLocation E, unsigned *b, unsigned *e)
    {
        if (B.isFileID() && E.isFileID()) {
            if (!plain(B) || !plain(E)) return false;
            *b = off(X, B); *e = tok_end(X, E);
            return true;
        }
        if (B.isMacroID()) {
            if (!X.SM.isMacroBodyExpansion(B)) return false;   // a macro argument or other: not a macro call of ours
            std::string m = Lexer::getImmediateMacroName(B, X.SM, X.C.getLangOpts()).str();
            if (!g_pp.passthru.count(m)) return false;
        }
        CharSourceRange rb = B.isMacroID() ? X.SM.getImmediateExpansionRange(B) : CharSourceRange::getTokenRange(B, B);
        CharSourceRange re = E.isMacroID() ? X.SM.getImmediateExpansionRange(E) : CharSourceRange::getTokenRange(E, E);
        if (!rb.getBegin().isFileID() || !re.getEnd().isFileID()) return false;
        if (B.isMacroID() && E.isMacroID() && rb.getBegin() != re.getBegin()) return false;   // one invocation only
        if (!plain(rb.getBegin()) || !plain(re.getEnd())) return false;
        *b = off(X, rb.getBegin());
        *e = tok_end(X, re.getEnd());
        return *e > *b;
    }
    bool call_range(const CallExpr *CE, unsigned *b, unsigned *e) { return node_range(CE->getBeginLoc(), CE->getEndLoc(), b, e); }

    // the tokens `callee ( ... )` of a pp_a?() wrapper: offsets of the text between the parens
    bool inner_range(const CallExpr *AC, unsigned *b, unsigned *e)
    {
        SourceLocation lb = fl(AC->getBeginLoc()), le = fl(AC->getEndLoc());
        if (lb.isInvalid() || le.isInvalid()) return false;
        unsigned b0 = off(X, lb), e1 = tok_end(X, le);
        auto it = std::lower_bound(toks.begin(), toks.end(), b0, [](const Tok &t, unsigned v) { return t.b < v; });
        if (it == toks.end() || it->b != b0 || it + 1 == toks.end()) return false;
        if (X.text[(it + 1)->b] != '(' || (it + 1)->e - (it + 1)->b != 1) return false;
        if (X.text[e1 - 1] != ')') return false;
        *b = (it + 1)->e;
        *e = e1 - 1;
        return *e >= *b;
    }
    static void trim(const std::string &t, unsigned *b, unsigned *e)
    {
        while (*b < *e && isspace((unsigned char)t[*b])) (*b)++;
        while (*e > *b && isspace((unsigned char)t[*e - 1])) (*e)--;
    }
    // the text of the argument of pp_a?(E): E without a redundant outer (u32) cast and parentheses
    bool arg_text(const CallExpr *AC, std::string &txt)
    {
        unsigned b, e;
        if (!inner_range(AC, &b, &e)) return false;
        trim(X.text, &b, &e);
        if (e <= b) return false;
        const Expr *E = AC->getArg(0)->IgnoreImpCasts();
        if (auto *CS = dyn_cast<CStyleCastExpr>(E)) {
            ASTContext &C = X.C;
            const Expr *SE = CS->getSubExprAsWritten();
            QualType ST = canon(C, SE->getType());
            bool ok_src = (ST->isIntegerType() && !ST->isBooleanType()) || ST->isRealFloatingType();
            SourceLocation cl = fl(CS->getLParenLoc()), cr = fl(CS->getRParenLoc());
            if (C.hasSameType(CS->getType(), C.UnsignedIntTy) && ok_src && cl.isValid() && cr.isValid() && off(X, cl) == b) {
                unsigned nb = tok_end(X, cr);
                unsigned ne = e;
                trim(X.text, &nb, &ne);
                if (ne > nb) {
                    b = nb;
                    // (u32)(expr): the parentheses are not needed in an argument list (not for a comma expression)
                    if (auto *PE = dyn_cast<ParenExpr>(SE)) {
                        const Expr *in = PE->getSubExpr()->IgnoreImpCasts();
                        auto *BO = dyn_cast<BinaryOperator>(in);
                        SourceLocation pl = fl(PE->getLParen()), pr = fl(PE->getRParen());
                        if (pl.isValid() && pr.isValid() && off(X, pl) == b && tok_end(X, pr) == ne &&
                            !(BO && BO->getOpcode() == BO_Comma)) {
                            b = tok_end(X, pl);
                            ne = off(X, pr);
                            trim(X.text, &b, &ne);
                        }
                    }
                    e = ne;
                }
            }
        }
        txt = X.text.substr(b, e - b);
        return !txt.empty();
    }

    struct Ret {
        const CStyleCastExpr *cast = nullptr;
        const Stmt *top = nullptr, *user = nullptr, *cur = nullptr;
        const Decl *decl = nullptr;
        bool discarded = false;
    };
    const Stmt *up(const Stmt *s) { return parent_stmt(X, s); }
    Ret ret_ctx(const CallExpr *CE)
    {
        Ret R;
        const Stmt *cur = CE, *p;
        const Decl *d = nullptr;
        while ((p = parent_stmt(X, cur, &d)) && (isa<ParenExpr>(p) || isa<ImplicitCastExpr>(p))) cur = p;
        if (p && isa<CStyleCastExpr>(p)) {
            R.cast = cast<CStyleCastExpr>(p);
            cur = p;
            d = nullptr;
            while ((p = parent_stmt(X, cur, &d)) && (isa<ParenExpr>(p) || isa<ImplicitCastExpr>(p))) cur = p;
        }
        R.top = cur;
        R.user = p;
        R.cur = cur;
        R.decl = p ? nullptr : d;
        if (p) {
            if (auto *CS = dyn_cast<CompoundStmt>(p)) {
                const Stmt *pp = up(p);
                R.discarded = !(pp && isa<StmtExpr>(pp) && !CS->body_empty() && CS->body_back() == cur);
            } else if (auto *I = dyn_cast<IfStmt>(p)) R.discarded = (const Stmt *)I->getCond() != cur;
            else if (auto *W = dyn_cast<WhileStmt>(p)) R.discarded = (const Stmt *)W->getCond() != cur;
            else if (auto *D = dyn_cast<DoStmt>(p)) R.discarded = (const Stmt *)D->getCond() != cur;
            else if (auto *F = dyn_cast<ForStmt>(p)) R.discarded = (const Stmt *)F->getCond() != cur;
            else if (isa<CaseStmt>(p) || isa<DefaultStmt>(p) || isa<LabelStmt>(p) || isa<AttributedStmt>(p)) R.discarded = true;
        }
        return R;
    }
    bool int_le32(QualType T)
    {
        T = canon(X.C, T);
        return T->isIntegerType() && !T->isBooleanType() && X.C.getIntWidth(T) <= 32;
    }
    // The call is used as an unsigned 32-bit value, but only in a place where an s32 with the same bits gives the
    // same result: tested for zero / non-zero, compared for (in)equality with a value of at most 32 bits, stored or
    // passed on as an integer of at most 32 bits.
    bool sign_blind(const Ret &R)
    {
        const Stmt *p = R.user;
        if (!p) {
            if (auto *VD = dyn_cast_or_null<VarDecl>(R.decl)) return int_le32(VD->getType());
            return false;
        }
        if (auto *U = dyn_cast<UnaryOperator>(p)) return U->getOpcode() == UO_LNot;
        if (auto *B = dyn_cast<BinaryOperator>(p)) {
            if (B->getOpcode() == BO_LAnd || B->getOpcode() == BO_LOr) return true;
            bool lhs = (const Stmt *)B->getLHS() == R.cur;
            const Expr *o = lhs ? B->getRHS() : B->getLHS();
            if (B->getOpcode() == BO_EQ || B->getOpcode() == BO_NE) {
                Expr::EvalResult V;
                if (o->EvaluateAsInt(V, X.C) && V.Val.getInt() == 0) return true;
                return int_le32(o->IgnoreImpCasts()->getType());
            }
            if (B->getOpcode() == BO_Assign && !lhs) return int_le32(B->getLHS()->getType());
            return false;
        }
        if (auto *I = dyn_cast<IfStmt>(p)) return (const Stmt *)I->getCond() == R.cur;
        if (auto *W = dyn_cast<WhileStmt>(p)) return (const Stmt *)W->getCond() == R.cur;
        if (auto *D = dyn_cast<DoStmt>(p)) return (const Stmt *)D->getCond() == R.cur;
        if (auto *F = dyn_cast<ForStmt>(p)) return (const Stmt *)F->getCond() == R.cur;
        if (auto *Q = dyn_cast<ConditionalOperator>(p)) return (const Stmt *)Q->getCond() == R.cur;
        if (auto *C2 = dyn_cast<CallExpr>(p)) {
            const FunctionDecl *FD = C2->getDirectCallee();
            if (!FD) return false;
            for (unsigned i = 0; i < C2->getNumArgs() && i < FD->getNumParams(); i++)
                if ((const Stmt *)C2->getArg(i) == R.cur) return int_le32(FD->getParamDecl(i)->getType());
            return false;
        }
        if (isa<ReturnStmt>(p)) {
            const Stmt *q = p;
            while (q) {
                auto ps = X.C.getParents(*q);
                if (ps.empty()) break;
                if (auto *FD = ps[0].get<FunctionDecl>()) return int_le32(FD->getReturnType());
                q = ps[0].get<Stmt>();
            }
        }
        return false;
    }

    // can this call be rewritten now? fills the edit
    bool convert(const CallExpr *CE, const Site &S, const WrapRow &W, Edit &E, std::string *why)
    {
        unsigned cb, ce_;
        if (!call_range(CE, &cb, &ce_)) { *why = "macro context"; return false; }
        std::string txt = W.name + "(";
        for (size_t i = 0; i < S.args.size(); i++) {
            std::string a;
            if (!arg_text(S.args[i], a)) { *why = "argument text"; return false; }
            txt += (i ? ", " : "") + a;
        }
        txt += ")";
        ASTContext &C = X.C;
        Ret R = ret_ctx(CE);
        if (S.kind != W.kind[0] && !R.discarded) { *why = "kind differs and the result is used"; return false; }
        QualType orig = CE->getType();
        bool s32 = W.ret == "s32";
        const Stmt *first = CE, *last = CE;
        if (R.discarded) {
            first = last = R.top;
        } else if (W.ret != "void") {
            if (R.cast) {
                QualType T = canon(C, R.cast->getType());
                bool same = C.hasSameType(T, s32 ? C.IntTy : canon(C, orig));
                if (same) first = last = R.cast;
                else if (s32) {
                    bool narrow = T->isIntegerType() && !T->isBooleanType() && C.getIntWidth(T) <= 32;
                    if (!narrow) txt = "(u32)" + txt;
                }
            } else if (s32 && !sign_blind(R)) {
                txt = "(u32)" + txt;
            }
        }
        unsigned b, e;
        if (first == CE && last == CE) { b = cb; e = ce_; }
        else {
            unsigned b2, e2;
            if (!node_range(first->getBeginLoc(), first->getEndLoc(), &b, &e2) ||
                !node_range(last->getBeginLoc(), last->getEndLoc(), &b2, &e)) { *why = "macro context"; return false; }
        }
        E = {b, e, txt, P_CALLWRAP, "call wrapper"};
        return true;
    }

    const WrapRow *row_for(const Site &S, std::string *why, bool *loose_out = nullptr)
    {
        bool loose = false;
        struct Fin { bool *o, *l; ~Fin() { if (o) *o = *l; } } fin{loose_out, &loose};
        if (!S.shape.empty()) { *why = "shape " + S.shape; return nullptr; }
        auto it = g_wraps.find(S.addr);
        if (it == g_wraps.end()) { *why = "no wrapper"; return nullptr; }
        const WrapRow &W = it->second;
        if (W.kind[0] != S.kind) {
            bool vi = (S.kind == 'v' && W.kind[0] == 'i') || (S.kind == 'i' && W.kind[0] == 'v');
            if (!(g_loose_kind && vi)) { *why = std::string("kind ") + S.kind + " vs wrapper " + W.kind; return nullptr; }
            loose = true;
        }
        if (W.sig != S.sig) { *why = "signature \"" + S.sig + "\" vs wrapper \"" + W.sig + "\""; return nullptr; }
        // a different debug label does not matter: the wrapper's label is the function's current name; the changed
        // string is a G-obj string rename (tools/refactor/data/call_label_renames.tsv)
        return &W;
    }

    // a convertible pp_call inside the arguments of CE (so CE waits one round)
    bool has_inner_convertible(const Stmt *S)
    {
        for (const Stmt *c : S->children()) {
            if (!c) continue;
            if (auto *CE = dyn_cast<CallExpr>(c)) {
                Site s;
                if (parse_site(CE, s)) {
                    std::string why;
                    const WrapRow *W = row_for(s, &why);
                    Edit e;
                    if (W && convert(CE, s, *W, e, &why)) return true;
                }
            }
            if (has_inner_convertible(c)) return true;
        }
        return false;
    }

    std::string type_tag(const Expr *E)
    {
        ASTContext &C = X.C;
        E = E->IgnoreImpCasts();
        if (auto *CS = dyn_cast<CStyleCastExpr>(E)) {
            const Expr *SE = CS->getSubExprAsWritten();
            QualType ST = canon(C, SE->getType());
            if (C.hasSameType(CS->getType(), C.UnsignedIntTy) &&
                ((ST->isIntegerType() && !ST->isBooleanType()) || ST->isRealFloatingType()))
                E = SE;
        }
        QualType T = canon(C, E->getType());
        if (T->isPointerType() || T->isArrayType()) return "ptr";
        if (T->isIntegerType() && !T->isBooleanType()) {
            Expr::EvalResult V;
            if (E->EvaluateAsInt(V, C) && !E->HasSideEffects(C)) {
                if (V.Val.getInt().isSigned() && V.Val.getInt().isNegative()) return "int";
                if (C.hasSameType(T, C.IntTy)) return "K";
            }
        }
        return T.getAsString();
    }

    void emit_site(const CallExpr *CE, const Site &S)
    {
        unsigned rb, re_;
        bool pl = call_range(CE, &rb, &re_) || wrapper_expansion(CE);
        PresumedLoc PL = X.SM.getPresumedLoc(X.SM.getExpansionLoc(CE->getBeginLoc()));
        Ret R = ret_ctx(CE);
        std::string ctx = R.discarded ? "D" : (sign_blind(R) ? "Ub" : "U");
        std::string ct = R.cast ? canon(X.C, R.cast->getType()).getAsString() : "-";
        std::string at;
        for (size_t i = 0; i < S.args.size(); i++)
            at += (i ? "," : "") + (S.sig[i] == 'i' ? type_tag(S.args[i]->getArg(0)) : std::string(1, S.sig[i]));
        char a[32];
        if (S.have_addr) snprintf(a, sizeof a, "0x%08llX", S.addr);
        else snprintf(a, sizeof a, "?");
        rows += "site\t" + X.SM.getFilename(X.SM.getExpansionLoc(CE->getBeginLoc())).str() + "\t" +
                std::to_string(PL.isValid() ? PL.getLine() : 0) + "\t" + S.kind + "\t" + a + "\t" + S.sig + "\t" + S.label +
                "\t" + std::to_string(S.n) + "\t" + (S.shape.empty() ? "ok" : S.shape) + "\t" + (pl ? "1" : "0") + "\t" + ctx +
                "\t" + ct + "\t" + (at.empty() ? "-" : at) + "\n";
    }

    bool VisitNamedDecl(NamedDecl *D)
    {
        if (!scan || g_cand.empty() || !D->getIdentifier()) return true;
        std::string n = D->getIdentifier()->getName().str();
        if (!g_cand.count(n)) return true;
        const char *k = isa<FunctionDecl>(D) ? "function" : isa<FieldDecl>(D) ? "field" : isa<TypedefNameDecl>(D) ? "typedef"
                        : isa<EnumConstantDecl>(D) ? "enum" : isa<VarDecl>(D) ? "var" : isa<TagDecl>(D) ? "tag" : "other";
        clash.insert(n + "\t" + k);
        return true;
    }

    // a call that is the expansion of one of the wrapper macros of rom_calls.h (already rewritten)
    bool wrapper_expansion(const CallExpr *CE)
    {
        SourceLocation L = CE->getBeginLoc();
        if (!L.isMacroID() || !in_main_file(X, X.SM.getExpansionLoc(L))) return false;
        return llvm::sys::path::filename(X.SM.getFilename(X.SM.getSpellingLoc(L))) == "rom_calls.h";
    }

    bool VisitCallExpr(CallExpr *CE)
    {
        Site S;
        if (!parse_site(CE, S)) return true;
        if (scan) { emit_site(CE, S); return true; }
        if (!in_main_file(X, X.SM.getExpansionLoc(CE->getBeginLoc()))) return true;  // another file's call (a textually included .c)
        if (wrapper_expansion(CE)) return true;
        std::string why;
        const WrapRow *W = row_for(S, &why);
        Edit e;
        if (W && has_inner_convertible(CE)) { postponed = true; return true; }
        if (W && convert(CE, S, *W, e, &why)) {
            out.push_back(e);
            X.res.counts["callwrap/converted"]++;
            return true;
        }
        char a[32];
        if (S.have_addr) snprintf(a, sizeof a, "0x%08llX", S.addr);
        else snprintf(a, sizeof a, "?");
        PresumedLoc PLk = X.SM.getPresumedLoc(X.SM.getExpansionLoc(CE->getBeginLoc()));
        kept.push_back(std::string("callwrap kept ") + a + " " + (W ? W->name : S.label) + ": " + why + " @" +
                       std::to_string(PLk.isValid() ? PLk.getLine() : 0));
        return true;
    }

    // the body of a file's own call macro that is one registry call:  `#define COL(c) CV(0x800B42F0u, "i", "font_size_set", 1, A(c))`
    // (CV / CI / pp_call_<kind>, arguments in pp_a?() or an alias of it) becomes `#define COL(c) font_size_set(c)`
    void rewrite_defs()
    {
        for (const MacroDef &d : g_pp.defs) {
            const std::vector<MacroTok> &t = d.body;
            size_t n = t.size(), i = 0, tail = 0;
            std::string castT;
            bool wrapped = n >= 6 && t[0].k == tok::l_paren && t[1].k == tok::l_paren && t[2].k == tok::identifier &&
                           t[3].k == tok::r_paren && t[n - 1].k == tok::r_paren;
            if (wrapped) { castT = t[2].sp; i = 4; tail = 1; }
            if (i + 1 >= n || t[i].k != tok::identifier || t[i + 1].k != tok::l_paren) continue;
            char kind = 0;
            auto pt = g_pp.passthru.find(t[i].sp);
            if (pt != g_pp.passthru.end()) kind = pt->second;
            else if (t[i].sp.size() == 9 && t[i].sp.compare(0, 8, "pp_call_") == 0 && strchr("vifdl", t[i].sp[8])) kind = t[i].sp[8];
            if (!kind) continue;
            // the matching close paren of the call must be the last token (before the closing paren of the cast form)
            size_t close = n - 1 - tail;
            int depth = 0;
            bool match = t[close].k == tok::r_paren;
            std::vector<std::pair<size_t, size_t>> groups;   // token ranges of the call's arguments
            size_t gs = i + 2;
            for (size_t k = i + 1; match && k <= close; k++) {
                if (t[k].k == tok::l_paren) depth++;
                else if (t[k].k == tok::r_paren) {
                    depth--;
                    if (depth == 0) { if (k != close) match = false; else groups.push_back({gs, k}); }
                } else if (t[k].k == tok::comma && depth == 1) { groups.push_back({gs, k}); gs = k + 1; }
            }
            if (!match || groups.size() < 4) continue;
            auto one = [&](size_t g, tok::TokenKind kk) { return groups[g].second == groups[g].first + 1 && t[groups[g].first].k == kk; };
            if (!one(0, tok::numeric_constant) || !one(1, tok::string_literal) || !one(2, tok::string_literal) || !one(3, tok::numeric_constant)) continue;
            unsigned long long addr = strtoull(t[groups[0].first].sp.c_str(), nullptr, 16);
            std::string sig = t[groups[1].first].sp;
            sig = sig.substr(1, sig.size() - 2);
            int cnt = atoi(t[groups[3].first].sp.c_str());
            if ((int)sig.size() != cnt || (int)groups.size() != 4 + cnt) continue;
            auto w = g_wraps.find(addr);
            if (w == g_wraps.end() || w->second.kind[0] != kind || w->second.sig != sig || w->second.n != cnt) continue;
            std::string txt = w->second.name + "(";
            bool ok = true;
            for (int a = 0; a < cnt && ok; a++) {
                auto g = groups[4 + a];
                std::string fn = t[g.first].sp;
                if (g_pp.alias.count(fn)) fn = g_pp.alias[fn];
                if (g.second < g.first + 3 || t[g.first].k != tok::identifier || t[g.first + 1].k != tok::l_paren || t[g.second - 1].k != tok::r_paren ||
                    fn.size() != 5 || fn.compare(0, 4, "pp_a") != 0 || fn[4] != sig[a]) { ok = false; break; }
                unsigned b = t[g.first + 1].e, e = t[g.second - 1].b;
                trim(X.text, &b, &e);
                if (e <= b) { ok = false; break; }
                txt += (a ? ", " : "") + X.text.substr(b, e - b);
            }
            if (!ok) continue;
            txt += ")";
            const std::string &ret = w->second.ret;
            unsigned eb = t[i].b, ee = t[close].e;
            if (wrapped) {
                bool narrow = castT == "s32" || castT == "u32" || castT == "s16" || castT == "u16" || castT == "s8" || castT == "u8";
                if (ret == "s32" && castT == "s32") { eb = t[0].b; ee = t[n - 1].e; }
                else if (ret == "s32" && !narrow) txt = "(u32)" + txt;
            } else if (ret == "s32" && kind == 'i') txt = "(u32)" + txt;
            out.push_back({eb, ee, txt, P_CALLWRAP, "call macro body"});
            X.res.counts["callwrap/macro-body"]++;
        }
    }

    void finish()
    {
        if (!scan) rewrite_defs();
        if (scan) {
            for (const std::string &m : g_pp.macros) clash.insert(m + "\tmacro");
            std::string fn;
            if (auto FE = X.SM.getFileEntryRefForID(X.main)) fn = FE->getName().str();
            for (const std::string &c : clash) rows += "clash\t" + fn + "\t" + c + "\n";
            if (!g_scan_out.empty() && !rows.empty()) {
                FILE *f = fopen(g_scan_out.c_str(), "a");
                if (f) { fwrite(rows.data(), 1, rows.size(), f); fclose(f); }
            }
            return;
        }
        if (out.empty()) {
            if (!postponed) for (auto &k : kept) X.res.notes.push_back(k);
            return;
        }
        if (X.text.find("\"rom_calls.h\"") == std::string::npos) {
            unsigned first = ~0u;
            for (const Edit &e : out) first = std::min(first, e.begin);
            const PPInfo::Inc *anchor = nullptr;
            for (const PPInfo::Inc &i : g_pp.includes)
                if (i.depth == 0 && i.hash < first) anchor = &i;
            if (!anchor) { X.res.error = "callwrap: no top-level #include before the first call site"; return; }
            size_t eol = X.text.find('\n', anchor->hash);
            if (eol == std::string::npos) eol = X.text.size();
            const Tok *lastt = nullptr;
            for (const Tok &t : toks)
                if (t.b >= anchor->hash && t.e <= eol) lastt = &t;
            if (!lastt) { X.res.error = "callwrap: cannot find the include line"; return; }
            out.push_back({lastt->b, lastt->e, X.text.substr(lastt->b, lastt->e - lastt->b) + "\n#include \"rom_calls.h\"",
                           P_CALLWRAP, "include"});
            X.res.counts["callwrap/include"]++;
        }
    }
};

// ------------------------------------------------------- pass: fieldrw ----
// Phase 2: a pp_ld_<t> / pp_st_<t> call whose address is a state-map field becomes LD(field) / ST(field, v)
// (game/runtime/state.h). The address is resolved as a linear form  C + sum(k_i * idx_i)  (literals, + - * <<, casts,
// parens; every non-constant factor is one opaque index expression) and looked up in the rewrite table
// (tools/refactor/data/field_table.tsv, written by gen_state_h.py) by (C, stride, inner stride). The call's width
// and type must be the field's. Everything else stays raw and is counted by reason (fieldrw-skip:<reason>).
static bool read_file(const std::string &p, std::string &out);
struct FieldRow {
    std::string ctype, tpl;
};
static std::map<std::string, FieldRow> g_fields;  // "C:stride:inner"
struct ArrRow { unsigned long long c; unsigned stride, inner; FieldRow row; };
static std::vector<ArrRow> g_arrays;  // the indexed entries, for a constant address into element k
static bool load_field_table(const std::string &path)
{
    std::string t;
    if (!read_file(path, t)) return false;
    std::stringstream ss(t);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.empty() || line[0] == '#' || line.compare(0, 5, "addr\t") == 0) continue;
        std::vector<std::string> c;
        std::stringstream ls(line);
        std::string x;
        while (std::getline(ls, x, '\t')) c.push_back(x);
        if (c.size() < 5) continue;
        unsigned long long a = strtoull(c[0].c_str(), nullptr, 16);
        g_fields[std::to_string(a) + ":" + c[1] + ":" + c[2]] = {c[3], c[4]};
        if (c[1] != "0") g_arrays.push_back({a, (unsigned)atoi(c[1].c_str()), (unsigned)atoi(c[2].c_str()), {c[3], c[4]}});
    }
    return true;
}

static std::string add_state_include(const std::string &text, FileResult &res)
{
    if (!res.counts.count("fieldrw") || text.find("\"state.h\"") != std::string::npos) return text;
    size_t at = text.find("#include \"pp_rt.h\"");
    if (at == std::string::npos) {
        size_t last = std::string::npos, p = 0;
        while ((p = text.find("\n#include", p)) != std::string::npos) { last = p + 1; p++; }
        if (last == std::string::npos) { res.error = "no include to put state.h after"; return text; }
        at = last;
    }
    size_t eol = text.find('\n', at);
    if (eol == std::string::npos) eol = text.size();
    return text.substr(0, eol) + "\n#include \"state.h\"" + text.substr(eol);
}

struct FieldSite {
    unsigned b, e;  // replaced range
    std::vector<std::pair<std::string, std::pair<unsigned, unsigned>>> parts;  // literal text, or (when empty) an index range
    bool top = true;
};

struct FieldPass : RecursiveASTVisitor<FieldPass> {
    Ctx &X;
    std::vector<Edit> &out;
    std::vector<FieldSite> sites;
    FieldPass(Ctx &x, std::vector<Edit> &o) : X(x), out(o) {}

    struct Term { unsigned coef; const Expr *idx; };
    struct Lin { unsigned c = 0; std::vector<Term> t; };

    bool const_of(const Expr *E, unsigned *v)
    {
        Expr::EvalResult R;
        if (E->isValueDependent() || !E->EvaluateAsInt(R, X.C)) return false;
        *v = (unsigned)R.Val.getInt().getExtValue();
        return true;
    }
    static const Expr *strip_pi(const Expr *E)
    {
        while (true) {
            if (auto *P = dyn_cast<ParenExpr>(E)) E = P->getSubExpr();
            else if (auto *I = dyn_cast<ImplicitCastExpr>(E)) E = I->getSubExpr();
            else return E;
        }
    }
    // an index expression: strip parens, implicit casts and casts to a 32/64-bit integer (the LD/ST macros cast the index to
    // u32 themselves, so the address is the same u32 arithmetic as the raw access)
    const Expr *idx_of(const Expr *E)
    {
        while (true) {
            E = strip_pi(E);
            auto *C = dyn_cast<CStyleCastExpr>(E);
            if (!C) return E;
            QualType T = C->getType();
            if (!T->isIntegerType() || X.C.getTypeSize(T) < 32) return E;
            E = C->getSubExpr();
        }
    }
    void lin(const Expr *E, Lin &L, unsigned mul)
    {
        E = strip_pi(E);
        unsigned v;
        if (const_of(E, &v)) { L.c += v * mul; return; }
        if (auto *B = dyn_cast<BinaryOperator>(E)) {
            if (B->getOpcode() == BO_Add) { lin(B->getLHS(), L, mul); lin(B->getRHS(), L, mul); return; }
            if (B->getOpcode() == BO_Sub) { lin(B->getLHS(), L, mul); lin(B->getRHS(), L, 0u - mul); return; }
            if (B->getOpcode() == BO_Mul) {
                if (const_of(strip_pi(B->getLHS()), &v)) { L.t.push_back({v * mul, idx_of(B->getRHS())}); return; }
                if (const_of(strip_pi(B->getRHS()), &v)) { L.t.push_back({v * mul, idx_of(B->getLHS())}); return; }
            }
            if (B->getOpcode() == BO_Shl && const_of(strip_pi(B->getRHS()), &v) && v < 32) {
                L.t.push_back({(1u << v) * mul, idx_of(B->getLHS())});
                return;
            }
        }
        L.t.push_back({mul, idx_of(E)});
    }

    // Is the macro body at [Sb, Se] (spelled tokens of a #define) exactly one expression, i.e. the whole replacement list?
    // `need_pp`: the first token must be pp_ld_* / pp_st_* (a forwarding macro such as `#define LDF(a) pp_ld_f32(a)`).
    bool body_is_whole(SourceLocation Sb, SourceLocation Se, bool need_pp)
    {
        if (!Sb.isFileID() || !Se.isFileID()) return false;
        FileID f = X.SM.getFileID(Sb);
        if (f != X.SM.getFileID(Se)) return false;
        bool inv = false;
        StringRef buf = X.SM.getBufferData(f, &inv);
        if (inv) return false;
        unsigned sb = X.SM.getFileOffset(Sb);
        unsigned se = X.SM.getFileOffset(Se) + Lexer::MeasureTokenLength(Se, X.SM, X.C.getLangOpts());
        if (se > buf.size() || sb >= se) return false;
        if (need_pp && buf.substr(sb, 6) != "pp_ld_" && buf.substr(sb, 6) != "pp_st_") return false;
        size_t ls = buf.rfind('\n', sb);
        ls = ls == StringRef::npos ? 0 : ls + 1;
        std::string pre = buf.substr(ls, sb - ls).str();
        // "#  define NAME" or "#define NAME(params)" then blanks
        size_t i = 0;
        auto ws = [&]() { while (i < pre.size() && (pre[i] == ' ' || pre[i] == '\t')) i++; };
        ws();
        if (i >= pre.size() || pre[i] != '#') return false;
        i++; ws();
        if (pre.compare(i, 6, "define") != 0) return false;
        i += 6; ws();
        if (i >= pre.size() || !(isalpha((unsigned char)pre[i]) || pre[i] == '_')) return false;
        while (i < pre.size() && (isalnum((unsigned char)pre[i]) || pre[i] == '_')) i++;
        if (i < pre.size() && pre[i] == '(') {
            size_t c = pre.find(')', i);
            if (c == std::string::npos) return false;
            i = c + 1;
        }
        ws();
        if (i != pre.size()) return false;
        size_t eol = buf.find('\n', se);
        std::string post = buf.substr(se, (eol == StringRef::npos ? buf.size() : eol) - se).str();
        size_t k = 0;
        while (k < post.size() && (post[k] == ' ' || post[k] == '\t' || post[k] == '\r')) k++;
        if (k == post.size()) return true;
        if (post.compare(k, 2, "/*") == 0) { size_t c = post.find("*/", k + 2); if (c == std::string::npos) return false; k = c + 2; }
        else if (post.compare(k, 2, "//") == 0) return true;
        while (k < post.size() && (post[k] == ' ' || post[k] == '\t' || post[k] == '\r')) k++;
        return k == post.size();
    }
    // The main-file range [*b, *e) that the tokens B..E are written as: file locations as they are, tokens that came in through
    // a macro argument at their spelling, and a macro use whose whole replacement list is exactly the expression (a forwarding
    // macro) as the use itself.
    bool file_range(SourceLocation B, SourceLocation E, unsigned *b, unsigned *e, bool *via_body = nullptr)
    {
        bool first = true;
        for (int n = 0; n < 16; n++) {
            if (!B.isValid() || !E.isValid()) return false;
            if (B.isFileID() && E.isFileID()) {
                if (!in_main_file(X, B) || !in_main_file(X, E)) return false;
                *b = off(X, B);
                *e = tok_end(X, E);
                return *b < *e;
            }
            if (B.isFileID() != E.isFileID()) {
                // an object-like alias of the callee (#define F pp_ld_f32), the parentheses written in the text
                if (B.isFileID() || X.SM.isMacroArgExpansion(B)) return false;
                CharSourceRange R = X.SM.getImmediateExpansionRange(B);
                if (R.getBegin() != R.getEnd()) return false;
                SourceLocation Sb = X.SM.getImmediateSpellingLoc(B);
                if (!body_is_whole(Sb, Sb, first)) return false;
                if (via_body) *via_body = true;
                B = R.getBegin();
                first = false;
                continue;
            }
            bool ba = X.SM.isMacroArgExpansion(B), ea = X.SM.isMacroArgExpansion(E);
            if (ba && ea) { B = X.SM.getImmediateSpellingLoc(B); E = X.SM.getImmediateSpellingLoc(E); continue; }
            if (ba || ea) return false;
            CharSourceRange R1 = X.SM.getImmediateExpansionRange(B), R2 = X.SM.getImmediateExpansionRange(E);
            if (R1.getBegin() != R2.getBegin() || R1.getEnd() != R2.getEnd()) return false;
            if (!body_is_whole(X.SM.getImmediateSpellingLoc(B), X.SM.getImmediateSpellingLoc(E), first)) return false;
            if (via_body) *via_body = true;
            first = false;
            B = R1.getBegin();
            E = R1.getEnd();
        }
        return false;
    }
    // The call is written inside the replacement list of a macro of the main file that takes no parameters (so every use is the
    // same address): the range of its tokens in the #define.
    bool body_range(SourceLocation B, SourceLocation E, unsigned *b, unsigned *e)
    {
        if (B.isFileID() || E.isFileID() || X.SM.isMacroArgExpansion(B) || X.SM.isMacroArgExpansion(E)) return false;
        SourceLocation Sb = X.SM.getImmediateSpellingLoc(B), Se = X.SM.getImmediateSpellingLoc(E);
        if (!in_main_file(X, Sb) || !in_main_file(X, Se)) return false;
        *b = off(X, Sb);
        *e = tok_end(X, Se);
        if (*b >= *e) return false;
        // the #define line (one line, the call in it): "#define NAME" or "#define NAME()"
        size_t ls = X.text.rfind('\n', *b);
        ls = ls == std::string::npos ? 0 : ls + 1;
        size_t le = X.text.find('\n', *e);
        if (le == std::string::npos) le = X.text.size();
        std::string line = X.text.substr(ls, le - ls);
        if (!line.empty() && line.back() == '\\') return false;
        size_t i = 0;
        auto ws = [&]() { while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) i++; };
        ws();
        if (i >= line.size() || line[i] != '#') return false;
        i++; ws();
        if (line.compare(i, 6, "define") != 0) return false;
        i += 6; ws();
        if (i >= line.size() || !(isalpha((unsigned char)line[i]) || line[i] == '_')) return false;
        while (i < line.size() && (isalnum((unsigned char)line[i]) || line[i] == '_')) i++;
        if (i < line.size() && line[i] == '(') {
            i++; ws();
            if (i >= line.size() || line[i] != ')') return false;
            i++;
        }
        return ls + i <= *b;
    }
    // does the token at L sit in the written text (file location, or macro argument spelled in the file)?
    bool written_loc(SourceLocation L)
    {
        for (int n = 0; n < 16 && L.isValid(); n++) {
            if (L.isFileID()) return in_main_file(X, L);
            if (!X.SM.isMacroArgExpansion(L)) return false;
            L = X.SM.getImmediateSpellingLoc(L);
        }
        return false;
    }
    bool plain_range(const Expr *E, unsigned *b, unsigned *e)
    {
        return file_range(E->getBeginLoc(), E->getEndLoc(), b, e);
    }
    void skip(const std::string &why) { X.res.counts["fieldrw-skip:" + why]++; }

    bool VisitCallExpr(CallExpr *CE)
    {
        const FunctionDecl *FD = CE->getDirectCallee();
        bool ld = is_pp_ld(FD), st = !ld && is_pp_st(FD);
        if (!ld && !st) return true;
        if (!X.SM.isWrittenInMainFile(X.SM.getExpansionLoc(CE->getBeginLoc()))) return true;
        std::string acc = FD->getNameAsString().substr(6);  // u8 .. f64
        if ((int)CE->getNumArgs() != (ld ? 1 : 2)) { skip("shape"); return true; }
        unsigned cb, ce;
        bool via_body = false;
        bool body_mode = false;
        if (!file_range(CE->getBeginLoc(), CE->getEndLoc(), &cb, &ce, &via_body)) {
          if (body_range(CE->getBeginLoc(), CE->getEndLoc(), &cb, &ce)) body_mode = true;
          else {
            if (getenv("RUSH_MACRO_DEBUG")) {
                SourceLocation b = CE->getBeginLoc();
                StringRef imm = Lexer::getImmediateMacroName(b, X.SM, X.C.getLangOpts());
                SourceLocation el = X.SM.getExpansionLoc(b);
                fprintf(stderr, "macrosite %s imm=%s outer=%s line %u\n", acc.c_str(), imm.str().c_str(),
                        X.text.substr(off(X, el), 24).c_str(), X.SM.getExpansionLineNumber(b));
            }
            {
                StringRef imm = Lexer::getImmediateMacroName(CE->getBeginLoc(), X.SM, X.C.getLangOpts());
                // already a typed access (the call is the expansion of LD / ST), not a raw site
                if (imm == "LD_1" || imm == "LD_3" || imm == "LD_4" || imm == "ST_2" || imm == "ST_4" || imm == "ST_5") { skip("typed"); return true; }
            }
            skip("macro");
            return true;
          }
        }
        Lin L;
        lin(CE->getArg(0), L, 1);
        if (body_mode && !L.t.empty()) { skip("macro"); return true; }
        if (L.t.size() > 2) { skip(via_body || body_mode ? "unresolved-macro" : "unresolved"); return true; }
        for (auto &t : L.t)
            if (!t.idx->getType()->isIntegerType()) { skip(via_body || body_mode ? "unresolved-macro" : "unresolved"); return true; }
        unsigned c = L.c;
        if (!(c >= 0x80000000u && c < 0x80800000u)) { skip(via_body || body_mode ? "unresolved-macro" : "unresolved"); return true; }
        auto key = [&](unsigned s, unsigned i) { return std::to_string(c) + ":" + std::to_string(s) + ":" + std::to_string(i); };
        const FieldRow *row = nullptr;
        std::vector<const Expr *> ix;
        std::vector<std::string> kfix;   // a constant address into element k of an array: the literal indices
        if (L.t.empty()) {
            auto it = g_fields.find(key(0, 0));
            if (it != g_fields.end()) row = &it->second;
            else {
                unsigned bestk = 99;
                for (auto &A : g_arrays) {
                    if (A.c > c || A.inner) continue;
                    unsigned long long d = c - A.c;
                    if (d % A.stride || d / A.stride >= 8 || d / A.stride >= bestk) continue;
                    bestk = (unsigned)(d / A.stride);
                    row = &A.row;
                    kfix = {std::to_string(bestk)};
                }
            }
        } else if (L.t.size() == 1) {
            auto it = g_fields.find(key(L.t[0].coef, 0));
            if (it != g_fields.end()) { row = &it->second; ix = {L.t[0].idx}; }
        } else {
            auto it = g_fields.find(key(L.t[0].coef, L.t[1].coef));
            if (it != g_fields.end()) { row = &it->second; ix = {L.t[0].idx, L.t[1].idx}; }
            else {
                it = g_fields.find(key(L.t[1].coef, L.t[0].coef));
                if (it != g_fields.end()) { row = &it->second; ix = {L.t[1].idx, L.t[0].idx}; }
            }
        }
        if (!row) {
            if (getenv("RUSH_FIELD_DEBUG")) {
                std::string k = std::to_string(c) + ":";
                for (auto &t : L.t) k += std::to_string(t.coef) + ",";
                fprintf(stderr, "noentry 0x%X terms %s line %u\n", c, k.c_str(), X.SM.getSpellingLineNumber(CE->getBeginLoc()));
            }
            skip(L.t.empty() ? "noentry" : "noentry-indexed");
            return true;
        }
        if (row->tpl == "-") { skip("unnamed"); return true; }
        if (row->tpl[0] == '!') { skip(row->tpl.substr(1)); return true; }
        if (row->ctype != acc) { skip("type"); return true; }
        FieldSite S;
        S.b = cb;
        if (ld) S.e = ce;
        else {
            // the stored value stays as written; a parenthesis that only the macro body put around it is not in the text
            const Expr *v = CE->getArg(1)->IgnoreImpCasts();
            unsigned vb, ve;
            if (body_mode) {
                // the value is written in the same #define, after the address
                SourceLocation vl = v->getBeginLoc();
                if (vl.isFileID() || X.SM.isMacroArgExpansion(vl)) { skip("macro"); return true; }
                SourceLocation sp = X.SM.getImmediateSpellingLoc(vl);
                if (!in_main_file(X, sp) || off(X, sp) <= S.b) { skip("macro"); return true; }
                vb = off(X, sp);
            } else {
                while (auto *P = dyn_cast<ParenExpr>(v))
                    if (written_loc(P->getBeginLoc())) break;
                    else v = P->getSubExpr()->IgnoreImpCasts();
                if (!file_range(v->getBeginLoc(), v->getEndLoc(), &vb, &ve)) { skip("macro"); return true; }
            }
            S.e = vb;
        }
        if (!ld) {
            while (S.e > S.b && isspace((unsigned char)X.text[S.e - 1])) S.e--;
            if (X.text[S.e - 1] != ',') { skip("comma"); return true; }
        }
        S.parts.push_back({ld ? "LD(" : "ST(", {0, 0}});
        const std::string &tp = row->tpl;
        std::string lit;
        for (size_t i = 0; i < tp.size(); i++) {
            if (tp[i] == '$' && i + 1 < tp.size() && isdigit((unsigned char)tp[i + 1])) {
                size_t k = tp[i + 1] - '0';
                if (k >= ix.size() && k >= kfix.size()) { skip("template"); return true; }
                if (!lit.empty()) S.parts.push_back({lit, {0, 0}});
                lit.clear();
                if (!kfix.empty()) S.parts.push_back({kfix[k], {0, 0}});
                else {
                    unsigned ib, ie;
                    if (!plain_range(ix[k], &ib, &ie)) { skip("macro"); return true; }
                    S.parts.push_back({"", {ib, ie}});
                }
                i++;
            } else lit += tp[i];
        }
        if (!lit.empty()) S.parts.push_back({lit, {0, 0}});
        S.parts.push_back({ld ? ")" : ",", {0, 0}});
        sites.push_back(S);
        return true;
    }

    std::string render(const FieldSite &S)
    {
        std::string r;
        for (auto &p : S.parts) {
            if (!p.first.empty()) r += p.first;
            else r += slice(p.second.first, p.second.second);
        }
        return r;
    }
    // the file text of [b, e) with the sites inside it replaced
    std::string slice(unsigned b, unsigned e)
    {
        std::string r;
        unsigned pos = b;
        for (auto &S : sites) {
            if (S.b < pos || S.e > e) continue;
            r += X.text.substr(pos, S.b - pos);
            r += render(S);
            pos = S.e;
        }
        r += X.text.substr(pos, e - pos);
        return r;
    }
    void finish()
    {
        std::sort(sites.begin(), sites.end(), [](const FieldSite &a, const FieldSite &b) { return a.b != b.b ? a.b < b.b : a.e > b.e; });
        unsigned top_end = 0;
        for (auto &S : sites) {
            if (S.b < top_end) { S.top = false; continue; }  // rendered inside the site that contains it
            top_end = S.e;
        }
        for (auto &S : sites) {
            if (S.top) out.push_back({S.b, S.e, render(S), P_FIELDRW, "field"});
            X.res.counts["fieldrw"]++;
        }
    }
};

// ------------------------------------------------------------- driver ----
struct RunPass : ASTConsumer {
    int pass;
    const std::string &text;
    std::vector<Edit> &edits;
    FileResult &res;
    bool *parse_ok;
    RunPass(int p, const std::string &t, std::vector<Edit> &e, FileResult &r, bool *ok)
        : pass(p), text(t), edits(e), res(r), parse_ok(ok) {}
    void HandleTranslationUnit(ASTContext &C) override
    {
        if (C.getDiagnostics().hasErrorOccurred()) {
            *parse_ok = false;
            return;
        }
        *parse_ok = true;
        Ctx X{C, C.getSourceManager(), C.getSourceManager().getMainFileID(), text, res};
        TranslationUnitDecl *TU = C.getTranslationUnitDecl();
        switch (pass) {
        case P_CASTS: { CastPass p(X, edits); p.TraverseDecl(TU); break; }
        case P_PARENS: { ParenPass p(X, edits); p.TraverseDecl(TU); break; }
        case P_HEXFLOAT: { HexFloatPass p(X, edits); p.TraverseDecl(TU); break; }
        case P_STMTEXPR: { StmtExprPass p(X, edits); p.TraverseDecl(TU); break; }
        case P_RENAME: { RenamePass p(X, edits); p.finish(TU); break; }
        case P_FIELDRW: { FieldPass p(X, edits); p.TraverseDecl(TU); p.finish(); break; }
        case P_CALLSCAN:
        case P_CALLWRAP: { CallPass p(X, edits, pass == P_CALLSCAN); p.TraverseDecl(TU); p.finish(); break; }
        }
    }
};
struct PassAction : ASTFrontendAction {
    int pass;
    const std::string &text;
    std::vector<Edit> &edits;
    FileResult &res;
    bool *ok;
    PassAction(int p, const std::string &t, std::vector<Edit> &e, FileResult &r, bool *o)
        : pass(p), text(t), edits(e), res(r), ok(o) {}
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &CI, StringRef) override
    {
        g_pp.clear();
        if (pass == P_CALLSCAN || pass == P_CALLWRAP)
            CI.getPreprocessor().addPPCallbacks(std::make_unique<PPObs>(CI.getSourceManager(), CI.getPreprocessor()));
        return std::make_unique<RunPass>(pass, text, edits, res, ok);
    }
};

struct Diags : DiagnosticConsumer {
    std::string first;
    void HandleDiagnostic(DiagnosticsEngine::Level L, const Diagnostic &Info) override
    {
        DiagnosticConsumer::HandleDiagnostic(L, Info);
        if (L >= DiagnosticsEngine::Error && first.empty()) {
            SmallString<200> m;
            Info.FormatDiagnostic(m);
            first = (Info.getLocation().isValid() && Info.hasSourceManager()
                         ? Info.getLocation().printToString(Info.getSourceManager()) + ": "
                         : std::string()) + m.str().str();
        }
    }
};

// one parse + one pass over `text`; returns false on a parse error
static bool run_once(int pass, const std::string &file, const std::string &text, const std::vector<std::string> &args,
                     std::vector<Edit> &edits, FileResult &res)
{
    bool ok = false;
    std::vector<std::string> argv = args;
    auto files = std::make_shared<PCHContainerOperations>();
    bool r = tooling::runToolOnCodeWithArgs(std::make_unique<PassAction>(pass, text, edits, res, &ok), text, argv, file,
                                            "rush-rewrite", files);
    (void)r;
    if (!ok) {
        res.error = "parse error";
        return false;
    }
    return true;
}

static std::vector<std::string> parser_args(const std::vector<std::string> &cmd, const std::string &file)
{
    std::vector<std::string> out;
    for (size_t i = 1; i < cmd.size(); i++) {
        const std::string &a = cmd[i];
        if (a == "-c") continue;
        if (a == "-o") { i++; continue; }
        if (a == file) continue;
        if (a.size() > 2 && a.substr(a.size() - 2) == ".c" && a[0] != '-') continue;
        out.push_back(a);
    }
    out.push_back("-fsyntax-only");
    out.push_back("-Wno-everything");
    out.push_back("-ferror-limit=1");
    if (!g_resource_dir.empty()) { out.push_back("-resource-dir"); out.push_back(g_resource_dir); }
    if (!g_sysroot.empty()) { out.push_back("-isysroot"); out.push_back(g_sysroot); }
    return out;
}

static bool read_file(const std::string &p, std::string &out)
{
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

static std::string process(const std::string &file, const std::string &orig, const std::vector<std::string> &args,
                           const std::vector<int> &passes, FileResult &res)
{
    std::string text = orig;
    for (int iter = 0; iter < 8; iter++) {
        std::string before = text;
        for (int p : passes) {
            for (int round = 0; round < 64; round++) {
                std::vector<Edit> edits;
                if (!run_once(p, file, text, args, edits, res)) {
                    if (iter || round || p != passes[0])
                        res.error = std::string("parse error after pass ") + pass_name(p) + " (round " +
                                    std::to_string(round) + "): the pass produced unparsable code";
                    return orig;
                }
                if (!res.error.empty()) return orig;
                if (edits.empty()) break;
                std::string err;
                std::string nt = apply_edits(text, edits, &err);
                if (!err.empty()) {
                    res.error = err;
                    return orig;
                }
                if (nt == text) break;
                text = nt;
                if (p == P_RENAME || p == P_HEXFLOAT || p == P_FIELDRW) break;  // single-round passes
                if (round == 63) {
                    res.error = std::string("pass ") + pass_name(p) + " did not converge";
                    return orig;
                }
            }
        }
        if (text == before) return text;
        // the rename pass is a one-shot map, not a fixed point: a second application would apply a chained or
        // exchanged rename again (a -> b -> c, or a pair that swaps back)
        if (passes.size() == 1 && (passes[0] == P_RENAME || passes[0] == P_FIELDRW)) return add_state_include(text, res);
    }
    res.error = "pipeline did not converge";
    return orig;
}

// engine self-test: ordering, overlap detection, trivia, token pasting
static int selftest()
{
    int fails = 0;
    auto check = [&](const char *name, bool ok) {
        printf("%s %s\n", ok ? "ok  " : "FAIL", name);
        if (!ok) fails++;
    };
    std::string err;
    std::string t = "x = (s32) (a)-(-1);";
    //               0123456789012345678
    std::vector<Edit> e1 = {{4, 5, "", P_CASTS, ""}, {5, 8, "", P_CASTS, ""}, {8, 9, "", P_CASTS, ""},
                            {10, 11, "", P_PARENS, ""}, {12, 13, "", P_PARENS, ""},
                            {14, 15, "", P_PARENS, ""}, {17, 18, "", P_PARENS, ""}};
    std::string r1 = apply_edits(t, e1, &err);
    check("deletions + trivia + token paste guard", err.empty() && r1 == "x = a- -1;");
    std::vector<Edit> e2(e1.rbegin(), e1.rend());
    err.clear();
    check("result independent of edit order", apply_edits(t, e2, &err) == r1 && err.empty());
    err.clear();
    std::vector<Edit> e3 = {{4, 9, "", P_CASTS, "a"}, {8, 11, "", P_PARENS, "b"}};
    apply_edits(t, e3, &err);
    check("overlapping edits fail loudly", err.find("overlapping") != std::string::npos);
    err.clear();
    std::vector<Edit> e4 = {{5, 7, "", P_CASTS, ""}};
    apply_edits(t, e4, &err);
    check("edit off token boundaries fails", err.find("token boundaries") != std::string::npos);
    err.clear();
    std::string t5 = "return(x);";
    std::vector<Edit> e5 = {{6, 7, "", P_PARENS, ""}, {8, 9, "", P_PARENS, ""}};
    check("keyword paste guard", apply_edits(t5, e5, &err) == "return x;" && err.empty());
    err.clear();
    std::string t6 = "a = ({ u32 _t = 1; f(_t); }) ;";
    std::vector<Edit> e6 = {{4, 28, "f(1)", P_STMTEXPR, ""}};
    check("replacement drops inner trivia", apply_edits(t6, e6, &err) == "a = f(1) ;" && err.empty());
    err.clear();
    std::string t7 = "y = (u32)\n    /* c */ (z);";
    std::vector<Edit> e7 = {{4, 9, "", P_CASTS, ""}};
    check("comments/newlines in deleted span are kept", apply_edits(t7, e7, &err) == "y = \n    /* c */ (z);" && err.empty());
    bool ok;
    llvm::APFloat one(1.0f);
    check("hexfloat 1.0f", decimal_for(one, llvm::APFloat::IEEEsingle(), "f", &ok) == "1.0f" && ok);
    llvm::APFloat tenth(0.1f);
    check("hexfloat 0.1f", decimal_for(tenth, llvm::APFloat::IEEEsingle(), "f", &ok) == "0.1f" && ok);
    llvm::APFloat dt(0.1);
    check("hexfloat 0.1", decimal_for(dt, llvm::APFloat::IEEEdouble(), "", &ok) == "0.1" && ok);
    llvm::APFloat big(1e30f);
    check("hexfloat 1e30f", decimal_for(big, llvm::APFloat::IEEEsingle(), "f", &ok) == "1.0e30f" && ok);
    printf("selftest: %s\n", fails ? "FAIL" : "ok");
    return fails ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && std::string(argv[1]) == "--selftest") return selftest();
    std::string compdb, report, rename, callwrap, callnames, fieldtable;
    std::vector<int> passes = {P_STMTEXPR, P_CASTS, P_PARENS, P_HEXFLOAT};
    bool to_stdout = false;
    std::vector<std::string> files;
    std::vector<std::string> extra;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-p" && i + 1 < argc) compdb = argv[++i];
        else if (a.rfind("--passes=", 0) == 0) {
            passes.clear();
            std::stringstream ss(a.substr(9));
            std::string t;
            while (std::getline(ss, t, ',')) {
                int id = -1;
                for (int k = 0; k <= P_FIELDRW; k++) if (t == pass_name(k)) id = k;
                if (id < 0) { fprintf(stderr, "unknown pass %s\n", t.c_str()); return 2; }
                passes.push_back(id);
            }
        } else if (a.rfind("--callwrap=", 0) == 0) callwrap = a.substr(11);
        else if (a.rfind("--fieldtable=", 0) == 0) fieldtable = a.substr(13);
        else if (a.rfind("--callscan-out=", 0) == 0) g_scan_out = a.substr(15);
        else if (a.rfind("--callnames=", 0) == 0) callnames = a.substr(12);
        else if (a == "--callwrap-loose-kind") g_loose_kind = true;
        else if (a.rfind("--rename=", 0) == 0) rename = a.substr(9);
        else if (a.rfind("--report=", 0) == 0) report = a.substr(9);
        else if (a.rfind("--resource-dir=", 0) == 0) g_resource_dir = a.substr(15);
        else if (a.rfind("--sysroot=", 0) == 0) g_sysroot = a.substr(10);
        else if (a == "--stdout") to_stdout = true;
        else if (a.rfind("--extra-arg=", 0) == 0) extra.push_back(a.substr(12));
        else if (a[0] == '-') { fprintf(stderr, "unknown option %s\n", a.c_str()); return 2; }
        else files.push_back(a);
    }
    if (!rename.empty()) {
        std::string t;
        if (!read_file(rename, t)) { fprintf(stderr, "cannot read %s\n", rename.c_str()); return 2; }
        std::stringstream ss(t);
        std::string line;
        while (std::getline(ss, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> col;
            std::stringstream ls(line);
            std::string c;
            while (std::getline(ls, c, '\t')) col.push_back(c);
            if (col.size() < 2) continue;
            g_rename.push_back({col[0], col[1], col.size() > 2 && !col[2].empty() ? col[2] : "any",
                                col.size() > 3 ? col[3] : ""});
        }
        if (std::find(passes.begin(), passes.end(), (int)P_RENAME) == passes.end()) passes = {P_RENAME};
    }
    if (!callwrap.empty()) {
        std::string t;
        if (!read_file(callwrap, t)) { fprintf(stderr, "cannot read %s\n", callwrap.c_str()); return 2; }
        std::stringstream ss(t);
        std::string line;
        while (std::getline(ss, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> col;
            std::stringstream ls(line);
            std::string c;
            while (std::getline(ls, c, '\t')) col.push_back(c);
            if (col.size() < 7) continue;
            WrapRow W;
            W.name = col[1]; W.kind = col[2]; W.sig = col[3]; W.label = col[4]; W.ret = col[5]; W.n = atoi(col[6].c_str());
            g_wraps[strtoull(col[0].c_str(), nullptr, 16)] = W;
        }
    }
    if (!fieldtable.empty() && !load_field_table(fieldtable)) { fprintf(stderr, "cannot read %s\n", fieldtable.c_str()); return 2; }
    if (!callnames.empty()) {
        std::string t;
        if (!read_file(callnames, t)) { fprintf(stderr, "cannot read %s\n", callnames.c_str()); return 2; }
        std::stringstream ss(t);
        std::string line;
        while (std::getline(ss, line)) if (!line.empty() && line[0] != '#') g_cand.insert(line);
    }
    // compile database
    std::map<std::string, std::vector<std::string>> db;
    if (!compdb.empty()) {
        std::string t;
        if (!read_file(compdb, t)) { fprintf(stderr, "cannot read %s\n", compdb.c_str()); return 2; }
        auto v = llvm::json::parse(t);
        if (!v) { fprintf(stderr, "bad json %s\n", compdb.c_str()); return 2; }
        for (auto &e : *v->getAsArray()) {
            auto *o = e.getAsObject();
            std::vector<std::string> args;
            for (auto &x : *o->getArray("arguments")) args.push_back(x.getAsString()->str());
            db[o->getString("file")->str()] = args;
        }
    }
    FILE *rep = report.empty() ? nullptr : fopen(report.c_str(), "w");
    int failures = 0;
    for (const std::string &f : files) {
        llvm::SmallString<256> abs(f);
        llvm::sys::fs::make_absolute(abs);
        std::string af = abs.str().str();
        std::vector<std::string> cmd;
        auto it = db.find(af);
        if (it != db.end()) cmd = it->second;
        else cmd = {"cc", "-std=gnu11"};
        std::vector<std::string> args = parser_args(cmd, af);
        for (auto &x : extra) args.push_back(x);
        std::string orig;
        FileResult res;
        if (!read_file(af, orig)) res.error = "cannot read";
        std::string out = res.error.empty() ? process(af, orig, args, passes, res) : orig;
        if (!res.error.empty()) failures++;
        if (to_stdout) fwrite(out.data(), 1, out.size(), stdout);
        else if (res.error.empty() && out != orig) {
            std::ofstream o(af, std::ios::binary);
            o << out;
        }
        if (rep) {
            std::string counts;
            for (auto &kv : res.counts) counts += (counts.empty() ? "" : ",") + kv.first + "=" + std::to_string(kv.second);
            std::string notes;
            for (auto &n : res.notes) notes += (notes.empty() ? "" : " | ") + n;
            fprintf(rep, "%s\t%s\t%s\t%zu\t%zu\t%s\t%s\n", af.c_str(),
                    !res.error.empty() ? "error" : (out == orig ? "unchanged" : "rewritten"), res.error.c_str(),
                    orig.size(), out.size(), counts.c_str(), notes.c_str());
        }
        if (!res.error.empty()) fprintf(stderr, "%s: %s\n", af.c_str(), res.error.c_str());
    }
    if (rep) fclose(rep);
    return failures ? 1 : 0;
}
