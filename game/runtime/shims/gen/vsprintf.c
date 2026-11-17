/* GENERATED FILE — build output of game/runtime/shims/gen_shims.py. DO NOT EDIT.
 *   function : fcvt   (BSD vsprintf(buf, fmt, ap) (decomp name "fcvt"))
 *   ROM addr : 0x80002CD0   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_34a0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

f64 pp_modf(f64 input, u32 ip);
s32 pp_vsprintf(u32 fp, u32 fmt0, u32 ap);
s32 pp___ecvt_internal(f64 number, s32 prec, s32 flags, u32 signp, s32 fmtch, u32 startp, u32 endp);
u32 pp___round_helper(f64 value, u32 exponent, u32 start, u32 end, u8 nextDigit, u32 sign);
static u32 pp___write_exponent(u32 output, s32 exponent, s32 format);

/* modf @ 0x800028A0: mechanically ported by port.py */
f64 pp_modf(f64 input, u32 ip)
{
    {
        f64 ax;
        f64 t;
        f64 x = input;
        ax = x > 0.0 ? x : -x;
        if (ax >= 4503599627370496.0)
            {
                pp_st_f64(ip, x);
                return 0.0;
            }
        else
            {
                t = ax + 4503599627370496.0;
                t = t - 4503599627370496.0;
                if (ax < t)
                    t = t - 1.0;
                if (t > 0.0)
                    {
                    }
                else
                    t = -t;
            }
        if (x - t == 1.0)
            t = t + 1.0;
        if (x >= 0.0)
            {
                pp_st_f64(ip, t);
                return x - t;
            }
        else
            {
                pp_st_f64(ip, -t);
                return x + t;
            }
    }
}

