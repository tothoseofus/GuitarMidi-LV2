// SPDX-License-Identifier: GPL-3.0-or-later
// See LICENSE and LICENSING.md for scope and attribution.

#include <guitarmidi/noteinferencer.hpp>
#include <iostream>
#include <tensorflow/lite/logger.h>

#ifdef GUITARMIDI_SYSEX_DIAGNOSTICS
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    void encodeConfidence(float confidence, uint8_t* dest)
    {
        // Clamp to the expected confidence range of 0 to 1.
        const float clamped =
            std::isfinite(confidence)
                ? std::clamp(confidence, 0.0f, 1.0f)
                : 0.0f;

        // Convert to a 14-bit unsigned integer.
        const uint16_t value =
            static_cast<uint16_t>(
                std::lround(clamped * 16383.0f));

        // MIDI SysEx data bytes must be 7-bit.
        dest[0] =
            static_cast<uint8_t>(value & 0x7F);

        dest[1] =
            static_cast<uint8_t>((value >> 7) & 0x7F);
    }
}
#endif

namespace GuitarMidi
{

    // TFlite C++ API reference: https://ai.google.dev/edge/api/tflite/cc?hl=en
#define TFLITE_MINIMAL_CHECK(x)                                  \
    if (!(x))                                                    \
    {                                                            \
        fprintf(stderr, "Error at %s:%d\n", __FILE__, __LINE__); \
        exit(1);                                                 \
    }

    NoteInferencer::NoteInferencer(GuitarMidiOutput *midioutput) : m_midioutput(midioutput)
    {
        for (auto& note_on : m_note_on)
            note_on.store(false, std::memory_order_relaxed);
    }
    bool NoteInferencer::initialize(const std::string &bundle_path)
    {
        if (m_midioutput)
            m_midioutput->initializeSequence();
        // #ifdef WITH_AUDIO_OUTPUT
        m_submission.reset();
        // #endif
        return m_model.initialize(bundle_path);
    }
    void NoteInferencer::finalize()
    {
        m_submission.reset();
        // The host's output sequence is finalised in the processing callback.
    }

    void NoteInferencer::discardPendingModelOutput()
    {
        float discarded[NUM_NOTES];

        while (m_model.get_model_output(discarded, 1))
        {
        }
    }

    void NoteInferencer::setBypassed(bool bypassed)
    {
        if (bypassed)
        {
            m_model.setProcessingEnabled(false);

            for (int i = 0; i < NUM_NOTES; ++i)
            {
                m_note_on[i].store(false, std::memory_order_relaxed);

                smoothed_onsetoutput[i] = 0.0f;
                smoothed_offsetoutput[i] = 0.0f;
                smoothed_noteenergies[i] = 0.0f;
                smoothed_offsetnoteenergies[i] = 0.0f;

                m_momentary_confidences[i] = 0.0f;
                m_momentary_noteenergies[i] = 0.0f;
            }

            m_submission.reset();

    #ifdef GUITARMIDI_SYSEX_DIAGNOSTICS
            m_diagnostic_counter = 0;
    #endif

            discardPendingModelOutput();
        }
        else
        {
            discardPendingModelOutput();
            m_submission.reset();
            m_model.setProcessingEnabled(true);
        }
    }

    void NoteInferencer::setAudioInputBuffer(AudioBuffer2D input)
    {
        m_audiobuffer = input;
    }
    void NoteInferencer::getDebugData(float *smoothed_confidences, float *smoothed_energies,
                                      float *momentary_confidences, float *momentary_energies,
                                      bool *note_on) const
    {
        for (int i = 0; i < NUM_NOTES; ++i)
        {
            smoothed_confidences[i] = smoothed_onsetoutput[i];
            smoothed_energies[i] = smoothed_noteenergies[i];
            momentary_confidences[i] = m_momentary_confidences[i];
            momentary_energies[i] = m_momentary_noteenergies[i];
            if (note_on != nullptr)
                note_on[i] = m_note_on[i].load(std::memory_order_relaxed);
        }
    }

