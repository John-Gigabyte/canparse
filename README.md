# canparse — workbook edition

A build-it-yourself version of a C99 CAN frame parsing library with C# and
Python bindings, and a benchmark that measures what crossing the language
boundary actually costs.

**Start here: [`GUIDE.md`](GUIDE.md).** It has 26 steps, each with a goal, a
file, and a checkpoint command that tells you objectively whether you're done.

## What's given vs. what you write

| Given complete | You write |
| --- | --- |
| `include/canparse.h` — the ABI contract | `src/canparse.c` |
| `tests/test_canparse.c` — 31 assertions | `bindings/python/canparse/*.py` |
| `bindings/python/tests/test_bindings.py` | `bindings/csharp/CanParse.Net/*.cs` |
| `CMakeLists.txt` — partial, builds tests | `bench/*`, `bindings/*/bench*` |
| project/csproj files | the shared-library target, CI, the writeup |

The header and the tests are the specification. You are not meant to invent
the spec; you are meant to satisfy it. Everything else is a stub with
`TODO(step N)` markers keyed to the guide.

## First run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The skeleton compiles cleanly with `-Wall -Wextra -Wpedantic` and then fails
**31 checks**. That's the intended starting state — the failure list is your
task list. Work down it in order.

Find every remaining task at any time with:

```bash
grep -rn "TODO(step" --include='*.c' --include='*.h' --include='*.py' \
     --include='*.cs' --include='*.txt' --include='*.yml' .
```

## solutions/

The complete reference implementation of every file. Use it when you're stuck
— but read it *after* you've written something wrong, then close it and write
your own version. A wrong attempt you then compare against is worth ten
correct files you pasted.

Verified working: the reference passes all 31 C checks and all 10 Python
binding tests, warning-free under `-Wall -Wextra -Wpedantic`.

## Prerequisites

C compiler, CMake ≥ 3.15, Python ≥ 3.9, .NET 8 SDK.

```bash
cc --version && cmake --version && python3 --version && dotnet --version
```

## Why this project

Industrial telemetry pipelines almost always look the same: a tight native
core doing the bit-twiddling, wrapped by a higher-level language doing the
orchestration. The wrapping is usually treated as free. It isn't. Steps 21–25
measure how un-free it is, and how much of that cost good API design recovers.

That measurement — not the parser — is the part worth putting in front of an
admissions committee. Don't stop when the tests go green.
# canparse
