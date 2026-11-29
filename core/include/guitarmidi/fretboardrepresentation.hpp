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
#include <vector>
#include <guitarmidi/guitarstring.hpp>
using namespace std;

namespace GuitarMidi
{
/*
    The FretBoardRepresentation class represents the guitar fretboard as a collection of GuitarString objects.
    Each GuitarString contains a mapping of fret numbers to their corresponding frequencies. 
    The get_filterrepresentations method aggregates the filter representations from all strings, which can be used for further processing in the note inference model.
*/
    class FretBoardRepresentation
    {
        vector<GuitarString> m_strings;

        public:
        /** Creates the standard guitar tuning and fret mapping. */
        FretBoardRepresentation();

        /** Collects filter representations for all strings and frets. */
        map<unsigned int,FilterRepresentation> get_filterrepresentations(){
            map<unsigned int,FilterRepresentation> res;
            for (auto f: m_strings)
                f.get_filterrepresentations(res);

            return res;
        }
    };
}
