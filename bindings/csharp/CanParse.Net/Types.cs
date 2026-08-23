// Types.cs -- YOUR IMPLEMENTATION GOES HERE (step 18).
// Reference: solutions/csharp/Types.cs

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

// TODO(step 18): make this an exact mirror of canp_frame.
//
// [StructLayout(LayoutKind.Sequential, Size = 80)] and `unsafe struct`, with
// a `private fixed byte _data[64]` inline buffer. The fixed buffer is why the
// csproj needs AllowUnsafeBlocks.
//
// The word to understand here is BLITTABLE: a type whose managed and native
// representations are byte-identical, so the runtime passes a pointer instead
// of copying and converting. Get it wrong and everything still works -- just
// with a hidden per-call copy that will quietly dominate the measurements you
// are about to take.
//
// `bool` is the classic trap: 1 byte in C, marshals as 4 by default. That is
// exactly why CanSignal below uses `byte IsSigned` rather than `bool`.
//
// Also add:
//   - IsExtended / IsRemote convenience properties over Flags
//   - a Span<byte> Payload property over the fixed buffer (zero copy --
//     use a fixed block and `new Span<byte>(p, Dlc)`)
//   - SetPayload(ReadOnlySpan<byte>) with a length check
//   - ToString() worth reading in a debugger
//
// Checkpoint: sizeof(CanFrame) == 80 inside an unsafe context.
public struct CanFrame
{
    public const int MaxPayload = 64;

    // TODO(step 18): fields, in order:
    //   uint Id; byte Dlc; CanFlags Flags; ushort _reserved;
    //   ulong TimestampNs; fixed byte _data[MaxPayload];
}

// TODO(step 18): exact mirror of canp_signal, 24 bytes.
//   ushort StartBit; ushort BitLength; Endianness Endianness; byte IsSigned;
//   ushort _reserved; double Scale; double Offset;
// Give it a constructor taking (startBit, bitLength, endianness, isSigned,
// scale, offset) with sensible defaults.
public struct CanSignal
{
}

public sealed class CanParseException : Exception
{
    public int Status { get; }

    // TODO(step 18): format the message from the native status string.
    internal CanParseException(int status, string message)
        : base($"canparse: {message} (status {status})") => Status = status;
}
