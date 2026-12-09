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

#include <stackup_impedance.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <unordered_map>
#include <utility>

#include <transline_calculations/coplanar.h>
#include <transline_calculations/coupled_microstrip.h>
#include <transline_calculations/coupled_stripline.h>
#include <transline_calculations/microstrip.h>
#include <transline_calculations/stripline.h>

#include <wx/intl.h>

namespace
{

using TCP = TRANSLINE_PARAMETERS;
using RESULT_MAP = std::unordered_map<TCP, std::pair<double, TRANSLINE_STATUS>>;

// Conductivity of copper in S/m, the conductor the transmission line page assumes
constexpr double COPPER_SIGMA = 1.0 / 1.72e-8;

// Losses are computed for a one millimetre length so that they are already per millimetre
constexpr double REFERENCE_LENGTH = 1.0e-3;

// A cover this far away does not affect the trace
constexpr double NO_COVER_HEIGHT = 1.0e20;

// Bounds of the search for a trace width or a gap, in metres.  The lower bound is well
// below anything a fabricator can etch, so "no solution" also covers targets that would
// only be reachable with an unmanufacturable trace.
constexpr double MIN_DIMENSION = 1.0e-5;
constexpr double MAX_DIMENSION = 20.0e-3;

// A typical loss tangent for liquid photo imageable solder mask
constexpr double MASK_LOSS_TANGENT = 0.025;

template <typename T>
void setDielectricModel( T& aCalc, const IMPEDANCE_INPUT& aInput )
{
    aCalc.SetParameter( TCP::DIELECTRIC_MODEL_SEL,
                        static_cast<double>( DIELECTRIC_MODEL::CONSTANT ) );
    aCalc.SetParameter( TCP::EPSILONR_SPEC_FREQ, aInput.frequency );
}

template <typename T>
void setSolderMask( T& aCalc, const IMPEDANCE_INPUT& aInput, bool aIncludeFillsGaps = false )
{
    aCalc.SetParameter( TCP::SOLDERMASK_PRESENT, aInput.solderMask ? 1.0 : 0.0 );
    aCalc.SetParameter( TCP::SOLDERMASK_THICKNESS, aInput.maskThickness );
    aCalc.SetParameter( TCP::SOLDERMASK_EPSILONR, aInput.maskEpsilonR );
    aCalc.SetParameter( TCP::SOLDERMASK_TAND, MASK_LOSS_TANGENT );

    if( aIncludeFillsGaps )
        aCalc.SetParameter( TCP::SOLDERMASK_FILLS_GAPS, 1.0 );
}

double resultValue( const RESULT_MAP& aResults, TCP aParameter )
{
    auto it = aResults.find( aParameter );

    if( it == aResults.end() )
        return std::numeric_limits<double>::quiet_NaN();

    return it->second.first;
}

IMPEDANCE_RESULT analyseMicrostrip( const IMPEDANCE_INPUT& aInput, double aWidth )
{
    MICROSTRIP calc;
    calc.SetParameter( TCP::EPSILONR, aInput.epsilonR );
    calc.SetParameter( TCP::TAND, aInput.lossTangent );
    calc.SetParameter( TCP::H, aInput.height );
    calc.SetParameter( TCP::H_T, NO_COVER_HEIGHT );
    calc.SetParameter( TCP::PHYS_WIDTH, aWidth );
    calc.SetParameter( TCP::T, aInput.copperThickness );
    calc.SetParameter( TCP::FREQUENCY, aInput.frequency );
    calc.SetParameter( TCP::PHYS_LEN, REFERENCE_LENGTH );
    calc.SetParameter( TCP::SIGMA, COPPER_SIGMA );
    calc.SetParameter( TCP::ROUGH, 0.0 );
    calc.SetParameter( TCP::MUR, 1.0 );
    calc.SetParameter( TCP::MURC, 1.0 );
    calc.SetParameter( TCP::ANG_L, 0.0 );
    setDielectricModel( calc, aInput );
    setSolderMask( calc, aInput );
    calc.Analyse();

    RESULT_MAP& results = calc.GetAnalysisResults();

    IMPEDANCE_RESULT result;
    result.ok = results[TCP::Z0].second != TRANSLINE_STATUS::TS_ERROR;
    result.impedance = resultValue( results, TCP::Z0 );
    result.width = aWidth;
    result.epsilonEff = resultValue( results, TCP::EPSILON_EFF );
    result.propDelay = resultValue( results, TCP::UNIT_PROP_DELAY ) / 10.0;
    result.conductorLoss = resultValue( results, TCP::ATTEN_COND );
    result.dielectricLoss = resultValue( results, TCP::ATTEN_DILECTRIC );

    return result;
}

IMPEDANCE_RESULT analyseCoupledMicrostrip( const IMPEDANCE_INPUT& aInput, double aWidth,
                                            double aGap )
{
    COUPLED_MICROSTRIP calc;
    calc.SetParameter( TCP::EPSILONR, aInput.epsilonR );
    calc.SetParameter( TCP::TAND, aInput.lossTangent );
    calc.SetParameter( TCP::H, aInput.height );
    calc.SetParameter( TCP::H_T, NO_COVER_HEIGHT );
    calc.SetParameter( TCP::PHYS_WIDTH, aWidth );
    calc.SetParameter( TCP::PHYS_S, aGap );
    calc.SetParameter( TCP::T, aInput.copperThickness );
    calc.SetParameter( TCP::FREQUENCY, aInput.frequency );
    calc.SetParameter( TCP::PHYS_LEN, REFERENCE_LENGTH );
    calc.SetParameter( TCP::SIGMA, COPPER_SIGMA );
    calc.SetParameter( TCP::ROUGH, 0.0 );
    calc.SetParameter( TCP::MURC, 1.0 );
    calc.SetParameter( TCP::ANG_L, 0.0 );
    calc.SetParameter( TCP::Z0_E, 0.0 );
    calc.SetParameter( TCP::Z0_O, 0.0 );
    calc.SetParameter( TCP::Z_DIFF, 0.0 );
    setDielectricModel( calc, aInput );
    setSolderMask( calc, aInput );
    calc.Analyse();

    RESULT_MAP& results = calc.GetAnalysisResults();

    IMPEDANCE_RESULT result;
    result.ok = results[TCP::Z_DIFF].second != TRANSLINE_STATUS::TS_ERROR;
    result.impedance = resultValue( results, TCP::Z_DIFF );
    result.width = aWidth;
    result.gap = aGap;
    result.epsilonEff = resultValue( results, TCP::EPSILON_EFF_ODD );
    result.propDelay = resultValue( results, TCP::UNIT_PROP_DELAY_ODD ) / 10.0;
    result.conductorLoss = resultValue( results, TCP::ATTEN_COND_ODD );
    result.dielectricLoss = resultValue( results, TCP::ATTEN_DILECTRIC_ODD );

    return result;
}

IMPEDANCE_RESULT analyseStripline( const IMPEDANCE_INPUT& aInput, double aWidth )
{
    STRIPLINE calc;
    calc.SetParameter( TCP::EPSILONR, aInput.epsilonR );
    calc.SetParameter( TCP::TAND, aInput.lossTangent );
    // The engine takes the spacing of the two planes and the distance from the upper
    // plane to the surface of the trace.
    calc.SetParameter( TCP::H, aInput.heightAbove + aInput.copperThickness + aInput.height );
    calc.SetParameter( TCP::STRIPLINE_A, aInput.heightAbove );
    calc.SetParameter( TCP::PHYS_WIDTH, aWidth );
    calc.SetParameter( TCP::T, aInput.copperThickness );
    calc.SetParameter( TCP::FREQUENCY, aInput.frequency );
    calc.SetParameter( TCP::PHYS_LEN, REFERENCE_LENGTH );
    calc.SetParameter( TCP::SIGMA, COPPER_SIGMA );
    calc.SetParameter( TCP::MURC, 1.0 );
    calc.SetParameter( TCP::ANG_L, 0.0 );
    calc.SetParameter( TCP::Z0, 0.0 );
    setDielectricModel( calc, aInput );
    calc.Analyse();

    RESULT_MAP& results = calc.GetAnalysisResults();

    IMPEDANCE_RESULT result;
    result.ok = results[TCP::Z0].second != TRANSLINE_STATUS::TS_ERROR;
    result.impedance = resultValue( results, TCP::Z0 );
    result.width = aWidth;
    result.epsilonEff = resultValue( results, TCP::EPSILON_EFF );
    result.propDelay = resultValue( results, TCP::UNIT_PROP_DELAY ) / 10.0;
    result.conductorLoss = resultValue( results, TCP::LOSS_CONDUCTOR );
    result.dielectricLoss = resultValue( results, TCP::LOSS_DIELECTRIC );

    return result;
}

IMPEDANCE_RESULT analyseCoupledStripline( const IMPEDANCE_INPUT& aInput, double aWidth,
                                          double aGap )
{
    COUPLED_STRIPLINE calc;
    calc.SetParameter( TCP::EPSILONR, aInput.epsilonR );
    calc.SetParameter( TCP::TAND, aInput.lossTangent );
    calc.SetParameter( TCP::H, aInput.heightAbove + aInput.copperThickness + aInput.height );
    // Unlike the single stripline engine, this one takes the distance from the upper plane
    // to the middle of the trace, and goes through its centred calculation when that is
    // half of the spacing of the planes
    calc.SetParameter( TCP::STRIPLINE_A,
                       aInput.heightAbove + 0.5 * aInput.copperThickness );
    calc.SetParameter( TCP::PHYS_WIDTH, aWidth );
    calc.SetParameter( TCP::PHYS_S, aGap );
    calc.SetParameter( TCP::T, aInput.copperThickness );
    calc.SetParameter( TCP::FREQUENCY, aInput.frequency );
    calc.SetParameter( TCP::PHYS_LEN, REFERENCE_LENGTH );
    calc.SetParameter( TCP::SIGMA, COPPER_SIGMA );
    calc.SetParameter( TCP::ROUGH, 0.0 );
    calc.SetParameter( TCP::MUR, 1.0 );
    calc.SetParameter( TCP::MURC, 1.0 );
    calc.SetParameter( TCP::ANG_L, 0.0 );
    calc.SetParameter( TCP::Z0_E, 0.0 );
    calc.SetParameter( TCP::Z0_O, 0.0 );
    calc.SetParameter( TCP::Z_DIFF, 0.0 );
    calc.SetParameter( TCP::Z_COMM, 0.0 );
    calc.SetParameter( TCP::COUPLING_K, 0.0 );
    setDielectricModel( calc, aInput );
    calc.Analyse();

    RESULT_MAP& results = calc.GetAnalysisResults();

    IMPEDANCE_RESULT result;
    result.ok = results[TCP::Z_DIFF].second != TRANSLINE_STATUS::TS_ERROR;
    result.impedance = resultValue( results, TCP::Z_DIFF );
    result.width = aWidth;
    result.gap = aGap;
    result.epsilonEff = resultValue( results, TCP::EPSILON_EFF_ODD );
    result.conductorLoss = resultValue( results, TCP::ATTEN_COND_ODD );
    result.dielectricLoss = resultValue( results, TCP::ATTEN_DILECTRIC_ODD );

    // The coupled stripline engine publishes no odd mode delay; the homogeneous medium
    // makes it a function of the permittivity alone.
    result.propDelay = std::sqrt( result.epsilonEff ) * ( 1.0e10 / 2.99e8 ) / 10.0;

    return result;
}

IMPEDANCE_RESULT analyseCoplanar( const IMPEDANCE_INPUT& aInput, double aWidth, double aGap )
{
    COPLANAR calc;
    calc.SetParameter( TCP::EPSILONR, aInput.epsilonR );
    calc.SetParameter( TCP::TAND, aInput.lossTangent );
    calc.SetParameter( TCP::H, aInput.height );
    calc.SetParameter( TCP::PHYS_WIDTH, aWidth );
    calc.SetParameter( TCP::PHYS_S, aGap );
    calc.SetParameter( TCP::T, aInput.copperThickness );
    calc.SetParameter( TCP::FREQUENCY, aInput.frequency );
    calc.SetParameter( TCP::PHYS_LEN, REFERENCE_LENGTH );
    calc.SetParameter( TCP::SIGMA, COPPER_SIGMA );
    calc.SetParameter( TCP::MURC, 1.0 );
    calc.SetParameter( TCP::ANG_L, 0.0 );
    calc.SetParameter( TCP::Z0, 0.0 );
    // The plane under the trace is always there on a multilayer board.
    calc.SetParameter( TCP::CPW_BACKMETAL, 1.0 );
    setDielectricModel( calc, aInput );
    setSolderMask( calc, aInput, true );
    calc.Analyse();

    RESULT_MAP& results = calc.GetAnalysisResults();

    IMPEDANCE_RESULT result;
    result.ok = results[TCP::Z0].second != TRANSLINE_STATUS::TS_ERROR;
    result.impedance = resultValue( results, TCP::Z0 );
    result.width = aWidth;
    result.gap = aGap;
    result.epsilonEff = resultValue( results, TCP::EPSILON_EFF );
    result.propDelay = resultValue( results, TCP::UNIT_PROP_DELAY ) / 10.0;
    result.conductorLoss = resultValue( results, TCP::LOSS_CONDUCTOR );
    result.dielectricLoss = resultValue( results, TCP::LOSS_DIELECTRIC );

    return result;
}

/// Evaluate the trace for the unknown @a aX with everything else taken from @a aInput
IMPEDANCE_RESULT evaluate( const IMPEDANCE_INPUT& aInput, IMPEDANCE_UNKNOWN aUnknown, double aX )
{
    IMPEDANCE_INPUT input = aInput;

    // Nothing is searched when the impedance itself is analysed
    if( aUnknown == IMPEDANCE_UNKNOWN::WIDTH )
        input.width = aX;
    else if( aUnknown == IMPEDANCE_UNKNOWN::GAP )
        input.gap = aX;

    if( input.model == IMPEDANCE_MODEL::STRIPLINE )
    {
        if( input.mode == IMPEDANCE_MODE::DIFFERENTIAL )
            return analyseCoupledStripline( input, input.width, input.gap );

        return analyseStripline( input, input.width );
    }

    if( input.model == IMPEDANCE_MODEL::COPLANAR )
        return analyseCoplanar( input, input.width, input.gap );

    if( input.mode == IMPEDANCE_MODE::DIFFERENTIAL )
        return analyseCoupledMicrostrip( input, input.width, input.gap );

    return analyseMicrostrip( input, input.width );
}

/// @return the impedance for @a aX, or NaN when the model does not evaluate there
double impedanceAt( const IMPEDANCE_INPUT& aInput, IMPEDANCE_UNKNOWN aUnknown, double aX )
{
    IMPEDANCE_RESULT result = evaluate( aInput, aUnknown, aX );

    if( !result.ok || !std::isfinite( result.impedance ) )
        return std::numeric_limits<double>::quiet_NaN();

    return result.impedance;
}

/**
 * Find the point where the impedance crosses @a aTarget between @a aLow and @a aHigh.
 *
 * The impedance of a trace falls with its width and rises with its gap, so it is monotonic
 * in the unknown and bisection always converges.
 *
 * @param aLowImpedance and aHighImpedance receive the impedances at the ends of the
 *                      interval that is left: the bounds when the target is outside them,
 *                      or the two sides of a step of the model.
 * @return the solution, or a NaN when the target is outside [impedance(aLow),
 *         impedance(aHigh)].
 */
double bisect( const IMPEDANCE_INPUT& aInput, IMPEDANCE_UNKNOWN aUnknown, double aTarget,
               double aLow, double aHigh, double& aLowImpedance, double& aHighImpedance )
{
    double low = aLow;
    double high = aHigh;
    double fLow = impedanceAt( aInput, aUnknown, low );
    double fHigh = impedanceAt( aInput, aUnknown, high );

    // The closed form models stop evaluating for extreme geometries; move the bound until
    // they do.
    for( int i = 0; i < 40 && std::isnan( fLow ); ++i )
    {
        low *= 10.0;
        fLow = impedanceAt( aInput, aUnknown, low );
    }

    for( int i = 0; i < 40 && std::isnan( fHigh ); ++i )
    {
        high *= 0.5;
        fHigh = impedanceAt( aInput, aUnknown, high );
    }

    aLowImpedance = std::min( fLow, fHigh );
    aHighImpedance = std::max( fLow, fHigh );

    if( std::isnan( fLow ) || std::isnan( fHigh ) || aTarget < aLowImpedance
        || aTarget > aHighImpedance )
    {
        return std::numeric_limits<double>::quiet_NaN();
    }

    while( high - low > 1.0e-10 )
    {
        double middle = ( low + high ) / 2.0;
        double fMiddle = impedanceAt( aInput, aUnknown, middle );

        if( std::isnan( fMiddle ) )
            break;

        // Keep the half the target is in: its ends evaluate to opposite sides of the target.
        if( ( fLow - aTarget ) * ( fMiddle - aTarget ) <= 0.0 )
        {
            high = middle;
            fHigh = fMiddle;
        }
        else
        {
            low = middle;
            fLow = fMiddle;
        }
    }

    aLowImpedance = std::min( fLow, fHigh );
    aHighImpedance = std::max( fLow, fHigh );

    return ( low + high ) / 2.0;
}

/// Append the materials of a dielectric stack to @a aDescription, merging repeated plies
void describeDielectric( const IMPEDANCE_LAYER& aLayer,
                         std::vector<std::pair<wxString, int>>& aParts )
{
    wxString material = aLayer.material;

    if( aLayer.type == FAB_LAYER_TYPE::CORE )
        material.Replace( wxS( "FR-4 core" ), wxS( "core" ) );

    if( !aParts.empty() && aParts.back().first == material )
        aParts.back().second += 1;
    else
        aParts.emplace_back( material, 1 );
}

} // namespace


