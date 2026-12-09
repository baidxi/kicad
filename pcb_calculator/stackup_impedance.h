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

#ifndef STACKUP_IMPEDANCE_H
#define STACKUP_IMPEDANCE_H

#include <vector>
#include <wx/string.h>

#include <stackup_presets.h>

/**
 * One layer of the stackup the controlled impedance panel works on.
 *
 * It is copied from a fabricator preset, read back from a board, or belongs to the custom
 * stackup.  Multi-ply prepregs are one entry per ply.
 */
struct IMPEDANCE_LAYER
{
    FAB_LAYER_TYPE type;
    double         thickness; ///< mm
    wxString       material;
    double         epsilonR;  ///< Relative permittivity, or 0 when the source publishes none
};

/// The dielectric stack between a signal layer and one of its reference planes
struct IMPEDANCE_DIELECTRIC
{
    double   thickness = 0.0; ///< mm, sum of the dielectric layers
    double   epsilonR = 0.0;  ///< Thickness weighted relative permittivity
    bool     published = true; ///< False when a layer had no published permittivity
    wxString description;     ///< The layers, for display
};

/**
 * The stackup the controlled impedance panel shows and calculates with.
 *
 * It comes from a fabricator preset, from the board open in the PCB editor, or is the
 * custom stackup the user builds on the page.
 */
struct IMPEDANCE_STACKUP
{
    wxString                   name;         ///< Fabricator stackup identifier
    wxString                   description;  ///< Layer count, thickness and copper summary
    wxString                   source;       ///< Fabricator, or the board the stackup came from
    wxString                   url;          ///< Where the fabricator publishes the stackup
    int                        copperLayers = 0;
    double                     boardThickness = 0.0; ///< mm, what the fabricator specifies, or the
                                                     ///< sum of the layers
    double                     defaultEpsilonR = 4.5; ///< For dielectrics with no published value
    double                     maskThickness = 0.0;   ///< mm, solder mask over substrate
    double                     maskEpsilonR = 0.0;    ///< Solder mask relative permittivity
    std::vector<IMPEDANCE_LAYER> layers;              ///< Top of the board to bottom
};

/**
 * Copy a fabricator preset into @a aStackup.
 */
void ImpedanceStackupFromPreset( const FAB_MANUFACTURER& aManufacturer,
                                 const FAB_STACKUP& aPreset, IMPEDANCE_STACKUP& aStackup );

// What a layer of the custom stackup can be given
constexpr int    IMPEDANCE_MAX_COPPER_LAYERS = 32;
constexpr double IMPEDANCE_MIN_LAYER_THICKNESS_MM = 0.001;
constexpr double IMPEDANCE_MAX_LAYER_THICKNESS_MM = 10.0;
constexpr double IMPEDANCE_MAX_EPSILON_R = 200.0;

/**
 * Build a custom stackup with @a aCopperLayers copper layers.
 *
 * The stackup is symmetrical: the bottom half mirrors the top one.  When @a aPrevious has
 * at least four copper layers, the finished thickness, the copper thicknesses and the
 * dielectric next to the outer copper layers are taken from it; the other dielectrics share
 * the remaining thickness, 0.1 mm for each prepreg, as the board setup of the PCB editor
 * does.  Without such a stackup, 1.6 mm, 0.035 mm outer copper, 0.0175 mm inner copper and
 * a 0.1 mm prepreg are used.
 *
 * @param aCopperLayers is the number of copper layers; odd values are rounded up and the
 *                     range is 2 to #IMPEDANCE_MAX_COPPER_LAYERS.
 */
IMPEDANCE_STACKUP ImpedanceCustomStackup( const IMPEDANCE_STACKUP& aPrevious, int aCopperLayers );

/**
 * Update the copper layer count, the finished thickness and the description of @a aStackup
 * from its layers.  Call it after a layer of the custom stackup was changed.
 */
void ImpedanceRefreshStackup( IMPEDANCE_STACKUP& aStackup );

