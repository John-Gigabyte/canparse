"""canparse - Python bindings for libcanparse.

    >>> from canparse import Signal, parse_stream, decode_series
    >>> frames, tail = parse_stream(b"t1002AABB\\rt2001FF\\r")
    >>> rpm = Signal(start_bit=0, bit_length=16, scale=0.25)
    >>> decode_series(frames, rpm)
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
    def __init__(self, status: int):
        self.status = status
        super().__init__(lib.canp_status_string(status).decode())


def _check(status: int) -> None:
    if status != 0:
        raise CanParseError(status)


def version() -> str:
    return lib.canp_version_string().decode()


@dataclass(frozen=True)
class Frame:
    """Immutable Python view of a decoded frame."""
    id: int
    data: bytes
    flags: int = 0
    timestamp_ns: int = 0

    @property
    def is_extended(self) -> bool:
        return bool(self.flags & FLAG_EXTENDED)

    @property
    def is_remote(self) -> bool:
        return bool(self.flags & FLAG_RTR)

    def __repr__(self) -> str:
        width = 8 if self.is_extended else 3
        return f"Frame(0x{self.id:0{width}X}, {self.data.hex(' ').upper()})"

    @classmethod
    def _from_native(cls, nf: CanpFrame) -> "Frame":
        return cls(id=nf.id, data=bytes(nf.data[:nf.dlc]),
                   flags=nf.flags, timestamp_ns=nf.timestamp_ns)


@dataclass(frozen=True)
class Signal:
    """DBC-style signal descriptor: physical = raw * scale + offset."""
    start_bit: int
    bit_length: int
    endianness: int = Endianness.LITTLE
    is_signed: bool = False
    scale: float = 1.0
    offset: float = 0.0
    name: str = ""
    unit: str = ""

    def _to_native(self) -> CanpSignal:
        return CanpSignal(start_bit=self.start_bit, bit_length=self.bit_length,
                          endianness=self.endianness,
                          is_signed=1 if self.is_signed else 0,
                          scale=self.scale, offset=self.offset)


# ---------------------------------------------------------------- parsing

def parse_slcan(buf: bytes) -> tuple[Frame, int]:
    """Parse a single SLCAN line. Returns (frame, bytes_consumed)."""
    nf = CanpFrame()
    used = ctypes.c_size_t()
    _check(lib.canp_parse_slcan(buf, len(buf), ctypes.byref(nf),
                                ctypes.byref(used)))
    return Frame._from_native(nf), used.value


def parse_stream(buf: bytes, max_frames: int = 4096) -> tuple[list[Frame], bytes]:
    """Drain an SLCAN byte stream in one FFI transition.

    Returns (frames, unconsumed_tail). Feed the tail back in prepended to
    the next read -- this is the entry point for a live serial reader.
    """
    frames: list[Frame] = []
    view = buf
    while view:
        arr = (CanpFrame * max_frames)()
        n = ctypes.c_size_t()
        consumed = ctypes.c_size_t()
        _check(lib.canp_parse_slcan_batch(view, len(view), arr, max_frames,
                                          ctypes.byref(n),
                                          ctypes.byref(consumed)))
        frames.extend(Frame._from_native(arr[i]) for i in range(n.value))
        if consumed.value == 0:
            break
        view = view[consumed.value:]
        if n.value < max_frames:
            break
    return frames, view


def parse_socketcan(buf: bytes) -> tuple[Frame, int]:
    """Parse one 16-byte Linux SocketCAN struct can_frame."""
    nf = CanpFrame()
    used = ctypes.c_size_t()
    raw = (ctypes.c_uint8 * len(buf)).from_buffer_copy(buf)
    _check(lib.canp_parse_socketcan(raw, len(buf), ctypes.byref(nf),
                                    ctypes.byref(used)))
    return Frame._from_native(nf), used.value


# --------------------------------------------------------------- decoding

def _native_frame(f: Frame) -> CanpFrame:
    nf = CanpFrame(id=f.id, dlc=len(f.data), flags=f.flags,
                   timestamp_ns=f.timestamp_ns)
    ctypes.memmove(nf.data, f.data, len(f.data))
    return nf


def decode(frame: Frame, sig: Signal) -> float:
    out = ctypes.c_double()
    nf, ns = _native_frame(frame), sig._to_native()
    _check(lib.canp_extract_signal(ctypes.byref(nf), ctypes.byref(ns),
                                   ctypes.byref(out)))
    return out.value


def decode_many(frame: Frame, sigs: Sequence[Signal]) -> list[float]:
    """All signals of one frame in a single transition."""
    n = len(sigs)
    arr = (CanpSignal * n)(*(s._to_native() for s in sigs))
    out = (ctypes.c_double * n)()
    nf = _native_frame(frame)
    _check(lib.canp_extract_signals(ctypes.byref(nf), arr, n, out))
    return list(out)


def decode_series(frames: Iterable[Frame], sig: Signal) -> list[float]:
    """One signal across many frames in a single transition.

    The marshalling cost of building the native array is real; measuring it
    against a per-frame decode() loop is the whole point of the bench suite.
    """
    fl = list(frames)
    n = len(fl)
    arr = (CanpFrame * n)(*(_native_frame(f) for f in fl))
    out = (ctypes.c_double * n)()
    ns = sig._to_native()
    _check(lib.canp_extract_signal_series(arr, n, ctypes.byref(ns), out))
    return list(out)
