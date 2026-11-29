#!/usr/bin/env python3
"""Formal Z3 bit-vector equivalence proofs for src/fixed.h over all 2^64 inputs."""
import sys
from z3 import BitVec, BitVecVal, SignExt, ZeroExt, Extract, LShR, Solver, unsat, And


def prove_fixed_multiply():
    left = BitVec("left", 32)
    right = BitVec("right", 32)

    # x86: imul edx -> 64-bit signed product in edx:eax; shrd eax, edx, 16
    prod = SignExt(32, left) * SignExt(32, right)
    eax = Extract(31, 0, prod)
    edx = Extract(63, 32, prod)
    asm_res = Extract(47, 16, prod)
    # Check shrd eax, edx, 16 explicitly: (eax >> 16) | (edx << 16)
    shrd_res = LShR(eax, 16) | (edx << 16)

    # C: (int)(uint32_t)((uint64_t)((int64_t)left * (int64_t)right) >> 16)
    c_res = Extract(31, 0, LShR(SignExt(32, left) * SignExt(32, right), 16))

    s = Solver()
    s.add(shrd_res != c_res)
    assert s.check() == unsat, f"Counterexample: {s.model()}"
    s2 = Solver()
    s2.add(asm_res != c_res)
    assert s2.check() == unsat, f"Counterexample: {s2.model()}"
    print("PROVED fixed_multiply: bit-exact across all 2^64 (int32, int32) inputs (Z3 unsat)")


if __name__ == "__main__":
    prove_fixed_multiply()
