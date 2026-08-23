using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace CanParse;

/// <summary>
/// Managed facade over libcanparse. All methods are allocation-free on the
/// hot path: callers supply the destination <see cref="Span{T}"/>, so frames
/// can be parsed into a pooled buffer and never touch the GC heap.
/// </summary>
public static unsafe class CanParser
{
    public static string Version =>
        Marshal.PtrToStringAnsi(NativeMethods.VersionString()) ?? "unknown";

    static CanParser()
    {
        // Catch struct-layout drift at type-init instead of corrupting memory.
        if ((int)NativeMethods.SizeofFrame() != sizeof(CanFrame))
            throw new InvalidOperationException(
                $"ABI mismatch: managed CanFrame is {sizeof(CanFrame)} bytes, " +
                $"native is {NativeMethods.SizeofFrame()}.");
        if ((int)NativeMethods.SizeofSignal() != sizeof(CanSignal))
            throw new InvalidOperationException("ABI mismatch on CanSignal.");
    }

    [MethodImpl(MethodImplOptions.AggressiveInlining)]
    private static void Check(int status)
    {
        if (status != 0)
        {
            var msg = Marshal.PtrToStringAnsi(NativeMethods.StatusString(status))
                      ?? "unknown error";
            throw new CanParseException(status, msg);
        }
    }

    // ------------------------------------------------------------ parsing

    /// <summary>Parses a single SLCAN line. Returns bytes consumed.</summary>
    public static int ParseSlcan(ReadOnlySpan<byte> buffer, out CanFrame frame)
    {
        nuint consumed;
        CanFrame f;
        fixed (byte* p = buffer)
        {
            Check(NativeMethods.ParseSlcan(p, (nuint)buffer.Length, &f, &consumed));
        }
        frame = f;
        return (int)consumed;
    }

    /// <summary>
    /// Drains an SLCAN stream into <paramref name="destination"/> in a single
    /// native transition. Malformed lines are skipped; a partial trailing
    /// frame is left unconsumed so the caller can prepend it to the next read.
    /// </summary>
    /// <returns>Number of frames written.</returns>
    public static int ParseStream(ReadOnlySpan<byte> buffer,
                                  Span<CanFrame> destination,
                                  out int consumed)
    {
        nuint n, used;
        fixed (byte* pb = buffer)
        fixed (CanFrame* pf = destination)
        {
            Check(NativeMethods.ParseSlcanBatch(pb, (nuint)buffer.Length, pf,
                                                (nuint)destination.Length,
                                                &n, &used));
        }
        consumed = (int)used;
        return (int)n;
    }

    /// <summary>Parses one 16-byte Linux SocketCAN <c>struct can_frame</c>.</summary>
    public static int ParseSocketCan(ReadOnlySpan<byte> buffer, out CanFrame frame)
    {
        nuint consumed;
        CanFrame f;
        fixed (byte* p = buffer)
        {
            Check(NativeMethods.ParseSocketCan(p, (nuint)buffer.Length, &f, &consumed));
        }
        frame = f;
        return (int)consumed;
    }

    // ----------------------------------------------------------- decoding

    public static ulong ExtractRaw(in CanFrame frame, in CanSignal signal)
    {
        ulong raw;
        fixed (CanFrame* pf = &frame)
        fixed (CanSignal* ps = &signal)
        {
            Check(NativeMethods.ExtractRaw(pf, ps, &raw));
        }
        return raw;
    }

    public static double Decode(in CanFrame frame, in CanSignal signal)
    {
        double value;
        fixed (CanFrame* pf = &frame)
        fixed (CanSignal* ps = &signal)
        {
            Check(NativeMethods.ExtractSignal(pf, ps, &value));
        }
        return value;
    }

    /// <summary>Decodes every signal of one frame in a single transition.</summary>
    public static void DecodeMany(in CanFrame frame,
                                  ReadOnlySpan<CanSignal> signals,
                                  Span<double> destination)
    {
        if (destination.Length < signals.Length)
            throw new ArgumentException("destination too small", nameof(destination));
        fixed (CanFrame* pf = &frame)
        fixed (CanSignal* ps = signals)
        fixed (double* pd = destination)
        {
            Check(NativeMethods.ExtractSignals(pf, ps, (nuint)signals.Length, pd));
        }
    }

    /// <summary>
    /// Decodes one signal across many frames -- one column of a time series.
    /// This is the shape to benchmark against a per-frame <see cref="Decode"/>
    /// loop: identical work, N-1 fewer managed/native transitions.
    /// </summary>
    public static void DecodeSeries(ReadOnlySpan<CanFrame> frames,
                                    in CanSignal signal,
                                    Span<double> destination)
    {
        if (destination.Length < frames.Length)
            throw new ArgumentException("destination too small", nameof(destination));
        fixed (CanFrame* pf = frames)
        fixed (CanSignal* ps = &signal)
        fixed (double* pd = destination)
        {
            Check(NativeMethods.ExtractSignalSeries(pf, (nuint)frames.Length, ps, pd));
        }
    }
}
