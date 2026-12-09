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

#ifndef STACKUP_PRESETS_H
#define STACKUP_PRESETS_H

#include <vector>

/// Type of a physical layer in a fabricator's published stackup
enum class FAB_LAYER_TYPE
{
    COPPER,   ///< Copper foil or finished copper layer
    PREPREG,  ///< Prepreg bonding layer
    CORE      ///< Laminate core
};

/**
 * One physical layer of a fabricator stackup.
 *
 * Multi-ply prepregs are stored one ply per entry.
 */
struct FAB_LAYER
{
    FAB_LAYER_TYPE type;
    double         thickness; ///< mm
    const char*    material;  ///< Prepreg style (for example "7628") or laminate name
    double         epsilonR;  ///< Relative permittivity, or 0 when the fabricator does not
                              ///< publish one
};

/// A stackup a fabricator publishes for impedance controlled boards
struct FAB_STACKUP
{
    const char*            name;            ///< The fabricator's identifier for the stackup
    const char*            description;     ///< Layer count, thickness and copper summary
    int                    copperLayers;
    double                 boardThickness;  ///< mm, nominal finished thickness
    std::vector<FAB_LAYER> layers;          ///< Top of the board to bottom
};

/**
 * A PCB fabricator and the stackups it publishes.
 *
 * Values the fabricator does not publish are left at 0 so that the controlled impedance
 * panel can fall back to its own defaults and tell the user about it.
 */
struct FAB_MANUFACTURER
{
    const char*              name;
    const char*              url;             ///< Where the stackups are published
    double                   defaultEpsilonR; ///< Used for dielectrics with no published value
    double                   maskThickness;   ///< mm, solder mask over substrate
    double                   maskEpsilonR;    ///< Solder mask relative permittivity
    std::vector<FAB_STACKUP> stackups;
};

/**
 * @return the fabricators and the stackups they publish, in display order.
 */
const std::vector<FAB_MANUFACTURER>& FabManufacturers();

#endif // STACKUP_PRESETS_H
