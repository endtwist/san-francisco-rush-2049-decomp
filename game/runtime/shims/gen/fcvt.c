/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : fcvt   (BSD vsprintf(buf, fmt, ap) (decomp name "fcvt"))
 *   ROM addr : 0x80002CD0   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_34a0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

f64 pp_modf(f64 input, u32 ip);
s32 pp_fcvt(u32 fp, u32 fmt0, u32 ap);
s32 pp___ecvt_internal(f64 number, s32 prec, s32 flags, u32 signp, s32 fmtch, u32 startp, u32 endp);
u32 pp___round_helper(f64 value, u32 exponent, u32 start, u32 end, u8 nextDigit, u32 sign);
static u32 pp___write_exponent(u32 output, s32 exponent, s32 format);

/* modf @ 0x800028A0: mechanically ported by port.py */
f64 pp_modf(f64 input, u32 ip)
{
    {
        f64 ax;
        f64 t;
        f64 x = (f64)(input);
        (ax = (f64)(((x > 0x0.0p+0) ? x : (-x))));
        if ((ax >= 0x1.0000000000000p+52))
            {
                pp_st_f64(ip, x);
                return 0x0.0p+0;
            }
        else
            {
                (t = (f64)((ax + 0x1.0000000000000p+52)));
                (t = (f64)((t - 0x1.0000000000000p+52)));
                if ((ax < t))
                    (t = (f64)((t - 0x1.0000000000000p+0)));
                if ((t > 0x0.0p+0))
                    {
                    }
                else
                    (t = (f64)((-t)));
            }
        if (((x - t) == 0x1.0000000000000p+0))
            (t = (f64)((t + 0x1.0000000000000p+0)));
        if ((x >= 0x0.0p+0))
            {
                pp_st_f64(ip, t);
                return (x - t);
            }
        else
            {
                pp_st_f64(ip, (-t));
                return (x + t);
            }
    }
}

PPRet pp_thunk_modf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.d = pp_modf((f64)a[0].v.d, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_modf = { "modf", 0x800028A0u, "di", 'd', 32, pp_thunk_modf, 'g' };

/* fcvt @ 0x80002CD0: mechanically ported by port.py */
s32 pp_fcvt(u32 fp, u32 fmt0, u32 ap)
{
    PP_FRAME(_fp, 392);
    {
        u32 fmt;
        s32 ch;
        s32 n;
        u32 cp;
        s32 flags;
        s32 ret;
        s32 width;
        s32 prec;
        f64 _double;
        s32 fpprec;
        u32 _ulong;
        s32 base;
        s32 dprec;
        s32 fieldsz;
        s32 realsz;
        s32 size;
        u32 xdigs = (u32)(((u32)((((u32)(0))))));
        u32 original_output = (u32)(fp);
        pp_copy((_fp + 360), 0x8002D4D0u, 16u);
        pp_copy((_fp + 376), 0x8002D4E0u, 16u);
        (fmt = (u32)(((u32)(fmt0))));
        (ret = (s32)(0));
        for (; ; )
            {
                for ((cp = (u32)(fmt)); ((((ch = (s32)(((s32)(pp_ld_u8(fmt)))))) != 0) && (ch != 37)); (fmt++))
                    ;
                if ((((n = (s32)(((s32)((u32)(fmt) - (u32)(cp)) / 1)))) != 0))
                    {
                        {
                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(cp)))), pp_ai((u32)(((u32)(n)))));
                            (fp += (u32)(n) * 1u);
                        }
                        ;
                        (ret = (s32)((s32)ret + (s32)(n)));
                    }
                if ((ch == 0))
                    goto done;
                (fmt++);
                (flags = (s32)(0));
                (dprec = (s32)(0));
                (fpprec = (s32)(0));
                (width = (s32)(0));
                (prec = (s32)((-1)));
                pp_st_u8((_fp + 0), ((u8)(0)));
rflag:
                (ch = (s32)(((s32)(pp_ld_u8((fmt++))))));
