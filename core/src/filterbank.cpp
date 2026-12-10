// SPDX-License-Identifier: GPL-3.0-or-later
// See LICENSE and LICENSING.md for scope and attribution.
// Adapted from upstream GuitarMidi-LV2 at 3f498a5b9884 (Tristan Tarrant's timing/SIMD contributions); upstream notices retained.
// filterbank.cpp
#include <guitarmidi/filterbank.hpp>
#include <guitarmidi/butterworth.hpp>
#include <guitarmidi/simd4.hpp>
#include <algorithm>
#include <complex>
#include <cmath>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
using namespace GuitarMidi;

namespace
{
    /**
     * One Transposed Direct Form II biquad section, four filters at a time.
     * The operation order is the scalar kernel's:
     *   y  = b0 * x + s1
     *   s1 = b1 * x - a1 * y + s2
     *   s2 = b2 * x - a2 * y
     * so the vector path reproduces the scalar results (no FMA contraction is
     * requested; see simd4.hpp).
     */
    inline simd4::v4 biquad_section(simd4::v4 x, simd4::v4 b0, simd4::v4 b1, simd4::v4 b2,
                                    simd4::v4 a1, simd4::v4 a2, simd4::v4 &s1, simd4::v4 &s2)
    {
        const simd4::v4 y = simd4::add(simd4::mul(b0, x), s1);
        s1 = simd4::add(simd4::sub(simd4::mul(b1, x), simd4::mul(a1, y)), s2);
        s2 = simd4::sub(simd4::mul(b2, x), simd4::mul(a2, y));
        return y;
    }
} // namespace

// Design and process a 4th-order Butterworth bandpass filter using Transposed Direct Form II.

void FilterBank::setup(std::map<unsigned, FilterRepresentation> filterreps,
                       int samplerate, int hostbuffer_size)
{
    m_hostbuffer_size = hostbuffer_size;

    for (auto &kv : filterreps)
    {
        const int fid = kv.second.filter_id;
        const double fc = kv.second.center_freq;
        const double bw = fc / Q_FACTOR;

        // The design works per filter; the coefficient arrays are
        // section-major, so scatter the two sections into them.
        float b0[NUM_SECTIONS], b1[NUM_SECTIONS], b2[NUM_SECTIONS];
        float a1[NUM_SECTIONS], a2[NUM_SECTIONS];
        design_butterworth_bandpass_N2(fc, bw, (double)samplerate,
                                       b0, b1, b2, a1, a2);
        for (int s = 0; s < NUM_SECTIONS; ++s)
        {
            m_b0[s][fid] = b0[s];
            m_b1[s][fid] = b1[s];
            m_b2[s][fid] = b2[s];
            m_a1[s][fid] = a1[s];
            m_a2[s][fid] = a2[s];
        }
    }

    reset();
}
void FilterBank::reset()
{
    m_current_buffer_offset = 0;
    std::memset(m_filterbankbuffer.audio_buffer_2D, 0,
                NUM_FILTERS * BUFFER_SIZE * sizeof(float));
    std::memset(m_s1, 0, sizeof(m_s1));
    std::memset(m_s2, 0, sizeof(m_s2));
    std::memset(m_filterwaveformbuffer.audio_buffer_2D, 0,
                NUM_FILTERS * WAVEFORM_SAMPLES * sizeof(float));
    m_waveform_sample_phase = 0;
    m_waveform_capture_column = 0;
}

void FilterBank::process(int nsamples, int pos)
{
    if (!m_input || nsamples <= 0 || pos < 0)
        return;

    // Unlike the new upstream queue-slot path, retain our rolling buffer and
    // support unsplit callers without discarding partial windows or samples.
    // The FretBoard still splits first so inference sees completed windows.
    int offset = 0;
    while (offset < nsamples)
    {
        const int count = std::min(nsamples - offset, samplesUntilWindowEnd());
        processChunk(count, pos + offset, pos + offset);
        offset += count;
    }
}