PPRet pp_thunk_modf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.d = pp_modf(a[0].v.d, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_modf = { "modf", 0x800028A0u, "di", 'd', 32, pp_thunk_modf, 'g' };

/* fcvt @ 0x80002CD0: mechanically ported by port.py */
s32 pp_vsprintf(u32 fp, u32 fmt0, u32 ap)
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
        u32 xdigs = 0;
        u32 original_output = fp;
        pp_copy(_fp + 360, 0x8002D4D0u, 16u);
        pp_copy(_fp + 376, 0x8002D4E0u, 16u);
        fmt = fmt0;
        ret = 0;
        for (; ; )
            {
                for (cp = fmt; (ch = pp_ld_u8(fmt)) != 0 && ch != 37; fmt++)
                    ;
                if ((n = (s32)(fmt - cp) / 1) != 0)
                    {
                        {
                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(cp), pp_ai((u32)n));
                            fp += (u32)n * 1u;
                        }
                        ;
                        ret = ret + n;
                    }
                if (ch == 0)
                    goto done;
                fmt++;
                flags = 0;
                dprec = 0;
                fpprec = 0;
                width = 0;
                prec = -1;
                pp_st_u8(_fp + 0, 0);
rflag:
                ch = pp_ld_u8(fmt++);
reswitch:
                switch (ch)
                    {
                        case 32:
                            if (!pp_ld_u8(_fp + 0))
                                pp_st_u8(_fp + 0, 32);
                        goto rflag;
                        case 35:
                            flags = flags | 8;
                        goto rflag;
                        case 42:
                            if ((width = pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u)) >= 0)
                                goto rflag;
                        width = -width;
                        case 45:
                            flags = flags | 16;
                        goto rflag;
                        case 43:
                            pp_st_u8(_fp + 0, 43);
                        goto rflag;
                        case 46:
                            if ((ch = pp_ld_u8(fmt++)) == 42)
                                {
                                    n = pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u);
                                    prec = n < 0 ? -1 : n;
                                    goto rflag;
                                }
                        n = 0;
                        while ((u32)(ch - 48) <= 9)
                            {
                                n = 10 * n + ch - 48;
                                ch = pp_ld_u8(fmt++);
                            }
                        prec = n < 0 ? -1 : n;
                        goto reswitch;
                        case 48:
                            flags = flags | 32;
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
                                                            n = 0;
                        do
                            {
                                n = 10 * n + ch - 48;
                                ch = pp_ld_u8(fmt++);
                            }
                        while ((u32)(ch - 48) <= 9);
                        width = n;
                        goto reswitch;
                        case 76:
                            flags = flags | 2;
                        goto rflag;
                        case 104:
                            flags = flags | 4;
                        goto rflag;
                        case 108:
                            flags = flags | 1;
                        goto rflag;
                        case 99:
                            pp_st_u8(cp = _fp + 8, (u8)pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u));
                        size = 1;
                        pp_st_u8(_fp + 0, 0);
                        break;
                        case 68:
                            flags = flags | 1;
                        case 100:
                            case 105:
                                _ulong = (u32)((flags & 1) ? pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : ((flags & 4) ? (s32)(s16)pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u)));
                        if ((s32)_ulong < 0)
                            {
                                _ulong = -_ulong;
                                pp_st_u8(_fp + 0, 45);
                            }
                        base = 1;
                        goto number;
                        case 101:
                            case 69:
                                case 102:
                                    case 103:
                                        case 71:
                                            _double = pp_ld_f64((ap = ((ap + (8u > 4 ? 7 : 3)) & (u32)(8u > 4 ? -8 : -4)) + (8u > 4 ? 8 : 4) * 1u) + (u32)-1 * 8u);
                        if ((s32)pp_call_i(0x80002C60u, "d", "__isinf", 1, pp_ad(_double)))
                            {
                                if (_double < (f64)0)
                                    pp_st_u8(_fp + 0, 45);
                                cp = 0x8002D4F0u;
                                size = 3;
                                break;
                            }
                        if ((s32)pp_call_i(0x80002BF0u, "d", "__isnan", 1, pp_ad(_double)))
                            {
                                cp = 0x8002D4F4u;
                                size = 3;
                                break;
                            }
                        if (prec > 39)
                            {
                                if ((ch != 103 && ch != 71) || (flags & 8))
                                    fpprec = prec - 39;
                                prec = 39;
                            }
                        else
                            if (prec == -1)
                                prec = 6;
                        cp = _fp + 8;
                        pp_st_u8(cp, 0);
                        size = pp___ecvt_internal(_double, prec, flags, _fp + 4, ch, cp, _fp + 8 + 348u * 1u);
                        if (pp_ld_u8(_fp + 4))
                            pp_st_u8(_fp + 0, 45);
                        if (pp_ld_u8(cp) == 0)
                            cp++;
                        break;
                        case 110:
                            if (flags & 1)
                                pp_st_s32(pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u), ret);
                            else
                                if (flags & 4)
                                    pp_st_s16(pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u), (s16)ret);
                                else
                                    pp_st_s32(pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u), ret);
                        continue;
                        case 79:
                            flags = flags | 1;
                        case 111:
                            _ulong = (flags & 1) ? pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : ((flags & 4) ? (u32)(u16)pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u));
                        base = 0;
                        goto nosign;
                        case 112:
                            _ulong = pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u);
                        base = 2;
                        xdigs = 0x8002D4F8u;
                        flags = flags | 64;
                        ch = 120;
                        goto nosign;
                        case 115:
                            if ((cp = pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u)) == 0)
                                cp = 0x8002D50Cu;
                        if (prec >= 0)
                            {
                                u32 p = pp_call_i(0x80002730u, "iii", "memchr", 3, pp_ai(cp), pp_ai(0), pp_ai((u32)prec));
                                if (p != 0)
                                    {
                                        size = (s32)(p - cp) / 1;
                                        if (size > prec)
                                            size = prec;
                                    }
                                else
                                    size = prec;
                            }
                        else
                            size = (s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai(cp));
                        pp_st_u8(_fp + 0, 0);
                        break;
                        case 85:
                            flags = flags | 1;
                        case 117:
                            _ulong = (flags & 1) ? pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : ((flags & 4) ? (u32)(u16)pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u));
                        base = 1;
                        goto nosign;
                        case 66:
                            case 98:
                                _ulong = (flags & 1) ? pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : ((flags & 4) ? (u32)(u16)pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u));
                        base = 3;
                        goto nosign;
                        case 88:
                            xdigs = 0x8002D514u;
                        goto hex;
                        case 120:
                            xdigs = 0x8002D528u;
