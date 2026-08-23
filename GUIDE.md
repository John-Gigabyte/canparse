# Building `canparse` — a step-by-step workbook

You are going to build a small C99 library that parses CAN frames and decodes
signals out of them, then wrap it in C# and Python, then **measure what the
wrapping costs**. That last part is the point. The library is a vehicle for a
measurable claim about foreign-function-interface overhead.

## How this workbook works

- `include/canparse.h` and the test files are **given to you complete**. They
  are the specification. You are not meant to write the spec; you are meant to
  satisfy it.
- Everything else is a stub with `TODO(step N)` markers. The stubs compile but
  fail their tests. Your job is to make the tests pass, in order.
- `solutions/` holds the reference implementation for every file. Use it when
  you are stuck, but read it *after* you have written something wrong — a
  wrong attempt you then compare is worth ten correct files you copied.

Each step below has a **goal**, a **file**, and a **checkpoint** — a command
that tells you objectively whether you are done. Do not move on until the
checkpoint passes.

Steps 1–12 build the C library. Steps 13–17 do Python. Steps 18–22 do C#.
Steps 23–26 are the measurement and writeup — do not skip those; they are what
makes this a portfolio piece rather than a parser.

---

## Phase 0 — Setup

### Step 0. Toolchain

You need: a C compiler, CMake ≥ 3.15, Python ≥ 3.9, and .NET 8 SDK.

```bash
cc --version && cmake --version && python3 --version && dotnet --version
```

On Windows the C compiler comes from Visual Studio Build Tools; on macOS from
Xcode command line tools; on Debian/Ubuntu, `build-essential`.

**Checkpoint:** all four commands print a version.

Initialize a git repo now, and commit after every step that passes its
checkpoint. The commit history is itself evidence of how you work — a reviewer
who sees 30 meaningful commits reads that very differently from one `initial
commit` dump.

```bash
git init && git add -A && git commit -m "step 0: workbook scaffold"
```

---

## Phase 1 — The C library

### Step 1. Read the ABI header and answer the design questions

Open `include/canparse.h` and read it end to end before writing any code. It is
short. Then answer these, in writing, in a file called `NOTES.md`:

1. `canp_frame.dlc` is a `uint8_t`, not an `int`. Why does the width matter here
   in a way it would not for a purely internal struct?
2. There are two `_reserved` byte arrays. Delete them mentally — what would
   `sizeof(canp_frame)` become, and why is "whatever the compiler picks" a
   problem when C# and Python each independently declare their own mirror?
3. Every function returns `int` and writes its result through an out-parameter.
   Name two things this buys you at a language boundary that returning a struct
   by value would not.
4. `canp_signal.endianness` is a `uint8_t`, not the `canp_endianness` enum,
   even though the enum exists. Why?
5. Nothing in this library calls `malloc`. What boundary problem does that
   avoid entirely?

You will reuse these answers in your writeup. If you cannot answer one, that is
the thing to go read about before continuing — search terms: "C ABI stability",
"struct padding", "blittable types", "enum underlying type C".

**Checkpoint:** `NOTES.md` exists with five answers in your own words.

---

### Step 2. Build the skeleton and watch it fail

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

It should compile cleanly and then fail a pile of assertions. That is correct.
Read the failure output — it is your task list for the next ten steps.

**Checkpoint:** it compiles with zero warnings, and `ctest` fails.

If you get warnings, fix them now. Build with `-Wall -Wextra -Wpedantic` (the
`CMakeLists.txt` already does this) and keep it warning-free the whole way. A
warning you tolerate on day one is a bug on day forty.

---

### Step 3. Struct layout assertions

**File:** `src/canparse.c` — the `CANP_STATIC_ASSERT` lines and
`canp_sizeof_frame` / `canp_sizeof_signal`.

Implement the two size accessors. They are one line each. Then make sure the
static assertions at the top of the file are active.

The trick worth understanding: the assertion declares an array with a negative
length when the condition is false, which is a compile error. C11 has
`_Static_assert` natively; the macro exists so this stays C99.

**Checkpoint:** `test_layout` passes. Then deliberately add a `uint32_t` field
to `canp_frame` in the header and confirm the build *fails to compile*. Undo it.
You want to have seen that failure once, so you trust it later.

---

### Step 4. Hex helpers

**File:** `src/canparse.c` — `hex_val`, `hex_run`.

`hex_val` maps one ASCII character to 0–15, returning -1 for anything else.
`hex_run` reads `n` hex characters into a `uint32_t`, returning 0 on any bad
character.