reswitch:
                switch (ch)
                    {
                        case 32:
                            if ((!pp_ld_u8((_fp + 0))))
                                pp_st_u8((_fp + 0), ((u8)(32)));
                        goto rflag;
                        case 35:
                            (flags = (s32)((s32)flags | (s32)(8)));
                        goto rflag;
                        case 42:
                            if ((((width = (s32)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u))))) >= 0))
                                goto rflag;
                        (width = (s32)((-width)));
                        case 45:
                            (flags = (s32)((s32)flags | (s32)(16)));
                        goto rflag;
                        case 43:
                            pp_st_u8((_fp + 0), ((u8)(43)));
                        goto rflag;
                        case 46:
                            if ((((ch = (s32)(((s32)(pp_ld_u8((fmt++))))))) == 42))
                                {
                                    (n = (s32)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u))));
                                    (prec = (s32)(((n < 0) ? (-1) : n)));
                                    goto rflag;
                                }
                        (n = (s32)(0));
                        while (((((u32)(((ch - 48)))) <= ((u32)(9)))))
                            {
                                (n = (s32)((((10 * n) + ch) - 48)));
                                (ch = (s32)(((s32)(pp_ld_u8((fmt++))))));
                            }
                        (prec = (s32)(((n < 0) ? (-1) : n)));
                        goto reswitch;
                        case 48:
                            (flags = (s32)((s32)flags | (s32)(32)));
                        goto rflag;
                        case 49:
                            case 50:
                                case 51:
                                    case 52:
                                        case 53:
                                            case 54:
                                                case 55:
                                                    case 56:
                                                        case 57:
                                                            (n = (s32)(0));
                        do
                            {
                                (n = (s32)((((10 * n) + ch) - 48)));
                                (ch = (s32)(((s32)(pp_ld_u8((fmt++))))));
                            }
                        while (((((u32)(((ch - 48)))) <= ((u32)(9)))));
                        (width = (s32)(n));
                        goto reswitch;
                        case 76:
                            (flags = (s32)((s32)flags | (s32)(2)));
                        goto rflag;
                        case 104:
                            (flags = (s32)((s32)flags | (s32)(4)));
                        goto rflag;
                        case 108:
                            (flags = (s32)((s32)flags | (s32)(1)));
                        goto rflag;
                        case 99:
                            pp_st_u8(((cp = (u32)((_fp + 8)))), ((u8)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))));
                        (size = (s32)(1));
                        pp_st_u8((_fp + 0), ((u8)(0)));
                        break;
                        case 68:
                            (flags = (s32)((s32)flags | (s32)(1)));
                        case 100:
                            case 105:
                                (_ulong = (u32)(((u32)((((flags & 1) ? pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)) : ((flags & 4) ? ((s32)(((s16)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))) : ((s32)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))))))));
                        if ((((s32)(_ulong)) < ((s32)(0))))
                            {
                                (_ulong = (u32)((-_ulong)));
                                pp_st_u8((_fp + 0), ((u8)(45)));
                            }
                        (base = (s32)(1));
                        goto number;
                        case 101:
                            case 69:
                                case 102:
                                    case 103:
                                        case 71:
                                            (_double = (f64)(pp_ld_f64(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((8u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((8u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((8u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 8u))));
                        if (((s32)pp_call_i(0x80002C60u, "d", "__isnan", 1, pp_ad(_double))))
                            {
                                if ((_double < ((f64)(0))))
                                    pp_st_u8((_fp + 0), ((u8)(45)));
                                (cp = (u32)(0x8002D4F0u));
                                (size = (s32)(3));
                                break;
                            }
                        if (((s32)pp_call_i(0x80002BF0u, "d", "__isinf", 1, pp_ad(_double))))
                            {
                                (cp = (u32)(0x8002D4F4u));
                                (size = (s32)(3));
                                break;
                            }
                        if ((prec > 39))
                            {
                                if ((((ch != 103) && (ch != 71)) || ((flags & 8))))
                                    (fpprec = (s32)((prec - 39)));
                                (prec = (s32)(39));
                            }
                        else
                            if ((prec == (-1)))
                                (prec = (s32)(6));
                        (cp = (u32)((_fp + 8)));
                        pp_st_u8(cp, ((u8)(0)));
                        (size = (s32)(pp___ecvt_internal(_double, prec, flags, (_fp + 4), ch, cp, ((u32)((_fp + 8)) + (u32)(348u) * 1u))));
                        if (pp_ld_u8((_fp + 4)))
                            pp_st_u8((_fp + 0), ((u8)(45)));
                        if ((((s32)(pp_ld_u8(cp))) == 0))
                            (cp++);
                        break;
                        case 110:
                            if ((flags & 1))
                                pp_st_s32(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)), ((s32)(ret)));
                            else
                                if ((flags & 4))
                                    pp_st_s16(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)), ((s16)(ret)));
                                else
                                    pp_st_s32(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)), ret);
                        continue;
                        case 79:
                            (flags = (s32)((s32)flags | (s32)(1)));
                        case 111:
                            (_ulong = (u32)((((flags & 1) ? pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)) : ((flags & 4) ? ((u32)(((u16)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))) : ((u32)(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))))));
                        (base = (s32)(0));
                        goto nosign;
                        case 112:
                            (_ulong = (u32)(((u32)(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u))))));
                        (base = (s32)(2));
                        (xdigs = (u32)(0x8002D4F8u));
                        (flags = (s32)((s32)flags | (s32)(64)));
                        (ch = (s32)(120));
                        goto nosign;
                        case 115:
                            if ((((cp = (u32)(((u32)(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u))))))) == ((u32)((((u32)(0)))))))
                                (cp = (u32)(0x8002D50Cu));
                        if ((prec >= 0))
                            {
                                u32 p = (u32)(pp_call_i(0x80002730u, "iii", "memchr", 3, pp_ai((u32)(cp)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(prec))));
                                if ((p != ((u32)((((u32)(0)))))))
                                    {
                                        (size = (s32)(((s32)((u32)(p) - (u32)(cp)) / 1)));
                                        if ((size > prec))
                                            (size = (s32)(prec));
                                    }
                                else
                                    (size = (s32)(prec));
                            }
                        else
                            (size = (s32)(((s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai((u32)(((u32)(cp))))))));
                        pp_st_u8((_fp + 0), ((u8)(0)));
                        break;
                        case 85:
                            (flags = (s32)((s32)flags | (s32)(1)));
                        case 117:
                            (_ulong = (u32)((((flags & 1) ? pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)) : ((flags & 4) ? ((u32)(((u16)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))) : ((u32)(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))))));
                        (base = (s32)(1));
                        goto nosign;
                        case 66:
                            case 98:
                                (_ulong = (u32)((((flags & 1) ? pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)) : ((flags & 4) ? ((u32)(((u16)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))) : ((u32)(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))))));
                        (base = (s32)(3));
                        goto nosign;
                        case 88:
                            (xdigs = (u32)(0x8002D514u));
                        goto hex;
                        case 120:
                            (xdigs = (u32)(0x8002D528u));