void FilterBank::processChunk(int nsamples, int pos, int output_pos)
{
    // Host-block index of this chunk in the filter output buffer. Only the
    // audio-output build reads it; the resampled path passes a different
    // value than the input offset.
    const int out_pos = output_pos >= 0 ? output_pos : pos;
    (void)out_pos;
#ifdef WITH_AUDIO_OUTPUT
    // Selection controls, read once per chunk: NULL ports (never connected,
    // or connected to NULL) select nothing and disable the output write.
    const int selectednote = m_note_select ? static_cast<int>(*m_note_select) : -1;
    const int selectedharmonic = m_harmonic_select ? static_cast<int>(*m_harmonic_select) : -1;
    // Frames of this chunk that land inside the host block (and through a
    // connected port). This used to be decided per filter and per sample.
    const int audio_frames =
        m_filter_output_buffer
            ? std::clamp(m_hostbuffer_size - out_pos, 0, nsamples)
            : 0;
#endif

    const float gain = powf(10.0f, (m_gain_db ? *m_gain_db : 0.0f) * 0.05f);
    const float *const input = m_input + pos;
    // Stage 1 retains the existing rolling buffer and inference interface.
    float *const out_base = m_filterbankbuffer.audio_buffer_2D;
    const int stride = m_filterbankbuffer.window_size;
    const int base = m_current_buffer_offset;

    // Waveform-visualization capture columns for this chunk, one per sample:
    // the visualization takes one column per filter every
    // WAVEFORM_CAPTURE_INTERVAL input samples. Computing them here keeps the
    // phase bookkeeping out of the per-filter loop below, which would
    // otherwise repeat it for every filter and sample.
    bool capture_any = false;
    for (int n = 0; n < nsamples; ++n)
    {
        m_waveform_sample_phase += WAVEFORM_SAMPLES;
        if (m_waveform_sample_phase >= WAVEFORM_CAPTURE_INTERVAL)
        {
            m_waveform_sample_phase -= WAVEFORM_CAPTURE_INTERVAL;
            m_capture_column[n] = static_cast<int16_t>(m_waveform_capture_column);
            m_waveform_capture_column = (m_waveform_capture_column + 1) % WAVEFORM_SAMPLES;
            capture_any = true;
        }
        else
        {
            m_capture_column[n] = -1;
        }
    }

    static_assert(NUM_FILTERS % simd4::lanes == 0,
                  "the filter bank is processed in groups of four filters");
    // The audio-output path sums one note's harmonics from one group, and a
    // group is exactly one note's harmonics.
    static_assert(NUM_HARMONICS == simd4::lanes,
                  "a filter group must be one note's harmonics");

    // Groups of four filters, sample loop innermost: the four filters' state
    // and coefficients live in registers for the whole chunk instead of being
    // loaded and stored once per filter and sample.
    for (int g = 0; g < NUM_FILTERS / simd4::lanes; ++g)
    {
        const int f = g * simd4::lanes;

        const simd4::v4 b0_0 = simd4::load(&m_b0[0][f]);
        const simd4::v4 b1_0 = simd4::load(&m_b1[0][f]);
        const simd4::v4 b2_0 = simd4::load(&m_b2[0][f]);
        const simd4::v4 a1_0 = simd4::load(&m_a1[0][f]);
        const simd4::v4 a2_0 = simd4::load(&m_a2[0][f]);
        const simd4::v4 b0_1 = simd4::load(&m_b0[1][f]);
        const simd4::v4 b1_1 = simd4::load(&m_b1[1][f]);
        const simd4::v4 b2_1 = simd4::load(&m_b2[1][f]);
        const simd4::v4 a1_1 = simd4::load(&m_a1[1][f]);
        const simd4::v4 a2_1 = simd4::load(&m_a2[1][f]);

        simd4::v4 s1_0 = simd4::load(&m_s1[0][f]);
        simd4::v4 s2_0 = simd4::load(&m_s2[0][f]);
        simd4::v4 s1_1 = simd4::load(&m_s1[1][f]);
        simd4::v4 s2_1 = simd4::load(&m_s2[1][f]);

        float *rows[simd4::lanes];
        float *waveform_rows[simd4::lanes];
        for (int l = 0; l < simd4::lanes; ++l)
        {
            rows[l] = out_base + (f + l) * stride + base;
            waveform_rows[l] = m_filterwaveformbuffer.audio_buffer_2D +
                               (f + l) * m_filterwaveformbuffer.window_size;
        }

#ifdef WITH_AUDIO_OUTPUT
        // A group is one note (four harmonics), so the selection is decided
        // once per group instead of once per filter and sample.
        const bool group_selected = selectedharmonic >= 0 && g == selectednote;
#endif

        for (int n = 0; n < nsamples; ++n)
        {
            // Every filter sees the same gained input sample.
            const float xf = gain * input[n];
            const simd4::v4 x = simd4::set1(xf);

            const simd4::v4 y0 = biquad_section(x, b0_0, b1_0, b2_0, a1_0, a2_0, s1_0, s2_0);
            const simd4::v4 y1 = biquad_section(y0, b0_1, b1_1, b2_1, a1_1, a2_1, s1_1, s2_1);

            const simd4::v4 rectified = simd4::abs(y1);
            simd4::store_rows(rows, n, rectified);

            if (capture_any)
            {
                const int column = m_capture_column[n];
                if (column >= 0)
                    for (int l = 0; l < simd4::lanes; ++l)
                        waveform_rows[l][column] = simd4::lane(rectified, l);
            }

#ifdef WITH_AUDIO_OUTPUT
            // The audio output for the selected filter, or the sum of the
            // selected note's harmonics (harmonic select 4).
            if (group_selected && n < audio_frames)
            {
                float *const filter_out = m_filter_output_buffer + out_pos + n;
                if (selectedharmonic < NUM_HARMONICS)
                    *filter_out = xf;
                else
                    *filter_out = simd4::ordered_sum(y1);
            }
#endif
        }

        simd4::store(&m_s1[0][f], s1_0);
        simd4::store(&m_s2[0][f], s2_0);
        simd4::store(&m_s1[1][f], s1_1);
        simd4::store(&m_s2[1][f], s2_1);
    }

    m_current_buffer_offset += nsamples;
    if (m_current_buffer_offset >= BUFFER_SIZE)
    {
        m_current_buffer_offset = 0;
    }
}