void ImpedanceStackupFromPreset( const FAB_MANUFACTURER& aManufacturer,
                                 const FAB_STACKUP& aPreset, IMPEDANCE_STACKUP& aStackup )
{
    aStackup = IMPEDANCE_STACKUP();
    aStackup.name = aPreset.name;
    aStackup.description = aPreset.description;
    aStackup.source = aManufacturer.name;
    aStackup.url = aManufacturer.url;
    aStackup.copperLayers = aPreset.copperLayers;
    aStackup.boardThickness = aPreset.boardThickness;
    aStackup.defaultEpsilonR = aManufacturer.defaultEpsilonR;
    aStackup.maskThickness = aManufacturer.maskThickness;
    aStackup.maskEpsilonR = aManufacturer.maskEpsilonR;

    for( const FAB_LAYER& layer : aPreset.layers )
    {
        aStackup.layers.push_back(
                { layer.type, layer.thickness, layer.material, layer.epsilonR } );
    }
}


namespace
{

// The copper of a custom stackup that starts from the defaults: 1 oz outside, 0.5 oz inside
constexpr double DEFAULT_OUTER_COPPER_MM = 0.035;
constexpr double DEFAULT_INNER_COPPER_MM = 0.0175;

// The board setup of the PCB editor gives every prepreg this thickness and lets the cores
// take what is left of the board thickness
constexpr double DEFAULT_PREPREG_MM = 0.1;
constexpr double DEFAULT_BOARD_THICKNESS_MM = 1.6;

wxString formatMm( double aValue )
{
    return wxString::Format( wxS( "%.*g" ), 4, aValue );
}

/// @return the thickness weighted permittivity of @a aLayers, or @a aDefault when they have
///         none
double meanEpsilonR( const std::vector<IMPEDANCE_LAYER>& aLayers, double aDefault )
{
    double thickness = 0.0;
    double sum = 0.0;

    for( const IMPEDANCE_LAYER& layer : aLayers )
    {
        if( !( layer.epsilonR > 0.0 ) )
            return aDefault;

        thickness += layer.thickness;
        sum += layer.thickness * layer.epsilonR;
    }

    return ( thickness > 0.0 ) ? sum / thickness : aDefault;
}

} // namespace