Do not use `strtoul` here. It needs a NUL-terminated string, and you are parsing
inside a byte buffer that has no NULs and may end mid-frame. This is a small
example of a large theme: parsers that work on streams cannot use the string
functions that assume termination.

**Checkpoint:** no direct test yet. Write a scratch `main` if you want to poke
at it, or move on and let Step 5 exercise it.

---

### Step 5. Parse one standard SLCAN frame

**File:** `src/canparse.c` — `canp_parse_slcan`, standard-frame path only.

The format, as emitted by essentially every USB-serial CAN adapter:

```
t 123 8 0011223344556677 \r
│  │  │ └── dlc*2 hex chars of payload
│  │  └──── dlc, one hex char, 0-8
│  └─────── 3 hex chars of 11-bit id
└────────── 't' = standard data frame
```

Order of operations matters. **Find the terminator first**, before validating
anything else. If there is no `\r` or `\n` in the buffer, you have a partial
frame and must return `CANP_ERR_TRUNCATED` with `*consumed = 0` — the caller
will hand you more bytes later. Only once you know where the line ends can you
safely report `*consumed` on a malformed line, which is what lets the batch
parser skip garbage instead of stalling on it.

Validate the id against its width (`0x7FF` for standard) and reject `dlc > 8`
with `CANP_ERR_BAD_DLC` specifically — the tests distinguish error codes, and a
caller debugging a flaky adapter will want that distinction too.

`memset` the output frame before filling it. Callers will read `data[]` past
`dlc` in a debugger and you do not want stale bytes there.

**Checkpoint:** `test_slcan_standard` passes.

---

### Step 6. Extended ids and remote frames

**File:** `src/canparse.c` — same function.

Four line-type characters: `t` / `T` standard / extended data, `r` / `R`
standard / extended remote. Extended ids are 8 hex chars and 29 bits
(`0x1FFFFFFF`). Remote frames carry a dlc but **no payload bytes** — the dlc
means "this many bytes are being requested".

Restructure rather than copy-paste: derive `extended` and `rtr` as flags from
the leading character, compute `id_chars` from `extended`, and let one code path
handle all four cases.

**Checkpoint:** `test_slcan_extended_and_rtr` passes.

---

### Step 7. The optional timestamp suffix

**File:** `src/canparse.c` — same function, at the end.

Some adapters append four hex digits of millisecond timestamp after the payload,
some do not, and the same adapter changes behaviour depending on whether
timestamps were enabled with the `Z1` command. Handle both: if at least four
characters remain before the terminator and they parse as hex, treat them as
milliseconds and store nanoseconds. Otherwise leave `timestamp_ns` at zero.

Note the design choice: an absent timestamp is zero rather than an error. This
is a "be liberal in what you accept" call, and it is the right one for hardware
whose firmware you do not control.

**Checkpoint:** still passing everything from Step 6; nothing new goes red.

---

### Step 8. Batch parsing with resynchronization

**File:** `src/canparse.c` — `canp_parse_slcan_batch`.

Loop `canp_parse_slcan` until the buffer is exhausted or the output array is
full. Three cases to handle, and getting them right is the whole exercise:

- **`CANP_OK`** — record the frame, advance by `consumed`, update the running
  total.
- **`CANP_ERR_TRUNCATED`** — stop immediately and *do not* advance. The
  remaining bytes are a partial frame; the caller re-feeds them next read.
- **anything else** — advance past the bad line and keep going. This is
  resynchronization. Advance by `consumed` if it is nonzero, and by 1 otherwise
  — that fallback is what guarantees forward progress and prevents an infinite
  loop on input you did not anticipate.

The function returns `CANP_OK` even when it skipped garbage. Per-line errors are
not batch-level errors; a serial line with noise on it is normal, not
exceptional.

**Checkpoint:** `test_slcan_truncated_and_batch` passes. Verify specifically
that the reported tail is exactly the partial frame — that assertion is the one
that catches off-by-one errors in `consumed` bookkeeping.

---

### Step 9. SocketCAN binary frames

**File:** `src/canparse.c` — `canp_parse_socketcan`.

Linux `struct can_frame` is 16 bytes: a little-endian `u32 can_id`, a `u8` length,
three padding bytes, then eight payload bytes. Three flag bits live in the top of
`can_id`: bit 31 is extended, bit 30 is RTR, bit 29 is an error frame.

Assemble the `u32` byte by byte with shifts rather than casting the buffer to a
`uint32_t*`. Two reasons, both worth being able to state: the buffer may not be
4-byte aligned, and a pointer cast would read in host byte order, silently
producing garbage on a big-endian machine. Explicit shifts are portable and the
compiler generates the same code anyway.

