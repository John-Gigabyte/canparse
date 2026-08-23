using System.Text;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using CanParse;

// The experiment: identical decoding work, different numbers of
// managed->native transitions. Report ns/frame for each and the delta
// against bench_native's pure-C figure.
[MemoryDiagnoser]
[SimpleJob(warmupCount: 3, iterationCount: 10)]
public class InteropBench
{
    [Params(1_000, 100_000)]
    public int N;

    private byte[] _stream = null!;
    private CanFrame[] _frames = null!;
    private double[] _out = null!;
    private CanSignal _sig;

    [GlobalSetup]
    public void Setup()
    {
        var sb = new StringBuilder(N * 22);
        for (int i = 0; i < N; i++)
            sb.Append($"t{0x100 + (i & 0xFF):X3}8{(ulong)i * 0x0102030405060708UL:X16}\r");
        _stream = Encoding.ASCII.GetBytes(sb.ToString());

        _frames = new CanFrame[N];
        _out = new double[N];
        _sig = new CanSignal(0, 16, Endianness.Little, false, 0.1, -40.0);

        CanParser.ParseStream(_stream, _frames, out _);
    }

    [Benchmark(Description = "Parse: one P/Invoke per frame")]
    public int ParsePerFrame()
    {
        int off = 0, count = 0;
        var span = _stream.AsSpan();
        while (off < span.Length)
        {
            try { off += CanParser.ParseSlcan(span[off..], out _frames[count]); count++; }
            catch (CanParseException) { break; }
        }
        return count;
    }

    [Benchmark(Baseline = true, Description = "Parse: one P/Invoke, batched")]
    public int ParseBatched()
        => CanParser.ParseStream(_stream, _frames, out _);

    [Benchmark(Description = "Decode: one P/Invoke per frame")]
    public void DecodePerFrame()
    {
        for (int i = 0; i < _frames.Length; i++)
            _out[i] = CanParser.Decode(_frames[i], _sig);
    }

    [Benchmark(Description = "Decode: one P/Invoke, batched")]
    public void DecodeBatched()
        => CanParser.DecodeSeries(_frames, _sig, _out);
}

public static class Program
{
    public static void Main(string[] args)
    {
        Console.WriteLine($"libcanparse {CanParser.Version}");
        BenchmarkRunner.Run<InteropBench>();
    }
}