IMPEDANCE_STACKUP ImpedanceCustomStackup( const IMPEDANCE_STACKUP& aPrevious, int aCopperLayers )
{
    aCopperLayers += aCopperLayers % 2;
    aCopperLayers = std::clamp( aCopperLayers, 2, IMPEDANCE_MAX_COPPER_LAYERS );

    IMPEDANCE_STACKUP stackup;

    stackup.defaultEpsilonR = ( aPrevious.defaultEpsilonR > 0.0 ) ? aPrevious.defaultEpsilonR
                                                                  : 4.5;
    stackup.maskThickness = aPrevious.maskThickness;
    stackup.maskEpsilonR = aPrevious.maskEpsilonR;

    // What the previous stackup contributes: the copper thicknesses and the dielectric
    // between its first two copper layers
    double                      outerCopper = DEFAULT_OUTER_COPPER_MM;
    double                      innerCopper = DEFAULT_INNER_COPPER_MM;
    double                      total = DEFAULT_BOARD_THICKNESS_MM;
    double                      previousTotal = 0.0;
    int                         copper = 0;
    std::vector<IMPEDANCE_LAYER> betweenOuter;

    for( const IMPEDANCE_LAYER& layer : aPrevious.layers )
    {
        previousTotal += layer.thickness;

        if( layer.type == FAB_LAYER_TYPE::COPPER )
        {
            if( copper == 0 )
                outerCopper = layer.thickness;
            else if( copper == 1 )
                innerCopper = layer.thickness;

            copper++;
        }
        else if( copper == 1 )
        {
            betweenOuter.push_back( layer );
        }
    }

    double topEpsilonR = meanEpsilonR( betweenOuter, stackup.defaultEpsilonR );

    // A stackup with two copper layers has its single core in the middle of the board, not
    // next to the outer copper layers
    if( copper < 4 )
    {
        betweenOuter.clear();
        outerCopper = DEFAULT_OUTER_COPPER_MM;
        innerCopper = DEFAULT_INNER_COPPER_MM;
        total = DEFAULT_BOARD_THICKNESS_MM;
    }
    else
    {
        total = previousTotal;
    }

    if( betweenOuter.empty() )
    {
        betweenOuter.push_back( { FAB_LAYER_TYPE::PREPREG, DEFAULT_PREPREG_MM,
                                  wxS( "FR-4 prepreg" ), topEpsilonR } );
    }

    if( !( outerCopper > 0.0 ) )
        outerCopper = DEFAULT_OUTER_COPPER_MM;

    if( !( innerCopper > 0.0 ) )
        innerCopper = DEFAULT_INNER_COPPER_MM;

    if( !( total > 0.0 ) )
        total = DEFAULT_BOARD_THICKNESS_MM;

    auto copperLayer = []( double aThickness ) -> IMPEDANCE_LAYER
    {
        return { FAB_LAYER_TYPE::COPPER, aThickness, wxEmptyString, 0.0 };
    };

    auto dielectricLayer = []( bool aCore, double aThickness, double aEpsilonR ) -> IMPEDANCE_LAYER
    {
        return { aCore ? FAB_LAYER_TYPE::CORE : FAB_LAYER_TYPE::PREPREG, aThickness,
                 aCore ? wxS( "FR-4 core" ) : wxS( "FR-4 prepreg" ), aEpsilonR };
    };

    if( aCopperLayers == 2 )
    {
        double core = std::max( total, 2.0 * outerCopper + DEFAULT_PREPREG_MM )
                      - 2.0 * outerCopper;

        stackup.layers = { copperLayer( outerCopper ),
                           dielectricLayer( true, core, topEpsilonR ),
                           copperLayer( outerCopper ) };
    }
    else
    {
        int    cores = aCopperLayers / 2 - 1;
        int    prepregs = aCopperLayers / 2 - 2;
        double topThickness = 0.0;

        for( const IMPEDANCE_LAYER& layer : betweenOuter )
            topThickness += layer.thickness;

        // What the inner dielectrics have left of the finished thickness
        double fixed = 2.0 * outerCopper + ( aCopperLayers - 2 ) * innerCopper
                       + 2.0 * topThickness;
        double coreThickness = ( total - fixed - prepregs * DEFAULT_PREPREG_MM ) / cores;
        double prepregThickness = DEFAULT_PREPREG_MM;

        // The cores would end up thinner than the prepregs: every inner dielectric gets the
        // same share, as in the board setup of the PCB editor
        if( !( coreThickness >= prepregThickness ) )
        {
            coreThickness = prepregThickness = ( total - fixed ) / ( aCopperLayers - 3 );

            if( !( coreThickness > 0.0 ) )
                coreThickness = prepregThickness = DEFAULT_PREPREG_MM;
        }

        // The top half of the board, up to the copper layer above the dielectric in its
        // middle.  A core comes first, then prepreg and core alternate, as in a pressed
        // laminate
        stackup.layers.push_back( copperLayer( outerCopper ) );

        for( const IMPEDANCE_LAYER& layer : betweenOuter )
            stackup.layers.push_back( layer );

        for( int gap = 2; gap < aCopperLayers / 2; ++gap )
        {
            stackup.layers.push_back( copperLayer( innerCopper ) );
            stackup.layers.push_back( dielectricLayer( gap % 2 == 0,
                                                       gap % 2 == 0 ? coreThickness
                                                                    : prepregThickness,
                                                       stackup.defaultEpsilonR ) );
        }

        stackup.layers.push_back( copperLayer( innerCopper ) );

        // The bottom half mirrors the top one
        size_t half = stackup.layers.size();

        for( size_t i = half; i-- > 0; )
        {
            IMPEDANCE_LAYER layer = stackup.layers[i];

            stackup.layers.push_back( layer );
        }

        // The dielectric in the middle belongs to both halves
        bool centreCore = ( aCopperLayers / 2 % 2 == 0 );

        stackup.layers.insert( stackup.layers.begin() + half,
                               dielectricLayer( centreCore,
                                                centreCore ? coreThickness : prepregThickness,
                                                stackup.defaultEpsilonR ) );
    }

    ImpedanceRefreshStackup( stackup );
    return stackup;
}