**Checkpoint:** `test_socketcan` passes.

---

### Step 10. Little-endian bit extraction

**File:** `src/canparse.c` — `bits_le`.

"Intel" layout: `start_bit` is the position of the signal's least significant
bit, counting from bit 0 of byte 0, and the signal grows upward.

Bounds-check first: `start + length > dlc * 8` is `CANP_ERR_OUT_OF_RANGE`. Do
this before touching memory, not after. A signal descriptor is caller-supplied
data and a wrong one must not turn into an out-of-bounds read.

The naive bit-at-a-time loop is correct and clear. Write that first. It is fast
enough that the FFI overhead you are here to measure dwarfs it, which is exactly
the point you will make later.

**Checkpoint:** the first `test_signals` assertion (`le raw == 0x3412`) passes.

---

### Step 11. Big-endian bit extraction

**File:** `src/canparse.c` — `bits_be`.

"Motorola" layout, and this is the part everyone gets wrong the first time.
`start_bit` is the position of the signal's **most significant** bit. Within a
byte, bit 7 is the MSB and you walk *down* to bit 0 — then you move to the
**next higher byte** and resume at bit 7. The bit index therefore sawtooths:
7,6,5,4,3,2,1,0, then 15,14,13,... in the DBC numbering scheme.

Concretely: payload `12 34`, start_bit 7, length 16, gives `0x1234` — the bytes
come out in the order you read them. The same payload read little-endian from
start_bit 0 gives `0x3412`. If your two functions return the same value for both
descriptors, one of them is wrong.

Shift the accumulator left and OR in each bit, as opposed to the LE version
which ORs each bit into position `i`. Getting these two loops to look different
is a sign you understand them.

**Checkpoint:** the `be raw == 0x1234` assertion passes.

---

### Step 12. Sign extension and scaling

**File:** `src/canparse.c` — `apply_scaling`, `canp_extract_*`.

Physical value = raw × scale + offset. Before that, if the signal is signed and
its top bit is set, sign-extend: OR in all the bits above `bit_length`, then
cast to `int64_t`.

The 64-bit-length case needs its own branch. `1ull << 64` is undefined behaviour,
not zero. If you have never been bitten by that, be glad, and write the branch
anyway.

Then the three public wrappers — `canp_extract_signal`, `canp_extract_signals`,
`canp_extract_signal_series` — are thin loops over the single-signal case. They
exist purely so a caller can do N decodes in one FFI transition instead of N.
That is the experiment, expressed in the API.

**Checkpoint:** all of `test_signals` passes, then all of `ctest`. Commit.

You now have a working C library. Everything from here is about crossing
language boundaries.

---

### Step 13. Fill in CMakeLists and build a real shared library

**File:** `CMakeLists.txt`

The stub builds only the test binary. Add:

- `add_library(canparse SHARED src/canparse.c)` with
  `CANPARSE_BUILD_SHARED` defined (that is what flips `__declspec(dllexport)`
  on for MSVC).
- `POSITION_INDEPENDENT_CODE ON` — required for a `.so`.
- `C_VISIBILITY_PRESET hidden` — so only your `CANP_API` symbols are exported
  rather than everything with external linkage. Verify with
  `nm -D --defined-only build/libcanparse.so | grep canp_`.
- A separate `canparse_static` target for the test and bench binaries, so they
  are not affected by visibility settings.

**Checkpoint:** `build/libcanparse.so` (or `.dylib` / `canparse.dll`) exists and
`nm -D` shows exactly your public functions and nothing else.

---

## Phase 2 — Python bindings

### Step 14. The ctypes structure mirrors

**File:** `bindings/python/canparse/_native.py`

Declare `CanpFrame` and `CanpSignal` as `ctypes.Structure` subclasses whose
`_fields_` match the C structs field for field, including the `_reserved`
padding. Order matters; a missing pad byte silently shifts every field after it.

**Checkpoint:** `ctypes.sizeof(CanpFrame) == 80` and `sizeof(CanpSignal) == 24`.

---

### Step 15. Library loading and the ABI guard

**File:** same.

Write `_load()` to find the shared library: honour a `CANPARSE_LIBRARY`
environment variable first (this is what makes development builds work without
installing anything), then look next to the package, then fall back to the
system loader. Handle the three platform naming conventions.

Then declare `argtypes` and `restype` for **every** function. This is not
optional politeness. Without `argtypes`, ctypes guesses, and on 64-bit systems
it will truncate pointers to 32 bits in some configurations — producing a crash
that looks random and is miserable to debug.