enum class IMPEDANCE_MODEL
{
    MICROSTRIP, ///< Outer layer trace over one reference plane
    STRIPLINE,  ///< Inner layer trace between two reference planes
    COPLANAR    ///< Outer layer trace over a reference plane with coplanar ground
};

enum class IMPEDANCE_MODE
{
    SINGLE_ENDED,
    DIFFERENTIAL
};

/// What #ImpedanceSynthesize() solves for
enum class IMPEDANCE_UNKNOWN
{
    WIDTH,
    GAP,
    IMPEDANCE
};

/**
 * The electrical and geometrical description of one trace (or pair) on a layer.
 *
 * Lengths are in metres, the frequency in Hz and the impedance in ohms.  #impedance is the
 * characteristic impedance for a single trace and the differential impedance for a pair.
 */
struct IMPEDANCE_INPUT
{
    IMPEDANCE_MODEL model = IMPEDANCE_MODEL::MICROSTRIP;
    IMPEDANCE_MODE  mode = IMPEDANCE_MODE::SINGLE_ENDED;

    double heightAbove = 0.0;      ///< Dielectric between the trace and the plane above
    double height = 0.0;           ///< Dielectric between the trace and the plane below
    double copperThickness = 0.0;
    double width = 0.0;
    double gap = 0.0;              ///< Pair spacing, or the gap to the coplanar ground
    double epsilonR = 4.5;
    double lossTangent = 0.02;
    double frequency = 1.0e9;
    double impedance = 50.0;

    bool   solderMask = false;
    double maskThickness = 0.0;
    double maskEpsilonR = 3.5;
};

struct IMPEDANCE_RESULT
{
    bool   ok = false;
    double impedance = 0.0;        ///< ohms, the impedance of the trace as analysed
    double width = 0.0;            ///< m
    double gap = 0.0;              ///< m
    double epsilonEff = 0.0;
    double propDelay = 0.0;        ///< ps/mm
    double conductorLoss = 0.0;    ///< dB/mm
    double dielectricLoss = 0.0;   ///< dB/mm
    double minImpedance = 0.0;     ///< ohms, what the layer reaches when no trace met the
    double maxImpedance = 0.0;     ///< impedance, or the two sides of a step of the models
};

/**
 * @return the number of copper layers in @a aLayers.
 */
int ImpedanceCopperLayerCount( const std::vector<IMPEDANCE_LAYER>& aLayers );

/**
 * Describe the dielectric between copper layer @a aCopperIndex and the copper layers above
 * and below it.  A layer of permittivity 0 is given @a aDefaultEpsilonR and @a aAbove or
 * aBelow is left empty for an outer layer.
 *
 * @param aCopperIndex is the copper layer to describe, counted from the top of the board.
 * @return false if the stackup does not hold the requested copper layer.
 */
bool ImpedanceLayerDielectrics( const std::vector<IMPEDANCE_LAYER>& aLayers, int aCopperIndex,
                                double aDefaultEpsilonR, IMPEDANCE_DIELECTRIC& aAbove,
                                IMPEDANCE_DIELECTRIC& aBelow );

/**
 * Compute the impedance of the trace described by @a aInput.
 */
IMPEDANCE_RESULT ImpedanceAnalyse( const IMPEDANCE_INPUT& aInput );

/**
 * Find the trace width or the gap that meets the impedance in @a aInput.
 *
 * The transmission line engine is analysed repeatedly and the unknown is bisected, so the
 * result is either exact to double precision or reported as unreachable, in which case
 * #IMPEDANCE_RESULT::minImpedance and #IMPEDANCE_RESULT::maxImpedance hold the impedances
 * the layer can reach.  The models step from one formula to another at a few geometries;
 * when such a step skips the impedance, the result is not ok either and holds the
 * impedances on either side of the step.
 */
IMPEDANCE_RESULT ImpedanceSynthesize( const IMPEDANCE_INPUT& aInput, IMPEDANCE_UNKNOWN aUnknown );

#endif // STACKUP_IMPEDANCE_H
