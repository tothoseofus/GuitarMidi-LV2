#pragma once
/* GuitarMidi-LV2 Library
 * Copyright (C) 2022 Gerald Mwangi
 * Copyright (C) 2026 Ken Spanks (original fork contributions)
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Converted from LGPL-2.0-or-later under LGPL v2 section 3.
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed WITHOUT ANY WARRANTY; see the GNU General
 * Public License for details. See LICENSE in the repository or
 * https://www.gnu.org/licenses/.
 */
#include <cstdint>
#include <vector>
#include <map>
#include <memory>
#include <guitarmidi/common.hpp>
using namespace std;
#define NUM_FILTERS     (NUM_NOTES * NUM_HARMONICS)
#define NUM_SECTIONS    2      // = N (LP prototype order). BP order = 2*N = 4.
namespace GuitarMidi{

    /**
    * The FilterBank class manages a collection of Filter objects and is set up based on a provided map of filter representations.
    * It contains one 2D audio buffer that holds the output of all the filters in the bank in which each row corresponds to the output of a single filter.
    * This buffer is then used in noteinferencer to infer the played notes based on the output of the filters in the filter bank.
    *  * Difference equation direct form II implementation of the filters in the filter bank:
 * d1[n]=v[n-1]
 * d2[n]=v[n-2]
 *  v[n] =         x[n] - (a1/a0)*d1[n] - (a2/a0)*d2[n]
 *  y(n) = (b0/a0)*v[n] + (b1/a0)*d1[n] + (b2/a0)*d2[n]
    */
    class FilterBank{

        private:
           
            AudioBuffer2D m_filterbankbuffer; //number of filters x buffersize
            AudioBuffer2D m_filterwaveformbuffer;
            // Section-major, filter-minor layout, as in upstream: four
            // adjacent filters are one note's four harmonics.
            alignas(16) float m_b0[NUM_SECTIONS][NUM_FILTERS]{};
            alignas(16) float m_b1[NUM_SECTIONS][NUM_FILTERS]{};
            alignas(16) float m_b2[NUM_SECTIONS][NUM_FILTERS]{};
            alignas(16) float m_a1[NUM_SECTIONS][NUM_FILTERS]{};
            alignas(16) float m_a2[NUM_SECTIONS][NUM_FILTERS]{};
            alignas(16) float m_s1[NUM_SECTIONS][NUM_FILTERS]{};
            alignas(16) float m_s2[NUM_SECTIONS][NUM_FILTERS]{};
            int16_t m_capture_column[BUFFER_SIZE];
            const float *m_input = nullptr;
            float *m_gain_db = nullptr;
            int m_hostbuffer_size = 0;
            int m_current_buffer_offset;
            // A chunk never crosses a row boundary. process() splits larger
            // calls to preserve the existing rolling-window semantics.
            void processChunk(int nsamples, int pos, int output_pos);
            uint32_t m_waveform_sample_phase = 0;
            uint32_t m_waveform_capture_column = 0;
            static constexpr uint32_t WAVEFORM_CAPTURE_INTERVAL = NATIVE_SAMPLERATE / 20;
            #ifdef WITH_AUDIO_OUTPUT
            float *m_filter_output_buffer = nullptr;
            float *m_note_select = nullptr;
            float *m_harmonic_select = nullptr;
            #endif
            public:
            static constexpr uint32_t WAVEFORM_SAMPLES = 64;

            /** Allocates and initializes the filter-bank output buffer. */
            FilterBank(){
                // Allocate the 2D audio buffer (num_filters x window_size)
                m_filterbankbuffer.num_filters = NUM_FILTERS;
                m_filterbankbuffer.window_size = BUFFER_SIZE;
                m_filterbankbuffer.audio_buffer_2D = new float[NUM_FILTERS * m_filterbankbuffer.window_size];
                m_filterwaveformbuffer.num_filters = NUM_FILTERS;
                m_filterwaveformbuffer.window_size = WAVEFORM_SAMPLES;
                m_filterwaveformbuffer.audio_buffer_2D = new float[NUM_FILTERS * m_filterwaveformbuffer.window_size];
                m_current_buffer_offset = 0;
            };
            /** Releases the filter-bank output buffer. */
            ~FilterBank(){
                // Free the 2D audio buffer
                delete[] m_filterbankbuffer.audio_buffer_2D;
                delete[] m_filterwaveformbuffer.audio_buffer_2D;
            };

            /** Configures filter coefficients for the requested fretboard representation. */
            void setup(map<unsigned int,FilterRepresentation> filterreps,int samplerate,int hostbuffer_size);
            /** Sets the filter-bank gain control. */
            void setGain(float* gain_db){
                m_gain_db = gain_db;
            }
            /** Sets the audio input buffer to process. */
            void setInput(const float *input)
            {
                m_input = input;
            }

            int samplesUntilWindowEnd() const noexcept {
                return BUFFER_SIZE - m_current_buffer_offset;
            }

            /** Processes a block of audio through all filters. */
            void process(int nsamples,int pos=0);
            /** Actual host callback size for bounded optional audio output. */
            void setHostBlockSize(int size) noexcept { m_hostbuffer_size = size; }

            /** Returns the filter-bank output buffer. */
            AudioBuffer2D get_buffer() const{
                return m_filterbankbuffer;
            }

            /** Returns the signed filter responses used for waveform visualization. */
            AudioBuffer2D get_waveform_buffer() const{
                return m_filterwaveformbuffer;
            }

            /** Resets filter state and processing offsets. */
            void reset();
#ifdef WITH_AUDIO_OUTPUT
            /** Sets the optional filter output buffer. */
            void setAudioOutputBuffer(float *output)
            {
                m_filter_output_buffer = output;
            }
            /** Sets the optional note-selection control buffer. */
            void setNoteSelectControl(float* note_select_buffer){
                m_note_select = note_select_buffer;
            }
            /** Sets the optional harmonic-selection control buffer. */
            void setHarmonicSelectControl(float* harmonic_select_buffer){
                m_harmonic_select = harmonic_select_buffer;
            }
#endif


    };
}
