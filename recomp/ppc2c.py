"""Translate Espresso PowerPC instructions to C statements.

Each instruction becomes a C statement operating on `Cpu* c` (see
runtime/include/ppc.h). Control flow is handled by the caller through the
Ctx callbacks: `branch(target)` returns C for a jump, `call(target)` for a call.

Semantics follow Cemu's interpreter (src/Cafe/HW/Espresso/Interpreter).
"""
import os
import sys
from enum import IntEnum


# Espresso instruction encoding and register-file dimensions.
GPR_COUNT = 32
FPR_COUNT = 32
OPCODE_SHIFT = 26
XO_SHIFT = 1
XO10_MASK = 0x3FF
XO9_MASK = 0x1FF
XO5_MASK = 0x1F
XO6_MASK = 0x3F
REGISTER_MASK = 0x1F
IMMEDIATE16_MASK = 0xFFFF
IMMEDIATE26_MASK = 0x03FFFFFC
BRANCH_DISPLACEMENT16_MASK = 0xFFFC
IMMEDIATE12_MASK = 0xFFF
BRANCH_ABSOLUTE_BIT = 0x02
INSTRUCTION_FLAG_BIT = 0x01
WORD_MASK = 0xFFFFFFFF
FPR_HALF_BITS = 2
FPR_HALF_MASK = 0x3
FIRST_CALLEE_SAVED_FPR = 14
PPC_WORD_BITS = 32
PPC_WORD_BYTES = 4
PPC_WORD_MSB_INDEX = PPC_WORD_BITS - 1
CR_FIELD_WIDTH = 4
CR_FIELD_INDEX_SHIFT = 2
INSTRUCTION_D_SHIFT = 21
INSTRUCTION_A_SHIFT = 16
INSTRUCTION_B_SHIFT = 11
INSTRUCTION_C_SHIFT = 6
SPR_FIELD_WIDTH = 5
SPR_FIELD_MASK = (1 << SPR_FIELD_WIDTH) - 1
SPR_LOW_FIELD_SHIFT = 16
SPR_HIGH_FIELD_SHIFT = 11
SPR_HIGH_VALUE_SHIFT = SPR_FIELD_WIDTH
BO_CTR_IGNORE_BIT = 0x04
BO_CTR_CONDITION_BIT = 0x02
BO_CR_IGNORE_BIT = 0x10
BO_CR_CONDITION_BIT = 0x08
INSTRUCTION_OE_SHIFT = 10
PSQ_W_SHIFT = 10
PSQ_I_SHIFT = 7
PSQ_D_SHIFT = 12
PSQ_W_FIELD_SHIFT = 15
FPSCR_FM_SHIFT = 17
FPSCR_IMMEDIATE_SHIFT = 12
FPSCR_FM_MASK = 0xFF
FPSCR_IMMEDIATE_MASK = 0xF
GQR_COUNT = 8
GQR_SPR_BASE = 912
GQR_SPR_ALIAS_BASE = 896
TRAP_ALWAYS_MASK = 0x1F
TRAP_SIGNED_LESS_BIT = 0x10
TRAP_SIGNED_GREATER_BIT = 0x08
TRAP_EQUAL_BIT = 0x04
TRAP_UNSIGNED_LESS_BIT = 0x02
TRAP_UNSIGNED_GREATER_BIT = 0x01
IMMEDIATE16_SIGN_BIT = 0x8000
IMMEDIATE16_MODULUS = 0x10000


class Opcode(IntEnum):
    TWI = 3
    MULLI = 7
    SUBFIC = 8
    CMPLI = 10
    CMPI = 11
    ADDIC = 12
    ADDIC_RECORD = 13
    ADDI = 14
    ADDIS = 15
    BC = 16
    SC = 17
    B = 18
    XL = 19
    RLWIMI = 20
    RLWINM = 21
    RLWNM = 23
    ORI = 24
    ORIS = 25
    XORI = 26
    XORIS = 27
    ANDI_RECORD = 28
    ANDIS_RECORD = 29
    LWZ = 32
    LWZU = 33
    LBZ = 34
    LBZU = 35
    STW = 36
    STWU = 37
    STB = 38
    STBU = 39
    LHZ = 40
    LHZU = 41
    LHA = 42
    LHAU = 43
    STH = 44
    STHU = 45
    X = 31
    LMW = 46
    STMW = 47
    LFS = 48
    LFSU = 49
    LFD = 50
    LFDU = 51
    STFS = 52
    STFSU = 53
    STFD = 54
    STFDU = 55
    PSQ_LOAD = 56
    PSQ_LOAD_UPDATE = 57
    PSQ_STORE = 60
    PSQ_STORE_UPDATE = 61
    FLOAT_SINGLE = 59
    FLOAT_DOUBLE = 63
    PAIRED_SINGLE = 4


class Xo(IntEnum):
    MCRF = 0
    CRANDC = 129
    CRXOR = 193
    CRORC = 417
    CRNAND = 225
    CRNOR = 33
    CREQV = 289
    BCLR = 16
    LWARX = 20
    LWZUX = 55
    MCRXR = 512
    STWCX_RECORD = 150
    ISYNC = 150
    BCCTR = 528
    LFSX = 535
    LFSUX = 567
    FRSP = 12
    FMR = 72
    FNEG = 40
    FABS = 264
    FNABS = 136
    MCRFS = 64
    TW = 4
    SUBFC = 8
    ADDC = 10
    MULHWU = 11
    FCTIWZ = 15
    FCTIW = 14
    FDIV = 18
    MFCR = 19
    FADD = 21
    FSQRT = 22
    FSEL = 23
    SLW = 24
    FMULS = 25
    CNTLZW = 26
    AND = 28
    FMADDS = 29
    FNMSUBS = 30
    FNMADDS = 31
    CMPL = 32
    MTFSB1 = 38
    SUBF = 40
    DCBST = 54
    ANDC = 60
    MTFSB0 = 70
    MULHW = 75
    DCBF = 86
    LBZX = 87
    CMP = 0
    FCMPU = 0
    FCMPO = 32
    PS_CMPU0 = 0
    PS_CMPO0 = 32
    PS_CMPU1 = 64
    PS_CMPO1 = 96
    FSUB = 20
    FRES = 24
    FMSUB = 28
    FMADD = 29
    FNMSUB = 30
    FNMADD = 31
    FRSQRTE = 26
    PS_MERGE00 = 528
    PS_MERGE10 = 592
    LWZX = 23
    LBZUX = 119
    NEG = 104
    NOR = 124
    MTFSFI = 134
    SUBFE = 136
    ADDE = 138
    MTCRF = 144
    STWX = 151
    STWUX = 183
    SUBFZE = 200
    ADDZE = 202
    STBX = 215
    DCBTST = 246
    SUBFME = 232
    ADDME = 234
    MULLW = 235
    STBUX = 247
    CRAND = 257
    ADD = 266
    LHZX = 279
    LHZUX = 311
    DCBT = 278
    EQV = 284
    XOR = 316
    MFSPR = 339
    LHAX = 343
    LHAUX = 375
    MFTB = 371
    STHX = 407
    STHUX = 439
    OR = 444
    ORC = 412
    CROR = 449
    DIVWU = 459
    MTSPR = 467
    DCBI = 470
    NAND = 476
    DIVW = 491
    LWBRX = 534
    SRW = 536
    MFFS = 583
    LSWI = 597
    SYNC = 598
    LFDX = 599
    LFDUX = 631
    PS_MERGE01 = 560
    PS_MERGE11 = 624
    STWBRX = 662
    STFSX = 663
    STFSUX = 695
    MTFSF = 711
    STSWI = 725
    STFDX = 727
    STFDUX = 759
    LHBRX = 790
    SRAW = 792
    SRAWI = 824
    EIEIO = 854
    ICBI = 982
    STHBRX = 918
    EXTSH = 922
    EXTSB = 954
    STFIWX = 983
    DCBZ = 1014


