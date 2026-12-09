/*
 * This program source code file is part of KiCad, a free EDA CAD application.
 *
 * Copyright The KiCad Developers, see AUTHORS.txt for contributors.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <stackup_presets.h>

namespace
{

constexpr FAB_LAYER Cu( double aThickness )
{
    return { FAB_LAYER_TYPE::COPPER, aThickness, "Copper", 0.0 };
}

constexpr FAB_LAYER PP( const char* aMaterial, double aThickness, double aEpsilonR )
{
    return { FAB_LAYER_TYPE::PREPREG, aThickness, aMaterial, aEpsilonR };
}

constexpr FAB_LAYER Core( double aThickness, double aEpsilonR )
{
    return { FAB_LAYER_TYPE::CORE, aThickness, "FR-4 core", aEpsilonR };
}

// The tables list the physical layers from the top of the board to the bottom, one entry
// per copper layer, prepreg ply or core.  Thicknesses are in mm.  Only what the fabricator
// publishes is stored: a permittivity of 0 means it was not published.

// JLCPCB lists its controlled impedance stackups at https://jlcpcb.com/impedance, with a
// prepreg permittivity of 4.4 for 7628, 4.1 for 3313, 3.91 for 1080 and 4.16 for 2116 and a
// core permittivity of 4.6.  JLCPCB gives no permittivity for 2313 there; JLC, the Chinese
// site of the same company, states that 2313 matches 3313 in thickness and permittivity
// (https://www.jlc.com/portal/server_guide_37381.html).
const std::vector<FAB_STACKUP> jlcStackups =
{
    { "JLC04161H-7628", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ), Core( 1.065, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), Cu( 0.035 ) } },
    { "JLC04161H-3313", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ), Core( 1.265, 4.6 ), Cu( 0.0152 ),
        PP( "3313", 0.0994, 4.1 ), Cu( 0.035 ) } },
    { "JLC04161H-1080", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 1.265, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), Cu( 0.035 ) } },
    { "JLC04161H-7628A", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ),
        Core( 0.865, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), PP( "7628", 0.218, 4.4 ),
        Cu( 0.035 ) } },
    { "JLC04161H-3313A", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.107, 4.1 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ),
        Core( 1.065, 4.6 ), Cu( 0.0152 ), PP( "3313", 0.0994, 4.1 ), PP( "3313", 0.107, 4.1 ),
        Cu( 0.035 ) } },
    { "JLC04161H-1080A", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.084, 3.91 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ),
        Core( 1.065, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), PP( "1080", 0.084, 3.91 ),
        Cu( 0.035 ) } },
    { "JLC04161H-7628B", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ),
        PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ), Core( 0.4, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1164, 4.16 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ),
        Cu( 0.035 ) } },
    { "JLC04161H-2116A", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.124, 4.16 ), PP( "7628", 0.218, 4.4 ),
        PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ), Core( 0.6, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1164, 4.16 ), PP( "7628", 0.218, 4.4 ), PP( "2116", 0.124, 4.16 ),
        Cu( 0.035 ) } },
    { "JLC04161H-2116B", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.124, 4.16 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.865, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ), PP( "2116", 0.124, 4.16 ),
        Cu( 0.035 ) } },
    { "JLC04161H-2116C", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.124, 4.16 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ),
        Core( 1.065, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), PP( "2116", 0.124, 4.16 ),
        Cu( 0.035 ) } },
    { "JLC04161H-1080B", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.084, 3.91 ), PP( "1080", 0.084, 3.91 ),
        PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 1.065, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), PP( "1080", 0.084, 3.91 ), PP( "1080", 0.084, 3.91 ),
        Cu( 0.035 ) } },
    { "JLC04161H-7628G", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ),
        PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.5, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ),
        Cu( 0.035 ) } },
    { "JLC04161H-2116", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ), Core( 1.265, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1164, 4.16 ), Cu( 0.035 ) } },
    { "JLC04161H-7628E", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.6, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ), PP( "7628", 0.218, 4.4 ),
        Cu( 0.035 ) } },
    { "JLC04161H-2116D", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.124, 4.16 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.7, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ), PP( "2116", 0.124, 4.16 ),
        Cu( 0.035 ) } },
    { "JLC04161H-7628F", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.2104, 4.4 ),
        Cu( 0.0152 ), Core( 0.25, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ),
        PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ), Cu( 0.035 ) } },
    { "JLC04161H-2116E", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.124, 4.16 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ),
        Core( 0.865, 4.6 ), Cu( 0.0152 ), PP( "2116", 0.1164, 4.16 ), PP( "2116", 0.124, 4.16 ),
        Cu( 0.035 ) } },
    { "JLC04161H-7628C", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.2104, 4.4 ),
        Cu( 0.0152 ), Core( 0.15, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ),
        PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ), Cu( 0.035 ) } },
    { "JLC06161H-3313", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ), Core( 0.55, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1088, 4.16 ), Cu( 0.0152 ), Core( 0.55, 4.6 ), Cu( 0.0152 ),
        PP( "3313", 0.0994, 4.1 ), Cu( 0.035 ) } },
    { "JLC06161H-7628", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ), Core( 0.4, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2028, 4.4 ), Cu( 0.0152 ), Core( 0.4, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), Cu( 0.035 ) } },
    { "JLC06161H-7628D", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.2, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2028, 4.4 ), Cu( 0.0152 ), Core( 0.2, 4.6 ),
        Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ), PP( "7628", 0.218, 4.4 ), Cu( 0.035 ) } },
    { "JLC06161H-1080", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.55, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ), Core( 0.55, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), Cu( 0.035 ) } },
    { "JLC06161H-2116A", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ), Core( 0.13, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1164, 4.16 ), Core( 0.7, 4.6 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ),
        Core( 0.13, 4.6 ), Cu( 0.0152 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.035 ) } },
    { "JLC06161H-1080A", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.6, 4.6 ), Cu( 0.0152 ),
        PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ), Core( 0.6, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), Cu( 0.035 ) } },
    { "JLC06161H-3313C", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.107, 4.1 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ),
        Core( 0.4, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), PP( "1080", 0.0764, 3.91 ),
        Cu( 0.0152 ), Core( 0.4, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0784, 3.91 ),
        PP( "3313", 0.107, 4.1 ), Cu( 0.035 ) } },
    { "JLC06161H-1080B", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.1, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), Core( 0.7, 4.6 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.1, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.035 ) } },
    { "JLC06161H-3313B", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ), Core( 0.4, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ), Core( 0.4, 4.6 ),
        Cu( 0.0152 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.035 ) } },
    { "JLC06161H-3313E", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ), Core( 0.1, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), Core( 0.7, 4.6 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.1, 4.6 ), Cu( 0.0152 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.035 ) } },
    { "JLC06161H-1080C", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.075, 4.6 ), Cu( 0.0152 ),
        PP( "7628", 0.2104, 4.4 ), Core( 0.7, 4.6 ), PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ),
        Core( 0.075, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.035 ) } },
    { "JLC06161H-3313A", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.0994, 4.1 ), Cu( 0.0152 ), Core( 0.55, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1088, 4.16 ), Cu( 0.0152 ), Core( 0.55, 4.6 ), Cu( 0.0152 ),
        PP( "3313", 0.0994, 4.1 ), Cu( 0.035 ) } },
    { "JLC06161H-2116B", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ), Core( 0.5, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.5, 4.6 ),
        Cu( 0.0152 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.035 ) } },
    { "JLC06161H-2116", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.127, 4.16 ), PP( "2313", 0.0964, 4.1 ), Cu( 0.0152 ),
        Core( 0.3, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2084, 4.4 ), PP( "7628", 0.2084, 4.4 ),
        Cu( 0.0152 ), Core( 0.3, 4.6 ), Cu( 0.0152 ), PP( "2313", 0.0964, 4.1 ),
        PP( "2116", 0.127, 4.16 ), Cu( 0.035 ) } },
    { "JLC06161H-7628B", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ),
        Core( 0.35, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), PP( "1080", 0.0764, 3.91 ),
        Cu( 0.0152 ), Core( 0.35, 4.6 ), Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ),
        PP( "7628", 0.218, 4.4 ), Cu( 0.035 ) } },
    { "JLC06161H-3313D", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "3313", 0.107, 4.1 ), PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ),
        Core( 0.25, 4.6 ), Cu( 0.0152 ), PP( "7628", 0.2104, 4.4 ), PP( "2116", 0.124, 4.16 ),
        PP( "7628", 0.2104, 4.4 ), Cu( 0.0152 ), Core( 0.25, 4.6 ), Cu( 0.0152 ),
        PP( "1080", 0.0764, 3.91 ), PP( "3313", 0.107, 4.1 ), Cu( 0.035 ) } },
    { "JLC06161H-2116C", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.127, 4.16 ), PP( "2116", 0.1194, 4.16 ), Cu( 0.0152 ),
        Core( 0.3, 4.6 ), Cu( 0.0152 ), PP( "2116", 0.1194, 4.16 ), PP( "2116", 0.127, 4.16 ),
        PP( "2116", 0.1194, 4.16 ), Cu( 0.0152 ), Core( 0.3, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1194, 4.16 ), PP( "2116", 0.127, 4.16 ), Cu( 0.035 ) } },
    { "JLC06161H-7628A", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "7628", 0.218, 4.4 ), PP( "7628", 0.218, 4.4 ),
        PP( "1080", 0.0764, 3.91 ), Cu( 0.0152 ), Core( 0.1, 4.6 ), Cu( 0.0152 ),
        PP( "2116", 0.1164, 4.16 ), PP( "2116", 0.1164, 4.16 ), Cu( 0.0152 ), Core( 0.1, 4.6 ),
        Cu( 0.0152 ), PP( "1080", 0.0764, 3.91 ), PP( "7628", 0.218, 4.4 ),
        PP( "7628", 0.218, 4.4 ), Cu( 0.035 ) } },
};

// Jiepei lists its stackups on https://www.jiepei.com/service_guide.html?goTable=pcb.  The
// data behind that table gives the pressed thickness of every prepreg and the copper
// weights but no permittivity, so permittivities are left unpublished here.  Only the two
// best ranked build-ups are kept for each layer count, thickness and copper combination.
// Outer copper is the finished weight (0.5 oz foil plus plating); inner copper is converted
// from the copper weight with 1 oz = 0.035 mm.  A core whose thickness includes its copper
// foils has the foils subtracted.
const std::vector<FAB_STACKUP> jiepeiStackups =
{
    { "JP04081H-2116A1", "4 layers, 0.8 mm, outer 1 oz, inner 0.5 oz", 4, 0.8,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.4, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP04081H-7628A1", "4 layers, 0.8 mm, outer 1 oz, inner 0.5 oz", 4, 0.8,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 0.3, 0.0 ), Cu( 0.0175 ),
        PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP040811-2116A1", "4 layers, 0.8 mm, outer 1 oz, inner 1 oz", 4, 0.8,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.4, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP040811-7628A1", "4 layers, 0.8 mm, outer 1 oz, inner 1 oz", 4, 0.8,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 0.3, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP04101H-7628A1", "4 layers, 1.0 mm, outer 1 oz, inner 0.5 oz", 4, 1.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 0.465, 0.0 ),
        Cu( 0.0175 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP04101H-2116A1", "4 layers, 1.0 mm, outer 1 oz, inner 0.5 oz", 4, 1.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.565, 0.0 ),
        Cu( 0.0175 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP041011-7628A1", "4 layers, 1.0 mm, outer 1 oz, inner 1 oz", 4, 1.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 0.4, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP041011-2116A1", "4 layers, 1.0 mm, outer 1 oz, inner 1 oz", 4, 1.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.6, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP04121H-7628A1", "4 layers, 1.2 mm, outer 1 oz, inner 0.5 oz", 4, 1.2,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 0.665, 0.0 ),
        Cu( 0.0175 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP04121H-1080A1", "4 layers, 1.2 mm, outer 1 oz, inner 0.5 oz", 4, 1.2,
      { Cu( 0.035 ), PP( "1080 RC68%", 0.072, 0.0 ), Cu( 0.0175 ), Core( 0.865, 0.0 ),
        Cu( 0.0175 ), PP( "1080 RC68%", 0.072, 0.0 ), Cu( 0.035 ) } },
    { "JP041211-7628A1", "4 layers, 1.2 mm, outer 1 oz, inner 1 oz", 4, 1.2,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 0.6, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP04161H-7628A1", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 1.065, 0.0 ),
        Cu( 0.0175 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP04161H-2116A1", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 1.165, 0.0 ),
        Cu( 0.0175 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP041611-7628A1", "4 layers, 1.6 mm, outer 1 oz, inner 1 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 1.03, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP041611-2116A1", "4 layers, 1.6 mm, outer 1 oz, inner 1 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 1.13, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP04201H-7628A1", "4 layers, 2.0 mm, outer 1 oz, inner 0.5 oz", 4, 2.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 1.465, 0.0 ),
        Cu( 0.0175 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP042011-7628A1", "4 layers, 2.0 mm, outer 1 oz, inner 1 oz", 4, 2.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 1.43, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP042011-2116A3", "4 layers, 2.0 mm, outer 1 oz, inner 1 oz", 4, 2.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.119167, 0.0 ), Cu( 0.035 ), Core( 1.13, 0.0 ),
        Cu( 0.035 ), PP( "2116 RC57%", 0.119167, 0.0 ), Cu( 0.035 ) } },
    { "JP06081H-1080C2", "6 layers, 0.8 mm, outer 1 oz, inner 0.5 oz", 6, 0.8,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.1, 0.0 ), Cu( 0.0175 ),
        PP( "1080 RC68%", 0.072, 0.0 ), Cu( 0.0175 ), Core( 0.1, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP06081H-2116A2", "6 layers, 0.8 mm, outer 1 oz, inner 0.5 oz", 6, 0.8,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.13, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.107, 0.0 ), Cu( 0.0175 ), Core( 0.13, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP060811-2116A2", "6 layers, 0.8 mm, outer 1 oz, inner 1 oz", 6, 0.8,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.1, 0.0 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.0635, 0.0 ), Cu( 0.035 ), Core( 0.1, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP060811-3313A2", "6 layers, 0.8 mm, outer 1 oz, inner 1 oz", 6, 0.8,
      { Cu( 0.035 ), PP( "3313 RC57%", 0.0825, 0.0 ), Cu( 0.035 ), Core( 0.1, 0.0 ), Cu( 0.035 ),
        PP( "3313 RC57%", 0.0825, 0.0 ), Cu( 0.035 ), Core( 0.1, 0.0 ), Cu( 0.035 ),
        PP( "3313 RC57%", 0.0825, 0.0 ), Cu( 0.035 ) } },
    { "JP06101H-2116A2", "6 layers, 1.0 mm, outer 1 oz, inner 0.5 oz", 6, 1.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.2, 0.0 ), Cu( 0.0175 ),
        PP( "1080 RC68%", 0.072, 0.0 ), Cu( 0.0175 ), Core( 0.2, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP061011-2116C2", "6 layers, 1.0 mm, outer 1 oz, inner 1 oz", 6, 1.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.2, 0.0 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.0635, 0.0 ), Cu( 0.035 ), Core( 0.2, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP06121H-2116A2", "6 layers, 1.2 mm, outer 1 oz, inner 0.5 oz", 6, 1.2,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.3, 0.0 ), Cu( 0.0175 ),
        PP( "1080 RC68%", 0.072, 0.0 ), Cu( 0.0175 ), Core( 0.3, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP06121H-1080A4", "6 layers, 1.2 mm, outer 1 oz, inner 0.5 oz", 6, 1.2,
      { Cu( 0.035 ), PP( "1080 RC68%", 0.0765, 0.0 ), Cu( 0.0175 ), Core( 0.2, 0.0 ), Cu( 0.0175 ),
        PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.2, 0.0 ), Cu( 0.0175 ),
        PP( "1080 RC68%", 0.0765, 0.0 ), Cu( 0.035 ) } },
    { "JP061211-2116C2", "6 layers, 1.2 mm, outer 1 oz, inner 1 oz", 6, 1.2,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.3, 0.0 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.0635, 0.0 ), Cu( 0.035 ), Core( 0.3, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP061211-1080A4", "6 layers, 1.2 mm, outer 1 oz, inner 1 oz", 6, 1.2,
      { Cu( 0.035 ), PP( "1080 RC68%", 0.07225, 0.0 ), Cu( 0.035 ), Core( 0.2, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.2, 0.0 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.07225, 0.0 ), Cu( 0.035 ) } },
    { "JP06161H-2116C2", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.465, 0.0 ),
        Cu( 0.0175 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.465, 0.0 ),
        Cu( 0.0175 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP06161H-7628B1", "6 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 0.4, 0.0 ), Cu( 0.0175 ),
        PP( "7628 RC46%", 0.177, 0.0 ), Cu( 0.0175 ), Core( 0.4, 0.0 ), Cu( 0.0175 ),
        PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP061611-2116B2", "6 layers, 1.6 mm, outer 1 oz, inner 1 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.4, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ),
        Core( 0.4, 0.0 ), Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
    { "JP061611-7628B1", "6 layers, 1.6 mm, outer 1 oz, inner 1 oz", 6, 1.6,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 0.4, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.16, 0.0 ), Cu( 0.035 ), Core( 0.4, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP06201H-7628A1", "6 layers, 2.0 mm, outer 1 oz, inner 0.5 oz", 6, 2.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.0175 ), Core( 0.6, 0.0 ), Cu( 0.0175 ),
        PP( "7628 RC46%", 0.177, 0.0 ), Cu( 0.0175 ), Core( 0.6, 0.0 ), Cu( 0.0175 ),
        PP( "7628 RC46%", 0.186, 0.0 ), Cu( 0.035 ) } },
    { "JP06201H-2116A2", "6 layers, 2.0 mm, outer 1 oz, inner 0.5 oz", 6, 2.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.665, 0.0 ),
        Cu( 0.0175 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.0175 ), Core( 0.665, 0.0 ),
        Cu( 0.0175 ), PP( "2116 RC57%", 0.116, 0.0 ), Cu( 0.035 ) } },
    { "JP062011-7628A1", "6 layers, 2.0 mm, outer 1 oz, inner 1 oz", 6, 2.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ), Core( 0.6, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.16, 0.0 ), Cu( 0.035 ), Core( 0.6, 0.0 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1775, 0.0 ), Cu( 0.035 ) } },
    { "JP062011-2116A2", "6 layers, 2.0 mm, outer 1 oz, inner 1 oz", 6, 2.0,
      { Cu( 0.035 ), PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.63, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ), Core( 0.63, 0.0 ), Cu( 0.035 ),
        PP( "2116 RC57%", 0.1075, 0.0 ), Cu( 0.035 ) } },
};

// HQPCB publishes its stackups as pictures: the recommended four and six layer build-ups
// answer the question "1.6mm 2mm的4层和6层板的各层厚度一般用多少" at
// https://www.hqpcb.com/guestbook/622525.html, and https://www.hqpcb.com/pcbjishu/1591.html
// shows six layer build-ups for five board thicknesses.  HQPCB gives them no identifier, so
// they are named here by layer count and thickness.  The pictures list thicknesses in mil;
// they are converted with 1 mil = 0.0254 mm (0.689 mil = 0.0175 mm, 4.921 mil = 0.125 mm,
// 47.244 mil = 1.2 mm, 3.031 mil = 0.077 mm, 31.496 mil = 0.8 mm, 4.055 mil = 0.103 mm).
// Cores labelled "含铜" include their two copper foils, which are subtracted here.  The
// 1.6 mm six layer picture labels its cores "不含铜", but the pressed thickness printed in
// that picture (1.50 mm) only adds up for cores including copper like its four siblings,
// so they are treated the same way.  HQPCB states an FR-4 permittivity of 4.2 in
// https://www.hqpcb.com/pcbjishu/494.html.
const std::vector<FAB_STACKUP> hqpcbStackups =
{
    { "HQ 4L 1.6 mm", "4 layers, 1.6 mm, outer 1 oz, inner 0.5 oz", 4, 1.6,
      { Cu( 0.035 ), PP( "2116", 0.125, 4.2 ), Cu( 0.0175 ), Core( 1.165, 4.2 ), Cu( 0.0175 ),
        PP( "2116", 0.125, 4.2 ), Cu( 0.035 ) } },
    { "HQ 6L 1.0 mm", "6 layers, 1.0 mm, outer 0.5 oz foil, inner 0.5 oz", 6, 1.0,
      { Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ), Core( 0.165, 4.2 ),
        Cu( 0.0175 ), PP( "7628 (50%)", 0.215, 4.2 ), Cu( 0.0175 ), Core( 0.165, 4.2 ),
        Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ) } },
    { "HQ 6L 1.2 mm", "6 layers, 1.2 mm, outer 0.5 oz foil, inner 0.5 oz", 6, 1.2,
      { Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ), Core( 0.265, 4.2 ),
        Cu( 0.0175 ), PP( "7628 (50%)", 0.215, 4.2 ), Cu( 0.0175 ), Core( 0.265, 4.2 ),
        Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ) } },
    { "HQ 6L 1.6 mm", "6 layers, 1.6 mm, outer 0.5 oz foil, inner 0.5 oz", 6, 1.6,
      { Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ), Core( 0.465, 4.2 ),
        Cu( 0.0175 ), PP( "7628 (50%)", 0.215, 4.2 ), Cu( 0.0175 ), Core( 0.465, 4.2 ),
        Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ) } },
    { "HQ 6L 2.0 mm", "6 layers, 2.0 mm, outer 0.5 oz foil, inner 0.5 oz", 6, 2.0,
      { Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ), Core( 0.665, 4.2 ),
        Cu( 0.0175 ), PP( "7628 (50%)", 0.215, 4.2 ), Cu( 0.0175 ), Core( 0.665, 4.2 ),
        Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ) } },
    { "HQ 6L 2.0 mm (recommended)", "6 layers, 2.0 mm, outer 1 oz, inner 0.5 oz", 6, 2.0,
      { Cu( 0.035 ), PP( "1080", 0.077, 4.2 ), Cu( 0.0175 ), Core( 0.765, 4.2 ), Cu( 0.0175 ),
        PP( "2313", 0.103, 4.2 ), Cu( 0.0175 ), Core( 0.765, 4.2 ), Cu( 0.0175 ),
        PP( "1080", 0.077, 4.2 ), Cu( 0.035 ) } },
    { "HQ 6L 2.5 mm", "6 layers, 2.5 mm, outer 0.5 oz foil, inner 0.5 oz", 6, 2.5,
      { Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ), Core( 0.865, 4.2 ),
        Cu( 0.0175 ), PP( "7628 (50%)", 0.215, 4.2 ), Cu( 0.0175 ), Core( 0.865, 4.2 ),
        Cu( 0.0175 ), PP( "2116 (55%)", 0.123, 4.2 ), Cu( 0.0175 ) } },
};

// JDBPCB lists its layer configurations on
// https://www.jdbpcb.com/processshow/pcb-layer-stackup.html.  The laminates are Shengyi
// materials and the table gives the permittivity of each prepreg and core.  Only the
// configurations with 1 oz finished outer copper and a 70% residual copper rate are kept.
// Where several prepreg plies are pressed as one group, the published pressed thickness of
// the group is split evenly between the plies.
const std::vector<FAB_STACKUP> jdbpcbStackups =
{
    { "JDB298", "4 layers, 0.4 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 0.4,
      { Cu( 0.035 ), PP( "1080 RC68%", 0.0705, 4.21 ), Cu( 0.035 ), Core( 0.065, 4.6 ),
        Cu( 0.035 ), PP( "1080 RC68%", 0.0705, 4.21 ), Cu( 0.035 ) } },
    { "JDB289", "4 layers, 0.6 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 0.6,
      { Cu( 0.035 ), PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ), Core( 0.23, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ) } },
    { "JDB271", "4 layers, 0.8 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 0.8,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ), Core( 0.23, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ) } },
    { "JDB250", "4 layers, 1.0 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 1.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ), Core( 0.43, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ) } },
    { "JDB211", "4 layers, 1.2 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 1.2,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ), Core( 0.63, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ) } },
    { "JDB158", "4 layers, 1.6 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 1.6,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ), Core( 1.03, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ) } },
    { "JDB086", "4 layers, 2.0 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 2.0,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 1.53, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB001", "4 layers, 2.4 mm, outer 1 oz, inner 1 oz, residual copper 70%", 4, 2.4,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 1.93, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB295", "6 layers, 0.6 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 0.6,
      { Cu( 0.035 ), PP( "1080 RC68%", 0.0705, 4.21 ), Cu( 0.035 ), Core( 0.065, 4.6 ),
        Cu( 0.035 ), PP( "1080 RC68%", 0.06, 4.21 ), Cu( 0.035 ), Core( 0.065, 4.6 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.0705, 4.21 ), Cu( 0.035 ) } },
    { "JDB283", "6 layers, 0.8 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 0.8,
      { Cu( 0.035 ), PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.082, 4.45 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ) } },
    { "JDB262", "6 layers, 1.0 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 1.0,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ),
        Core( 0.13, 4.6 ), Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB232", "6 layers, 1.2 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 1.2,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 0.23, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ),
        Core( 0.23, 4.6 ), Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB179", "6 layers, 1.6 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 1.6,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 0.43, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.175, 4.74 ), Cu( 0.035 ), Core( 0.43, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB104", "6 layers, 2.0 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 2.0,
      { Cu( 0.035 ), PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ), Core( 0.73, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.082, 4.45 ), Cu( 0.035 ), Core( 0.73, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ) } },
    { "JDB019", "6 layers, 2.4 mm, outer 1 oz, inner 1 oz, residual copper 70%", 6, 2.4,
      { Cu( 0.035 ), PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ), Core( 0.93, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.082, 4.45 ), Cu( 0.035 ), Core( 0.93, 4.6 ), Cu( 0.035 ),
        PP( "3313 RC58%", 0.0925, 4.45 ), Cu( 0.035 ) } },
    { "JDB265", "8 layers, 1.0 mm, outer 1 oz, inner 1 oz, residual copper 70%", 8, 1.0,
      { Cu( 0.035 ), PP( "1080 RC68%", 0.0705, 4.21 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.06, 4.21 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.06, 4.21 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "1080 RC68%", 0.0705, 4.21 ), Cu( 0.035 ) } },
    { "JDB241", "8 layers, 1.2 mm, outer 1 oz, inner 1 oz, residual copper 70%", 8, 1.2,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.109, 4.45 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.109, 4.45 ), Cu( 0.035 ), Core( 0.13, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB193", "8 layers, 1.6 mm, outer 1 oz, inner 1 oz, residual copper 70%", 8, 1.6,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 0.23, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.175, 4.74 ), Cu( 0.035 ), Core( 0.23, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.175, 4.74 ), Cu( 0.035 ), Core( 0.23, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
    { "JDB122", "8 layers, 2.0 mm, outer 1 oz, inner 1 oz, residual copper 70%", 8, 2.0,
      { Cu( 0.035 ), PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ), Core( 0.33, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.175, 4.74 ), Cu( 0.035 ), Core( 0.33, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.175, 4.74 ), Cu( 0.035 ), Core( 0.33, 4.6 ), Cu( 0.035 ),
        PP( "7628 RC46%", 0.1855, 4.74 ), Cu( 0.035 ) } },
    { "JDB043", "8 layers, 2.4 mm, outer 1 oz, inner 1 oz, residual copper 70%", 8, 2.4,
      { Cu( 0.035 ), PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ), Core( 0.53, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.109, 4.45 ), Cu( 0.035 ), Core( 0.53, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.109, 4.45 ), Cu( 0.035 ), Core( 0.53, 4.6 ), Cu( 0.035 ),
        PP( "2116 RC58%", 0.1195, 4.45 ), Cu( 0.035 ) } },
};

} // namespace


const std::vector<FAB_MANUFACTURER>& FabManufacturers()
{
    static const std::vector<FAB_MANUFACTURER> manufacturers =
    {
        { "JLCPCB", "https://jlcpcb.com/impedance", 4.5, 0.03048, 3.8, jlcStackups },
        { "HQPCB", "https://www.hqpcb.com/pcbjishu/1591.html", 4.5, 0.0127, 0.0, hqpcbStackups },
        { "Jiepei", "https://www.jiepei.com/service_guide.html?goTable=pcb", 4.5, 0.0, 0.0,
          jiepeiStackups },
        { "JDBPCB", "https://www.jdbpcb.com/processshow/pcb-layer-stackup.html", 4.5, 0.0, 0.0,
          jdbpcbStackups },
    };

    return manufacturers;
}
