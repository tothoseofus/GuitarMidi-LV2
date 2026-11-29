#pragma once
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
#include <guitarmidi/guitarnote.hpp>
using namespace std;

namespace GuitarMidi
{
    /**
     * The GuitarString class represents a single string on the guitar fretboard.
     * It contains a collection of GuitarNote objects, each representing a note that can be played on that string at different fret positions.
     */
    class GuitarString
    {
        vector<GuitarNote> m_notes;

    public:
        /** Creates the notes represented by the supplied MIDI note frequencies. */
        GuitarString(map<int,int> note_freqs);
        /** Adds this string's note filter representations to the supplied map. */
        void get_filterrepresentations(map<unsigned int,FilterRepresentation>& filterreps)
        {
        
            for (auto note : m_notes)
            {
                 note.get_filterrepresentations(filterreps);
                
            }
            return;
        }
    };
}