class Xo5(IntEnum):
    PSQ_LOAD_INDEXED = 6
    PSQ_STORE_INDEXED = 7
    PS_SUM0 = 10
    PS_SUM1 = 11
    PS_MULS0 = 12
    PS_MULS1 = 13
    PS_MADDS0 = 14
    PS_MADDS1 = 15
    DIV = 18
    SUB = 20
    ADD = 21
    SQRT = 22
    SELECT = 23
    RECIPROCAL_ESTIMATE = 24
    MULTIPLY = 25
    RECIPROCAL_SQRT_ESTIMATE = 26
    MULTIPLY_SUBTRACT = 28
    MULTIPLY_ADD = 29
    NEGATIVE_MULTIPLY_SUBTRACT = 30
    NEGATIVE_MULTIPLY_ADD = 31


class Xo6(IntEnum):
    PSQ_LOAD_UPDATE_INDEXED = 38
    PSQ_STORE_UPDATE_INDEXED = 39


class SpecialRegister(IntEnum):
    XER = 1
    LR = 8
    CTR = 9
    TBL = 268
    TBU = 269


def sext16(v):
    return v - IMMEDIATE16_MODULUS if v & IMMEDIATE16_SIGN_BIT else v


def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def mask(mb, me):
    """PowerPC MASK(mb, me) with bit 0 = MSB."""
    m = 0
    i = mb
    while True:
        m |= 1 << (PPC_WORD_MSB_INDEX - i)
        if i == me:
            break
        i = (i + 1) & REGISTER_MASK
    return m


class Unhandled(Exception):
    pass


R = lambda n: "c->r[%d]" % n
F0 = lambda n: "c->f[%d].ps0" % n
F1 = lambda n: "c->f[%d].ps1" % n


def pass_on(var):
    """The switch of a code-quality pass (recomp.py's usage text): on unless var=0. With
    NSMBU_RECOMP_PLAIN=1 every pass is off unless its own variable is 1."""
    return os.environ.get(var, "0" if os.environ.get("NSMBU_RECOMP_PLAIN") == "1" else "1") != "0"


SINGLE = pass_on("NSMBU_RECOMP_SINGLE")
SINGLE_CHECK = os.environ.get("NSMBU_RECOMP_SINGLE_CHECK", "0") == "1"
fp_state = 0
cur_addr = 0
single_stats = [0, 0]
SAVED_FPRS = sum(FPR_HALF_MASK << (FPR_HALF_BITS * n) for n in range(FIRST_CALLEE_SAVED_FPR, FPR_COUNT))


def M(n, half):
    """the multiplier operand of a single-precision multiplication: register n, half 0 (ps0) or 1"""
    e = F0(n) if half == 0 else F1(n)
    if SINGLE and fp_state >> (FPR_HALF_BITS * n + half) & 1:
        single_stats[1] += 1
        return "ppc_single_check(%s, 0x%08Xu)" % (e, cur_addr) if SINGLE_CHECK else e
    single_stats[0] += 1
    return "round25(%s)" % e


def fp_transfer(state, w, call_keeps_saved):
    """the single-precision halves after the instruction w, given those before it. A call keeps the
    callee-saved halves only when call_keeps_saved (ordinary callees restore f14-f31)."""
    op = w >> OPCODE_SHIFT
    d, a, b, cc = (w >> INSTRUCTION_D_SHIFT) & REGISTER_MASK, (w >> INSTRUCTION_A_SHIFT) & REGISTER_MASK, (w >> INSTRUCTION_B_SHIFT) & REGISTER_MASK, (w >> INSTRUCTION_C_SHIFT) & REGISTER_MASK
    k = lambda n, half: bool(state >> (FPR_HALF_BITS * n + half) & 1)

    def put(n, s0, s1):
        shift = FPR_HALF_BITS * n
        m = FPR_HALF_MASK << shift
        return (state & ~m) | (int(s0) << shift) | (int(s1) << (shift + 1))

    if (op in (Opcode.BC, Opcode.B) and w & INSTRUCTION_FLAG_BIT) or (op == Opcode.XL and ((w >> XO_SHIFT) & XO10_MASK) in (Xo.BCLR, Xo.BCCTR) and w & INSTRUCTION_FLAG_BIT):
        return state & SAVED_FPRS if call_keeps_saved else 0
    if op in (Opcode.LFS, Opcode.LFSU, Opcode.PSQ_LOAD, Opcode.PSQ_LOAD_UPDATE):
        return put(d, True, True)
    if op in (Opcode.LFD, Opcode.LFDU):
        return put(d, False, k(d, 1))
    if op == Opcode.FLOAT_SINGLE:
        return put(d, True, True)
    if op == Opcode.X:
        xo = (w >> XO_SHIFT) & XO10_MASK
        if xo in (Xo.LFSX, Xo.LFSUX):
            return put(d, True, True)
        if xo in (Xo.LFDX, Xo.LFDUX):
            return put(d, False, k(d, 1))
        return state
    if op == Opcode.FLOAT_DOUBLE:
        xo5 = (w >> XO_SHIFT) & XO5_MASK
        xo = (w >> XO_SHIFT) & XO10_MASK
        if xo5 == Xo5.SELECT:
            return put(d, k(b, 0) and k(cc, 0), k(d, 1))
        if xo5 in (Xo5.DIV, Xo5.SUB, Xo5.ADD, Xo5.SQRT, Xo5.MULTIPLY, Xo5.RECIPROCAL_SQRT_ESTIMATE, Xo5.MULTIPLY_SUBTRACT, Xo5.MULTIPLY_ADD, Xo5.NEGATIVE_MULTIPLY_SUBTRACT, Xo5.NEGATIVE_MULTIPLY_ADD):
            return put(d, False, k(d, 1))
        if xo in (Xo.FCMPU, Xo.FCMPO, Xo.MCRFS, Xo.MTFSF, Xo.MTFSFI, Xo.MTFSB1, Xo.MTFSB0):
            return state
        if xo == Xo.FRSP:
            return put(d, True, True)
        if xo in (Xo.FMR, Xo.FNEG, Xo.FABS, Xo.FNABS):
            return put(d, k(b, 0), k(d, 1))
        return put(d, False, k(d, 1))
    if op == Opcode.PAIRED_SINGLE:
        xo5 = (w >> XO_SHIFT) & XO5_MASK
        xo = (w >> XO_SHIFT) & XO10_MASK
        if xo5 == Xo5.PS_SUM0:
            return put(d, True, k(cc, 1))
        if xo5 == Xo5.PS_SUM1:
            return put(d, k(cc, 0), True)
        if xo5 == Xo5.SELECT:
            return put(d, k(b, 0) and k(cc, 0), k(b, 1) and k(cc, 1))
        if xo5 in (Xo5.PS_MULS0, Xo5.PS_MULS1, Xo5.PS_MADDS0, Xo5.PS_MADDS1, Xo5.DIV, Xo5.SUB, Xo5.ADD, Xo5.RECIPROCAL_ESTIMATE, Xo5.MULTIPLY, Xo5.RECIPROCAL_SQRT_ESTIMATE, Xo5.MULTIPLY_SUBTRACT, Xo5.MULTIPLY_ADD, Xo5.NEGATIVE_MULTIPLY_SUBTRACT, Xo5.NEGATIVE_MULTIPLY_ADD):
            return put(d, True, True)
        if xo5 == Xo5.PSQ_LOAD_INDEXED:
            return put(d, True, True)
        if xo5 == Xo5.PSQ_STORE_INDEXED:
            return state
        if xo in (Xo.PS_CMPU0, Xo.PS_CMPO0, Xo.PS_CMPU1, Xo.PS_CMPO1, Xo.DCBZ):
            return state
        if xo in (Xo.FNEG, Xo.FMR, Xo.FNABS, Xo.FABS):
            return put(d, k(b, 0), k(b, 1))
        if xo in (Xo.PS_MERGE00, Xo.PS_MERGE01, Xo.PS_MERGE10, Xo.PS_MERGE11):
            src = {Xo.PS_MERGE00: ((a, 0), (b, 0)), Xo.PS_MERGE01: ((a, 0), (b, 1)), Xo.PS_MERGE10: ((a, 1), (b, 0)), Xo.PS_MERGE11: ((a, 1), (b, 1))}[xo]
            return put(d, k(*src[0]), k(*src[1]))
        return put(d, False, False)
    return state


