"""Low-level ctypes layer -- YOUR IMPLEMENTATION GOES HERE (steps 14-15).

Nothing in this module is public API. The Pythonic wrappers live in
__init__.py and are step 16.

Reference: solutions/python/_native.py
"""

from __future__ import annotations

import ctypes
import os
import sys
from ctypes import (POINTER, c_char_p, c_double, c_int, c_size_t, c_uint8,
                    c_uint16, c_uint32, c_uint64)

MAX_PAYLOAD = 64


# ------------------------------------------------------------------ step 14

class CanpFrame(ctypes.Structure):
    """Mirror of canp_frame.

    TODO(step 14): fill in _fields_ to match the C struct field for field,
    INCLUDING the _reserved padding. Order matters -- a missing pad byte
    silently shifts every field after it, and the symptom is garbage values
    rather than a crash, which is much worse.

    From canparse.h:
        uint32_t id;
        uint8_t  dlc;
        uint8_t  flags;
        uint8_t  _reserved[2];
        uint64_t timestamp_ns;
        uint8_t  data[CANP_MAX_PAYLOAD];

    Checkpoint: ctypes.sizeof(CanpFrame) == 80
    """

    _fields_ = []  # TODO(step 14)


class CanpSignal(ctypes.Structure):
    """Mirror of canp_signal.

    TODO(step 14): same exercise.

        uint16_t start_bit;
        uint16_t bit_length;
        uint8_t  endianness;
        uint8_t  is_signed;
        uint8_t  _reserved[2];
        double   scale;
        double   offset;

    Checkpoint: ctypes.sizeof(CanpSignal) == 24
    """

    _fields_ = []  # TODO(step 14)


# ------------------------------------------------------------------ step 15

def _candidate_names() -> list[str]:
    """TODO(step 15): return the platform's shared-library filenames.

    win32  -> canparse.dll
    darwin -> libcanparse.dylib
    else   -> libcanparse.so (and the SONAME-versioned libcanparse.so.0)
    """
    return []  # TODO(step 15)


def _load() -> ctypes.CDLL:
    """TODO(step 15): locate and load the shared library.

    Search order, and the first entry is the one that makes development
    tolerable -- without it you have to install the library system-wide after
    every single rebuild:

      1. the CANPARSE_LIBRARY environment variable, used verbatim
      2. next to this package, and a couple of levels up for repo-local
         build/ directories
      3. the system loader, by bare name

    Raise OSError with an actionable message if all three miss. "not found"
    is useless; "build it with cmake --build build, or set CANPARSE_LIBRARY"
    is what you want to read at 2am.
    """
    raise NotImplementedError("TODO(step 15): implement _load()")


lib = _load()

# TODO(step 15): declare argtypes and restype for EVERY function.
#
# This is not optional politeness. With no argtypes, ctypes guesses, and on
# 64-bit platforms it will truncate pointers to 32 bits in some configurations
# -- producing a crash that looks random and is genuinely miserable to debug.
# Declare them all, even the ones returning void.
#
# Worked example for the first one:
#
#     lib.canp_version_string.restype = c_char_p
#
#     lib.canp_parse_slcan.argtypes = [c_char_p, c_size_t, POINTER(CanpFrame),
#                                      POINTER(c_size_t)]
#     lib.canp_parse_slcan.restype = c_int
#
# Now do the rest:
#     canp_status_string, canp_sizeof_frame, canp_sizeof_signal,
#     canp_parse_slcan_batch, canp_parse_socketcan, canp_extract_raw,
#     canp_extract_signal, canp_extract_signals, canp_extract_signal_series


# TODO(step 15): the ABI guard.
#
# Compare ctypes.sizeof(CanpFrame) against lib.canp_sizeof_frame() and raise
# RuntimeError if they differ. Same for CanpSignal.
#
# This is the payoff for the static assertions in step 3. A stale .so left
# over from an older build now fails loudly at import, instead of corrupting
# memory at some unrelated call an hour later. Put it at module scope so it
# runs on import.