Finally, at import time, compare `ctypes.sizeof(CanpFrame)` against
`lib.canp_sizeof_frame()` and raise if they differ. This is the payoff for
Step 3: a mismatched build now fails loudly at import instead of corrupting
memory at some later call.

**Checkpoint:** `python -c "import canparse"` succeeds with the env var set, and
raises a clear error when you point it at a deliberately stale `.so`.

---

### Step 16. The Pythonic API

**File:** `bindings/python/canparse/__init__.py`

Wrap the raw layer in something a Python user would actually want: frozen
dataclasses `Frame` and `Signal`, an exception type that carries the status
code, and functions that take and return normal Python objects.

Design decisions to make consciously, because you will defend them in the
writeup:

- `Frame.data` is `bytes`, not a ctypes array — immutable, sliceable, and it
  does not keep the native buffer alive.
- `parse_stream` returns `(frames, tail)`. The tail is the unconsumed partial
  frame. This makes the function directly usable in a serial read loop, which is
  the actual use case.
- `decode_series` exists as a separate entry point from a loop over `decode`.
  These do identical work. Keeping both is what makes the benchmark possible.

**Checkpoint:** `pytest bindings/python/tests -q` — all ten pass.

---

### Step 17. Python packaging

**File:** `bindings/python/pyproject.toml`

Minimal setuptools config, `requires-python = ">=3.9"`, a `[project.optional-dependencies] test` extra for pytest.

**Checkpoint:** `pip install -e "bindings/python[test]"` works in a fresh venv.

---

## Phase 3 — C# bindings

### Step 18. Blittable structs

**File:** `bindings/csharp/CanParse.Net/Types.cs`

`[StructLayout(LayoutKind.Sequential, Size = 80)]` on `CanFrame`, with a
`fixed byte _data[64]` inline buffer — which requires `AllowUnsafeBlocks`.

The word to understand here is **blittable**: a type whose managed and native
representations are byte-identical, so the runtime can pass a pointer to it
rather than copying and converting. Get this wrong and everything still works,
just with a hidden per-call copy that will quietly dominate your measurements.
`bool` is the classic trap — it is 1 byte in C but marshals as 4 by default,
which is why the struct uses `byte IsSigned` instead.

Expose the payload as a `Span<byte>` over the fixed buffer. Zero copy.

**Checkpoint:** `sizeof(CanFrame) == 80` in an unsafe context.

---

### Step 19. P/Invoke declarations

**File:** `bindings/csharp/CanParse.Net/NativeMethods.cs`

Use `[LibraryImport]`, not `[DllImport]`. The source generator emits the
marshalling stubs at compile time and will refuse to compile a non-blittable
signature — turning a runtime performance mystery into a build error.

Add `[SuppressGCTransition]` to the short, non-blocking functions. It skips the
cooperative-to-preemptive GC mode switch, which is a real fraction of the cost
of a sub-microsecond call. It is **only** safe for calls that are fast and never
block, never call back into managed code, and never trigger a GC — violate that
and you get a hang, not an exception. Leave it off the batch functions, which
can run long.

Register a `DllImportResolver` that honours `CANPARSE_LIBRARY`, mirroring the
Python side.

**Checkpoint:** `dotnet build -c Release` with `TreatWarningsAsErrors` — the
generator is silent, meaning every signature is blittable.

---

### Step 20. The safe facade

**File:** `bindings/csharp/CanParse.Net/CanParser.cs`

Public API over the P/Invoke layer. Rules:

- No allocation on the hot path. Callers pass a destination `Span<T>`; you never
  `new` an array inside a parse or decode call.
- `fixed` blocks to pin spans while native code touches them.
- Map nonzero status codes to `CanParseException`.
- Static constructor asserts the ABI sizes, same as Python.

`stackalloc CanFrame[256]` in the caller now works and touches the GC heap
exactly zero times. That is the design paying off.

**Checkpoint:** write a `CanParse.Tests` xunit project that ports the Python
test cases, and get it green. Same assertions, different language — if one
passes and the other fails, you have found a real binding bug.

---

## Phase 4 — The measurement

This is the part that makes the project worth talking about. Everything before
it was setup.

### Step 21. The native baseline

**File:** `bench/bench_native.c`

Generate a synthetic SLCAN stream, parse it, decode one signal across all
frames, print ns/frame for each phase. Use `clock_gettime(CLOCK_MONOTONIC)` —
and note you need `_POSIX_C_SOURCE 199309L` before the includes to get it under
strict C99, which is exactly the sort of thing that eats twenty minutes if you
have not seen it.

Print a checksum value derived from the results. Without it, an optimizing
compiler is entitled to delete the entire loop you are trying to time.