def ra0(a):
    """(rA|0) operand."""
    return "0u" if a == 0 else R(a)


def cond_expr(bo, bi):
    """C condition for a bc-family branch; the CTR decrement is emitted separately."""
    parts = []
    if not (bo & BO_CTR_IGNORE_BIT):
        parts.append("c->ctr == 0" if bo & BO_CTR_CONDITION_BIT else "c->ctr != 0")
    if not (bo & BO_CR_IGNORE_BIT):
        parts.append("c->cr[%d]" % bi if bo & BO_CR_CONDITION_BIT else "!c->cr[%d]" % bi)
    return " && ".join(parts) if parts else None


def rc(w, dst_expr):
    return " cr0_rc(c, %s);" % dst_expr if w & INSTRUCTION_FLAG_BIT else ""


def translate(addr, w, ctx):
    """Return C source for the instruction word `w` at `addr`."""
    op = w >> OPCODE_SHIFT
    d = (w >> INSTRUCTION_D_SHIFT) & REGISTER_MASK
    a = (w >> INSTRUCTION_A_SHIFT) & REGISTER_MASK
    b = (w >> INSTRUCTION_B_SHIFT) & REGISTER_MASK
    cc = (w >> INSTRUCTION_C_SHIFT) & REGISTER_MASK
    simm = sext16(w & IMMEDIATE16_MASK)
    uimm = w & IMMEDIATE16_MASK

    if addr in ctx.imm_override:
        value = ctx.imm_override[addr]
        simm = sext16(value)
        uimm = value

    if op == Opcode.B:
        tgt = (sext(w & IMMEDIATE26_MASK, 26) + (0 if w & BRANCH_ABSOLUTE_BIT else addr)) & WORD_MASK
        if w & INSTRUCTION_FLAG_BIT:
            return "c->lr = 0x%08Xu; %s" % (addr + PPC_WORD_BYTES, ctx.call(addr, tgt))
        return ctx.branch(addr, tgt)

    if op == Opcode.BC:
        bo, bi = d, a
        tgt = (sext(w & BRANCH_DISPLACEMENT16_MASK, 16) + (0 if w & BRANCH_ABSOLUTE_BIT else addr)) & WORD_MASK
        pre = "" if bo & BO_CTR_IGNORE_BIT else "c->ctr--; "
        cond = cond_expr(bo, bi)
        if w & INSTRUCTION_FLAG_BIT:
            body = "c->lr = 0x%08Xu; %s" % (addr + PPC_WORD_BYTES, ctx.call(addr, tgt))
        else:
            body = ctx.branch(addr, tgt)
        return pre + ("if (%s) { %s }" % (cond, body) if cond else body)

    if op == Opcode.XL:
        xo = (w >> XO_SHIFT) & XO10_MASK
        if xo in (Xo.BCLR, Xo.BCCTR):
            bo, bi = d, a
            if xo == Xo.BCCTR and not (bo & BO_CTR_IGNORE_BIT):
                raise Unhandled("bcctr with ctr decrement")
            pre = "" if bo & BO_CTR_IGNORE_BIT else "c->ctr--; "
            cond = cond_expr(bo, bi)
            src = "c->lr" if xo == Xo.BCLR else "c->ctr"
            if w & INSTRUCTION_FLAG_BIT:
                body = "{ uint32_t t = %s; c->lr = 0x%08Xu; c->pc = t; ppc_dispatch(c); }" % (src, addr + PPC_WORD_BYTES)
            elif xo == Xo.BCLR:
                body = ctx.ret()
            else:
                body = ctx.indirect_jump(addr)
            return pre + ("if (%s) { %s }" % (cond, body) if cond else body)
        crop = {Xo.CRAND: "&", Xo.CROR: "|", Xo.CRXOR: "^"}
        if xo in crop:
            return "c->cr[%d] = c->cr[%d] %s c->cr[%d];" % (d, a, crop[xo], b)
        if xo == Xo.CRNAND:
            return "c->cr[%d] = !(c->cr[%d] & c->cr[%d]);" % (d, a, b)
        if xo == Xo.CRNOR:
            return "c->cr[%d] = !(c->cr[%d] | c->cr[%d]);" % (d, a, b)
        if xo == Xo.CREQV:
            return "c->cr[%d] = !(c->cr[%d] ^ c->cr[%d]);" % (d, a, b)
        if xo == Xo.CRANDC:
            return "c->cr[%d] = c->cr[%d] & !c->cr[%d];" % (d, a, b)
        if xo == Xo.CRORC:
            return "c->cr[%d] = c->cr[%d] | !c->cr[%d];" % (d, a, b)
        if xo == Xo.MCRF:
            fd, fs = d >> CR_FIELD_INDEX_SHIFT, a >> CR_FIELD_INDEX_SHIFT
            return "memmove(&c->cr[%d], &c->cr[%d], 4);" % (CR_FIELD_WIDTH * fd, CR_FIELD_WIDTH * fs)
        if xo == Xo.ISYNC:
            return "__atomic_thread_fence(__ATOMIC_ACQUIRE);"
        raise Unhandled("op19 xo=%d" % xo)

    if op == Opcode.ADDI:
        return "%s = %s + 0x%08Xu;" % (R(d), ra0(a), simm & WORD_MASK)
    if op == Opcode.ADDIS:
        return "%s = %s + 0x%08Xu;" % (R(d), ra0(a), (uimm << 16) & WORD_MASK)
    if op in (Opcode.ADDIC, Opcode.ADDIC_RECORD):
        s = "{ uint64_t t = (uint64_t)%s + 0x%08Xu; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }" % (
            R(a), simm & WORD_MASK, R(d))
        return s + (" cr0_rc(c, %s);" % R(d) if op == Opcode.ADDIC_RECORD else "")
    if op == Opcode.SUBFIC:
        return "{ uint64_t t = (uint64_t)(uint32_t)~%s + 0x%08Xu + 1; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }" % (
            R(a), simm & WORD_MASK, R(d))
    if op == Opcode.MULLI:
        return "%s = (uint32_t)((int32_t)%s * %d);" % (R(d), R(a), simm)
    if op == Opcode.CMPLI:
        return "cr_set_u(c, %d, %s, 0x%04Xu);" % (d >> CR_FIELD_INDEX_SHIFT, R(a), uimm)
    if op == Opcode.CMPI:
        return "cr_set_s(c, %d, (int32_t)%s, %d);" % (d >> CR_FIELD_INDEX_SHIFT, R(a), simm)
    if op == Opcode.ORI:
        return ";" if (a == d == 0 and uimm == 0) else "%s = %s | 0x%04Xu;" % (R(a), R(d), uimm)
    if op == Opcode.ORIS:
        return "%s = %s | 0x%08Xu;" % (R(a), R(d), uimm << 16)
    if op == Opcode.XORI:
        return "%s = %s ^ 0x%04Xu;" % (R(a), R(d), uimm)
    if op == Opcode.XORIS:
        return "%s = %s ^ 0x%08Xu;" % (R(a), R(d), uimm << 16)
    if op == Opcode.ANDI_RECORD:
        return "%s = %s & 0x%04Xu; cr0_rc(c, %s);" % (R(a), R(d), uimm, R(a))
    if op == Opcode.ANDIS_RECORD:
        return "%s = %s & 0x%08Xu; cr0_rc(c, %s);" % (R(a), R(d), uimm << 16, R(a))

    if op in (Opcode.RLWIMI, Opcode.RLWINM, Opcode.RLWNM):
        sh, mb, me = b, cc, (w >> XO_SHIFT) & XO5_MASK
        m = mask(mb, me)
        if op == Opcode.RLWINM:
            rot = "rotl32(%s, %d)" % (R(d), sh) if sh else R(d)
            s = "%s = %s & 0x%08Xu;" % (R(a), rot, m)
        elif op == Opcode.RLWIMI:
            s = "%s = (rotl32(%s, %d) & 0x%08Xu) | (%s & 0x%08Xu);" % (R(a), R(d), sh, m, R(a), (~m) & WORD_MASK)
        else:
            s = "%s = rotl32(%s, %s & 31) & 0x%08Xu;" % (R(a), R(d), R(b), m)
        return s + rc(w, R(a))

    ld = {Opcode.LWZ: ("ld32", ""), Opcode.LBZ: ("ld8", ""), Opcode.LHZ: ("ld16", ""), Opcode.LHA: ("ld16", "(uint32_t)(int32_t)(int16_t)")}
    if op in ld or op in (Opcode.LWZU, Opcode.LBZU, Opcode.LHZU, Opcode.LHAU):
        upd = op in (Opcode.LWZU, Opcode.LBZU, Opcode.LHZU, Opcode.LHAU)
        fn, cast = ld[op - 1 if upd else op]
        if upd:
            return "{ uint32_t ea = %s + 0x%08Xu; %s = %s%s(ea); %s = ea; }" % (
                R(a), simm & WORD_MASK, R(d), cast, fn, R(a))
        return "%s = %s%s(%s + 0x%08Xu);" % (R(d), cast, fn, ra0(a), simm & WORD_MASK)
    st = {Opcode.STW: "st32", Opcode.STB: "st8", Opcode.STH: "st16"}
    if op in st or op in (Opcode.STWU, Opcode.STBU, Opcode.STHU):
        upd = op in (Opcode.STWU, Opcode.STBU, Opcode.STHU)
        fn = st[op - 1 if upd else op]
        if upd:
            return "{ uint32_t ea = %s + 0x%08Xu; %s(ea, %s); %s = ea; }" % (R(a), simm & WORD_MASK, fn, R(d), R(a))
        return "%s(%s + 0x%08Xu, %s);" % (fn, ra0(a), simm & WORD_MASK, R(d))
    if op == Opcode.LMW:
        return "{ uint32_t ea = %s + 0x%08Xu; %s }" % (
            ra0(a), simm & WORD_MASK, " ".join("%s = ld32(ea + %d);" % (R(r), 4 * (r - d)) for r in range(d, GPR_COUNT)))
    if op == Opcode.STMW:
        return "{ uint32_t ea = %s + 0x%08Xu; %s }" % (
            ra0(a), simm & WORD_MASK, " ".join("st32(ea + %d, %s);" % (4 * (r - d), R(r)) for r in range(d, GPR_COUNT)))

    if op in (Opcode.LFS, Opcode.LFSU, Opcode.LFD, Opcode.LFDU):
        upd = op in (Opcode.LFSU, Opcode.LFDU)
        single = op in (Opcode.LFS, Opcode.LFSU)
        base = R(a) if upd else ra0(a)
        load = ("{ double v = ldf32(ea); %s = v; %s = v; }" % (F0(d), F1(d))) if single else ("%s = ldf64(ea);" % F0(d))
        return "{ uint32_t ea = %s + 0x%08Xu; %s%s }" % (base, simm & WORD_MASK, load, " %s = ea;" % R(a) if upd else "")
    if op in (Opcode.STFS, Opcode.STFSU, Opcode.STFD, Opcode.STFDU):
        upd = op in (Opcode.STFSU, Opcode.STFDU)
        fn = "stf32" if op in (Opcode.STFS, Opcode.STFSU) else "stf64"
        base = R(a) if upd else ra0(a)
        return "{ uint32_t ea = %s + 0x%08Xu; %s(ea, %s);%s }" % (
            base, simm & WORD_MASK, fn, F0(d), " %s = ea;" % R(a) if upd else "")
    if op in (Opcode.PSQ_LOAD, Opcode.PSQ_LOAD_UPDATE, Opcode.PSQ_STORE, Opcode.PSQ_STORE_UPDATE):
        off = sext(w & IMMEDIATE12_MASK, 12) & WORD_MASK
        pw, pi = (w >> PSQ_W_FIELD_SHIFT) & 1, (w >> PSQ_D_SHIFT) & 7
        upd = op in (Opcode.PSQ_LOAD_UPDATE, Opcode.PSQ_STORE_UPDATE)
        base = R(a) if upd else ra0(a)
        fn = "psq_load" if op in (Opcode.PSQ_LOAD, Opcode.PSQ_LOAD_UPDATE) else "psq_store"
        return "{ uint32_t ea = %s + 0x%08Xu; %s(c, %d, ea, %d, %d);%s }" % (
            base, off, fn, d, pw, pi, " %s = ea;" % R(a) if upd else "")

    if op == Opcode.X:
        return translate31(addr, w, ctx, d, a, b)
    if op == Opcode.FLOAT_SINGLE:
        return translate59(w, d, a, b, cc)
    if op == Opcode.FLOAT_DOUBLE:
        return translate63(w, d, a, b, cc)
    if op == Opcode.PAIRED_SINGLE:
        return translate4(w, d, a, b, cc)
    if op == Opcode.TWI:
        to = d
        return trap_cond(to, R(a), "0x%08Xu" % (simm & WORD_MASK), addr)
    if op == Opcode.SC:
        return "ppc_unimplemented(c, 0x%08Xu, 0x%08Xu); /* sc */" % (addr, w)
    raise Unhandled("op=%d" % op)


