// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Ken Spanks (original fork contributions)
// See LICENSE and LICENSING.md for scope and attribution.

#include <guitarmidi/filterbank.hpp>
#include <guitarmidi/butterworth.hpp>
#include <guitarmidi/fretboardrepresentation.hpp>
#include <guitarmidi/denormals.hpp>
#include <guitarmidi/simd4.hpp>
#include <guitarmidi/inference_window.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
using namespace GuitarMidi;
static void check(bool ok, const char* message) {
    if (!ok) { std::cerr << message << '\n'; std::abort(); }
}
static std::vector<float> run(const std::vector<int>& blocks, bool split) {
    FilterBank bank;
    std::map<unsigned, FilterRepresentation> reps;
    for (int f = 0; f < NUM_FILTERS; ++f)
        reps.emplace(f, FilterRepresentation{f, 100.0f + f * 10.0f});
    bank.setup(reps, NATIVE_SAMPLERATE, 512);
    float gain = 0;
    bank.setGain(&gain);
#ifdef WITH_AUDIO_OUTPUT
    float note = 0, harmonic = 0;
    std::vector<float> output(1024);
    bank.setNoteSelectControl(&note);
    bank.setHarmonicSelectControl(&harmonic);
    bank.setAudioOutputBuffer(output.data());
#endif
    InferenceWindow<BUFFER_SIZE> submission;
    std::vector<float> snapshots;
    int total = 0, submitted = 0;
    constexpr int length = 8192;
    for (size_t b = 0; total < length; ++b) {
        int n = std::min(blocks[b % blocks.size()], length - total);
        std::vector<float> input(n);
        for (int i = 0; i < n; ++i)
            input[i] = std::sin((total+i)*0.031f);
        bank.setInput(input.data());
        if (!split) {
            bank.process(n);
            total += n;
            check(bank.samplesUntilWindowEnd() == BUFFER_SIZE - total % BUFFER_SIZE, "unsplit offset");
            continue;
        }
        for (int pos = 0; pos < n;) {
            int count = std::min(n-pos, bank.samplesUntilWindowEnd());
            bank.process(count, pos);
            pos += count;
            total += count;
            check(bank.samplesUntilWindowEnd() == BUFFER_SIZE - total % BUFFER_SIZE, "window offset");
            bool submit = submission.advance(count);
            check(submit == (total % (2*BUFFER_SIZE) == 0), "submission cadence");
            if (submit) {
                ++submitted;
                auto buf = bank.get_buffer();
                snapshots.insert(snapshots.end(), buf.audio_buffer_2D,
                                 buf.audio_buffer_2D + NUM_FILTERS*BUFFER_SIZE);
            }
        }
    }
    if (split) check(submitted == length/(2*BUFFER_SIZE), "submission count");
    else {
        const auto buf = bank.get_buffer();
        snapshots.assign(buf.audio_buffer_2D, buf.audio_buffer_2D + NUM_FILTERS*BUFFER_SIZE);
    }
    bank.reset();
    submission.reset();
    check(bank.samplesUntilWindowEnd() == BUFFER_SIZE, "reset offset");
    auto buf = bank.get_buffer();
    check(std::all_of(buf.audio_buffer_2D, buf.audio_buffer_2D + NUM_FILTERS*BUFFER_SIZE,
                      [](float v){return v == 0;}), "reset contents");
    const auto waveform = bank.get_waveform_buffer();
    check(std::all_of(waveform.audio_buffer_2D,
                      waveform.audio_buffer_2D + NUM_FILTERS*FilterBank::WAVEFORM_SAMPLES,
                      [](float v){return v == 0;}), "reset waveform contents");
    check(!submission.advance(BUFFER_SIZE) && submission.advance(BUFFER_SIZE), "reset cadence");
    return snapshots;
}
// Independent sample-major scalar reference, following upstream's
// test_filterbank_frame.cpp. Verify the actual model's row ordering, the
// existing waveform capture phase and the complete two-section arithmetic.
static void checkScalarReference(float gainDb) {
    FretBoardRepresentation fretboard;
    const auto reps = fretboard.get_filterrepresentations();
    check(reps.size() == NUM_FILTERS, "unexpected filter count");
    struct Reference {
        float b0[2], b1[2], b2[2], a1[2], a2[2];
        float s1[2]{}, s2[2]{};
    };
    std::vector<Reference> scalar(NUM_FILTERS);
    for (const auto& entry : reps) {
        const int f = entry.second.filter_id;
        const double fc = entry.second.center_freq;
        auto& r = scalar[f];
        design_butterworth_bandpass_N2(fc, fc / Q_FACTOR, NATIVE_SAMPLERATE,
                                       r.b0, r.b1, r.b2, r.a1, r.a2);
    }
    FilterBank bank;
    bank.setup(reps, NATIVE_SAMPLERATE, 512);
    bank.setGain(&gainDb);
    constexpr int hops = 32;
    constexpr int total = hops * BUFFER_SIZE;
    constexpr int captureInterval = NATIVE_SAMPLERATE / 20;
    constexpr int waveformSize = FilterBank::WAVEFORM_SAMPLES;
    std::vector<float> signal(total);
    for (int n = 0; n < total; ++n) {
        const double t = double(n) / NATIVE_SAMPLERATE;
        signal[n] = n >= total*3/4 ? 0.0f :
            float(0.3 * std::exp(-t/0.15) *
                  (std::sin(2*M_PI*82.0*t) + 0.5*std::sin(2*M_PI*392.0*t)));
    }
    std::vector<float> expected(NUM_FILTERS*BUFFER_SIZE);
    std::vector<float> expectedWaveform(NUM_FILTERS*waveformSize, 0.0f);
    const float gain = powf(10.0f, gainDb*0.05f);
    int phase = 0, column = 0, patternIndex = 0;
    const int pattern[] = {1, 7, 33, 97, 211, 64, 128};
    float worst = 0.0f;
    bank.setInput(signal.data());
    for (int hop = 0; hop < hops; ++hop) {
        const int start = hop*BUFFER_SIZE;
        for (int n = 0; n < BUFFER_SIZE; ++n) {
            const float x = gain * signal[start+n];
            phase += waveformSize;
            const bool capture = phase >= captureInterval;
            if (capture) phase -= captureInterval;
            for (int f = 0; f < NUM_FILTERS; ++f) {
                auto& r = scalar[f];
                const float y0 = r.b0[0]*x + r.s1[0];
                r.s1[0] = r.b1[0]*x - r.a1[0]*y0 + r.s2[0];
                r.s2[0] = r.b2[0]*x - r.a2[0]*y0;
                const float y1 = r.b0[1]*y0 + r.s1[1];
                r.s1[1] = r.b1[1]*y0 - r.a1[1]*y1 + r.s2[1];
                r.s2[1] = r.b2[1]*y0 - r.a2[1]*y1;
                expected[f*BUFFER_SIZE+n] = std::fabs(y1);
                if (capture) expectedWaveform[f*waveformSize+column] = std::fabs(y1);
            }
            if (capture) column = (column+1)%waveformSize;
        }
        for (int n = 0; n < BUFFER_SIZE;) {
            const int count = std::min(BUFFER_SIZE-n, pattern[patternIndex++%7]);
            bank.process(count, start+n);
            n += count;
        }
        const auto actual = bank.get_buffer();
        const auto waveform = bank.get_waveform_buffer();
        for (size_t i = 0; i < expected.size(); ++i) {
            const float v = actual.audio_buffer_2D[i];
            check(std::isfinite(v), "non-finite SIMD output");
            worst = std::max(worst, std::abs(v-expected[i]));
        }
        for (size_t i = 0; i < expectedWaveform.size(); ++i) {
            const float v = waveform.audio_buffer_2D[i];
            check(std::isfinite(v), "non-finite waveform output");
            worst = std::max(worst, std::abs(v-expectedWaveform[i]));
        }
    }
    std::cout << "Scalar reference vs SIMD at gain " << gainDb
              << " dB: max absolute difference " << worst << '\n';
    check(worst <= 2e-4f, "scalar/SIMD mismatch");
}

