// CanParser.cs -- YOUR IMPLEMENTATION GOES HERE (step 20).
// Reference: solutions/csharp/CanParser.cs

using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace CanParse;

/// <summary>
/// Managed facade over libcanparse.
///
/// TODO(step 20): the design rule for everything in this class is NO
/// ALLOCATION ON THE HOT PATH. Callers supply the destination Span; you never
/// `new` an array inside a parse or decode call. Done right, a caller can
/// `stackalloc CanFrame[256]` and touch the GC heap exactly zero times --
/// and [MemoryDiagnoser] in step 23 will prove it, or prove you wrong.
/// </summary>
public static unsafe class CanParser
{
    // TODO(step 20): Version property via Marshal.PtrToStringAnsi.

    // TODO(step 20): static constructor that asserts sizeof(CanFrame) matches
    // NativeMethods.SizeofFrame(), and likewise for CanSignal. Same guard as
    // the Python side, same reason: catch layout drift at type-init instead
    // of corrupting memory later.

    // TODO(step 20): private Check(int status) that maps nonzero to
    // CanParseException, pulling the message from StatusString. Mark it
    // AggressiveInlining -- it is on every call path.

    // ------------------------------------------------------------ parsing

    // TODO(step 20): ParseSlcan(ReadOnlySpan<byte> buffer, out CanFrame frame)
    //   -> returns bytes consumed
    //
    // Use a `fixed` block to pin the span while native code reads it. Note
    // you cannot use `out` parameters directly inside fixed blocks in the way
    // you might expect -- take a local CanFrame, pass &local, assign the out
    // parameter afterward.

    // TODO(step 20): ParseStream(ReadOnlySpan<byte> buffer,
    //                            Span<CanFrame> destination,
    //                            out int consumed)
    //   -> returns frames written
    //
    // This is the batched entry point and the one that matters for the
    // benchmark. Two fixed blocks, nested.

    // TODO(step 20): ParseSocketCan(ReadOnlySpan<byte>, out CanFrame)

    // ----------------------------------------------------------- decoding

    // TODO(step 20): ExtractRaw(in CanFrame, in CanSignal) -> ulong
    // TODO(step 20): Decode(in CanFrame, in CanSignal) -> double
    //
    // `in` parameters can be pinned with `fixed (CanFrame* p = &frame)`.

    // TODO(step 20): DecodeMany(in CanFrame frame,
    //                           ReadOnlySpan<CanSignal> signals,
    //                           Span<double> destination)

    // TODO(step 20): DecodeSeries(ReadOnlySpan<CanFrame> frames,
    //                             in CanSignal signal,
    //                             Span<double> destination)
    //
    // Identical work to a loop over Decode, N-1 fewer transitions. This pair
    // is the whole experiment -- keep both, benchmark both.
    //
    // Validate destination.Length >= the input length and throw
    // ArgumentException rather than letting native code write past the end.
}