def trap_cond(to, x, y, addr):
    conds = []
    if to & TRAP_SIGNED_LESS_BIT: conds.append("(int32_t)%s < (int32_t)%s" % (x, y))
    if to & TRAP_SIGNED_GREATER_BIT: conds.append("(int32_t)%s > (int32_t)%s" % (x, y))
    if to & TRAP_EQUAL_BIT: conds.append("%s == %s" % (x, y))
    if to & TRAP_UNSIGNED_LESS_BIT: conds.append("%s < %s" % (x, y))
    if to & TRAP_UNSIGNED_GREATER_BIT: conds.append("%s > %s" % (x, y))
    if to == TRAP_ALWAYS_MASK:
        return "ppc_trap(c, 0x%08Xu);" % addr
    if not conds:
        return ";"
    return "if (%s) ppc_trap(c, 0x%08Xu);" % (" || ".join(conds), addr)


def translate31(addr, w, ctx, d, a, b):
    xo = (w >> XO_SHIFT) & XO10_MASK
    xo9 = (w >> XO_SHIFT) & XO9_MASK
    oe = (w >> INSTRUCTION_OE_SHIFT) & 1
    rD, rA, rB = R(d), R(a), R(b)

    def ov_add(x, y, res):
        return " { uint8_t o = (uint8_t)((~(%s ^ %s) & (%s ^ %s)) >> 31); c->xer_ov = o; c->xer_so |= o; }" % (x, y, x, res)

    if xo9 == Xo.ADD:
        s = "%s = %s + %s;" % (rD, rA, rB)
        if oe:
            s = "{ uint32_t x = %s, y = %s, r = x + y; %s = r;%s }" % (rA, rB, rD, ov_add("x", "y", "r"))
        return s + rc(w, rD)
    if xo9 == Xo.SUBF:
        s = "%s = %s - %s;" % (rD, rB, rA)
        if oe:
            s = "{ uint32_t x = ~%s, y = %s, r = y - %s; %s = r;%s }" % (rA, rB, rA, rD, ov_add("x", "y", "r"))
        return s + rc(w, rD)
    if xo9 == Xo.ADDC:
        return "{ uint64_t t = (uint64_t)%s + %s; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rB, rD, rc(w, rD))
    if xo9 == Xo.ADDE:
        return "{ uint64_t t = (uint64_t)%s + %s + c->xer_ca; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rB, rD, rc(w, rD))
    if xo9 == Xo.SUBFC:
        return "{ uint64_t t = (uint64_t)(uint32_t)~%s + %s + 1; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rB, rD, rc(w, rD))
    if xo9 == Xo.SUBFE:
        return "{ uint64_t t = (uint64_t)(uint32_t)~%s + %s + c->xer_ca; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rB, rD, rc(w, rD))
    if xo9 == Xo.ADDME:
        return "{ uint64_t t = (uint64_t)%s + c->xer_ca + 0xFFFFFFFFu; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rD, rc(w, rD))
    if xo9 == Xo.ADDZE:
        return "{ uint64_t t = (uint64_t)%s + c->xer_ca; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rD, rc(w, rD))
    if xo9 == Xo.SUBFME:
        return "{ uint64_t t = (uint64_t)(uint32_t)~%s + c->xer_ca + 0xFFFFFFFFu; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rD, rc(w, rD))
    if xo9 == Xo.SUBFZE:
        return "{ uint64_t t = (uint64_t)(uint32_t)~%s + c->xer_ca; %s = (uint32_t)t; c->xer_ca = (uint8_t)(t >> 32); }%s" % (rA, rD, rc(w, rD))
    if xo9 == Xo.NEG:
        s = "%s = (uint32_t)-(int32_t)%s;" % (rD, rA) if not oe else \
            "{ uint8_t o = %s == 0x80000000u; %s = 0u - %s; c->xer_ov = o; c->xer_so |= o; }" % (rA, rD, rA)
        return s + rc(w, rD)
    if xo9 == Xo.MULLW:
        s = "%s = (uint32_t)((int32_t)%s * (int32_t)%s);" % (rD, rA, rB)
        if oe:
            s = "{ int64_t t = (int64_t)(int32_t)%s * (int32_t)%s; %s = (uint32_t)t; uint8_t o = t != (int32_t)t; c->xer_ov = o; c->xer_so |= o; }" % (rA, rB, rD)
        return s + rc(w, rD)
    if xo9 == Xo.MULHW:
        return "%s = (uint32_t)(((int64_t)(int32_t)%s * (int32_t)%s) >> 32);%s" % (rD, rA, rB, rc(w, rD))
    if xo9 == Xo.MULHWU:
        return "%s = (uint32_t)(((uint64_t)%s * %s) >> 32);%s" % (rD, rA, rB, rc(w, rD))
    if xo9 == Xo.DIVW:
        s = "%s = ppc_divw(%s, %s);" % (rD, rA, rB)
        if oe:
            s = "{ uint8_t o = %s == 0 || (%s == 0x80000000u && %s == 0xFFFFFFFFu); %s c->xer_ov = o; c->xer_so |= o; }" % (rB, rA, rB, s)
        return s + rc(w, rD)
    if xo9 == Xo.DIVWU:
        s = "%s = ppc_divwu(%s, %s);" % (rD, rA, rB)
        if oe:
            s = "{ uint8_t o = %s == 0; %s c->xer_ov = o; c->xer_so |= o; }" % (rB, s)
        return s + rc(w, rD)

    rS = rD
    logic = {Xo.AND: "%s & %s", Xo.OR: "%s | %s", Xo.XOR: "%s ^ %s", Xo.ANDC: "%s & ~%s", Xo.ORC: "%s | ~%s",
             Xo.NAND: "~(%s & %s)", Xo.NOR: "~(%s | %s)", Xo.EQV: "~(%s ^ %s)"}
    if xo in logic:
        if xo == Xo.OR and d == b:
            return "%s = %s;%s" % (rA, rS, rc(w, rA))
        return "%s = %s;%s" % (rA, logic[xo] % (rS, rB), rc(w, rA))
    if xo == Xo.SLW:
        return "%s = (%s & 0x20) ? 0 : %s << (%s & 31);%s" % (rA, rB, rS, rB, rc(w, rA))
    if xo == Xo.SRW:
        return "%s = (%s & 0x20) ? 0 : %s >> (%s & 31);%s" % (rA, rB, rS, rB, rc(w, rA))
    if xo == Xo.SRAW:
        return ("{ uint32_t n = %s & 0x3F; int32_t s = (int32_t)%s; if (n > 31) { %s = (uint32_t)(s >> 31); c->xer_ca = s < 0; }"
                " else { %s = (uint32_t)(s >> n); c->xer_ca = s < 0 && n && ((uint32_t)s << (32 - n)) != 0; } }%s") % (
            rB, rS, rA, rA, rc(w, rA))
    if xo == Xo.SRAWI:
        sh = b
        if sh == 0:
            return "%s = %s; c->xer_ca = 0;%s" % (rA, rS, rc(w, rA))
        return "{ int32_t s = (int32_t)%s; c->xer_ca = s < 0 && (s & 0x%08X); %s = (uint32_t)(s >> %d); }%s" % (
            rS, (1 << sh) - 1, rA, sh, rc(w, rA))
    if xo == Xo.CNTLZW:
        return "%s = %s ? (uint32_t)__builtin_clz(%s) : 32;%s" % (rA, rS, rS, rc(w, rA))
    if xo == Xo.EXTSB:
        return "%s = (uint32_t)(int32_t)(int8_t)%s;%s" % (rA, rS, rc(w, rA))
    if xo == Xo.EXTSH:
        return "%s = (uint32_t)(int32_t)(int16_t)%s;%s" % (rA, rS, rc(w, rA))

    if xo == Xo.CMP:
        return "cr_set_s(c, %d, (int32_t)%s, (int32_t)%s);" % (d >> CR_FIELD_INDEX_SHIFT, rA, rB)
    if xo == Xo.CMPL:
        return "cr_set_u(c, %d, %s, %s);" % (d >> CR_FIELD_INDEX_SHIFT, rA, rB)

    ea = "%s + %s" % (ra0(a), rB)
    ldx = {Xo.LWZX: ("ld32", ""), Xo.LBZX: ("ld8", ""), Xo.LHZX: ("ld16", ""), Xo.LHAX: ("ld16", "(uint32_t)(int32_t)(int16_t)")}
    ldux = {Xo.LWZUX: Xo.LWZX, Xo.LBZUX: Xo.LBZX, Xo.LHZUX: Xo.LHZX, Xo.LHAUX: Xo.LHAX}
    if xo in ldx:
        fn, cast = ldx[xo]
        return "%s = %s%s(%s);" % (rD, cast, fn, ea)
    if xo in ldux:
        fn, cast = ldx[ldux[xo]]
        return "{ uint32_t ea = %s + %s; %s = %s%s(ea); %s = ea; }" % (rA, rB, rD, cast, fn, rA)
    stx = {Xo.STWX: "st32", Xo.STBX: "st8", Xo.STHX: "st16"}
    stux = {Xo.STWUX: Xo.STWX, Xo.STBUX: Xo.STBX, Xo.STHUX: Xo.STHX}
    if xo in stx:
        return "%s(%s, %s);" % (stx[xo], ea, rS)
    if xo in stux:
        return "{ uint32_t ea = %s + %s; %s(ea, %s); %s = ea; }" % (rA, rB, stx[stux[xo]], rS, rA)
    if xo == Xo.LWBRX:
        return "%s = __builtin_bswap32(ld32(%s));" % (rD, ea)
    if xo == Xo.LHBRX:
        return "%s = __builtin_bswap16(ld16(%s));" % (rD, ea)
    if xo == Xo.STWBRX:
        return "st32(%s, __builtin_bswap32(%s));" % (ea, rS)
    if xo == Xo.STHBRX:
        return "st16(%s, __builtin_bswap16((uint16_t)%s));" % (ea, rS)
    if xo == Xo.LWARX:
        return "%s = ppc_lwarx(c, %s);" % (rD, ea)
    if xo == Xo.STWCX_RECORD:
        return "ppc_stwcx(c, %s, %s);" % (ea, rS)
    if xo == Xo.LSWI:
        n = b or 32
        stmts, r = [], d - 1
        for i in range(n):
            if i % 4 == 0:
                r = (r + 1) & REGISTER_MASK
                stmts.append("%s = 0;" % R(r))
            stmts.append("%s |= (uint32_t)ld8(ea + %d) << %d;" % (R(r), i, 24 - 8 * (i % 4)))
        return "{ uint32_t ea = %s; %s }" % (ra0(a), " ".join(stmts))
    if xo == Xo.STSWI:
        n = b or 32
        stmts, r = [], d - 1
        for i in range(n):
            if i % 4 == 0:
                r = (r + 1) & REGISTER_MASK
            stmts.append("st8(ea + %d, (uint8_t)(%s >> %d));" % (i, R(r), 24 - 8 * (i % 4)))
        return "{ uint32_t ea = %s; %s }" % (ra0(a), " ".join(stmts))

    fpx = {Xo.LFSX: ("s", 0), Xo.LFSUX: ("s", 1), Xo.LFDX: ("d", 0), Xo.LFDUX: ("d", 1)}
    if xo in fpx:
        kind, upd = fpx[xo]
        base = "%s + %s" % (rA if upd else ra0(a), rB)
        load = ("{ double v = ldf32(ea); %s = v; %s = v; }" % (F0(d), F1(d))) if kind == "s" else "%s = ldf64(ea);" % F0(d)
        return "{ uint32_t ea = %s; %s%s }" % (base, load, " %s = ea;" % rA if upd else "")
    fsx = {Xo.STFSX: ("stf32", 0), Xo.STFSUX: ("stf32", 1), Xo.STFDX: ("stf64", 0), Xo.STFDUX: ("stf64", 1)}
    if xo in fsx:
        fn, upd = fsx[xo]
        base = "%s + %s" % (rA if upd else ra0(a), rB)
        return "{ uint32_t ea = %s; %s(ea, %s);%s }" % (base, fn, F0(d), " %s = ea;" % rA if upd else "")
    if xo == Xo.STFIWX:
        return "st32(%s, (uint32_t)f64_as_u64(%s));" % (ea, F0(d))

    if xo == Xo.DCBZ:
        return "ppc_dcbz(%s);" % ea
    if xo in (Xo.SYNC, Xo.EIEIO):
        return "__atomic_thread_fence(__ATOMIC_SEQ_CST);"
    if xo in (Xo.DCBF, Xo.DCBST, Xo.DCBT, Xo.DCBTST, Xo.DCBI, Xo.ICBI):
        return ";"

    spr = ((w >> SPR_LOW_FIELD_SHIFT) & SPR_FIELD_MASK) | (((w >> SPR_HIGH_FIELD_SHIFT) & SPR_FIELD_MASK) << SPR_HIGH_VALUE_SHIFT)
    if xo == Xo.MFSPR:
        if spr == SpecialRegister.LR: return "%s = c->lr;" % rD
        if spr == SpecialRegister.CTR: return "%s = c->ctr;" % rD
        if spr == SpecialRegister.XER: return "%s = ppc_mfxer(c);" % rD
        if GQR_SPR_BASE <= spr < GQR_SPR_BASE + GQR_COUNT: return "%s = c->gqr[%d];" % (rD, spr - GQR_SPR_BASE)
        if GQR_SPR_ALIAS_BASE <= spr < GQR_SPR_ALIAS_BASE + GQR_COUNT: return "%s = c->gqr[%d];" % (rD, spr - GQR_SPR_ALIAS_BASE)
        if spr in (SpecialRegister.TBL, SpecialRegister.TBU): return "%s = (uint32_t)(ppc_timebase() >> %d);" % (rD, 0 if spr == SpecialRegister.TBL else PPC_WORD_BITS)
        return "%s = 0; /* mfspr %d */" % (rD, spr)
    if xo == Xo.MTSPR:
        if spr == SpecialRegister.LR: return "c->lr = %s;" % rS
        if spr == SpecialRegister.CTR: return "c->ctr = %s;" % rS
        if spr == SpecialRegister.XER: return "ppc_mtxer(c, %s);" % rS
        if GQR_SPR_BASE <= spr < GQR_SPR_BASE + GQR_COUNT: return "c->gqr[%d] = %s;" % (spr - GQR_SPR_BASE, rS)
        if GQR_SPR_ALIAS_BASE <= spr < GQR_SPR_ALIAS_BASE + GQR_COUNT: return "c->gqr[%d] = %s;" % (spr - GQR_SPR_ALIAS_BASE, rS)
        return "; /* mtspr %d */" % spr
    if xo == Xo.MFTB:
        return "%s = (uint32_t)(ppc_timebase() >> %d);" % (rD, 0 if spr == SpecialRegister.TBL else PPC_WORD_BITS)
    if xo == Xo.MFCR:
        return "%s = ppc_mfcr(c);" % rD
    if xo == Xo.MTCRF:
        return "ppc_mtcrf(c, 0x%02X, %s);" % ((w >> 12) & 0xFF, rS)
    if xo == Xo.MCRXR:
        f = d >> CR_FIELD_INDEX_SHIFT
        return "c->cr[%d] = c->xer_so; c->cr[%d] = c->xer_ov; c->cr[%d] = c->xer_ca; c->cr[%d] = 0; c->xer_so = c->xer_ov = c->xer_ca = 0;" % (
            CR_FIELD_WIDTH * f, CR_FIELD_WIDTH * f + 1, CR_FIELD_WIDTH * f + 2, CR_FIELD_WIDTH * f + 3)
    if xo == Xo.TW:
        return trap_cond(d, rA, rB, addr)
    raise Unhandled("op31 xo=%d" % xo)