static void checkDenormalScope() {
#if defined(__aarch64__)
    uint64_t before, inside, after;
    __asm__ volatile("mrs %0, fpcr" : "=r"(before));
    {
        const ScopedFlushToZero scope;
        __asm__ volatile("mrs %0, fpcr" : "=r"(inside));
        check((inside & (uint64_t{1} << 24)) != 0, "FTZ not enabled");
    }
    __asm__ volatile("mrs %0, fpcr" : "=r"(after));
    check(before == after, "FPCR not restored");
#elif defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    const unsigned before = _mm_getcsr();
    {
        const ScopedFlushToZero scope;
        check((_mm_getcsr() & 0x8040u) == 0x8040u, "FTZ/DAZ not enabled");
    }
    check((_mm_getcsr() & 0x8040u) == (before & 0x8040u), "MXCSR mode not restored");
#endif
}

#ifdef WITH_AUDIO_OUTPUT
static void checkAudioOutput() {
    FilterBank bank;
    FretBoardRepresentation fretboard;
    bank.setup(fretboard.get_filterrepresentations(), NATIVE_SAMPLERATE, 96);
    float gain = 0.0f, note = 0.0f, harmonic = 0.0f;
    std::vector<float> input(160, 0.25f), output(98, -99.0f);
    bank.setGain(&gain);
    bank.setInput(input.data());
    bank.setNoteSelectControl(&note);
    bank.setHarmonicSelectControl(&harmonic);
    bank.setAudioOutputBuffer(output.data()+1);
    bank.setHostBlockSize(96);
    bank.process(160); // Optional output must not run beyond the host port.
    check(output.front() == -99.0f && output.back() == -99.0f, "audio port guard overwritten");
    for (int i = 1; i <= 96; ++i)
        check(output[i] == 0.25f, "selected filter passthrough mismatch");
    bank.setAudioOutputBuffer(nullptr);
    bank.setNoteSelectControl(nullptr);
    bank.setHarmonicSelectControl(nullptr);
    bank.process(160); // Unconnected optional ports must be safe.
}
#endif

int main() {
    checkDenormalScope();
    checkScalarReference(0.0f);
    checkScalarReference(6.0f);
#ifdef WITH_AUDIO_OUTPUT
    checkAudioOutput();
#endif
    const auto reference = run({256}, true);
    for (const auto& blocks : std::vector<std::vector<int>>{{32},{64},{96},{128},{480},{512},{1,97,480,17,256,511}}) {
        const auto actual = run(blocks, true);
        check(actual.size() == reference.size(), "snapshot count");
        for (size_t i = 0; i < actual.size(); ++i)
            check(std::isfinite(actual[i]) && std::abs(actual[i]-reference[i]) <= 1e-6f, "window data differs by host block size");
        const auto unsplit = run(blocks, false);
        check(std::equal(unsplit.begin(), unsplit.end(),
                         reference.end()-NUM_FILTERS*BUFFER_SIZE),
              "unsplit final window differs");
    }
    std::cout << "Filterbank window regression passed\n";
}
