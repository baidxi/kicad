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

#include <pcb_calculator_bridge.h>

#include <memory>

#include <nlohmann/json.hpp>
#include <wx/filename.h>

#include <base_units.h>
#include <board.h>
#include <board_design_settings.h>
#include <board_stackup_manager/board_stackup.h>
#include <board_stackup_manager/stackup_predefined_prms.h>
#include <confirm.h>
#include <footprint.h>
#include <layer_ids.h>
#include <lset.h>
#include <project/net_settings.h>
#include <pad.h>
#include <pcb_edit_frame.h>
#include <tool/actions.h>
#include <tool/tool_manager.h>

// The requests and replies are JSON objects shared with the calculator, which documents
// them in pcb_calculator/stackup_transfer.cpp.  The reply to a request is "success", the
// reason of a failure, or empty when the user declined the change.

namespace
{

using CALC_LAYER = CALCULATOR_STACKUP::LAYER;


int copperLayers( const CALCULATOR_STACKUP& aStackup )
{
    int count = 0;

    for( const CALC_LAYER& layer : aStackup.layers )
    {
        if( layer.copper )
            count++;
    }

    return count;
}


int thicknessIU( const nlohmann::json& aJson )
{
    return pcbIUScale.mmToIU( aJson.value( "thickness_mm", 0.0 ) );
}


/// @return true when deleting @a aLayer from the board would lose board items
bool layerHasItems( BOARD& aBoard, PCB_LAYER_ID aLayer )
{
    if( aBoard.HasItemsOnLayer( aLayer ) )
        return true;

    for( FOOTPRINT* footprint : aBoard.Footprints() )
    {
        for( PAD* pad : footprint->Pads() )
        {
            if( pad->HasExplicitDefinitionForLayer( aLayer ) )
                return true;
        }
    }

    return false;
}

} // namespace


std::string BoardStackupForCalculator( const BOARD& aBoard )
{
    const BOARD_DESIGN_SETTINGS& settings = aBoard.GetDesignSettings();
    BOARD_STACKUP                defaultStackup;
    const BOARD_STACKUP*         stackup = &settings.GetStackupDescriptor();

    if( stackup->GetCount() == 0 )
    {
        // The board has no stackup yet: describe the one the editor would give it
        defaultStackup.BuildDefaultStackupList( &settings );
        stackup = &defaultStackup;
    }

    nlohmann::json layers = nlohmann::json::array();
    nlohmann::json solderMask;

    for( const BOARD_STACKUP_ITEM* item : stackup->GetList() )
    {
        if( !item->IsEnabled() )
            continue;

        switch( item->GetType() )
        {
        case BS_ITEM_TYPE_COPPER:
            layers.push_back( { { "type", "copper" },
                                { "layer", LSET::Name( item->GetBrdLayerId() ).ToStdString() },
                                { "thickness_mm", pcbIUScale.IUTomm( item->GetThickness() ) } } );
            break;

        case BS_ITEM_TYPE_DIELECTRIC:
        {
            nlohmann::json sublayers = nlohmann::json::array();

            for( int i = 0; i < item->GetSublayersCount(); ++i )
            {
                sublayers.push_back(
                        { { "thickness_mm", pcbIUScale.IUTomm( item->GetThickness( i ) ) },
                          { "material", item->GetMaterial( i ).ToStdString() },
                          { "epsilon_r", item->GetEpsilonR( i ) },
                          { "loss_tangent", item->GetLossTangent( i ) } } );
            }

            layers.push_back( { { "type", "dielectric" },
                                { "kind", item->GetTypeName() == KEY_CORE ? "core" : "prepreg" },
                                { "sublayers", sublayers } } );
            break;
        }

        case BS_ITEM_TYPE_SOLDERMASK:
            if( item->GetBrdLayerId() == F_Mask )
            {
                solderMask = { { "thickness_mm", pcbIUScale.IUTomm( item->GetThickness() ) },
                               { "epsilon_r", item->GetEpsilonR() } };
            }

            break;

        default:
            break;
        }
    }

    nlohmann::json json = {
        { "name", wxFileName( aBoard.GetFileName() ).GetFullName().ToStdString() },
        { "source", "board" },
        { "board_thickness_mm", pcbIUScale.IUTomm( settings.GetBoardThickness() ) },
        { "layers", layers }
    };

    if( !solderMask.is_null() )
        json["solder_mask"] = solderMask;

    return json.dump();
}