hex:
                        _ulong = (flags & 1) ? pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : ((flags & 4) ? (u32)(u16)pp_ld_s32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u) : pp_ld_u32((ap = ((ap + (4u > 4 ? 7 : 3)) & (u32)(4u > 4 ? -8 : -4)) + (4u > 4 ? 8 : 4) * 1u) + (u32)-1 * 4u));
                        base = 2;
                        if ((flags & 8) && _ulong != 0)
                            flags = flags | 64;
nosign:
                        pp_st_u8(_fp + 0, 0);
number:
                        if ((dprec = prec) >= 0)
                            flags = flags & ~32;
                        cp = _fp + 8 + (308 + 39 + 1) * 1u;
                        if (_ulong != 0 || prec != 0)
                            {
                                switch (base)
                                    {
                                        case 0:
                                            do
                                                {
                                                    pp_st_u8(--cp, (u8)((_ulong & 7) + 48));
                                                    _ulong = _ulong >> 3;
                                                }
                                            while (_ulong);
                                        if ((flags & 8) && pp_ld_u8(cp) != 48)
                                            pp_st_u8(--cp, 48);
                                        break;
                                        case 1:
                                            while (_ulong >= 10)
                                                {
                                                    pp_st_u8(--cp, (u8)(pp_rem_u32(_ulong, 10) + 48));
                                                    _ulong = pp_div_u32(_ulong, 10);
                                                }
                                        pp_st_u8(--cp, (u8)(_ulong + 48));
                                        break;
                                        case 2:
                                            do
                                                {
                                                    pp_st_u8(--cp, pp_ld_u8(xdigs + (_ulong & 15) * 1u));
                                                    _ulong = _ulong >> 4;
                                                }
                                            while (_ulong);
                                        break;
                                        case 3:
                                            do
                                                {
                                                    pp_st_u8(--cp, (u8)((_ulong & 1) + 48));
                                                    _ulong = _ulong >> 1;
                                                }
                                            while (_ulong);
                                        break;
                                        default:
                                            cp = 0x8002D53Cu;
                                        size = (s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai(cp));
                                        goto skipsize;
                                    }
                            }
                        size = (s32)(_fp + 8 - cp) / 1 + (308 + 39 + 1);