void ImpedanceRefreshStackup( IMPEDANCE_STACKUP& aStackup )
{
    aStackup.copperLayers = ImpedanceCopperLayerCount( aStackup.layers );
    aStackup.boardThickness = 0.0;

    for( const IMPEDANCE_LAYER& layer : aStackup.layers )
        aStackup.boardThickness += layer.thickness;

    if( aStackup.copperLayers < 2 )
    {
        aStackup.description = wxEmptyString;
        return;
    }

    double outer = 0.0;
    double inner = 0.0;
    int    copper = 0;

    for( const IMPEDANCE_LAYER& layer : aStackup.layers )
    {
        if( layer.type != FAB_LAYER_TYPE::COPPER )
            continue;

        if( copper == 0 )
            outer = layer.thickness;
        else if( copper == 1 )
            inner = layer.thickness;

        copper++;
    }

    wxString thickness = formatMm( aStackup.boardThickness );

    if( aStackup.copperLayers == 2 )
    {
        aStackup.description = wxString::Format( _( "%d layers, %s mm, %s mm copper" ),
                                                 aStackup.copperLayers, thickness,
                                                 formatMm( outer ) );
    }
    else
    {
        aStackup.description = wxString::Format( _( "%d layers, %s mm, %s mm outer and %s mm "
                                                    "inner copper" ),
                                                 aStackup.copperLayers, thickness,
                                                 formatMm( outer ), formatMm( inner ) );
    }
}