    void NoteInferencer::process(int nsamples, int pos)
    {
        // Submit every second COMPLETE native window (512 samples).
        // FretBoard splits at window boundaries, so no partial window is queued.
        if (m_submission.advance(nsamples))
            m_model.add_audio_input(m_audiobuffer.audio_buffer_2D, 1);

        // Check for completed inference results on EVERY
        // processing call, independently of input submission.
        float output_data[NUM_NOTES];

        const bool has_model_output =
            m_model.get_model_output(output_data, 1);

        // Do not update smoothing or MIDI note states
        // using old model data.
        if (!has_model_output)
        {
            return;
        }

        int num_active_notes = 0;

        for (int h = 0; h < NUM_NOTES; ++h)
        {
            num_active_notes += m_note_on[h];
        }

        stringstream msg;

        float gain =
            powf(10.0f, *m_gain_db * 0.05f);

        float expressivity =
            powf(10.0f, *m_expressivity_db * 0.05f);

        float en_threshold =
            pow(10, *m_onset_energy_threshold / 20) * gain;

        float en_threshold_offset =
            pow(10, *m_offset_energy_threshold / 20) * gain;

        bool triggeron[NUM_NOTES] = {false};
        bool triggeroff[NUM_NOTES] = {false};

        if (has_model_output)
        {
            msg << "Output data:";
            for (int i = 0; i < NUM_NOTES; i++)
            {
                // check if all harmonics of the note are active before sending note on message
                float note_energy = 0;
                int h = 1; // for (int h = 1; h <= NUM_HARMONICS; h++)
                {
                    int harmonic_index = i * NUM_HARMONICS + h - 1;
                    if (harmonic_index < NUM_HARMONICS * NUM_NOTES)
                    {
                        float harmonicenergy = 0;
                        for (int w = 0; w < BUFFER_SIZE; w++)
                        {
                            harmonicenergy += m_audiobuffer.audio_buffer_2D[harmonic_index * BUFFER_SIZE + w];
                        }
                        note_energy += harmonicenergy;
                    }
                }

                m_momentary_confidences[i] = output_data[i];
                m_momentary_noteenergies[i] = note_energy;

                smoothed_onsetoutput[i] = *m_smoothing * smoothed_onsetoutput[i] + (1 - *m_smoothing) * output_data[i]; // simple low pass filter to smooth the output and reduce jitter
                smoothed_offsetoutput[i] = *m_smoothing_offset * smoothed_offsetoutput[i] + (1 - *m_smoothing_offset) * output_data[i];
                if (num_active_notes == 1)
                {
                    smoothed_noteenergies[i] = *m_smoothing * smoothed_noteenergies[i] + (1 - *m_smoothing) * note_energy *output_data[i];// smoothed_onsetoutput[i]; // smooth the note energy to avoid jitter
                    smoothed_offsetnoteenergies[i] = *m_smoothing_offset * smoothed_offsetnoteenergies[i] + (1 - *m_smoothing_offset) * note_energy * output_data[i];//smoothed_offsetoutput[i];
                }
                else
                {
                    smoothed_noteenergies[i] = *m_smoothing * smoothed_noteenergies[i] + (1 - *m_smoothing) * note_energy;                           // * smoothed_onsetoutput[i]; // smooth the note energy to avoid jitter
                    smoothed_offsetnoteenergies[i] = *m_smoothing_offset * smoothed_offsetnoteenergies[i] + (1 - *m_smoothing_offset) * note_energy; // * smoothed_offsetoutput[i];
                }


                if (!m_note_on[i])
                {
                    triggeron[i] = (smoothed_onsetoutput[i] > *m_onset_threshold && smoothed_noteenergies[i] > en_threshold);

                    // if(triggeron[i])
                    // {
                    //     smoothed_noteenergies[i] = note_energy; // reset the smoothed note energy when a note is triggered on to avoid false offsets
                    // }
                }
                else
                {
                    triggeroff[i] = (smoothed_offsetoutput[i] < *m_offset_threshold && smoothed_offsetnoteenergies[i] < en_threshold_offset);

                    // if(triggeroff[i])
                    // {
                    //     smoothed_offsetnoteenergies[i] = note_energy; // reset the smoothed note energy when a note is triggered off to avoid false offsets
                    // }
                }
            }
        }
        if(num_active_notes==1)//fix for bendings in solos
            for (int i=0;i<(NUM_NOTES-1);i++)
            {
                if( smoothed_onsetoutput[i]> smoothed_onsetoutput[i+1])
                {
                    triggeroff[i+1] = m_note_on[i+1];
                }else
                {
                    triggeroff[i] = m_note_on[i];
                }
            }
        for (int i = 0; i < NUM_NOTES; i++)
        {
            if (triggeron[i])
            {
                int velocity = (int)(smoothed_noteenergies[i] / (gain * expressivity) * 127);
                velocity = std::min(velocity, 127); // cap the velocity at 127
                uint8_t midinote[3] = {0x90, static_cast<uint8_t>(i + NOTE_OFFSET), static_cast<uint8_t>(velocity)};
                m_midioutput->sendMidiMessage(midinote, pos);
                m_note_on[i] = true;
            }
            if (triggeroff[i] && m_note_on[i])
            {
                uint8_t midinote[3] = {0x90, static_cast<uint8_t>(i + NOTE_OFFSET), 0x00};
                m_midioutput->sendMidiMessage(midinote, pos);
                m_note_on[i] = false;
            }
        }

#ifdef GUITARMIDI_SYSEX_DIAGNOSTICS

        if (has_model_output && m_midioutput)
        {
            // Send one diagnostic message every 8 model results.
            if (++m_diagnostic_counter >= 8)
            {
                m_diagnostic_counter = 0;
    
                // Diagnostic SysEx protocol version 1.
                uint8_t sysex[14] = {
                    0xF0, 0x7D, 0x47, 0x4D, 0x01,
                    0x00, 0x00,  // E3
                    0x00, 0x00,  // E4
                    0x00, 0x00,  // B4
                    0x00, 0x00,  // E5
                    0xF7
                };

                encodeConfidence(output_data[12], &sysex[5]);
                encodeConfidence(output_data[24], &sysex[7]);
                encodeConfidence(output_data[31], &sysex[9]);
                encodeConfidence(output_data[36], &sysex[11]);

                // Only transmit diagnostics if at least one
                // measured confidence is non-zero.
                bool has_activity = false;

                for (int i = 5; i < 13; ++i)
                {
                    if (sysex[i] != 0)
                    {
                        has_activity = true;
                        break;
                    }
                }

                if (has_activity)
                {
                    m_midioutput->sendSysExMessage(
                        sysex,
                        sizeof(sysex),
                        pos);
                }
            }
        }

#endif
        // #ifdef WITH_AUDIO_OUTPUT

        // #endif
    }
}