bool ReadCalculatorStackup( const std::string& aJson, CALCULATOR_STACKUP& aStackup,
                            wxString& aError )
{
    nlohmann::json json = nlohmann::json::parse( aJson, nullptr, false );
    aStackup = CALCULATOR_STACKUP();

    auto fail = [&aError]( const wxString& aReason )
    {
        aError = wxString::Format( _( "The stackup sent by the calculator is not valid: %s" ),
                                   aReason );
        return false;
    };

    if( json.is_discarded() || !json.is_object() || !json.contains( "layers" )
            || !json["layers"].is_array() )
    {
        return fail( _( "it has no list of layers" ) );
    }

    for( const nlohmann::json& entry : json["layers"] )
    {
        std::string type = entry.value( "type", "" );
        CALC_LAYER       layer;

        if( type == "copper" )
        {
            layer.copper = true;
            layer.thickness = thicknessIU( entry );
        }
        else if( type == "dielectric" && entry.contains( "sublayers" )
                 && entry["sublayers"].is_array() )
        {
            layer.core = ( entry.value( "kind", "prepreg" ) == "core" );

            for( const nlohmann::json& sublayer : entry["sublayers"] )
            {
                layer.sublayers.push_back( { thicknessIU( sublayer ),
                                             wxString::FromUTF8( sublayer.value( "material", "" ) ),
                                             sublayer.value( "epsilon_r", 0.0 ),
                                             sublayer.value( "loss_tangent", 0.0 ) } );
            }
        }
        else
        {
            return fail( _( "a layer is neither copper nor dielectric" ) );
        }

        aStackup.layers.push_back( layer );
    }

    // Copper layers and dielectrics alternate, with copper on both sides of the board
    if( aStackup.layers.size() % 2 == 0 )
        return fail( _( "copper layers and dielectrics do not alternate" ) );

    for( size_t i = 0; i < aStackup.layers.size(); ++i )
    {
        const CALC_LAYER& layer = aStackup.layers[i];

        if( ( i % 2 == 0 ) != layer.copper )
            return fail( _( "copper layers and dielectrics do not alternate" ) );

        if( layer.copper )
        {
            if( layer.thickness <= 0 )
                return fail( _( "a copper layer has no thickness" ) );
        }
        else if( layer.sublayers.empty() )
        {
            return fail( _( "a dielectric has no sublayer" ) );
        }
        else
        {
            for( const CALC_LAYER::SUBLAYER& sublayer : layer.sublayers )
            {
                if( sublayer.thickness <= 0 || sublayer.epsilonR <= 0.0 )
                    return fail( _( "a dielectric has no thickness or permittivity" ) );
            }
        }
    }

    int count = copperLayers( aStackup );

    if( count < 1 || count > MAX_CU_LAYERS )
        return fail( _( "the number of copper layers is not supported" ) );

    if( json.contains( "solder_mask" ) && json["solder_mask"].value( "thickness_mm", 0.0 ) > 0.0
            && json["solder_mask"].value( "epsilon_r", 0.0 ) > 0.0 )
    {
        aStackup.hasSolderMask = true;
        aStackup.maskThickness = thicknessIU( json["solder_mask"] );
        aStackup.maskEpsilonR = json["solder_mask"].value( "epsilon_r", 0.0 );
    }

    aStackup.impedanceControlled = json.value( "impedance_controlled", true );

    aError = wxEmptyString;
    return true;
}