int ImpedanceCopperLayerCount( const std::vector<IMPEDANCE_LAYER>& aLayers )
{
    int count = 0;

    for( const IMPEDANCE_LAYER& layer : aLayers )
    {
        if( layer.type == FAB_LAYER_TYPE::COPPER )
            count++;
    }

    return count;
}


bool ImpedanceLayerDielectrics( const std::vector<IMPEDANCE_LAYER>& aLayers, int aCopperIndex,
                                double aDefaultEpsilonR, IMPEDANCE_DIELECTRIC& aAbove,
                                IMPEDANCE_DIELECTRIC& aBelow )
{
    aAbove = IMPEDANCE_DIELECTRIC();
    aBelow = IMPEDANCE_DIELECTRIC();

    size_t signal = 0;
    int    copperSeen = -1;

    for( size_t i = 0; i < aLayers.size(); ++i )
    {
        if( aLayers[i].type == FAB_LAYER_TYPE::COPPER && ++copperSeen == aCopperIndex )
        {
            signal = i;
            break;
        }
    }

    if( copperSeen != aCopperIndex )
        return false;

    // Summarise the dielectric layers in [aFirst, aLast)
    auto collect = [&]( size_t aFirst, size_t aLast, IMPEDANCE_DIELECTRIC& aDielectric )
    {
        std::vector<std::pair<wxString, int>> parts;

        for( size_t i = aFirst; i < aLast; ++i )
        {
            const IMPEDANCE_LAYER& layer = aLayers[i];
            double er = layer.epsilonR;

            if( er <= 0.0 )
            {
                er = aDefaultEpsilonR;
                aDielectric.published = false;
            }

            aDielectric.thickness += layer.thickness;
            aDielectric.epsilonR += er * layer.thickness;
            describeDielectric( layer, parts );
        }

        if( aDielectric.thickness > 0.0 )
            aDielectric.epsilonR /= aDielectric.thickness;

        for( size_t i = 0; i < parts.size(); ++i )
        {
            if( i > 0 )
                aDielectric.description += wxS( " + " );

            aDielectric.description += parts[i].first;

            if( parts[i].second > 1 )
                aDielectric.description += wxString::Format( wxS( " x%d" ), parts[i].second );
        }
    };

    // The dielectric above runs from the signal layer up to the next copper layer, the one
    // below from the signal layer down to the next copper layer.
    size_t top = signal;

    while( top > 0 && aLayers[top - 1].type != FAB_LAYER_TYPE::COPPER )
        top--;

    size_t bottom = signal + 1;

    while( bottom < aLayers.size() && aLayers[bottom].type != FAB_LAYER_TYPE::COPPER )
        bottom++;

    collect( top, signal, aAbove );
    collect( signal + 1, bottom, aBelow );

    return true;
}