def fp_rc(w):
    return " c->cr[4] = c->cr[5] = c->cr[6] = c->cr[7] = 0;" if w & INSTRUCTION_FLAG_BIT else ""


def translate59(w, d, a, b, cc):
    xo = (w >> XO_SHIFT) & XO5_MASK
    fa, fb, fc = F0(a), F0(b), F0(cc)
    ex = {
        Xo5.DIV: "%s / %s" % (fa, fb),
        Xo5.SUB: "%s - %s" % (fa, fb),
        Xo5.ADD: "%s + %s" % (fa, fb),
        Xo5.RECIPROCAL_ESTIMATE: "ppc_fres(%s)" % fb,
    }
    if xo in (Xo5.MULTIPLY, Xo5.MULTIPLY_SUBTRACT, Xo5.MULTIPLY_ADD, Xo5.NEGATIVE_MULTIPLY_SUBTRACT, Xo5.NEGATIVE_MULTIPLY_ADD):
        mc = M(cc, 0)
        ex.update({
            Xo5.MULTIPLY: "%s * %s" % (fa, mc),
            Xo5.MULTIPLY_SUBTRACT: "%s * %s - %s" % (fa, mc, fb),
            Xo5.MULTIPLY_ADD: "%s * %s + %s" % (fa, mc, fb),
            Xo5.NEGATIVE_MULTIPLY_SUBTRACT: "-(%s * %s - %s)" % (fa, mc, fb),
            Xo5.NEGATIVE_MULTIPLY_ADD: "-(%s * %s + %s)" % (fa, mc, fb),
        })
    if xo not in ex:
        raise Unhandled("op59 xo=%d" % xo)
    return "{ double v = to_single(%s); %s = v; %s = v; }%s" % (ex[xo], F0(d), F1(d), fp_rc(w))