skipsize:
                        break;
                        default:
                            if (ch == 0)
                                goto done;
                        cp = _fp + 8;
                        pp_st_u8(cp, (u8)ch);
                        size = 1;
                        pp_st_u8(_fp + 0, 0);
                        break;
                    }
                fieldsz = size + fpprec;
                if (pp_ld_u8(_fp + 0))
                    fieldsz++;
                else
                    if (flags & 64)
                        fieldsz = fieldsz + 2;
                realsz = dprec > fieldsz ? dprec : fieldsz;
                if ((flags & (16 | 32)) == 0)
                    {
                        if ((n = width - realsz) > 0)
                            {
                                while (n > 16)
                                    {
                                        {
                                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 360 + 0 /*FcvtPadBlock.bytes*/), pp_ai(16));
                                            fp += 16 * 1u;
                                        }
                                        ;
                                        n = n - 16;
                                    }
                                {
                                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 360 + 0 /*FcvtPadBlock.bytes*/), pp_ai((u32)n));
                                    fp += (u32)n * 1u;
                                }
                                ;
                            }
                    }
                ;
                if (pp_ld_u8(_fp + 0))
                    {
                        {
                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 0), pp_ai(1));
                            fp += 1 * 1u;
                        }
                        ;
                    }
                else
                    if (flags & 64)
                        {
                            pp_st_u8(_fp + 356 + 0 * 1u, 48);
                            pp_st_u8(_fp + 356 + 1 * 1u, (u8)ch);
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 356), pp_ai(2));
                                fp += 2 * 1u;
                            }
                            ;
                        }
                if ((flags & (16 | 32)) == 32)
                    {
                        if ((n = width - realsz) > 0)
                            {
                                while (n > 16)
                                    {
                                        {
                                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 376 + 0 /*FcvtPadBlock.bytes*/), pp_ai(16));
                                            fp += 16 * 1u;
                                        }
                                        ;
                                        n = n - 16;
                                    }
                                {
                                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 376 + 0 /*FcvtPadBlock.bytes*/), pp_ai((u32)n));
                                    fp += (u32)n * 1u;
                                }
                                ;
                            }
                    }
                ;
                {
                    if ((n = dprec - fieldsz) > 0)
                        {
                            while (n > 16)
                                {
                                    {
                                        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 376 + 0 /*FcvtPadBlock.bytes*/), pp_ai(16));
                                        fp += 16 * 1u;
                                    }
                                    ;
                                    n = n - 16;
                                }
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 376 + 0 /*FcvtPadBlock.bytes*/), pp_ai((u32)n));
                                fp += (u32)n * 1u;
                            }
                            ;
                        }
                }
                ;
                {
                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(cp), pp_ai((u32)size));
                    fp += (u32)size * 1u;
                }
                ;
                {
                    if ((n = fpprec) > 0)
                        {
                            while (n > 16)
                                {
                                    {
                                        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 376 + 0 /*FcvtPadBlock.bytes*/), pp_ai(16));
                                        fp += 16 * 1u;
                                    }
                                    ;
                                    n = n - 16;
                                }
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 376 + 0 /*FcvtPadBlock.bytes*/), pp_ai((u32)n));
                                fp += (u32)n * 1u;
                            }
                            ;
                        }
                }
                ;
                if (flags & 16)
                    {
                        if ((n = width - realsz) > 0)
                            {
                                while (n > 16)
                                    {
                                        {
                                            pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 360 + 0 /*FcvtPadBlock.bytes*/), pp_ai(16));
                                            fp += 16 * 1u;
                                        }
                                        ;
                                        n = n - 16;
                                    }
                                {
                                    pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(fp), pp_ai(_fp + 360 + 0 /*FcvtPadBlock.bytes*/), pp_ai((u32)n));
                                    fp += (u32)n * 1u;
                                }
                                ;
                            }
                    }
                ;
                ret = ret + (width > realsz ? width : realsz);
                pp_st_u8(fp, 0);
            }
done:
        pp_st_u8(fp, 0);
        return (s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai(original_output));
    }
}