void ApplyCalculatorStackup( const CALCULATOR_STACKUP& aStackup, BOARD& aBoard )
{
    BOARD_DESIGN_SETTINGS& settings = aBoard.GetDesignSettings();
    int                    copperCount = copperLayers( aStackup );
    int                    oldCount = aBoard.GetCopperLayerCount();
    LSET                   wasEnabled = aBoard.GetEnabledLayers();

    if( copperCount != oldCount )
        aBoard.SetCopperLayerCount( copperCount );

    aBoard.SetVisibleLayers( aBoard.GetVisibleLayers()
                             | ( aBoard.GetEnabledLayers() & ~wasEnabled ) );

    if( copperCount > oldCount )
    {
        // Items with through holes reach every inner copper layer
        for( FOOTPRINT* footprint : aBoard.Footprints() )
        {
            for( PAD* pad : footprint->Pads() )
            {
                if( pad->HasHole() && pad->IsOnCopperLayer() )
                    pad->SetLayerSet( pad->GetLayerSet() | LSET::InternalCuMask() );
            }
        }
    }

    // Start from the default list, which holds the board's silk screen, solder mask and
    // paste layers for the new copper layer count, and swap its copper and dielectric
    // items for the ones that were sent
    BOARD_STACKUP& current = settings.GetStackupDescriptor();
    BOARD_STACKUP  defaults;
    BOARD_STACKUP  rebuilt;
    bool           inserted = false;

    defaults.BuildDefaultStackupList( &settings );

    for( const BOARD_STACKUP_ITEM* item : defaults.GetList() )
    {
        if( item->GetType() == BS_ITEM_TYPE_COPPER || item->GetType() == BS_ITEM_TYPE_DIELECTRIC )
        {
            if( !inserted )
            {
                int copper = 0;
                int dielectric = 0;

                // Copper layer ids are not consecutive, so take them from the mask
                LSEQ copperIds = LSET::AllCuMask( copperCount ).CuStack();

                for( const CALC_LAYER& layer : aStackup.layers )
                {
                    BOARD_STACKUP_ITEM* added = nullptr;

                    if( layer.copper )
                    {
                        added = new BOARD_STACKUP_ITEM( BS_ITEM_TYPE_COPPER );
                        added->SetBrdLayerId( copperIds[copper] );
                        added->SetThickness( layer.thickness );
                        copper++;
                    }
                    else
                    {
                        added = new BOARD_STACKUP_ITEM( BS_ITEM_TYPE_DIELECTRIC );
                        added->SetTypeName( layer.core ? KEY_CORE : KEY_PREPREG );
                        added->SetDielectricLayerId( ++dielectric );

                        for( size_t i = 0; i < layer.sublayers.size(); ++i )
                        {
                            const CALC_LAYER::SUBLAYER& sublayer = layer.sublayers[i];
                            int                    index = static_cast<int>( i );

                            if( i > 0 )
                                added->AddDielectricPrms( index );

                            // A fabricator's build-up is fixed: its thickness is what the
                            // impedance was calculated for
                            added->SetThickness( sublayer.thickness, index );
                            added->SetThicknessLocked( true, index );

                            if( sublayer.material.empty() )
                                added->SetMaterial( NotSpecifiedPrm(), index );
                            else
                                added->SetMaterial( sublayer.material, index );

                            added->SetEpsilonR( sublayer.epsilonR, index );
                            added->SetLossTangent( sublayer.lossTangent, index );
                        }
                    }

                    rebuilt.Add( added );
                }

                inserted = true;
            }

            continue;
        }

        BOARD_STACKUP_ITEM* copy = new BOARD_STACKUP_ITEM( *item );

        // Keep what the board says about its silk screen, solder mask and paste
        for( const BOARD_STACKUP_ITEM* existing : current.GetList() )
        {
            if( existing->GetBrdLayerId() == item->GetBrdLayerId()
                    && existing->GetType() == item->GetType() )
            {
                *copy = *existing;
                break;
            }
        }

        if( aStackup.hasSolderMask && item->GetType() == BS_ITEM_TYPE_SOLDERMASK )
        {
            copy->SetThickness( aStackup.maskThickness );
            copy->SetEpsilonR( aStackup.maskEpsilonR );
        }

        rebuilt.Add( copy );
    }

    current = rebuilt;

    // The finish and the edge settings are not the calculator's to change
    current.m_FinishType = defaults.m_FinishType;
    current.m_EdgeConnectorConstraints = defaults.m_EdgeConnectorConstraints;
    current.m_EdgePlating = defaults.m_EdgePlating;
    current.m_HasDielectricConstrains = aStackup.impedanceControlled;

    settings.m_HasStackup = true;
    settings.SetBoardThickness( current.BuildBoardThicknessFromStackup() );

    // Backdrill stub lengths come from layer distances, so they are stale now
    aBoard.BumpDrillModelGeneration();
}


