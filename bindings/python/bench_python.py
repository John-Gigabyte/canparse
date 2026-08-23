"""Interop overhead benchmark -- YOUR IMPLEMENTATION (step 22).

Reference: solutions/python/bench_python.py

    python bench_python.py 200000
"""

from __future__ import annotations

import ctypes
import sys
import time

import canparse as cp
from canparse._native import CanpFrame, CanpSignal, lib


def make_stream(n: int) -> bytes:
    """TODO(step 22): synthetic SLCAN stream, same shape as bench_native.c."""
    raise NotImplementedError("TODO(step 22)")


def timed(label: str, n: int, fn):
    """TODO(step 22): time fn(), print ms and ns/frame, return its result.

    Use time.perf_counter(), not time.time(). perf_counter is monotonic and
    high resolution; time.time() can jump backwards when NTP adjusts the
    clock mid-measurement.
    """
    raise NotImplementedError("TODO(step 22)")


def main() -> None:
    """TODO(step 22): three configurations, all doing IDENTICAL work.

      1. one FFI call per frame, results marshalled into Python objects
      2. one FFI call total,     results marshalled into Python objects
      3. one FFI call total,     results left in the native array

    Then the same three shapes for decoding.

    Config 3 is the fair comparison against bench_native. The gap between 2
    and 3 is NOT transition cost at all -- it is the cost of constructing
    Python objects. Separating those two costs is the single most useful
    thing this benchmark does, and it is the finding most people miss when
    they report a single "ctypes is slow" number.

    For config 3 you call through `lib` directly rather than through the
    friendly wrappers, holding the (CanpFrame * n) array and never converting
    it. That is deliberate: it shows what the ceiling looks like when you
    keep data on the native side.
    """
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 200_000
    raise NotImplementedError("TODO(step 22)")


if __name__ == "__main__":
    main()
