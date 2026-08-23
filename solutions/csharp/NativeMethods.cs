using System.Reflection;
using System.Runtime.InteropServices;

namespace CanParse;

/// <summary>
/// Raw interop surface. Everything is [LibraryImport] (source-generated
/// stubs, no runtime marshalling IL) and every parameter is blittable, so
/// these calls compile down to little more than a direct native call.
///
/// [SuppressGCTransition] is applied to the short, non-blocking, non-callback
/// functions only. It skips the cooperative-to-preemptive GC mode switch,
/// which is a meaningful fraction of the cost of a sub-microsecond call --
/// and a good thing to toggle when benchmarking.
/// </summary>
internal static unsafe partial class NativeMethods
{
    private const string Lib = "canparse";

    static NativeMethods()
    {
        NativeLibrary.SetDllImportResolver(
            Assembly.GetExecutingAssembly(),
            static (name, asm, path) =>
            {
                if (name != Lib) return IntPtr.Zero;
                var over = Environment.GetEnvironmentVariable("CANPARSE_LIBRARY");
                if (!string.IsNullOrEmpty(over) && NativeLibrary.TryLoad(over, out var h))
                    return h;
                return IntPtr.Zero;   // fall through to the default probing
            });
    }

    [LibraryImport(Lib, EntryPoint = "canp_version_string")]
    internal static partial IntPtr VersionString();

    [LibraryImport(Lib, EntryPoint = "canp_status_string")]
    internal static partial IntPtr StatusString(int status);

    [LibraryImport(Lib, EntryPoint = "canp_sizeof_frame")]
    [SuppressGCTransition]
    internal static partial nuint SizeofFrame();

    [LibraryImport(Lib, EntryPoint = "canp_sizeof_signal")]
    [SuppressGCTransition]
    internal static partial nuint SizeofSignal();

    [LibraryImport(Lib, EntryPoint = "canp_parse_slcan")]
    [SuppressGCTransition]
    internal static partial int ParseSlcan(byte* buf, nuint len,
                                           CanFrame* outFrame, nuint* consumed);

    [LibraryImport(Lib, EntryPoint = "canp_parse_slcan_batch")]
    internal static partial int ParseSlcanBatch(byte* buf, nuint len,
                                                CanFrame* outFrames, nuint cap,
                                                nuint* nParsed, nuint* consumed);

    [LibraryImport(Lib, EntryPoint = "canp_parse_socketcan")]
    [SuppressGCTransition]
    internal static partial int ParseSocketCan(byte* buf, nuint len,
                                               CanFrame* outFrame, nuint* consumed);

    [LibraryImport(Lib, EntryPoint = "canp_extract_raw")]
    [SuppressGCTransition]
    internal static partial int ExtractRaw(CanFrame* frame, CanSignal* sig,
                                           ulong* outRaw);

    [LibraryImport(Lib, EntryPoint = "canp_extract_signal")]
    [SuppressGCTransition]
    internal static partial int ExtractSignal(CanFrame* frame, CanSignal* sig,
                                              double* outValue);

    [LibraryImport(Lib, EntryPoint = "canp_extract_signals")]
    internal static partial int ExtractSignals(CanFrame* frame, CanSignal* sigs,
                                               nuint n, double* outValues);

    [LibraryImport(Lib, EntryPoint = "canp_extract_signal_series")]
    internal static partial int ExtractSignalSeries(CanFrame* frames, nuint n,
                                                    CanSignal* sig,
                                                    double* outValues);
}
