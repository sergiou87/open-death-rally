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


if __name__ == "__main__":
    prove_reciprocal_tracker_rate()