PPRet pp_thunk_vsprintf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_vsprintf(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_vsprintf = { "vsprintf", 0x80002CD0u, "iii", 'i', 32, pp_thunk_vsprintf, 'g' };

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
        gformat = 0;
        pp_st_s32(_fp + 0, 0);
        dotrim = 0;
        if (number < (f64)0)
            {
                number = -number;
                pp_st_u8(signp, 45);
            }
        else
            pp_st_u8(signp, 0);
        fract = pp_modf(number, _fp + 8);
        t = ++startp;
        if (number >= 1.0)
            {
                for (p = endp - 1 * 1u; pp_ld_f64(_fp + 8); pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) + 1))
                    {
                        pp_st_f64(_fp + 16, pp_modf(pp_ld_f64(_fp + 8) / (f64)10, _fp + 8));
                        pp_st_u8(p--, (u8)(48 + pp_f2i_s32((pp_ld_f64(_fp + 16) + pp_ld_f64(0x8002D6C0u)) * (f64)10)));
                    }
            }
        else
            p = endp - 1 * 1u;
        switch (fmtch)
            {
                case 102:
                    if (pp_ld_s32(_fp + 0))
                        for (; ++p < endp; pp_st_u8(t++, pp_ld_u8(p)))
                            ;
                    else
                        pp_st_u8(t++, 48);
                if (prec || (flags & 8))
                    pp_st_u8(t++, 46);
                if (fract)
                    {
                        if (prec)
                            do
                                {
                                    fract = pp_modf(fract * (f64)10, _fp + 16);
                                    pp_st_u8(t++, (u8)(48 + pp_f2i_s32(pp_ld_f64(_fp + 16))));
                                }
                            while (--prec && fract);
                        if (fract)
                            startp = pp___round_helper(fract, 0, startp, t - 1 * 1u, 0, signp);
                    }
                for (; prec--; pp_st_u8(t++, 48))
                    ;
                break;
                case 101:
                    case 69:
eformat:
                        if (pp_ld_s32(_fp + 0))
                            {
                                pp_st_u8(t++, pp_ld_u8(++p));
                                if (prec || (flags & 8))
                                    pp_st_u8(t++, 46);
                                for (; prec && ++p < endp; --prec)
                                    pp_st_u8(t++, pp_ld_u8(p));
                                if (!prec && ++p < endp)
                                    {
                                        fract = (f64)0;
                                        startp = pp___round_helper((f64)0, _fp + 0, startp, t - 1 * 1u, pp_ld_u8(p), signp);
                                    }
                                pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) - 1);
                            }
                        else
                            if (fract)
                                {
                                    for (pp_st_s32(_fp + 0, -1); ; pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) - 1))
                                        {
                                            fract = pp_modf(fract * (f64)10, _fp + 16);
                                            if (pp_ld_f64(_fp + 16))
                                                break;
                                        }
                                    pp_st_u8(t++, (u8)(48 + pp_f2i_s32(pp_ld_f64(_fp + 16))));
                                    if (prec || (flags & 8))
                                        pp_st_u8(t++, 46);
                                }
                            else
                                {
                                    pp_st_u8(t++, 48);
                                    if (prec || (flags & 8))
                                        pp_st_u8(t++, 46);
                                }
                if (fract)
                    {
                        if (prec)
                            do
                                {
                                    fract = pp_modf(fract * (f64)10, _fp + 16);
                                    pp_st_u8(t++, (u8)(48 + pp_f2i_s32(pp_ld_f64(_fp + 16))));
                                }
                            while (--prec && fract);
                        if (fract)
                            startp = pp___round_helper(fract, _fp + 0, startp, t - 1 * 1u, 0, signp);
                    }
                for (; prec--; pp_st_u8(t++, 48))
                    ;
                if (gformat && !(flags & 8))
                    {
                        while (t > startp && pp_ld_u8(--t) == 48)
                            ;
                        if (pp_ld_u8(t) == 46)
                            --t;
                        ++t;
                    }
                t = pp___write_exponent(t, pp_ld_s32(_fp + 0), fmtch);
                break;
                case 103:
                    case 71:
                        if (!prec)
                            ++prec;
                if (pp_ld_s32(_fp + 0) > prec || (!pp_ld_s32(_fp + 0) && fract && fract < pp_ld_f64(0x8002D6C8u)))
                    {
                        --prec;
                        fmtch = fmtch - 2;
                        gformat = 1;
                        goto eformat;
                    }
                if (pp_ld_s32(_fp + 0))
                    for (; ++p < endp; pp_st_u8(t++, pp_ld_u8(p)), --prec)
                        ;
                else
                    pp_st_u8(t++, 48);
                if (prec || (flags & 8))
                    {
                        dotrim = 1;
                        pp_st_u8(t++, 46);
                    }
                else
                    dotrim = 0;
                if (fract)
                    {
                        if (prec)
                            {
                                do
                                    {
                                        fract = pp_modf(fract * (f64)10, _fp + 16);
                                        pp_st_u8(t++, (u8)(48 + pp_f2i_s32(pp_ld_f64(_fp + 16))));
                                    }
                                while (!pp_ld_f64(_fp + 16));
                                while (--prec && fract)
                                    {
                                        fract = pp_modf(fract * (f64)10, _fp + 16);
                                        pp_st_u8(t++, (u8)(48 + pp_f2i_s32(pp_ld_f64(_fp + 16))));
                                    }
                            }
                        if (fract)
                            startp = pp___round_helper(fract, 0, startp, t - 1 * 1u, 0, signp);
                    }
                if (flags & 8)
                    for (; prec--; pp_st_u8(t++, 48))
                        ;
                else
                    if (dotrim)
                        {
                            while (t > startp && pp_ld_u8(--t) == 48)
                                ;
                            if (pp_ld_u8(t) != 46)
                                ++t;
                        }
            }
        return (s32)(t - startp) / 1;
    }
}

