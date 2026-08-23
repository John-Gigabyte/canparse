"""Low-level ctypes bindings. Nothing here is part of the public API;
use the wrappers in canparse/__init__.py."""

from __future__ import annotations

import ctypes
import os
import sys
from ctypes import (POINTER, c_char_p, c_double, c_int, c_size_t, c_uint8,
                    c_uint16, c_uint32, c_uint64)

MAX_PAYLOAD = 64


class CanpFrame(ctypes.Structure):
    """Mirrors canp_frame. Field order and types must match exactly."""
    _fields_ = [
        ("id", c_uint32),
        ("dlc", c_uint8),
        ("flags", c_uint8),
        ("_reserved", c_uint8 * 2),
        ("timestamp_ns", c_uint64),
        ("data", c_uint8 * MAX_PAYLOAD),
    ]


class CanpSignal(ctypes.Structure):
    """Mirrors canp_signal."""
    _fields_ = [
        ("start_bit", c_uint16),
        ("bit_length", c_uint16),
        ("endianness", c_uint8),
        ("is_signed", c_uint8),
        ("_reserved", c_uint8 * 2),
        ("scale", c_double),
        ("offset", c_double),
    ]


def _candidate_names() -> list[str]:
    if sys.platform == "win32":
        return ["canparse.dll"]
    if sys.platform == "darwin":
        return ["libcanparse.dylib"]
    return ["libcanparse.so", "libcanparse.so.0"]


def _load() -> ctypes.CDLL:
    override = os.environ.get("CANPARSE_LIBRARY")
    if override:
        return ctypes.CDLL(override)

    here = os.path.dirname(os.path.abspath(__file__))
    roots = [here, os.path.join(here, "..", "..", "..")]  # repo-local dev builds
    for root in roots:
        for name in _candidate_names():
            path = os.path.join(root, name)
            if os.path.exists(path):
                return ctypes.CDLL(path)
    for name in _candidate_names():          # fall back to the system loader
        try:
            return ctypes.CDLL(name)
        except OSError:
            continue
    raise OSError(
        "libcanparse not found. Build it (cmake --build build) or set "
        "CANPARSE_LIBRARY to the shared object path."
    )


lib = _load()

lib.canp_version_string.restype = c_char_p
lib.canp_status_string.argtypes = [c_int]
lib.canp_status_string.restype = c_char_p
lib.canp_sizeof_frame.restype = c_size_t
lib.canp_sizeof_signal.restype = c_size_t

lib.canp_parse_slcan.argtypes = [c_char_p, c_size_t, POINTER(CanpFrame),
                                 POINTER(c_size_t)]
lib.canp_parse_slcan.restype = c_int

lib.canp_parse_slcan_batch.argtypes = [c_char_p, c_size_t, POINTER(CanpFrame),
                                       c_size_t, POINTER(c_size_t),
                                       POINTER(c_size_t)]
lib.canp_parse_slcan_batch.restype = c_int

lib.canp_parse_socketcan.argtypes = [POINTER(c_uint8), c_size_t,
                                     POINTER(CanpFrame), POINTER(c_size_t)]
lib.canp_parse_socketcan.restype = c_int

lib.canp_extract_raw.argtypes = [POINTER(CanpFrame), POINTER(CanpSignal),
                                 POINTER(c_uint64)]
lib.canp_extract_raw.restype = c_int

lib.canp_extract_signal.argtypes = [POINTER(CanpFrame), POINTER(CanpSignal),
                                    POINTER(c_double)]
lib.canp_extract_signal.restype = c_int

lib.canp_extract_signals.argtypes = [POINTER(CanpFrame), POINTER(CanpSignal),
                                     c_size_t, POINTER(c_double)]
lib.canp_extract_signals.restype = c_int

lib.canp_extract_signal_series.argtypes = [POINTER(CanpFrame), c_size_t,
                                           POINTER(CanpSignal), POINTER(c_double)]
lib.canp_extract_signal_series.restype = c_int

# Fail loudly at import time rather than corrupting memory later.
if ctypes.sizeof(CanpFrame) != lib.canp_sizeof_frame():
    raise RuntimeError(
        f"ABI mismatch: CanpFrame is {ctypes.sizeof(CanpFrame)} bytes, "
        f"native is {lib.canp_sizeof_frame()}"
    )
if ctypes.sizeof(CanpSignal) != lib.canp_sizeof_signal():
    raise RuntimeError("ABI mismatch: CanpSignal size differs from native")
