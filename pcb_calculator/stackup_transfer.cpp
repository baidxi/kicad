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

#include <stackup_transfer.h>

#include <utility>

#include <nlohmann/json.hpp>
#include <wx/intl.h>

// The messages are JSON objects shared with the PCB editor (see
// pcbnew/pcb_calculator_bridge.cpp):
//
//   {
//     "name": "JLC04161H-3313",          // where the stackup comes from
//     "source": "JLCPCB",
//     "url": "https://jlcpcb.com/impedance",
//     "impedance_controlled": true,
//     "board_thickness_mm": 1.6,         // nominal finished thickness, optional
//     "layers": [
//       { "type": "copper", "layer": "F.Cu", "thickness_mm": 0.035 },
//       { "type": "dielectric", "kind": "prepreg",
//         "sublayers": [ { "thickness_mm": 0.0994, "material": "3313", "epsilon_r": 4.1,
//                          "loss_tangent": 0.02 } ] },
//       ...
//     ],
//     "solder_mask": { "thickness_mm": 0.03048, "epsilon_r": 3.8 }   // optional
//   }
//
// Copper layers are named with the canonical KiCad layer names and listed from the top of
// the board down, so the dielectric between two copper layers is the item that follows the
// upper one.

namespace
{

/// @return the canonical name of copper layer @a aIndex, counted from the top of the board.
wxString copperLayerName( int aIndex, int aCount )
{
    if( aIndex == 0 )
        return wxS( "F.Cu" );

    if( aIndex == aCount - 1 )
        return wxS( "B.Cu" );

    return wxString::Format( wxS( "In%d.Cu" ), aIndex );
}


nlohmann::json sublayerToJson( const IMPEDANCE_LAYER& aLayer, double aDefaultEpsilonR,
                               double aLossTangent )
{
    return { { "thickness_mm", aLayer.thickness },
             { "material", aLayer.material.ToStdString() },
             { "epsilon_r", aLayer.epsilonR > 0.0 ? aLayer.epsilonR : aDefaultEpsilonR },
             { "loss_tangent", aLossTangent } };
}


nlohmann::json stackupJson( const IMPEDANCE_STACKUP& aStackup, double aLossTangent )
{
    nlohmann::json layers = nlohmann::json::array();
    int             copperIndex = 0;
    size_t          i = 0;

    while( i < aStackup.layers.size() )
    {
        const IMPEDANCE_LAYER& layer = aStackup.layers[i];

        if( layer.type == FAB_LAYER_TYPE::COPPER )
        {
            layers.push_back( { { "type", "copper" },
                                { "layer", copperLayerName( copperIndex++,
                                                            aStackup.copperLayers ).ToStdString() },
                                { "thickness_mm", layer.thickness } } );
            i++;
            continue;
        }

        // Everything up to the next copper layer is one dielectric.
        nlohmann::json sublayers = nlohmann::json::array();
        bool            prepreg = ( layer.type == FAB_LAYER_TYPE::PREPREG );

        for( ; i < aStackup.layers.size() && aStackup.layers[i].type != FAB_LAYER_TYPE::COPPER;
             i++ )
        {
            sublayers.push_back( sublayerToJson( aStackup.layers[i], aStackup.defaultEpsilonR,
                                                 aLossTangent ) );
        }

        layers.push_back( { { "type", "dielectric" },
                            { "kind", prepreg ? "prepreg" : "core" },
                            { "sublayers", sublayers } } );
    }

    nlohmann::json json = { { "name", aStackup.name.ToStdString() },
                            { "source", aStackup.source.ToStdString() },
                            { "url", aStackup.url.ToStdString() },
                            { "layers", layers } };

    if( aStackup.boardThickness > 0.0 )
        json["board_thickness_mm"] = aStackup.boardThickness;

    if( aStackup.maskThickness > 0.0 && aStackup.maskEpsilonR > 0.0 )
    {
        json["solder_mask"] = { { "thickness_mm", aStackup.maskThickness },
                                { "epsilon_r", aStackup.maskEpsilonR } };
    }

    return json;
}


bool stackupFromJson( const nlohmann::json& aJson, IMPEDANCE_STACKUP& aStackup )
{
    if( !aJson.is_object() || !aJson.contains( "layers" ) || !aJson["layers"].is_array() )
        return false;

    IMPEDANCE_STACKUP stackup;

    if( aJson.contains( "name" ) )
        stackup.name = wxString::FromUTF8( aJson["name"].get<std::string>() );

    if( aJson.contains( "source" ) )
    {
        std::string source = aJson["source"].get<std::string>();

        stackup.source = ( source == "board" ) ? _( "Board" )
                                                : wxString::FromUTF8( source.c_str() );
    }

    if( aJson.contains( "board_thickness_mm" ) )
        stackup.boardThickness = aJson["board_thickness_mm"].get<double>();

    for( const nlohmann::json& entry : aJson["layers"] )
    {
        std::string type = entry.value( "type", "" );

        if( type == "copper" )
        {
            stackup.layers.push_back( { FAB_LAYER_TYPE::COPPER,
                                        entry.value( "thickness_mm", 0.0 ), wxS( "Copper" ),
                                        0.0 } );
        }
        else if( type == "dielectric" && entry.contains( "sublayers" ) )
        {
            bool core = ( entry.value( "kind", "prepreg" ) == "core" );

            for( const nlohmann::json& sublayer : entry["sublayers"] )
            {
                stackup.layers.push_back( { core ? FAB_LAYER_TYPE::CORE : FAB_LAYER_TYPE::PREPREG,
                                            sublayer.value( "thickness_mm", 0.0 ),
                                            wxString::FromUTF8( sublayer.value( "material", "" ) ),
                                            sublayer.value( "epsilon_r", 0.0 ) } );
            }
        }
    }

    stackup.copperLayers = ImpedanceCopperLayerCount( stackup.layers );

    if( stackup.copperLayers == 0 )
        return false;

    if( aJson.contains( "solder_mask" ) )
    {
        stackup.maskThickness = aJson["solder_mask"].value( "thickness_mm", 0.0 );
        stackup.maskEpsilonR = aJson["solder_mask"].value( "epsilon_r", 0.0 );
    }

    aStackup = std::move( stackup );
    return true;
}

} // namespace


