# Stage 1: SIMD filterbank

Baseline: `zita-reintegration` at `93f62e47b5adeee13ef32cf89571d539125998c0`.
Imported implementation: [upstream GuitarMidi-LV2](https://github.com/geraldmwangi/GuitarMidi-LV2/tree/3f498a5b98845d62767acf86d0d6a32a655ed0d0), particularly the SIMD filterbank changes in PR #30. Original upstream notices are retained in the imported headers and benchmark.

The 148 filters are processed in groups of four harmonics using NEON on AArch64, SSE2 on x86-64, or the upstream four-lane scalar fallback. The filter coefficients, rectification, row ordering and waveform capture semantics remain unchanged. The rolling buffer and 512-sample inference cadence remain in use; queue-slot writing and stamped results are deliberately deferred. The filterbank splits unsplit calls at row boundaries, and the optional filter output is bounded by the current host callback size. Resampled optional audio-output positioning is not redesigned in this stage.

The DSP callback uses scoped flush-to-zero (and DAZ on x86), restoring the host floating-point mode on return. The standalone benchmark permits FTZ on/off comparisons. Compiler contraction is disabled for the kernel and scalar reference with GCC/Clang to preserve the intended arithmetic order.

Native CI runs the existing window test plus scalar-reference and waveform checks at 0 and +6 dB, and an additional build of the test with optional audio output enabled. ARM64 is cross-compiled; hardware execution is separate.

## Benchmark on piStomp

The ARM64 development workflow uploads a separate `filterbank-bench-pistomp-*` artifact. Extract it, copy the executable to piStomp and run (no compiler required):

```sh
chmod +x filterbank_bench
./filterbank_bench --block 128 --hops 3000 --ftz
./filterbank_bench --block 96 --hops 3000 --ftz
./filterbank_bench --block 256 --hops 3000 --ftz
./filterbank_bench --block 128 --hops 3000 --burst-period 20
./filterbank_bench --block 128 --hops 3000 --burst-period 20 --ftz
```

This times only filterbank processing at 48 kHz, summing all partial chunks for each 256-sample analysis window. The optional budget is a fraction of the window period (5.33 ms), not a JACK callback deadline. It does not measure inference, resampling, MIDI emission or total guitar-to-MIDI latency. Compare on the same machine and settings; use the preserved Stage 0 plugin for real guitar and CPU comparisons. The benchmark is not installed with the LV2 bundle.

Native standalone target: configure with `-DBUILD_TOOLS=ON`, then build `filterbank_bench`. The usual project configure still requires the existing dependencies.