hex:
                        (_ulong = (u32)((((flags & 1) ? pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)) : ((flags & 4) ? ((u32)(((u16)(pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))) : ((u32)(pp_ld_u32(((((u32)(((ap = (u32)(((u32)(((u32)((((((((u32)(ap))) + ((u32)((((4u > ((u32)(4))) ? 7 : 3)))))) & ((u32)((((4u > ((u32)(4))) ? (-8) : (-4)))))))))) + (u32)((((4u > ((u32)(4))) ? 8 : 4))) * 1u))))))) + (u32)((-1)) * 4u)))))))));
                        (base = (s32)(2));
                        if (((flags & 8) && (_ulong != ((u32)(0)))))
                            (flags = (s32)((s32)flags | (s32)(64)));
nosign:
                        pp_st_u8((_fp + 0), ((u8)(0)));
number:
                        if ((((dprec = (s32)(prec))) >= 0))
                            (flags = (s32)((s32)flags & (s32)((~32))));
                        (cp = (u32)(((u32)((_fp + 8)) + (u32)((((308 + 39) + 1))) * 1u)));
                        if (((_ulong != ((u32)(0))) || (prec != 0)))
                            {
                                switch (base)
                                    {
                                        case 0:
                                            do
                                                {
                                                    pp_st_u8((--cp), ((u8)(((((_ulong & ((u32)(7)))) + ((u32)(48)))))));
                                                    (_ulong = (u32)((u32)_ulong >> (3)));
                                                }
                                            while (_ulong);
                                        if (((flags & 8) && (((s32)(pp_ld_u8(cp))) != 48)))
                                            pp_st_u8((--cp), ((u8)(48)));
                                        break;
                                        case 1:
                                            while ((_ulong >= ((u32)(10))))
                                                {
                                                    pp_st_u8((--cp), ((u8)((((pp_rem_u32(_ulong, ((u32)(10)))) + ((u32)(48)))))));
                                                    (_ulong = (u32)pp_div_u32((u32)_ulong, (u32)(((u32)(10)))));
                                                }
                                        pp_st_u8((--cp), ((u8)(((_ulong + ((u32)(48)))))));
                                        break;
                                        case 2:
                                            do
                                                {
                                                    pp_st_u8((--cp), pp_ld_u8((xdigs + (u32)((_ulong & ((u32)(15)))) * 1u)));
                                                    (_ulong = (u32)((u32)_ulong >> (4)));
                                                }
                                            while (_ulong);
                                        break;
                                        case 3:
                                            do
                                                {
                                                    pp_st_u8((--cp), ((u8)(((((_ulong & ((u32)(1)))) + ((u32)(48)))))));
                                                    (_ulong = (u32)((u32)_ulong >> (1)));
                                                }
                                            while (_ulong);
                                        break;
                                        default:
                                            (cp = (u32)(0x8002D53Cu));
                                        (size = (s32)(((s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai((u32)(((u32)(cp))))))));
                                        goto skipsize;
                                    }
                            }
                        (size = (s32)((((s32)((u32)((_fp + 8)) - (u32)(cp)) / 1) + (((308 + 39) + 1)))));
