# canparse

A small C99 library for parsing CAN frames (SLCAN/Lawicel ASCII and Linux
SocketCAN) and decoding DBC-style signals out of them, with first-class C#
and Python bindings.

The library is deliberately boring. The interesting part is the **measurement**:
identical decoding work is exposed through both per-frame and batched entry
points so the cost of crossing the managed/native boundary can be isolated and
quantified in each language.

## Why this exists

Industrial telemetry pipelines almost always look the same: a tight, audited
native core doing the bit-twiddling, wrapped by a higher-level language doing
the orchestration. The wrapping is usually treated as free. It isn't. This
project measures how un-free it is, and how much of that cost good API design
recovers.

## Layout

```
include/canparse.h              public C ABI (flat, blittable, no callbacks)
src/canparse.c                  implementation; static asserts on struct layout
tests/test_canparse.c           C unit tests
bench/bench_native.c            pure-C baseline (the floor everything is measured against)
bindings/csharp/CanParse.Net/   LibraryImport P/Invoke + safe Span-based facade
bindings/csharp/CanParse.Bench/ BenchmarkDotNet harness
bindings/python/canparse/       ctypes layer + Pythonic API
bindings/python/bench_python.py mirrored benchmark
.github/workflows/ci.yml        3-OS native build, then per-binding test jobs
```

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Both bindings honour `CANPARSE_LIBRARY` as an explicit path override, which
keeps development builds working without installing anything system-wide.

### Python

```bash
pip install -e "bindings/python[test]"
CANPARSE_LIBRARY=$PWD/build/libcanparse.so pytest bindings/python/tests -q
```

```python
import canparse as cp

frames, tail = cp.parse_stream(serial_port.read(4096))   # tail = partial frame
rpm = cp.Signal(start_bit=0, bit_length=16, scale=0.25, name="EngineSpeed")
values = cp.decode_series(frames, rpm)
```

### C#

```bash
dotnet build bindings/csharp/CanParse.Net -c Release
```

```csharp
Span<CanFrame> frames = stackalloc CanFrame[256];
int n = CanParser.ParseStream(buffer, frames, out int consumed);

var rpm = new CanSignal(0, 16, Endianness.Little, scale: 0.25);
Span<double> values = stackalloc double[n];
CanParser.DecodeSeries(frames[..n], rpm, values);
```

## ABI design notes

These are the constraints that make one C library usable from both runtimes
without a per-language shim:

- **Fixed-width types and explicit padding.** `canp_frame` is 80 bytes and
  `canp_signal` is 24, asserted at compile time in C and re-checked at load
  time by both bindings via `canp_sizeof_frame()`. A layout drift fails loudly
  instead of silently corrupting memory.
- **No bitfields, no `bool`, no enums in structs.** Their representation is
  implementation-defined; `uint8_t` is not.
- **Integer status codes, never `errno` or exceptions.** Each binding maps them
  onto its own idiom (`CanParseException`, `CanParseError`).
- **Caller-owned memory everywhere.** The library never allocates, so there is
  no cross-heap free and no ownership question at the boundary.
- **No callbacks across the boundary.** Reverse P/Invoke and ctypes
  `CFUNCTYPE` both work, but both are slow and complicate GC interaction;
  batch-out parameters get the same result.
- **Stream-safe parsing.** `canp_parse_slcan_batch` reports bytes consumed so a
  partial trailing frame can be re-fed, which is what a real serial reader needs.

## The benchmark

Three configurations per language, all doing the same work:

1. one FFI transition per frame, results marshalled into managed objects
2. one FFI transition total, results marshalled into managed objects
3. one FFI transition total, results left in the native buffer

Sample run (50k frames, x86-64, GCC -O2, CPython 3.12 / ctypes):

| configuration                             | ns/frame |
| ----------------------------------------- | -------- |
| parse: 1 FFI call/frame → Python objects  | 3074     |
| parse: batched FFI → Python objects       | 1853     |
| parse: batched FFI → native array only    | 84       |
| decode: 1 FFI call/frame                  | 3012     |
| decode: batched over existing native array| 52       |

Two separate costs fall out of this, and separating them is the point: the
transition itself, and the marshalling into managed objects. Batching removes
the first; keeping results in native memory removes the second. Numbers for
C# (`dotnet run -c Release --project bindings/csharp/CanParse.Bench`) are
generally an order of magnitude closer to the C floor than ctypes, and
`[SuppressGCTransition]` is toggleable in `NativeMethods.cs` to isolate the
GC mode-switch component specifically.

## Scope / not implemented

Kept out on purpose, listed so the boundary is explicit:

- CAN FD payload lengths above 8 bytes (the struct reserves room; the parsers
  do not yet populate it)
- Multiplexed signals and value tables
- A real `.dbc` file parser — signal descriptors are constructed by the caller
- Error frames and adapter control commands

## License

MIT.
