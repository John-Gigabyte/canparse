"""Binding-level tests. These deliberately duplicate the C test cases:
the point is to prove the *binding* preserves semantics, not to retest C."""

import ctypes

import pytest

import canparse as cp
from canparse._native import CanpFrame, CanpSignal, lib


def test_abi_layout_matches_native():
    assert ctypes.sizeof(CanpFrame) == lib.canp_sizeof_frame() == 80
    assert ctypes.sizeof(CanpSignal) == lib.canp_sizeof_signal() == 24


def test_parse_standard_frame():
    frame, used = cp.parse_slcan(b"t12380011223344556677\r")
    assert frame.id == 0x123
    assert frame.data == bytes(range(0x00, 0x78, 0x11))
    assert not frame.is_extended
    assert used == 22


def test_parse_extended_frame():
    frame, _ = cp.parse_slcan(b"T1FFFFFFF2DEAD\r")
    assert frame.id == 0x1FFFFFFF
    assert frame.is_extended
    assert frame.data == b"\xde\xad"


def test_stream_skips_garbage_and_keeps_tail():
    frames, tail = cp.parse_stream(b"t1002AABB\rZZjunk\rt2001FF\rt30")
    assert [f.id for f in frames] == [0x100, 0x200]
    assert tail == b"t30"


def test_socketcan_roundtrip():
    raw = bytes([0x23, 0x01, 0, 0, 2, 0, 0, 0, 0xAA, 0xBB, 0, 0, 0, 0, 0, 0])
    frame, used = cp.parse_socketcan(raw)
    assert (frame.id, frame.data, used) == (0x123, b"\xaa\xbb", 16)


@pytest.mark.parametrize(
    "sig,expected",
    [
        (cp.Signal(0, 16), 0x3412),                              # Intel
        (cp.Signal(7, 16, cp.Endianness.BIG), 0x1234),           # Motorola
    ],
)
def test_endianness(sig, expected):
    frame = cp.Frame(id=1, data=bytes([0x12, 0x34, 0x56, 0x78]))
    assert cp.decode(frame, sig) == expected


def test_scale_offset_and_sign():
    frame = cp.Frame(id=1, data=bytes([0x12, 0x34, 0xF0]))
    temp = cp.Signal(0, 16, scale=0.1, offset=-40.0)
    assert cp.decode(frame, temp) == pytest.approx(0x3412 * 0.1 - 40.0)

    signed = cp.Signal(16, 8, is_signed=True)
    assert cp.decode(frame, signed) == -16.0


def test_out_of_range_raises_not_reads_past_payload():
    frame = cp.Frame(id=1, data=b"\x00\x01")
    with pytest.raises(cp.CanParseError) as exc:
        cp.decode(frame, cp.Signal(60, 16))
    assert exc.value.status == -6


def test_batched_matches_per_frame():
    frames, _ = cp.parse_stream(b"".join(
        b"t%03X2%02X00\r" % (0x100 + i, i) for i in range(50)
    ))
    sig = cp.Signal(0, 8, scale=2.0, offset=1.0)
    assert cp.decode_series(frames, sig) == [cp.decode(f, sig) for f in frames]
