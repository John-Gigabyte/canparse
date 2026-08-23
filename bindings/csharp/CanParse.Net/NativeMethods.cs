// NativeMethods.cs -- YOUR IMPLEMENTATION GOES HERE (step 19).
// Reference: solutions/csharp/NativeMethods.cs

using System.Reflection;
using System.Runtime.InteropServices;

namespace CanParse;

/// <summary>
/// Raw interop surface. Nothing outside this assembly should see it.
/// </summary>
internal static unsafe partial class NativeMethods
{
    private const string Lib = "canparse";

    // TODO(step 19): register a DllImportResolver in a static constructor
    // that honours the CANPARSE_LIBRARY environment variable, mirroring what
    // the Python side does in _load(). Return IntPtr.Zero to fall through to
    // the runtime's default probing.

    // TODO(step 19): declare every function with [LibraryImport], NOT
    // [DllImport].
    //
    // Why it matters: LibraryImport is a source generator. It emits the
    // marshalling stubs at compile time and REFUSES TO COMPILE a signature
    // that is not blittable. That turns a silent runtime performance mystery
    // into a build error you cannot ignore. Keep TreatWarningsAsErrors on in
    // the csproj so the generator's diagnostics are fatal.
    //
    // The class must be `partial` for the generator to extend it.
    //
    // Worked example:
    //
    //     [LibraryImport(Lib, EntryPoint = "canp_parse_slcan")]
    //     [SuppressGCTransition]
    //     internal static partial int ParseSlcan(byte* buf, nuint len,
    //                                            CanFrame* outFrame,
    //                                            nuint* consumed);
    //
    // Use nuint for size_t and raw pointers for out-parameters -- both are
    // blittable, so the generated stub is close to a bare native call.
    //
    // TODO(step 19): apply [SuppressGCTransition] to the SHORT functions only.
    //
    // It skips the cooperative-to-preemptive GC mode switch, which is a real
    // fraction of the cost of a sub-microsecond call. It is only safe when
    // the callee is fast, never blocks, never calls back into managed code,
    // and never triggers a GC. Violate that and you get a hang, not an
    // exception.
    //
    // So: yes on the single-frame parse/extract functions and the sizeof
    // accessors. NO on the batch functions -- they can run arbitrarily long.
    //
    // You will toggle this attribute in step 23 to isolate the GC
    // mode-switch cost on its own, so keep it easy to comment out.
    //
    // Functions to declare:
    //   canp_version_string       -> IntPtr
    //   canp_status_string        -> IntPtr
    //   canp_sizeof_frame         -> nuint
    //   canp_sizeof_signal        -> nuint
    //   canp_parse_slcan
    //   canp_parse_slcan_batch
    //   canp_parse_socketcan
    //   canp_extract_raw
    //   canp_extract_signal
    //   canp_extract_signals
    //   canp_extract_signal_series
}