def translate63(w, d, a, b, cc):
    xo5 = (w >> XO_SHIFT) & XO5_MASK
    fa, fb, fc = F0(a), F0(b), F0(cc)
    if xo5 in (Xo5.DIV, Xo5.SUB, Xo5.ADD, Xo5.SQRT, Xo5.SELECT, Xo5.MULTIPLY, Xo5.RECIPROCAL_SQRT_ESTIMATE, Xo5.MULTIPLY_SUBTRACT, Xo5.MULTIPLY_ADD, Xo5.NEGATIVE_MULTIPLY_SUBTRACT, Xo5.NEGATIVE_MULTIPLY_ADD):
        ex = {
            Xo5.DIV: "%s / %s" % (fa, fb),
            Xo5.SUB: "%s - %s" % (fa, fb),
            Xo5.ADD: "%s + %s" % (fa, fb),
            Xo5.SQRT: "sqrt(%s)" % fb,
            Xo5.SELECT: "ppc_fsel(%s, %s, %s)" % (fa, fb, fc),
            Xo5.MULTIPLY: "%s * %s" % (fa, fc),
            Xo5.RECIPROCAL_SQRT_ESTIMATE: "ppc_frsqrte(%s)" % fb,
            Xo5.MULTIPLY_SUBTRACT: "fma(%s, %s, -%s)" % (fa, fc, fb),
            Xo5.MULTIPLY_ADD: "fma(%s, %s, %s)" % (fa, fc, fb),
            Xo5.NEGATIVE_MULTIPLY_SUBTRACT: "-fma(%s, %s, -%s)" % (fa, fc, fb),
            Xo5.NEGATIVE_MULTIPLY_ADD: "-fma(%s, %s, %s)" % (fa, fc, fb),
        }[xo5]
        return "%s = %s;%s" % (F0(d), ex, fp_rc(w))
    xo = (w >> XO_SHIFT) & XO10_MASK
    if xo in (Xo.FCMPU, Xo.FCMPO):
        return "cr_set_f(c, %d, %s, %s);" % (d >> CR_FIELD_INDEX_SHIFT, fa, fb)
    if xo == Xo.FRSP:
        return "{ double v = to_single(%s); %s = v; %s = v; }%s" % (fb, F0(d), F1(d), fp_rc(w))
    if xo == Xo.FCTIWZ:
        return "%s = u64_as_f64(ppc_fctiwz(%s));%s" % (F0(d), fb, fp_rc(w))
    if xo == Xo.FCTIW:
        return "%s = u64_as_f64(ppc_fctiw(c, %s));%s" % (F0(d), fb, fp_rc(w))
    if xo == Xo.FMR:
        return "%s = %s;%s" % (F0(d), fb, fp_rc(w))
    if xo == Xo.FNEG:
        return "%s = -%s;%s" % (F0(d), fb, fp_rc(w))
    if xo == Xo.FABS:
        return "%s = fabs(%s);%s" % (F0(d), fb, fp_rc(w))
    if xo == Xo.FNABS:
        return "%s = -fabs(%s);%s" % (F0(d), fb, fp_rc(w))
    if xo == Xo.MFFS:
        _fpcc_reader("mffs", w)
        return "%s = u64_as_f64(0xFFF8000000000000ull | c->fpscr);" % F0(d)
    if xo == Xo.MTFSF:
        fm = (w >> FPSCR_FM_SHIFT) & FPSCR_FM_MASK
        m = 0
        for i in range(CR_FIELD_WIDTH * 2):
            if fm & (0x80 >> i):
                m |= 0xF0000000 >> (4 * i)
        return "c->fpscr = (c->fpscr & 0x%08Xu) | ((uint32_t)f64_as_u64(%s) & 0x%08Xu);" % ((~m) & WORD_MASK, fb, m)
    if xo == Xo.MTFSFI:
        crf = d >> CR_FIELD_INDEX_SHIFT
        imm = (w >> FPSCR_IMMEDIATE_SHIFT) & FPSCR_IMMEDIATE_MASK
        sh = 28 - 4 * crf
        return "c->fpscr = (c->fpscr & ~0x%08Xu) | 0x%08Xu;" % (0xF << sh, imm << sh)
    if xo == Xo.MTFSB1:
        return "c->fpscr |= 0x%08Xu;" % (0x80000000 >> d)
    if xo == Xo.MTFSB0:
        return "c->fpscr &= ~0x%08Xu;" % (0x80000000 >> d)
    if xo == Xo.MCRFS:
        _fpcc_reader("mcrfs", w)
        fd, fs = d >> CR_FIELD_INDEX_SHIFT, a >> CR_FIELD_INDEX_SHIFT
        sh = 28 - CR_FIELD_WIDTH * fs
        return "{ uint32_t v = (c->fpscr >> %d) & 0xF; c->cr[%d] = v >> 3; c->cr[%d] = (v >> 2) & 1; c->cr[%d] = (v >> 1) & 1; c->cr[%d] = v & 1; }" % (
            sh, CR_FIELD_WIDTH * fd, CR_FIELD_WIDTH * fd + 1, CR_FIELD_WIDTH * fd + 2, CR_FIELD_WIDTH * fd + 3)
    raise Unhandled("op63 xo=%d" % xo)

