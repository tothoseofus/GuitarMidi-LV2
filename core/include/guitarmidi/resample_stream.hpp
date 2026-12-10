// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Ken Spanks (original fork contributions)
// See LICENSE and LICENSING.md for scope and attribution.

#pragma once
#include <zita-resampler/resampler.h>
#include <cstdint>

namespace GuitarMidi
{
// Match upstream's mono, half-length-16 setup and documented zero prefill.
inline bool initializeResampler(Resampler& state, unsigned input_rate,
                                unsigned output_rate)
{
    if (!input_rate || !output_rate ||
        state.setup(input_rate, output_rate, 1, 16) != 0)
        return false;
    state.inp_count = state.inpsize() / 2 - 1;
    state.inp_data = nullptr;
    state.out_count = 999999;
    state.out_data = nullptr;
    return state.process() == 0 && state.inp_count == 0;
}

// Shared allocation-free streaming driver. The caller owns the state and
// fixed-size scratch. Report cumulative host input consumption to preserve
// the fork's current MIDI timestamp convention.
template<class OutputFn>
bool resampleStreamingBlock(
    Resampler& state,
    const float* input,
    std::uint32_t input_frames,
    float* scratch,
    std::uint32_t scratch_capacity,
    OutputFn&& on_output)
{
    if (!scratch || !scratch_capacity || (!input && input_frames))
        return false;
    if (!input_frames)
        return true;

    // Zita's API takes a mutable pointer but does not modify input samples.
    state.inp_data = const_cast<float*>(input);
    state.inp_count = input_frames;
    do
    {
        const auto before = state.inp_count;
        state.out_data = scratch;
        state.out_count = scratch_capacity;
        if (state.process() != 0)
            return false;

        const auto produced = scratch_capacity - state.out_count;
        const auto consumed = input_frames - state.inp_count;
        if (produced && !on_output(scratch, produced, consumed))
            return false;

        if (before == state.inp_count && produced == 0)
            return state.inp_count == 0; // No progress: never spin.
        // Drain output still available after the final input sample if the
        // preceding call filled the scratch buffer.
    } while (state.inp_count || state.out_count == 0);
    return true;
}
}