skipsize:
                        break;
                        default:
                            if ((ch == 0))
                                goto done;
                        (cp = (u32)((_fp + 8)));
                        pp_st_u8(cp, ((u8)(ch)));
                        (size = (s32)(1));
                        pp_st_u8((_fp + 0), ((u8)(0)));
                        break;
                    }
                (fieldsz = (s32)((size + fpprec)));
                if (pp_ld_u8((_fp + 0)))
                    (fieldsz++);
                else
                    if ((flags & 64))
                        (fieldsz = (s32)((s32)fieldsz + (s32)(2)));
                (realsz = (s32)(((dprec > fieldsz) ? dprec : fieldsz)));
                if ((((flags & ((16 | 32)))) == 0))
                    {
                        if ((((n = (s32)(((width - realsz))))) > 0))
                            {
                                while ((n > 16))
                                    {
                                        {
                                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 360) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)((16))))));
                                            (fp += (u32)((16)) * 1u);
                                        }
                                        ;
                                        (n = (s32)((s32)n - (s32)(16)));
                                    }
                                {
                                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 360) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)(n)))));
                                    (fp += (u32)(n) * 1u);
                                }
                                ;
                            }
                    }
                ;
                if (pp_ld_u8((_fp + 0)))
                    {
                        {
                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 0)))))), pp_ai((u32)(((u32)((1))))));
                            (fp += (u32)((1)) * 1u);
                        }
                        ;
                    }
                else
                    if ((flags & 64))
                        {
                            pp_st_u8(((_fp + 356) + (u32)(0) * 1u), ((u8)(48)));
                            pp_st_u8(((_fp + 356) + (u32)(1) * 1u), ((u8)(ch)));
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)((_fp + 356))))), pp_ai((u32)(((u32)((2))))));
                                (fp += (u32)((2)) * 1u);
                            }
                            ;
                        }
                if ((((flags & ((16 | 32)))) == 32))
                    {
                        if ((((n = (s32)(((width - realsz))))) > 0))
                            {
                                while ((n > 16))
                                    {
                                        {
                                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 376) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)((16))))));
                                            (fp += (u32)((16)) * 1u);
                                        }
                                        ;
                                        (n = (s32)((s32)n - (s32)(16)));
                                    }
                                {
                                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 376) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)(n)))));
                                    (fp += (u32)(n) * 1u);
                                }
                                ;
                            }
                    }
                ;
                {
                    if ((((n = (s32)(((dprec - fieldsz))))) > 0))
                        {
                            while ((n > 16))
                                {
                                    {
                                        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 376) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)((16))))));
                                        (fp += (u32)((16)) * 1u);
                                    }
                                    ;
                                    (n = (s32)((s32)n - (s32)(16)));
                                }
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 376) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)(n)))));
                                (fp += (u32)(n) * 1u);
                            }
                            ;
                        }
                }
                ;
                {
                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(cp)))), pp_ai((u32)(((u32)(size)))));
                    (fp += (u32)(size) * 1u);
                }
                ;
                {
                    if ((((n = (s32)(fpprec))) > 0))
                        {
                            while ((n > 16))
                                {
                                    {
                                        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 376) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)((16))))));
                                        (fp += (u32)((16)) * 1u);
                                    }
                                    ;
                                    (n = (s32)((s32)n - (s32)(16)));
                                }
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 376) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)(n)))));
                                (fp += (u32)(n) * 1u);
                            }
                            ;
                        }
                }
                ;
                if ((flags & 16))
                    {
                        if ((((n = (s32)(((width - realsz))))) > 0))
                            {
                                while ((n > 16))
                                    {
                                        {
                                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 360) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)((16))))));
                                            (fp += (u32)((16)) * 1u);
                                        }
                                        ;
                                        (n = (s32)((s32)n - (s32)(16)));
                                    }
                                {
                                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(fp)))), pp_ai((u32)(((u32)(((_fp + 360) + 0 /*FcvtPadBlock.bytes*/))))), pp_ai((u32)(((u32)(n)))));
                                    (fp += (u32)(n) * 1u);
                                }
                                ;
                            }
                    }
                ;
                (ret = (s32)((s32)ret + (s32)(((width > realsz) ? width : realsz))));
                (pp_st_u8(fp, ((u8)(0))));
            }