bool ApplyStackupFromCalculator( PCB_EDIT_FRAME& aFrame, const std::string& aJson,
                                 wxString& aError )
{
    CALCULATOR_STACKUP stackup;

    if( !ReadCalculatorStackup( aJson, stackup, aError ) )
        return false;

    BOARD* board = aFrame.GetBoard();
    int    copperCount = copperLayers( stackup );
    int    oldCount = board->GetCopperLayerCount();

    // Copper layers that disappear take what lies on them
    LSET removed;
    bool hasItems = false;

    if( copperCount < oldCount )
    {
        removed = LSET::AllCuMask( oldCount ) & ~LSET::AllCuMask( copperCount );

        for( PCB_LAYER_ID layer : removed )
        {
            if( layerHasItems( *board, layer ) )
            {
                hasItems = true;
                break;
            }
        }
    }

    if( hasItems )
    {
        wxString message = wxString::Format(
                _( "The stackup has %d copper layers but the board has %d.\n\n"
                   "Items on the removed layers will be deleted. This cannot be undone.\n\n"
                   "Apply the stackup anyway?" ),
                copperCount, oldCount );

        if( !IsOK( &aFrame, message ) )
            return false;
    }

    if( hasItems )
    {
        aFrame.GetToolManager()->RunAction( ACTIONS::selectionClear );

        for( PCB_LAYER_ID layer : removed )
            board->RemoveAllItemsOnLayer( layer );

        // RemoveAllItemsOnLayer() deletes items behind the view's back, so rebuild the view
        aFrame.GetCanvas()->DisplayBoard( board );

        // Undo states may hold copies of pointers that were just deleted
        aFrame.ClearUndoRedoList();
    }

    ApplyCalculatorStackup( stackup, *board );

    aFrame.OnModify();
    aFrame.RefreshProjectSettings();

    return true;
}


bool AddCalculatorNetclass( const std::string& aJson, BOARD& aBoard, wxString& aError )
{
    nlohmann::json json = nlohmann::json::parse( aJson, nullptr, false );

    if( json.is_discarded() || !json.is_object() || !json.contains( "name" ) )
    {
        aError = _( "The net class sent by the calculator could not be read." );
        return false;
    }

    wxString name = wxString::FromUTF8( json["name"].get<std::string>() );

    name.Trim( true );
    name.Trim( false );

    if( name.IsEmpty() )
    {
        aError = _( "The net class has no name." );
        return false;
    }

    NET_SETTINGS* netSettings = aBoard.GetDesignSettings().m_NetSettings.get();

    if( netSettings->HasNetclass( name ) )
    {
        aError = wxString::Format( _( "The project already has a net class named '%s'." ), name );
        return false;
    }

    // Only the sizes that were sent are set; the net class inherits the rest
    auto netclass = std::make_shared<NETCLASS>( name, false );

    auto sizeIU = [&json]( const char* aKey ) -> int
    {
        return pcbIUScale.mmToIU( json[aKey].get<double>() );
    };

    if( json.contains( "track_width_mm" ) && json["track_width_mm"].get<double>() > 0.0 )
        netclass->SetTrackWidth( sizeIU( "track_width_mm" ) );

    if( json.contains( "diff_pair_width_mm" ) && json["diff_pair_width_mm"].get<double>() > 0.0 )
        netclass->SetDiffPairWidth( sizeIU( "diff_pair_width_mm" ) );

    if( json.contains( "diff_pair_gap_mm" ) && json["diff_pair_gap_mm"].get<double>() > 0.0 )
        netclass->SetDiffPairGap( sizeIU( "diff_pair_gap_mm" ) );

    if( json.contains( "description" ) )
        netclass->SetDescription( wxString::FromUTF8( json["description"].get<std::string>() ) );

    netclass->SetPriority( static_cast<int>( netSettings->GetNetclasses().size() ) );

    netSettings->SetNetclass( name, netclass );

    aError = wxEmptyString;
    return true;
}


bool AddNetclassFromCalculator( PCB_EDIT_FRAME& aFrame, const std::string& aJson,
                                wxString& aError )
{
    if( !AddCalculatorNetclass( aJson, *aFrame.GetBoard(), aError ) )
        return false;

    // Net classes are saved with the board, so make the editor ask for that save
    aFrame.OnModify();
    aFrame.RefreshProjectSettings();

    return true;
}