**Checkpoint:** `./build/bench_native 500000` prints plausible numbers. Run it
five times; if the variance is large, you are measuring your machine's thermal
state, not your code.

---

### Step 22. The Python benchmark

**File:** `bindings/python/bench_python.py`

Three configurations, all doing identical work:

1. one FFI call per frame, results marshalled into Python objects
2. one FFI call total, results marshalled into Python objects
3. one FFI call total, results left in the native array

The third is the fair comparison against C. The gap between 2 and 3 is not
transition cost at all — it is the cost of constructing Python objects. Keeping
those two costs separate is the single most useful thing this benchmark does,
and it is the finding most people miss.

**Checkpoint:** three distinct numbers spanning at least an order of magnitude.

---

### Step 23. The C# benchmark

**File:** `bindings/csharp/CanParse.Bench/Program.cs`

Use BenchmarkDotNet. Do not hand-roll `Stopwatch` timing on a JIT'd runtime —
you will measure tier-0 code, or a not-yet-warm cache, and report a number
that is wrong by 10x. BenchmarkDotNet handles warmup, tiering, and statistics.

Add `[MemoryDiagnoser]` so allocations show up in the table. If your "no
allocation on the hot path" claim from Step 20 is true, the batched benchmarks
should report 0 B allocated. If they do not, find out why — that is a real
finding either way.

Then run the extra experiment: comment out `[SuppressGCTransition]`, re-run, and
record the delta. You have now isolated the GC mode-switch cost specifically,
separate from everything else. That is a genuinely interesting number and almost
nobody measures it.

**Checkpoint:** a results table, and a second table with the attribute removed.

---

### Step 24. CI across three operating systems

**File:** `.github/workflows/ci.yml`

A `native` job on ubuntu/windows/macos that configures, builds, and runs `ctest`;
then `python` and `dotnet` jobs that depend on it and run their binding tests
with `CANPARSE_LIBRARY` pointed at the built artifact.

Expect Windows to break first. It usually does, and the reason is usually the
`__declspec(dllexport)` / visibility split from Step 13. Fixing it is worth more
than avoiding it.

**Checkpoint:** three green checkmarks.

---

### Step 25. The writeup

**File:** `README.md`, plus a longer `WRITEUP.md` if you want.

Structure it as a claim with evidence, not a feature list:

1. **Question.** What does crossing the managed/native boundary actually cost,
   and how much of it is recoverable through API design?
2. **Method.** Identical work, varying transition counts, three languages, one
   machine, stated compiler versions and flags.
3. **Results.** The tables. Include the C floor as the reference line.
4. **Analysis.** Separate transition cost from marshalling cost — this is your
   central finding. Explain why ctypes and P/Invoke land where they do.
5. **Threats to validity.** Be honest and specific: single machine, synthetic
   input, one payload shape, `perf_counter` resolution, no NUMA or affinity
   pinning, results are wall-clock not instruction counts.
6. **Scope.** What you deliberately did not build (CAN FD payloads > 8 bytes,
   multiplexed signals, a real `.dbc` parser) and why.

Section 5 is the one that signals research maturity. A benchmark with no stated
limitations reads as marketing; a benchmark that names its own weaknesses reads
as science. Admissions readers can tell the difference immediately.

**Checkpoint:** someone who has never seen the project can read the README and
state your finding in one sentence.

---

### Step 26. Extensions, if you want to go further

In rough order of effort-to-payoff:

- **A real `.dbc` parser.** The file format is well documented and this turns a
  library into a tool people would actually use.
- **CAN FD.** The struct already reserves 64 bytes; the parsers do not populate
  past 8. The DLC-to-length mapping above 8 is a small lookup table.
- **SIMD bit extraction.** Then re-run the benchmark and observe that it barely
  moves the end-to-end number, because FFI dominates. That negative result is a
  better story than a positive one — it demonstrates you measured before
  optimizing.
- **A Rust binding.** Rust's FFI has different tradeoffs from both C# and
  Python; a third data point strengthens the comparison considerably.
- **`perf stat` instruction counts** instead of wall clock, to remove scheduler
  noise from the comparison entirely.

---

## If you get stuck

1. Re-read the failing assertion. The tests are written to be specific about
   what they expected.
2. Check `solutions/` for that one file — but read it, do not paste it. Then
   close it and write your own version.
3. For layout bugs specifically: print `sizeof` and `offsetof` for every field
   on both sides of the boundary. Nearly every "it crashes randomly" bug in FFI
   code is a layout mismatch, and this finds it in two minutes.

Good luck. The interesting part is Step 22 onward — resist the temptation to
stop once the tests are green.
