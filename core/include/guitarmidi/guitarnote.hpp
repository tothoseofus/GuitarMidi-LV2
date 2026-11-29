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
#include <iostream>
#include <vector>
#include <map>
#include <memory>
#include <guitarmidi/common.hpp>
using namespace std;

namespace GuitarMidi
{


    /**
     * The GuitarNote class represents a note on the guitar fretboard.
     */
    class GuitarNote
    {
    private:
        vector<FilterRepresentation> m_filters;


    public:
        /** Creates a note and its harmonic filter representations. */
        GuitarNote(int note_id, float centerfreq);
        /** Releases the note resources. */
        ~GuitarNote();

        /** Adds this note's filter representations to the supplied map. */
        void get_filterrepresentations(map<unsigned int,FilterRepresentation>& filterreps){
            for (auto f:m_filters){
                filterreps[f.filter_id]=f;
            }
        }
    };
}
