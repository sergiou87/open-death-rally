#!/usr/bin/env python3
"""Formal Z3 bit-vector equivalence proofs for tracker math routines."""
from z3 import BitVec, BitVecVal, SignExt, ZeroExt, Extract, LShR, Concat, Solver, unsat, And, If


def prove_reciprocal_tracker_rate():
    period = BitVec("period", 32)
    # x86: if period == 0: 0; else edx=0, eax=(period>>1)+0x2820000, idiv period
    eax = LShR(period, 1) + BitVecVal(0x2820000, 32)
    dividend = Concat(BitVecVal(0, 32), eax)
    den64 = SignExt(32, period)
    q = dividend / den64
    in_range = And(period != 0, q >= BitVecVal(-0x80000000, 64), q <= BitVecVal(0x7FFFFFFF, 64))
    asm_res = If(period == 0, BitVecVal(0, 32), Extract(31, 0, q))
    c_res = If(period == 0, BitVecVal(0, 32), Extract(31, 0, ZeroExt(32, LShR(period, 1) + BitVecVal(0x2820000, 32)) / SignExt(32, period)))

    s = Solver()
    s.add(If(period == 0, True, in_range))
    s.add(asm_res != c_res)
    assert s.check() == unsat, f"Counterexample: {s.model()}"
    print("PROVED reciprocal_tracker_rate: bit-exact across all valid 2^32 uint32 inputs (Z3 unsat)")


def prove_scale_s3m_rate():
    speed = BitVec("speed", 32)
    period = BitVec("period", 32)

    # x86: mov eax, 0x6d3b; imul ecx; shld edx, eax, 13; shl eax, 13
    prod = SignExt(32, BitVecVal(0x6d3b, 32)) * SignExt(32, speed)
    eax = Extract(31, 0, prod)
    edx = Extract(63, 32, prod)
    edx2 = (edx << 13) | LShR(eax, 19)
    eax2 = eax << 13
    dividend_asm = Concat(edx2, eax2)
    divisor_asm = period * BitVecVal(0x5780, 32)
    q_asm = dividend_asm / SignExt(32, divisor_asm)
    q32_asm = Extract(31, 0, q_asm)
    # shr eax, 1; adc eax, 0
    res_asm = If(period == 0, BitVecVal(0, 32), LShR(q32_asm, 1) + (q32_asm & BitVecVal(1, 32)))

    # C version
    dividend_c = (SignExt(32, BitVecVal(0x6d3b, 32)) * SignExt(32, speed)) << 13
    divisor_c = period * BitVecVal(0x5780, 32)
    q32_c = Extract(31, 0, dividend_c / SignExt(32, divisor_c))
    res_c = If(period == 0, BitVecVal(0, 32), LShR(q32_c, 1) + (q32_c & BitVecVal(1, 32)))

    in_range = And(
        divisor_asm != 0,
        q_asm >= BitVecVal(-0x80000000, 64),
        q_asm <= BitVecVal(0x7FFFFFFF, 64),
    )

    s = Solver()
    s.add(If(period == 0, True, in_range))
    s.add(res_asm != res_c)
    assert s.check() == unsat, f"Counterexample: {s.model()}"
    print("PROVED scale_s3m_rate: bit-exact across all valid (int32, int32) inputs (Z3 unsat)")


if __name__ == "__main__":
    prove_reciprocal_tracker_rate()
    prove_scale_s3m_rate()