IMPEDANCE_RESULT ImpedanceAnalyse( const IMPEDANCE_INPUT& aInput )
{
    IMPEDANCE_RESULT result = evaluate( aInput, IMPEDANCE_UNKNOWN::IMPEDANCE, 0.0 );

    if( !std::isfinite( result.impedance ) )
        result.ok = false;

    return result;
}


IMPEDANCE_RESULT ImpedanceSynthesize( const IMPEDANCE_INPUT& aInput, IMPEDANCE_UNKNOWN aUnknown )
{
    if( aUnknown == IMPEDANCE_UNKNOWN::IMPEDANCE )
        return ImpedanceAnalyse( aInput );

    double lowImpedance = 0.0;
    double highImpedance = 0.0;
    double solution = bisect( aInput, aUnknown, aInput.impedance, MIN_DIMENSION, MAX_DIMENSION,
                              lowImpedance, highImpedance );

    IMPEDANCE_RESULT result;

    if( std::isnan( solution ) )
    {
        result.minImpedance = lowImpedance;
        result.maxImpedance = highImpedance;
        return result;
    }

    result = evaluate( aInput, aUnknown, solution );
    result.ok = result.ok && std::isfinite( result.impedance );

    // The models step from one formula to another at a few geometries.  When such a step
    // skips the target, the trace found is as close as the model gets, not a solution.
    if( result.ok && std::abs( result.impedance - aInput.impedance ) > 0.01 )
    {
        result.minImpedance = lowImpedance;
        result.maxImpedance = highImpedance;
        result.ok = false;
    }

    return result;
}
