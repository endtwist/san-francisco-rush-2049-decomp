/*
 * rdl_util — names of the F3DEX2 commands, and combiner / blender decoding.
 *
 * Uses the standard RDP bit layouts. Shared by the display-list interpreter
 * and the tools that read its output.
 *
 * ROM: none (C helper)
 */
#include "rdl.h"
#include "rdl_internal.h"

#include <stdio.h>
#include <string.h>

const char *rdl_op_name(uint8_t op)
{
    switch (op) {
    case 0x00: return "G_NOOP";        case 0x01: return "G_VTX";
    case 0x02: return "G_MODIFYVTX";   case 0x03: return "G_CULLDL";
    case 0x04: return "G_BRANCH_Z";    case 0x05: return "G_TRI1";
    case 0x06: return "G_TRI2";        case 0x07: return "G_QUAD";
    case 0xD3: return "G_SPECIAL_3";   case 0xD4: return "G_SPECIAL_2";
    case 0xD5: return "G_SPECIAL_1";   case 0xD6: return "G_DMA_IO";
    case 0xD7: return "G_TEXTURE";     case 0xD8: return "G_POPMTX";
    case 0xD9: return "G_GEOMETRYMODE";case 0xDA: return "G_MTX";
    case 0xDB: return "G_MOVEWORD";    case 0xDC: return "G_MOVEMEM";
    case 0xDD: return "G_LOAD_UCODE";  case 0xDE: return "G_DL";
    case 0xDF: return "G_ENDDL";       case 0xE0: return "G_SPNOOP";
    case 0xE1: return "G_RDPHALF_1";   case 0xE2: return "G_SETOTHERMODE_L";
    case 0xE3: return "G_SETOTHERMODE_H"; case 0xE4: return "G_TEXRECT";
    case 0xE5: return "G_TEXRECTFLIP"; case 0xE6: return "G_RDPLOADSYNC";
    case 0xE7: return "G_RDPPIPESYNC"; case 0xE8: return "G_RDPTILESYNC";
    case 0xE9: return "G_RDPFULLSYNC"; case 0xEA: return "G_SETKEYGB";
    case 0xEB: return "G_SETKEYR";     case 0xEC: return "G_SETCONVERT";
    case 0xED: return "G_SETSCISSOR";  case 0xEE: return "G_SETPRIMDEPTH";
    case 0xEF: return "G_RDPSETOTHERMODE"; case 0xF0: return "G_LOADTLUT";
    case 0xF1: return "G_RDPHALF_2";   case 0xF2: return "G_SETTILESIZE";
    case 0xF3: return "G_LOADBLOCK";   case 0xF4: return "G_LOADTILE";
    case 0xF5: return "G_SETTILE";     case 0xF6: return "G_FILLRECT";
    case 0xF7: return "G_SETFILLCOLOR";case 0xF8: return "G_SETFOGCOLOR";
    case 0xF9: return "G_SETBLENDCOLOR"; case 0xFA: return "G_SETPRIMCOLOR";
    case 0xFB: return "G_SETENVCOLOR"; case 0xFC: return "G_SETCOMBINE";
    case 0xFD: return "G_SETTIMG";     case 0xFE: return "G_SETZIMG";
    case 0xFF: return "G_SETCIMG";
    default:   return "?";
    }
}

/* combiner fields: [cycle][0..3] = a,b,c,d (colour) / Aa,Ab,Ac,Ad (alpha) */
static void comb_fields(uint32_t w0, uint32_t w1, int col[2][4], int alp[2][4])
{
    col[0][0] = (w0 >> 20) & 0xF;  col[0][2] = (w0 >> 15) & 0x1F;
    alp[0][0] = (w0 >> 12) & 0x7;  alp[0][2] = (w0 >> 9) & 0x7;
    col[1][0] = (w0 >> 5) & 0xF;   col[1][2] = w0 & 0x1F;
    col[0][1] = (w1 >> 28) & 0xF;  col[1][1] = (w1 >> 24) & 0xF;
    alp[1][0] = (w1 >> 21) & 0x7;  alp[1][2] = (w1 >> 18) & 0x7;
    col[0][3] = (w1 >> 15) & 0x7;  alp[0][1] = (w1 >> 12) & 0x7;
    alp[0][3] = (w1 >> 9) & 0x7;   col[1][3] = (w1 >> 6) & 0x7;
    alp[1][1] = (w1 >> 3) & 0x7;   alp[1][3] = w1 & 0x7;
}