PPRet pp_thunk___ecvt_internal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp___ecvt_internal(a[0].v.d, (s32)a[1].v.i, (s32)a[2].v.i, a[3].v.i, (s32)a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info___ecvt_internal = { "__ecvt_internal", 0x80003C3Cu, "diiiiii", 'i', 32, pp_thunk___ecvt_internal, 'g' };

/* __round_helper @ 0x80004674: mechanically ported by port.py */
u32 pp___round_helper(f64 value, u32 exponent, u32 start, u32 end, u8 nextDigit, u32 sign)
{
    PP_FRAME(_fp, 8);
    {
        if (value != 0.0)
            {
                pp_modf(value * 1.0e1, _fp + 0);
            }
        else
            {
                pp_st_f64(_fp + 0, (f64)(nextDigit - 48));
            }
        if (pp_ld_f64(_fp + 0) > 4.0)
            {
                for (; ; --end)
                    {
                        if (pp_ld_u8(end) == 46)
                            end--;
                        pp_st_u8(end, (u8)(pp_ld_u8(end) + 1));
                        if (pp_ld_u8(end) <= 57)
                            break;
                        pp_st_u8(end, 48);
                        if (end == start)
                            {
                                if (exponent != 0)
                                    {
                                        pp_st_u8(end, 49);
                                        pp_st_s32(exponent, pp_ld_s32(exponent) + 1);
                                    }
                                else
                                    {
                                        pp_st_u8(--end, 49);
                                        --start;
                                    }
                                break;
                            }
                    }
            }
        else
            if (pp_ld_u8(sign) == 45)
                {
                    for (; ; --end)
                        {
                            if (pp_ld_u8(end) == 46)
                                end--;
                            if (pp_ld_u8(end) != 48)
                                break;
                            if (end == start)
                                pp_st_u8(sign, 0);
                        }
                }
        return start;
    }
}

PPRet pp_thunk___round_helper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp___round_helper(a[0].v.d, a[1].v.i, a[2].v.i, a[3].v.i, (u8)a[4].v.i, a[5].v.i);
    return r;
}
const PPPortInfo pp_info___round_helper = { "__round_helper", 0x80004674u, "diiiii", 'i', 32, pp_thunk___round_helper, 'g' };

static /* __write_exponent @ 0x80004878: mechanically ported by port.py */
u32 pp___write_exponent(u32 output, s32 exponent, s32 format)
{
    PP_FRAME(_fp, 312);
    {
        u32 digit;
        pp_st_u8(output++, (u8)format);
        if (exponent < 0)
            {
                exponent = -exponent;
                pp_st_u8(output++, 45);
            }
        else
            pp_st_u8(output++, 43);
        digit = _fp + 0 + 308u * 1u;
        if (exponent > 9)
            {
                do
                    {
                        pp_st_u8(--digit, (u8)(pp_rem_s32(exponent, 10) + 48));
                    }
                while ((exponent = pp_div_s32(exponent, 10)) > 9);
                pp_st_u8(--digit, (u8)(exponent + 48));
                for (; digit < _fp + 0 + 308u * 1u; pp_st_u8(output++, pp_ld_u8(digit++)))
                    {
                    }
            }
        else
            {
                pp_st_u8(output++, 48);
                pp_st_u8(output++, (u8)(exponent + 48));
            }
        return output;
    }
}