done:
        (pp_st_u8(fp, ((u8)(0))));
        return ((s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai((u32)(((u32)(original_output))))));
    }
}

PPRet pp_thunk_fcvt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_fcvt((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_fcvt = { "fcvt", 0x80002CD0u, "iii", 'i', 32, pp_thunk_fcvt, 'g' };

/* __ecvt_internal @ 0x80003C3C: mechanically ported by port.py */
s32 pp___ecvt_internal(f64 number, s32 prec, s32 flags, u32 signp, s32 fmtch, u32 startp, u32 endp)
{
    PP_FRAME(_fp, 24);
    {
        u32 p;
        u32 t;
        f64 fract;
        s32 dotrim;
        s32 gformat;
        (gformat = (s32)(0));
        pp_st_s32((_fp + 0), 0);
        (dotrim = (s32)(0));
        if ((number < ((f64)(0))))
            {
                (number = (f64)((-number)));
                pp_st_u8(signp, ((u8)(45)));
            }
        else
            pp_st_u8(signp, ((u8)(0)));
        (fract = (f64)(pp_modf(number, (_fp + 8))));
        (t = (u32)((++startp)));
        if ((number >= 0x1.0000000000000p+0))
            {
                for ((p = (u32)(((u32)(endp) - (u32)(1) * 1u))); pp_ld_f64((_fp + 8)); ({ u32 _t1 = (_fp + 0); s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _n; }))
                    {
                        pp_st_f64((_fp + 16), pp_modf((pp_ld_f64((_fp + 8)) / ((f64)(10))), (_fp + 8)));
                        pp_st_u8((p--), ((u8)(((48 + pp_f2i_s32(((((pp_ld_f64((_fp + 16)) + pp_ld_f64(0x8002D6C0u))) * ((f64)(10))))))))));
                    }
            }
        else
            (p = (u32)(((u32)(endp) - (u32)(1) * 1u)));
        switch (fmtch)
            {
                case 102:
                    if (pp_ld_s32((_fp + 0)))
                        for (; ((++p) < endp); pp_st_u8((t++), pp_ld_u8(p)))
                            ;
                    else
                        pp_st_u8((t++), ((u8)(48)));
                if ((prec || (flags & 8)))
                    pp_st_u8((t++), ((u8)(46)));
                if (fract)
                    {
                        if (prec)
                            do
                                {
                                    (fract = (f64)(pp_modf((fract * ((f64)(10))), (_fp + 16))));
                                    pp_st_u8((t++), ((u8)(((48 + pp_f2i_s32(pp_ld_f64((_fp + 16))))))));
                                }
                            while (((--prec) && fract));
                        if (fract)
                            (startp = (u32)(pp___round_helper(fract, ((u32)((((u32)(0))))), startp, ((u32)(t) - (u32)(1) * 1u), ((u8)(((u8)(0)))), signp)));
                    }
                for (; (prec--); pp_st_u8((t++), ((u8)(48))))
                    ;
                break;
                case 101:
                    case 69:
eformat:
                        if (pp_ld_s32((_fp + 0)))
                            {
                                pp_st_u8((t++), pp_ld_u8((++p)));
                                if ((prec || (flags & 8)))
                                    pp_st_u8((t++), ((u8)(46)));
                                for (; (prec && ((++p) < endp)); (--prec))
                                    pp_st_u8((t++), pp_ld_u8(p));
                                if (((!prec) && ((++p) < endp)))
                                    {
                                        (fract = (f64)(((f64)(0))));
                                        (startp = (u32)(pp___round_helper(((f64)(0)), (_fp + 0), startp, ((u32)(t) - (u32)(1) * 1u), pp_ld_u8(p), signp)));
                                    }
                                ({ u32 _t2 = (_fp + 0); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o - 1); pp_st_s32(_t2, _n); _n; });
                            }
                        else
                            if (fract)
                                {
                                    for (pp_st_s32((_fp + 0), (-1)); ; ({ u32 _t3 = (_fp + 0); s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o - 1); pp_st_s32(_t3, _n); _n; }))
                                        {
                                            (fract = (f64)(pp_modf((fract * ((f64)(10))), (_fp + 16))));
                                            if (pp_ld_f64((_fp + 16)))
                                                break;
                                        }
                                    pp_st_u8((t++), ((u8)(((48 + pp_f2i_s32(pp_ld_f64((_fp + 16))))))));
                                    if ((prec || (flags & 8)))
                                        pp_st_u8((t++), ((u8)(46)));
                                }
                            else
                                {
                                    pp_st_u8((t++), ((u8)(48)));
                                    if ((prec || (flags & 8)))
                                        pp_st_u8((t++), ((u8)(46)));
                                }
                if (fract)
                    {
                        if (prec)
                            do
                                {
                                    (fract = (f64)(pp_modf((fract * ((f64)(10))), (_fp + 16))));
                                    pp_st_u8((t++), ((u8)(((48 + pp_f2i_s32(pp_ld_f64((_fp + 16))))))));
                                }
                            while (((--prec) && fract));
                        if (fract)
                            (startp = (u32)(pp___round_helper(fract, (_fp + 0), startp, ((u32)(t) - (u32)(1) * 1u), ((u8)(((u8)(0)))), signp)));
                    }
                for (; (prec--); pp_st_u8((t++), ((u8)(48))))
                    ;
                if ((gformat && (!((flags & 8)))))
                    {
                        while (((t > startp) && (((s32)(pp_ld_u8((--t)))) == 48)))
                            ;
                        if ((((s32)(pp_ld_u8(t))) == 46))
                            (--t);
                        (++t);
                    }
                (t = (u32)(pp___write_exponent(t, pp_ld_s32((_fp + 0)), fmtch)));
                break;
                case 103:
                    case 71:
                        if ((!prec))
                            (++prec);
                if (((pp_ld_s32((_fp + 0)) > prec) || ((((!pp_ld_s32((_fp + 0))) && fract) && (fract < pp_ld_f64(0x8002D6C8u))))))
                    {
                        (--prec);
                        (fmtch = (s32)((s32)fmtch - (s32)(2)));
                        (gformat = (s32)(1));
                        goto eformat;
                    }
                if (pp_ld_s32((_fp + 0)))
                    for (; ((++p) < endp); (pp_st_u8((t++), pp_ld_u8(p)), (--prec)))
                        ;
                else
                    pp_st_u8((t++), ((u8)(48)));
                if ((prec || (flags & 8)))
                    {
                        (dotrim = (s32)(1));
                        pp_st_u8((t++), ((u8)(46)));
                    }
                else
                    (dotrim = (s32)(0));
                if (fract)
                    {
                        if (prec)
                            {
                                do
                                    {
                                        (fract = (f64)(pp_modf((fract * ((f64)(10))), (_fp + 16))));
                                        pp_st_u8((t++), ((u8)(((48 + pp_f2i_s32(pp_ld_f64((_fp + 16))))))));
                                    }
                                while ((!pp_ld_f64((_fp + 16))));
                                while (((--prec) && fract))
                                    {
                                        (fract = (f64)(pp_modf((fract * ((f64)(10))), (_fp + 16))));
                                        pp_st_u8((t++), ((u8)(((48 + pp_f2i_s32(pp_ld_f64((_fp + 16))))))));
                                    }
                            }
                        if (fract)
                            (startp = (u32)(pp___round_helper(fract, ((u32)((((u32)(0))))), startp, ((u32)(t) - (u32)(1) * 1u), ((u8)(((u8)(0)))), signp)));
                    }
                if ((flags & 8))
                    for (; (prec--); pp_st_u8((t++), ((u8)(48))))
                        ;
                else
                    if (dotrim)
                        {
                            while (((t > startp) && (((s32)(pp_ld_u8((--t)))) == 48)))
                                ;
                            if ((((s32)(pp_ld_u8(t))) != 46))
                                (++t);
                        }
            }
        return (((s32)((u32)(t) - (u32)(startp)) / 1));
    }
}

