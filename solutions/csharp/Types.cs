using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace CanParse;

[Flags]
public enum CanFlags : byte
{
    None     = 0x00,
    Extended = 0x01,
    Rtr      = 0x02,
    Fd       = 0x04,
    Brs      = 0x08,
}

public enum Endianness : byte
{
    /// <summary>"Intel": StartBit is the LSB position.</summary>
    Little = 0,
    /// <summary>"Motorola": StartBit is the MSB, sawtooth numbering.</summary>
    Big = 1,
}

/// <summary>
/// Exact mirror of <c>canp_frame</c> (80 bytes). Blittable by design: it can
/// be passed to native code, stored in a <see cref="Span{T}"/>, or pooled in
/// an array without any per-frame allocation or marshalling copy.
/// </summary>
[StructLayout(LayoutKind.Sequential, Size = 80)]
public unsafe struct CanFrame
{
    public const int MaxPayload = 64;

    public uint  Id;
    public byte  Dlc;
    public CanFlags Flags;
    private ushort _reserved;
    public ulong TimestampNs;
    private fixed byte _data[MaxPayload];

    public readonly bool IsExtended => (Flags & CanFlags.Extended) != 0;
    public readonly bool IsRemote   => (Flags & CanFlags.Rtr) != 0;

    /// <summary>Zero-copy view of the payload. Valid while the frame lives.</summary>
    [MethodImpl(MethodImplOptions.AggressiveInlining)]
    public Span<byte> Payload
    {
        get
        {
            fixed (byte* p = _data) return new Span<byte>(p, Dlc);
        }
    }

    public void SetPayload(ReadOnlySpan<byte> source)
    {
        if (source.Length > MaxPayload)
            throw new ArgumentOutOfRangeException(nameof(source));
        fixed (byte* p = _data) source.CopyTo(new Span<byte>(p, MaxPayload));
        Dlc = (byte)source.Length;
    }

    public override string ToString()
        => $"0x{Id:X}  [{Dlc}]  {Convert.ToHexString(Payload)}";
}

/// <summary>
/// Exact mirror of <c>canp_signal</c> (24 bytes).
/// Physical value = raw * <see cref="Scale"/> + <see cref="Offset"/>.
/// </summary>
[StructLayout(LayoutKind.Sequential, Size = 24)]
public struct CanSignal
{
    public ushort StartBit;
    public ushort BitLength;
    public Endianness Endianness;
    public byte IsSigned;
    private ushort _reserved;
    public double Scale;
    public double Offset;

    public CanSignal(ushort startBit, ushort bitLength,
                     Endianness endianness = Endianness.Little,
                     bool isSigned = false,
                     double scale = 1.0, double offset = 0.0)
    {
        StartBit = startBit;
        BitLength = bitLength;
        Endianness = endianness;
        IsSigned = isSigned ? (byte)1 : (byte)0;
        _reserved = 0;
        Scale = scale;
        Offset = offset;
    }
}

public sealed class CanParseException : Exception
{
    public int Status { get; }

    internal CanParseException(int status, string message)
        : base($"canparse: {message} (status {status})") => Status = status;
}
