// Program.cs -- YOUR IMPLEMENTATION GOES HERE (step 23).
// Reference: solutions/csharp/Program.cs

using System.Text;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using CanParse;

// TODO(step 23): use BenchmarkDotNet. Do NOT hand-roll Stopwatch timing on a
// JIT'd runtime -- you will measure tier-0 code or a cold cache and report a
// number that is wrong by 10x. BDN handles warmup, tiering, and statistics.
//
// Attributes you want on the class:
//   [MemoryDiagnoser]  -> allocations appear in the results table. If your
//                         "no allocation on the hot path" claim from step 20
//                         is true, the batched benchmarks report 0 B. If they
//                         do not, find out why -- that is a real finding
//                         either way.
//   [SimpleJob(warmupCount: 3, iterationCount: 10)]
//   [Params(1_000, 100_000)] on an N field -> shows whether the per-frame
//                         overhead is constant or scales, which is the whole
//                         question.
//
// TODO(step 23): [GlobalSetup] builds the synthetic stream once, outside the
// measured region. Same "tIIILDD...\r" shape as bench_native.c so the numbers
// are comparable.
//
// TODO(step 23): four benchmarks, the same pairs as the Python side:
//   ParsePerFrame   -- one P/Invoke per frame
//   ParseBatched    -- one P/Invoke total   [Baseline = true]
//   DecodePerFrame  -- one P/Invoke per frame
//   DecodeBatched   -- one P/Invoke total
//
// TODO(step 23): after you have a results table, run the extra experiment.
// Comment out [SuppressGCTransition] in NativeMethods.cs, re-run, record the
// delta. You have now isolated the GC mode-switch cost specifically, separate
// from marshalling and from the call itself. That number is genuinely
// interesting and almost nobody measures it -- it is a good candidate for the
// most novel line in your writeup.

public static class Program
{
    public static void Main(string[] args)
    {
        // TODO(step 23): print CanParser.Version, then BenchmarkRunner.Run<...>()
        Console.WriteLine("TODO(step 23): implement the benchmark");
    }
}