PPRet pp_thunk___ecvt_internal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp___ecvt_internal((f64)a[0].v.d, (s32)a[1].v.i, (s32)a[2].v.i, (u32)a[3].v.i, (s32)a[4].v.i, (u32)a[5].v.i, (u32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info___ecvt_internal = { "__ecvt_internal", 0x80003C3Cu, "diiiiii", 'i', 32, pp_thunk___ecvt_internal, 'g' };

/* __round_helper @ 0x80004674: mechanically ported by port.py */
u32 pp___round_helper(f64 value, u32 exponent, u32 start, u32 end, u8 nextDigit, u32 sign)
{
    PP_FRAME(_fp, 8);
    {
        if ((value != 0x0.0p+0))
            {
                pp_modf((value * 0x1.4000000000000p+3), (_fp + 0));
            }
        else
            {
                pp_st_f64((_fp + 0), ((f64)((((s32)(nextDigit)) - 48))));
            }
        if ((pp_ld_f64((_fp + 0)) > 0x1.0000000000000p+2))
            {
                for (; ; (--end))
                    {
                        if ((((s32)(pp_ld_u8(end))) == 46))
                            (end--);
                        ({ u32 _t1 = end; u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o + 1); pp_st_u8(_t1, _n); _n; });
                        if ((((s32)(pp_ld_u8(end))) <= 57))
                            break;
                        pp_st_u8(end, ((u8)(48)));
                        if ((end == start))
                            {
                                if ((exponent != ((u32)((((u32)(0)))))))
                                    {
                                        pp_st_u8(end, ((u8)(49)));
                                        ({ u32 _t2 = exponent; s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _n; });
                                    }
                                else
                                    {
                                        pp_st_u8((--end), ((u8)(49)));
                                        (--start);
                                    }
                                break;
                            }
                    }
            }
        else
            if ((((s32)(pp_ld_u8(sign))) == 45))
                {
                    for (; ; (--end))
                        {
                            if ((((s32)(pp_ld_u8(end))) == 46))
                                (end--);
                            if ((((s32)(pp_ld_u8(end))) != 48))
                                break;
                            if ((end == start))
                                pp_st_u8(sign, ((u8)(0)));
                        }
                }
        return start;
    }
}

PPRet pp_thunk___round_helper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp___round_helper((f64)a[0].v.d, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u8)a[4].v.i, (u32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info___round_helper = { "__round_helper", 0x80004674u, "diiiii", 'i', 32, pp_thunk___round_helper, 'g' };

static /* __write_exponent @ 0x80004878: mechanically ported by port.py */
u32 pp___write_exponent(u32 output, s32 exponent, s32 format)
{
    PP_FRAME(_fp, 312);
    {
        u32 digit;
        pp_st_u8((output++), ((u8)(format)));
        if ((exponent < 0))
            {
                (exponent = (s32)((-exponent)));
                pp_st_u8((output++), ((u8)(45)));
            }
        else
            pp_st_u8((output++), ((u8)(43)));
        (digit = (u32)(((u32)((_fp + 0)) + (u32)(308u) * 1u)));
        if ((exponent > 9))
            {
                do
                    {
                        pp_st_u8((--digit), ((u8)((pp_rem_s32(exponent, 10) + 48))));
                    }
                while ((((exponent = (s32)pp_div_s32((s32)exponent, (s32)(10)))) > 9));
                pp_st_u8((--digit), ((u8)((exponent + 48))));
                for (; (digit < ((u32)((_fp + 0)) + (u32)(308u) * 1u)); pp_st_u8((output++), pp_ld_u8((digit++))))
                    {
                    }
            }
        else
            {
                pp_st_u8((output++), ((u8)(48)));
                pp_st_u8((output++), ((u8)((exponent + 48))));
            }
        return output;
    }
}
