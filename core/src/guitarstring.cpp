// SPDX-License-Identifier: GPL-3.0-or-later
// See LICENSE and LICENSING.md for scope and attribution.

#include <guitarmidi/guitarstring.hpp>

namespace GuitarMidi
{
    GuitarString::GuitarString(map<int,int> note_freqs)
    {
        for (auto nf: note_freqs){
            m_notes.push_back(GuitarNote(nf.first,nf.second));
        }
    }
}