static const char *cA[16] = { "CMB", "T0", "T1", "PRIM", "SHADE", "ENV", "1", "NOISE", "0", "0", "0", "0", "0", "0", "0", "0" };
static const char *cB[16] = { "CMB", "T0", "T1", "PRIM", "SHADE", "ENV", "CENTER", "K4", "0", "0", "0", "0", "0", "0", "0", "0" };
static const char *cC[32] = { "CMB", "T0", "T1", "PRIM", "SHADE", "ENV", "SCALE", "CMB_A", "T0_A", "T1_A", "PRIM_A",
                              "SHADE_A", "ENV_A", "LOD", "PRIM_LOD", "K5", "0", "0", "0", "0", "0", "0", "0", "0",
                              "0", "0", "0", "0", "0", "0", "0", "0" };
static const char *cD[8]  = { "CMB", "T0", "T1", "PRIM", "SHADE", "ENV", "1", "0" };
static const char *aABD[8] = { "CMB", "T0", "T1", "PRIM", "SHADE", "ENV", "1", "0" };
static const char *aC[8]  = { "LOD", "T0", "T1", "PRIM", "SHADE", "ENV", "PRIM_LOD", "0" };

void rdl_combiner_str(uint32_t w0, uint32_t w1, char *buf, size_t n)
{
    int col[2][4], alp[2][4];
    comb_fields(w0, w1, col, alp);
    snprintf(buf, n, "c0=(%s-%s)*%s+%s a0=(%s-%s)*%s+%s | c1=(%s-%s)*%s+%s a1=(%s-%s)*%s+%s",
             cA[col[0][0]], cB[col[0][1]], cC[col[0][2]], cD[col[0][3]],
             aABD[alp[0][0]], aABD[alp[0][1]], aC[alp[0][2]], aABD[alp[0][3]],
             cA[col[1][0]], cB[col[1][1]], cC[col[1][2]], cD[col[1][3]],
             aABD[alp[1][0]], aABD[alp[1][1]], aC[alp[1][2]], aABD[alp[1][3]]);
}

void rdl_blender_str(uint32_t om_l, char *buf, size_t n)
{
    static const char *PM[4] = { "IN", "MEM", "BLEND", "FOG" };
    static const char *A[4]  = { "IN_A", "FOG_A", "SHADE_A", "0" };
    static const char *B[4]  = { "1-A", "MEM_A", "1", "0" };
    snprintf(buf, n, "c0=%s*%s+%s*%s c1=%s*%s+%s*%s%s%s zcmp=%u zupd=%u zmode=%u ac=%u",
             PM[(om_l >> 30) & 3], A[(om_l >> 26) & 3], PM[(om_l >> 22) & 3], B[(om_l >> 18) & 3],
             PM[(om_l >> 28) & 3], A[(om_l >> 24) & 3], PM[(om_l >> 20) & 3], B[(om_l >> 16) & 3],
             (om_l & 0x4000) ? " FORCE_BL" : "", (om_l & 0x40) ? " IMG_READ" : "",
             (om_l >> 4) & 1, (om_l >> 5) & 1, (om_l >> 10) & 3, om_l & 3);
}

/* Does the combiner (as executed for the cycle type) read TEXELn? */
int rdl_combiner_uses_texel(uint32_t w0, uint32_t w1, uint32_t om_h, int texel)
{
    uint32_t cyc = (om_h >> 20) & 3;
    if (cyc == 2) return texel == 0;   /* copy: texel 0 straight to the fb */
    if (cyc == 3) return 0;            /* fill */
    int col[2][4], alp[2][4];
    comb_fields(w0, w1, col, alp);
    int t = 1 + texel;                 /* T0 = 1, T1 = 2 in every input slot */
    /* 1-cycle mode executes the cycle-1 (second) fields in hardware; games
     * set both cycles identically. Check both to be safe. */
    for (int k = 0; k < 2; k++) {
        if (col[k][0] == t || col[k][1] == t || col[k][2] == t || col[k][3] == t) return 1;
        if (col[k][2] == 7 + t) return 1;      /* T0_A = 8, T1_A = 9 */
        if (alp[k][0] == t || alp[k][1] == t || alp[k][2] == t || alp[k][3] == t) return 1;
    }
    return 0;
}