std::string StackupToJson( const IMPEDANCE_STACKUP& aStackup, double aLossTangent )
{
    return StackupToJsonValue( aStackup, aLossTangent ).dump();
}


nlohmann::json StackupToJsonValue( const IMPEDANCE_STACKUP& aStackup, double aLossTangent )
{
    return stackupJson( aStackup, aLossTangent );
}


bool StackupFromJson( const std::string& aJson, IMPEDANCE_STACKUP& aStackup )
{
    nlohmann::json json = nlohmann::json::parse( aJson, nullptr, false );

    if( json.is_discarded() )
        return false;

    return stackupFromJson( json, aStackup );
}


bool StackupFromJsonValue( const nlohmann::json& aJson, IMPEDANCE_STACKUP& aStackup )
{
    return stackupFromJson( aJson, aStackup );
}


std::string NetclassToJson( const wxString& aName, const wxString& aDescription,
                            std::optional<double> aTrackWidthMm,
                            std::optional<double> aDiffPairWidthMm,
                            std::optional<double> aDiffPairGapMm )
{
    nlohmann::json json = { { "name", aName.ToStdString() },
                            { "description", aDescription.ToStdString() } };

    if( aTrackWidthMm )
        json["track_width_mm"] = *aTrackWidthMm;

    if( aDiffPairWidthMm )
        json["diff_pair_width_mm"] = *aDiffPairWidthMm;

    if( aDiffPairGapMm )
        json["diff_pair_gap_mm"] = *aDiffPairGapMm;

    return json.dump();
}
