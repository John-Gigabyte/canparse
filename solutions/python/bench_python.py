"""Interop overhead benchmark: identical work, differing FFI transition counts.

Run alongside bench_native and the C# BenchmarkDotNet harness; the interesting
number is (python_ns_per_frame - native_ns_per_frame), and how much of that gap
the batched entry points close.

    python bench_python.py 200000
"""

from __future__ import annotations

import sys
import time

import canparse as cp
from canparse._native import CanpFrame, CanpSignal, lib
import ctypes


def make_stream(n: int) -> bytes:
    return b"".join(
        b"t%03X8%016X\r" % (0x100 + (i & 0xFF), (i * 0x0102030405060708) & 0xFFFFFFFFFFFFFFFF)
        for i in range(n)
    )


def timed(label: str, n: int, fn):
    t0 = time.perf_counter()
    result = fn()
    dt = time.perf_counter() - t0
    print(f"{label:<42} {dt * 1e3:9.2f} ms  ({dt * 1e9 / n:8.1f} ns/frame)")
    return result


def main() -> None:
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 200_000
    stream = make_stream(n)
    sig = cp.Signal(0, 16, scale=0.1, offset=-40.0)

    print(f"libcanparse {cp.version()}   n={n}\n")

    # (1) One FFI call per frame, marshalled into Python objects.
    def per_frame():
        out, off = [], 0
        view = memoryview(stream)
        while off < len(stream):
            frame, used = cp.parse_slcan(bytes(view[off:off + 32]))
            out.append(frame)
            off += used
        return out

    frames = timed("parse: 1 FFI call/frame -> Frame objects", n, per_frame)

    # (2) One FFI call total, then object construction in Python.
    timed("parse: batched FFI -> Frame objects", n,
          lambda: cp.parse_stream(stream, max_frames=n)[0])

    # (3) One FFI call total, results left in the native array (no Python
    #     objects at all). This is the fair comparison against C.
    def batched_raw():
        arr = (CanpFrame * n)()
        parsed, consumed = ctypes.c_size_t(), ctypes.c_size_t()
        lib.canp_parse_slcan_batch(stream, len(stream), arr, n,
                                   ctypes.byref(parsed), ctypes.byref(consumed))
        return arr, parsed.value

    arr, parsed = timed("parse: batched FFI -> native array only", n, batched_raw)

    print()
    timed("decode: 1 FFI call/frame", len(frames),
          lambda: [cp.decode(f, sig) for f in frames])
    timed("decode: batched (rebuilds native array)", len(frames),
          lambda: cp.decode_series(frames, sig))

    def decode_in_place():
        out = (ctypes.c_double * parsed)()
        ns = sig._to_native()
        lib.canp_extract_signal_series(arr, parsed, ctypes.byref(ns), out)
        return out

    timed("decode: batched over existing native array", parsed, decode_in_place)

    print("\nCompare against `bench_native` for the pure-C floor.")


if __name__ == "__main__":
    main()