_fpcc_warned = set()


def _fpcc_reader(name, w):
    """fcmpu/fcmpo do not keep FPSCR's FPCC field (ppc.h cr_set_f): a game that reads it needs that back"""
    if w not in _fpcc_warned:
        _fpcc_warned.add(w)
        sys.stderr.write("warning: %s (%08X) reads FPSCR, whose FPCC field the FP compares do not update (ppc.h cr_set_f)\n" % (name, w))


def translate4(w, d, a, b, cc):
    xo5 = (w >> XO_SHIFT) & XO5_MASK
    A0, A1, B0, B1, C0, C1 = F0(a), F1(a), F0(b), F1(b), F0(cc), F1(cc)

    def pair(e0, e1):
        return "{ double v0 = to_single(%s), v1 = to_single(%s); %s = v0; %s = v1; }%s" % (e0, e1, F0(d), F1(d), fp_rc(w))

    if xo5 in (Xo5.PS_SUM0, Xo5.PS_SUM1, Xo5.PS_MULS0, Xo5.PS_MULS1, Xo5.PS_MADDS0, Xo5.PS_MADDS1, Xo5.DIV, Xo5.SUB, Xo5.ADD, Xo5.SELECT, Xo5.RECIPROCAL_ESTIMATE, Xo5.MULTIPLY, Xo5.RECIPROCAL_SQRT_ESTIMATE, Xo5.MULTIPLY_SUBTRACT, Xo5.MULTIPLY_ADD, Xo5.NEGATIVE_MULTIPLY_SUBTRACT, Xo5.NEGATIVE_MULTIPLY_ADD):
        if xo5 == Xo5.PS_SUM0: return "{ double v0 = to_single(%s), v1 = %s; %s = v0; %s = v1; }" % (
            "%s + %s" % (A0, B1), C1, F0(d), F1(d))
        if xo5 == Xo5.PS_SUM1: return "{ double v0 = %s, v1 = to_single(%s); %s = v0; %s = v1; }" % (
            C0, "%s + %s" % (A0, B1), F0(d), F1(d))
        if xo5 == Xo5.PS_MULS0: return pair("%s * %s" % (A0, M(cc, 0)), "%s * %s" % (A1, M(cc, 0)))
        if xo5 == Xo5.PS_MULS1: return pair("%s * %s" % (A0, M(cc, 1)), "%s * %s" % (A1, M(cc, 1)))
        if xo5 == Xo5.PS_MADDS0: return pair("%s * %s + %s" % (A0, M(cc, 0), B0),
                                  "%s * %s + %s" % (A1, M(cc, 0), B1))
        if xo5 == Xo5.PS_MADDS1: return pair("%s * %s + %s" % (A0, M(cc, 1), B0),
                                  "%s * %s + %s" % (A1, M(cc, 1), B1))
        if xo5 == Xo5.DIV: return pair("%s / %s" % (A0, B0), "%s / %s" % (A1, B1))
        if xo5 == Xo5.SUB: return pair("%s - %s" % (A0, B0), "%s - %s" % (A1, B1))
        if xo5 == Xo5.ADD: return pair("%s + %s" % (A0, B0), "%s + %s" % (A1, B1))
        if xo5 == Xo5.SELECT:
            return "{ double v0 = ppc_fsel(%s, %s, %s), v1 = ppc_fsel(%s, %s, %s); %s = v0; %s = v1; }" % (
                A0, B0, C0, A1, B1, C1, F0(d), F1(d))
        if xo5 == Xo5.RECIPROCAL_ESTIMATE: return pair("ppc_fres(%s)" % B0, "ppc_fres(%s)" % B1)
        if xo5 == Xo5.MULTIPLY: return pair("%s * %s" % (A0, M(cc, 0)), "%s * %s" % (A1, M(cc, 1)))
        if xo5 == Xo5.RECIPROCAL_SQRT_ESTIMATE: return pair("ppc_frsqrte(%s)" % B0, "ppc_frsqrte(%s)" % B1)
        if xo5 == Xo5.MULTIPLY_SUBTRACT: return pair("%s * %s - %s" % (A0, M(cc, 0), B0),
                                  "%s * %s - %s" % (A1, M(cc, 1), B1))
        if xo5 == Xo5.MULTIPLY_ADD: return pair("%s * %s + %s" % (A0, M(cc, 0), B0),
                                  "%s * %s + %s" % (A1, M(cc, 1), B1))
        if xo5 == Xo5.NEGATIVE_MULTIPLY_SUBTRACT: return pair("-(%s * %s - %s)" % (A0, M(cc, 0), B0),
                                  "-(%s * %s - %s)" % (A1, M(cc, 1), B1))
        if xo5 == Xo5.NEGATIVE_MULTIPLY_ADD: return pair("-(%s * %s + %s)" % (A0, M(cc, 0), B0),
                                  "-(%s * %s + %s)" % (A1, M(cc, 1), B1))
    if xo5 in (Xo5.PSQ_LOAD_INDEXED, Xo5.PSQ_STORE_INDEXED):
        xo6 = (w >> 1) & 0x3F
        upd = xo6 in (Xo6.PSQ_LOAD_UPDATE_INDEXED, Xo6.PSQ_STORE_UPDATE_INDEXED)
        pw, pi = (w >> PSQ_W_SHIFT) & 1, (w >> PSQ_I_SHIFT) & 7
        base = "%s + %s" % (R(a) if upd else ra0(a), R(b))
        fn = "psq_load" if xo5 == Xo5.PSQ_LOAD_INDEXED else "psq_store"
        return "{ uint32_t ea = %s; %s(c, %d, ea, %d, %d);%s }" % (base, fn, d, pw, pi, " %s = ea;" % R(a) if upd else "")
    xo = (w >> XO_SHIFT) & XO10_MASK
    if xo in (Xo.PS_CMPU0, Xo.PS_CMPO0):
        return "cr_set_f(c, %d, %s, %s);" % (d >> CR_FIELD_INDEX_SHIFT, A0, B0)
    if xo in (Xo.PS_CMPU1, Xo.PS_CMPO1):
        return "cr_set_f(c, %d, %s, %s);" % (d >> CR_FIELD_INDEX_SHIFT, A1, B1)
    un = {Xo.FNEG: "-%s", Xo.FMR: "%s", Xo.FNABS: "-fabs(%s)", Xo.FABS: "fabs(%s)"}
    if xo in un:
        e = un[xo]
        return "{ double v0 = %s, v1 = %s; %s = v0; %s = v1; }%s" % (e % B0, e % B1, F0(d), F1(d), fp_rc(w))
    merge = {Xo.PS_MERGE00: (A0, B0), Xo.PS_MERGE01: (A0, B1), Xo.PS_MERGE10: (A1, B0), Xo.PS_MERGE11: (A1, B1)}
    if xo in merge:
        e0, e1 = merge[xo]
        return "{ double v0 = %s, v1 = %s; %s = v0; %s = v1; }%s" % (e0, e1, F0(d), F1(d), fp_rc(w))
    if xo == Xo.DCBZ:
        return "ppc_dcbz(%s + %s);" % (ra0(a), R(b))
    raise Unhandled("op4 xo=%d" % xo)
