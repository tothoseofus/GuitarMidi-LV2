#pragma once

#include <lv2/core/lv2.h>

/* GuitarMidi-LV2 Library
 * Copyright (C) 2022 Gerald Mwangi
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

#include <lv2/atom/util.h>
#include <lv2/core/lv2.h>
#include <lv2/core/lv2_util.h>
#include <lv2/log/log.h>
#include <lv2/log/logger.h>
#include <lv2/midi/midi.h>
#include <lv2/urid/urid.h>
#include <lv2/atom/atom.h>
#include <lv2/atom/forge.h>
#include <guitarmidi/logging.hpp>
#include <guitarmidi/fretboard_api.hpp>
#include <guitarmidi/midi_frame_time.hpp>
/**
 * @brief MidiOutput abstracts lv2's midi messaging. It needs some debugging
 * 
 */
namespace GuitarMidi {
    class MidiOutputLV2:public GuitarMidiOutput
    {
    private:
        /* atom-forge and URI mapping */
        LV2_Atom_Forge m_forge;
        LV2_Atom_Forge_Frame m_frame;
        LV2_URID m_midiEvent;
        LV2_Atom_Sequence *m_midioutput;
        MidiFrameTime m_frame_time;
      

        bool forge_midimessage(
            const uint8_t *const buffer,
            uint32_t size, int64_t frames);

    public:
        MidiOutputLV2(LV2_URID_Map *map);
        /** Set the current LV2 run block length before writing MIDI events. */
        void beginAudioBlock(uint32_t frames) noexcept {
            m_frame_time.beginBlock(frames);
        }
        void setMidiOutput(LV2_Atom_Sequence *output);
        virtual void initializeSequence();
        virtual void finalizeSequence();
        virtual void sendMidiMessage(uint8_t midinote[3], int64_t frames);

        void sendSysExMessage(const uint8_t* data, uint32_t size, int64_t frames) override;
    };
}
