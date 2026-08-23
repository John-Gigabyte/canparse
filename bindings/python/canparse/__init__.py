"""canparse -- Python bindings for libcanparse. YOUR IMPLEMENTATION (step 16).

Target usage, which the tests in tests/test_bindings.py assume:

    >>> import canparse as cp
    >>> frames, tail = cp.parse_stream(serial.read(4096))
    >>> rpm = cp.Signal(start_bit=0, bit_length=16, scale=0.25)
    >>> values = cp.decode_series(frames, rpm)

Reference: solutions/python/__init__.py
"""

from __future__ import annotations

import ctypes
from dataclasses import dataclass
from typing import Iterable, Sequence

from ._native import CanpFrame, CanpSignal, lib

__all__ = [
    "CanParseError", "Endianness", "Frame", "Signal",
    "parse_slcan", "parse_stream", "parse_socketcan",
    "decode", "decode_many", "decode_series", "version",
]

FLAG_EXTENDED = 0x01
FLAG_RTR = 0x02
FLAG_FD = 0x04
FLAG_BRS = 0x08


class Endianness:
    LITTLE = 0
    BIG = 1


class CanParseError(Exception):
    """TODO(step 16): carry the integer status AND the human-readable string
    from canp_status_string(). Callers test `exc.status == -6`, so the numeric
    code has to survive; the message is for humans reading tracebacks."""

    def __init__(self, status: int):
        raise NotImplementedError("TODO(step 16)")


def _check(status: int) -> None:
    """TODO(step 16): raise CanParseError on any nonzero status."""
    raise NotImplementedError("TODO(step 16)")


def version() -> str:
    """TODO(step 16): decode the bytes from canp_version_string()."""
    raise NotImplementedError("TODO(step 16)")


# ---------------------------------------------------------------- step 16

@dataclass(frozen=True)
class Frame:
    """Immutable Python view of a decoded frame.

    TODO(step 16): fields id, data, flags, timestamp_ns; properties
    is_extended and is_remote; a __repr__ worth reading in a debugger; and a
    _from_native classmethod.

    Design decision to make consciously, because you will defend it in the
    writeup: `data` is `bytes`, not a ctypes array. It is immutable and
    sliceable, and crucially it does not keep the native buffer alive -- so a
    Frame outliving the array it was parsed from is safe rather than a
    use-after-free.

    Slice the payload to dlc: bytes(nf.data[:nf.dlc]).
    """

    id: int
    data: bytes
    flags: int = 0
    timestamp_ns: int = 0


@dataclass(frozen=True)
class Signal:
    """DBC-style signal descriptor: physical = raw * scale + offset.

    TODO(step 16): add a _to_native() that builds a CanpSignal. Note the
    name and unit fields never cross the boundary -- they are Python-side
    metadata only, which is why the C struct has no room for them.
    """

    start_bit: int
    bit_length: int
    endianness: int = Endianness.LITTLE
    is_signed: bool = False
    scale: float = 1.0
    offset: float = 0.0
    name: str = ""
    unit: str = ""


# ------------------------------------------------------------------ parsing

def parse_slcan(buf: bytes) -> tuple[Frame, int]:
    """Parse a single SLCAN line. Returns (frame, bytes_consumed).

    TODO(step 16): allocate a CanpFrame and a c_size_t, call through with
    ctypes.byref, _check the status, convert.
    """
    raise NotImplementedError("TODO(step 16)")


def parse_stream(buf: bytes, max_frames: int = 4096) -> tuple[list[Frame], bytes]:
    """Drain an SLCAN byte stream. Returns (frames, unconsumed_tail).

    TODO(step 16): call canp_parse_slcan_batch into a (CanpFrame * max_frames)
    array, convert each result, and loop if the buffer had more than
    max_frames worth.

    Returning the tail is the design decision that matters here: it is what
    makes this directly usable in a serial read loop, where a read() will
    routinely cut a frame in half. Prepend the tail to the next read.

    Guard against consumed == 0 -- that means no forward progress, and
    looping on it hangs your caller.
    """
    raise NotImplementedError("TODO(step 16)")


def parse_socketcan(buf: bytes) -> tuple[Frame, int]:
    """TODO(step 16): parse one 16-byte SocketCAN struct can_frame.

    Note you need an actual (c_uint8 * len) array here rather than passing
    bytes directly, because argtypes says POINTER(c_uint8).
    """
    raise NotImplementedError("TODO(step 16)")


# ----------------------------------------------------------------- decoding

def _native_frame(f: Frame) -> CanpFrame:
    """TODO(step 16): convert a Python Frame back into a CanpFrame.

    ctypes.memmove into the data field. This conversion is not free, and the
    benchmark in step 22 exists partly to show exactly how un-free it is.
    """
    raise NotImplementedError("TODO(step 16)")


def decode(frame: Frame, sig: Signal) -> float:
    """TODO(step 16): one signal from one frame. One FFI transition."""
    raise NotImplementedError("TODO(step 16)")


def decode_many(frame: Frame, sigs: Sequence[Signal]) -> list[float]:
    """TODO(step 16): all signals of one frame in a single transition."""
    raise NotImplementedError("TODO(step 16)")


def decode_series(frames: Iterable[Frame], sig: Signal) -> list[float]:
    """TODO(step 16): one signal across many frames in a single transition.

    This does identical work to `[decode(f, sig) for f in frames]`. Keeping
    both is not redundancy -- it is the experiment. The marshalling cost of
    building the native array here is real and will show up in step 22 as the
    gap between "batched into Python objects" and "batched into native
    memory".
    """
    raise NotImplementedError("TODO(step 16)")
