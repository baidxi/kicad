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

#include <qa_utils/wx_utils/unit_test_utils.h>

#include <board.h>
#include <board_design_settings.h>
#include <board_stackup_manager/board_stackup.h>
#include <board_stackup_manager/stackup_predefined_prms.h>
#include <layer_ids.h>
#include <lset.h>
#include <project/net_settings.h>
#include <netclass.h>
#include <pcb_calculator_bridge.h>

#include <nlohmann/json.hpp>

namespace
{

struct PCB_CALCULATOR_BRIDGE_FIXTURE
{
    PCB_CALCULATOR_BRIDGE_FIXTURE() :
            m_board( new BOARD() )
    {
    }

    std::unique_ptr<BOARD> m_board;
};

// A four layer build-up in the form the controlled impedance panel sends it
const char* FOUR_LAYERS = R"JSON(
{
  "name": "TEST04161H-3313",
  "source": "Test",
  "impedance_controlled": true,
  "board_thickness_mm": 1.6,
  "layers": [
    { "type": "copper", "layer": "F.Cu", "thickness_mm": 0.035 },
    { "type": "dielectric", "kind": "prepreg",
      "sublayers": [ { "thickness_mm": 0.0994, "material": "3313", "epsilon_r": 4.1,
                       "loss_tangent": 0.02 } ] },
    { "type": "copper", "layer": "In1.Cu", "thickness_mm": 0.0152 },
    { "type": "dielectric", "kind": "core",
      "sublayers": [ { "thickness_mm": 1.265, "material": "FR-4 core", "epsilon_r": 4.6,
                       "loss_tangent": 0.02 } ] },
    { "type": "copper", "layer": "In2.Cu", "thickness_mm": 0.0152 },
    { "type": "dielectric", "kind": "prepreg",
      "sublayers": [ { "thickness_mm": 0.0994, "material": "3313", "epsilon_r": 4.1,
                       "loss_tangent": 0.02 } ] },
    { "type": "copper", "layer": "B.Cu", "thickness_mm": 0.035 }
  ],
  "solder_mask": { "thickness_mm": 0.03048, "epsilon_r": 3.8 }
}
)JSON";

// The same board with the outer dielectric pressed from two prepregs
const char* TWO_SUBLAYERS = R"JSON(
{
  "layers": [
    { "type": "copper", "layer": "F.Cu", "thickness_mm": 0.035 },
    { "type": "dielectric", "kind": "prepreg",
      "sublayers": [ { "thickness_mm": 0.218, "material": "7628", "epsilon_r": 4.4,
                       "loss_tangent": 0.02 },
                     { "thickness_mm": 0.0764, "material": "1080", "epsilon_r": 3.91,
                       "loss_tangent": 0.02 } ] },
    { "type": "copper", "layer": "B.Cu", "thickness_mm": 0.035 }
  ]
}
)JSON";


CALCULATOR_STACKUP readStackup( const char* aJson )
{
    CALCULATOR_STACKUP stackup;
    wxString           error;

    BOOST_REQUIRE_MESSAGE( ReadCalculatorStackup( aJson, stackup, error ),
                            "ReadCalculatorStackup failed: " << error );
    BOOST_CHECK( error.empty() );

    return stackup;
}


/// @return the items of the board stackup of @a aType, in board order
std::vector<const BOARD_STACKUP_ITEM*> stackupItems( const BOARD& aBoard,
                                                     BOARD_STACKUP_ITEM_TYPE aType )
{
    std::vector<const BOARD_STACKUP_ITEM*> items;

    const BOARD_STACKUP& stackup = aBoard.GetDesignSettings().GetStackupDescriptor();

    for( const BOARD_STACKUP_ITEM* item : stackup.GetList() )
    {
        if( item->GetType() == aType )
            items.push_back( item );
    }

    return items;
}

} // namespace


BOOST_FIXTURE_TEST_SUITE( PcbCalculatorBridge, PCB_CALCULATOR_BRIDGE_FIXTURE )


// The request is read as it was sent
BOOST_AUTO_TEST_CASE( ReadStackup )
{
    CALCULATOR_STACKUP stackup = readStackup( FOUR_LAYERS );
    int                copper = 0;
    int                dielectrics = 0;

    BOOST_CHECK_EQUAL( stackup.layers.size(), 7u );
    BOOST_CHECK( stackup.impedanceControlled );

    for( const CALCULATOR_STACKUP::LAYER& layer : stackup.layers )
    {
        if( layer.copper )
            copper++;
        else
            dielectrics++;
    }

    BOOST_CHECK_EQUAL( copper, 4 );
    BOOST_CHECK_EQUAL( dielectrics, 3 );

    BOOST_CHECK_EQUAL( stackup.layers[0].thickness, pcbIUScale.mmToIU( 0.035 ) );
    BOOST_CHECK_EQUAL( stackup.layers[2].thickness, pcbIUScale.mmToIU( 0.0152 ) );

    const CALCULATOR_STACKUP::LAYER& prepreg = stackup.layers[1];

    BOOST_CHECK( !prepreg.core );
    BOOST_REQUIRE_EQUAL( prepreg.sublayers.size(), 1u );
    BOOST_CHECK_EQUAL( prepreg.sublayers[0].thickness, pcbIUScale.mmToIU( 0.0994 ) );
    BOOST_CHECK_EQUAL( prepreg.sublayers[0].material, wxString( "3313" ) );
    BOOST_CHECK_CLOSE( prepreg.sublayers[0].epsilonR, 4.1, 1e-9 );

    BOOST_CHECK( stackup.layers[3].core );
    BOOST_CHECK_EQUAL( stackup.layers[3].sublayers[0].thickness, pcbIUScale.mmToIU( 1.265 ) );

    BOOST_CHECK( stackup.hasSolderMask );
    BOOST_CHECK_EQUAL( stackup.maskThickness, pcbIUScale.mmToIU( 0.03048 ) );
    BOOST_CHECK_CLOSE( stackup.maskEpsilonR, 3.8, 1e-9 );
}


// Anything that does not build a board is refused before the board is touched
BOOST_AUTO_TEST_CASE( RefuseInvalidStackups )
{
    CALCULATOR_STACKUP stackup;
    wxString           error;

    nlohmann::json dielectricFirst = nlohmann::json::parse( FOUR_LAYERS );

    std::swap( dielectricFirst["layers"][0], dielectricFirst["layers"][1] );

    BOOST_CHECK( !ReadCalculatorStackup( dielectricFirst.dump(), stackup, error ) );
    BOOST_CHECK( !error.empty() );

    // The last copper layer missing leaves a dielectric at the bottom of the board
    nlohmann::json noBottomCopper = nlohmann::json::parse( FOUR_LAYERS );

    noBottomCopper["layers"].erase( noBottomCopper["layers"].end() - 1 );

    BOOST_CHECK( !ReadCalculatorStackup( noBottomCopper.dump(), stackup, error ) );

    // An inner dielectric missing puts two copper layers next to each other
    nlohmann::json noInnerDielectric = nlohmann::json::parse( FOUR_LAYERS );

    noInnerDielectric["layers"].erase( noInnerDielectric["layers"].begin() + 3 );

    BOOST_CHECK( !ReadCalculatorStackup( noInnerDielectric.dump(), stackup, error ) );

    nlohmann::json noThickness = nlohmann::json::parse( FOUR_LAYERS );

    noThickness["layers"][2]["thickness_mm"] = 0.0;

    BOOST_CHECK( !ReadCalculatorStackup( noThickness.dump(), stackup, error ) );

    nlohmann::json noPermittivity = nlohmann::json::parse( FOUR_LAYERS );

    noPermittivity["layers"][1]["sublayers"][0]["epsilon_r"] = 0.0;

    BOOST_CHECK( !ReadCalculatorStackup( noPermittivity.dump(), stackup, error ) );

    nlohmann::json notALayer = nlohmann::json::parse( FOUR_LAYERS );

    notALayer["layers"][0]["type"] = "silk";

    BOOST_CHECK( !ReadCalculatorStackup( notALayer.dump(), stackup, error ) );

    BOOST_CHECK( !ReadCalculatorStackup( "{ not json", stackup, error ) );
    BOOST_CHECK( !ReadCalculatorStackup( "{}", stackup, error ) );
}


// The stackup becomes the stackup of the board, with its copper layer count
BOOST_AUTO_TEST_CASE( ApplyStackup )
{
    BOARD_DESIGN_SETTINGS& settings = m_board->GetDesignSettings();

    settings.GetStackupDescriptor().m_FinishType = wxS( "ENIG" );

    BOOST_CHECK_NE( m_board->GetCopperLayerCount(), 4 );

    ApplyCalculatorStackup( readStackup( FOUR_LAYERS ), *m_board );

    BOOST_CHECK_EQUAL( m_board->GetCopperLayerCount(), 4 );
    BOOST_CHECK( m_board->GetEnabledLayers()[In1_Cu] );
    BOOST_CHECK( m_board->GetEnabledLayers()[In2_Cu] );
    BOOST_CHECK( m_board->GetVisibleLayers()[In1_Cu] );
    BOOST_CHECK( settings.m_HasStackup );
    BOOST_CHECK( settings.GetStackupDescriptor().m_HasDielectricConstrains );

    // The finish is the board's, not the calculator's
    BOOST_CHECK_EQUAL( settings.GetStackupDescriptor().m_FinishType, wxString( "ENIG" ) );

    std::vector<const BOARD_STACKUP_ITEM*> copper = stackupItems( *m_board, BS_ITEM_TYPE_COPPER );
    std::vector<const BOARD_STACKUP_ITEM*> dielectrics = stackupItems( *m_board,
                                                                      BS_ITEM_TYPE_DIELECTRIC );

    BOOST_REQUIRE_EQUAL( copper.size(), 4u );
    BOOST_REQUIRE_EQUAL( dielectrics.size(), 3u );

    BOOST_CHECK_EQUAL( copper[0]->GetBrdLayerId(), F_Cu );
    BOOST_CHECK_EQUAL( copper[1]->GetBrdLayerId(), In1_Cu );
    BOOST_CHECK_EQUAL( copper[2]->GetBrdLayerId(), In2_Cu );
    BOOST_CHECK_EQUAL( copper[3]->GetBrdLayerId(), B_Cu );
    BOOST_CHECK_EQUAL( copper[0]->GetThickness(), pcbIUScale.mmToIU( 0.035 ) );
    BOOST_CHECK_EQUAL( copper[1]->GetThickness(), pcbIUScale.mmToIU( 0.0152 ) );

    BOOST_CHECK_EQUAL( dielectrics[0]->GetTypeName(), KEY_PREPREG );
    BOOST_CHECK_EQUAL( dielectrics[1]->GetTypeName(), KEY_CORE );
    BOOST_CHECK_EQUAL( dielectrics[0]->GetThickness(), pcbIUScale.mmToIU( 0.0994 ) );
    BOOST_CHECK_EQUAL( dielectrics[1]->GetThickness(), pcbIUScale.mmToIU( 1.265 ) );
    BOOST_CHECK_EQUAL( dielectrics[0]->GetMaterial(), wxString( "3313" ) );
    BOOST_CHECK_CLOSE( dielectrics[0]->GetEpsilonR(), 4.1, 1e-9 );
    BOOST_CHECK_CLOSE( dielectrics[1]->GetEpsilonR(), 4.6, 1e-9 );

    // A fabricator's build-up is fixed
    BOOST_CHECK( dielectrics[0]->IsThicknessLocked() );
    BOOST_CHECK( dielectrics[1]->IsThicknessLocked() );

    // The board thickness follows the layers
    BOOST_CHECK_EQUAL( settings.GetBoardThickness(),
                       settings.GetStackupDescriptor().BuildBoardThicknessFromStackup() );

    // The solder mask the calculator sends replaces the board's
    for( const BOARD_STACKUP_ITEM* item : stackupItems( *m_board, BS_ITEM_TYPE_SOLDERMASK ) )
    {
        BOOST_CHECK_EQUAL( item->GetThickness(), pcbIUScale.mmToIU( 0.03048 ) );
        BOOST_CHECK_CLOSE( item->GetEpsilonR(), 3.8, 1e-9 );
    }
}


// A six layer build-up lands on the right copper layers
BOOST_AUTO_TEST_CASE( ApplySixLayerStackup )
{
    nlohmann::json request = nlohmann::json::parse( FOUR_LAYERS );
    nlohmann::json layers = nlohmann::json::array();

    layers.push_back( request["layers"][0] );
    layers.push_back( request["layers"][1] );
    layers.push_back( request["layers"][2] );
    layers.push_back( request["layers"][3] );
    layers.push_back( { { "type", "copper" }, { "thickness_mm", 0.0152 } } );
    layers.push_back( request["layers"][1] );
    layers.push_back( { { "type", "copper" }, { "thickness_mm", 0.0152 } } );
    layers.push_back( request["layers"][3] );
    layers.push_back( { { "type", "copper" }, { "thickness_mm", 0.0152 } } );
    layers.push_back( request["layers"][5] );
    layers.push_back( request["layers"][6] );
    request["layers"] = layers;

    ApplyCalculatorStackup( readStackup( request.dump().c_str() ), *m_board );

    std::vector<const BOARD_STACKUP_ITEM*> copper = stackupItems( *m_board, BS_ITEM_TYPE_COPPER );

    BOOST_REQUIRE_EQUAL( copper.size(), 6u );
    BOOST_CHECK_EQUAL( m_board->GetCopperLayerCount(), 6 );
    BOOST_CHECK_EQUAL( copper[0]->GetBrdLayerId(), F_Cu );
    BOOST_CHECK_EQUAL( copper[1]->GetBrdLayerId(), In1_Cu );
    BOOST_CHECK_EQUAL( copper[2]->GetBrdLayerId(), In2_Cu );
    BOOST_CHECK_EQUAL( copper[3]->GetBrdLayerId(), In3_Cu );
    BOOST_CHECK_EQUAL( copper[4]->GetBrdLayerId(), In4_Cu );
    BOOST_CHECK_EQUAL( copper[5]->GetBrdLayerId(), B_Cu );
    BOOST_CHECK_EQUAL( stackupItems( *m_board, BS_ITEM_TYPE_DIELECTRIC ).size(), 5u );
}


// What the board sends back is what the calculator sent
BOOST_AUTO_TEST_CASE( RoundTrip )
{
    CALCULATOR_STACKUP sent = readStackup( FOUR_LAYERS );

    ApplyCalculatorStackup( sent, *m_board );

    CALCULATOR_STACKUP read = readStackup( BoardStackupForCalculator( *m_board ).c_str() );

    BOOST_REQUIRE_EQUAL( read.layers.size(), sent.layers.size() );

    for( size_t i = 0; i < sent.layers.size(); ++i )
    {
        const CALCULATOR_STACKUP::LAYER& expected = sent.layers[i];
        const CALCULATOR_STACKUP::LAYER& actual = read.layers[i];

        BOOST_CHECK_EQUAL( actual.copper, expected.copper );
        BOOST_CHECK_EQUAL( actual.thickness, expected.thickness );
        BOOST_REQUIRE_EQUAL( actual.sublayers.size(), expected.sublayers.size() );

        for( size_t j = 0; j < expected.sublayers.size(); ++j )
        {
            BOOST_CHECK_EQUAL( actual.sublayers[j].thickness, expected.sublayers[j].thickness );
            BOOST_CHECK_EQUAL( actual.sublayers[j].material, expected.sublayers[j].material );
            BOOST_CHECK_CLOSE( actual.sublayers[j].epsilonR, expected.sublayers[j].epsilonR, 1e-9 );
        }
    }

    BOOST_CHECK( read.hasSolderMask );
    BOOST_CHECK_EQUAL( read.maskThickness, sent.maskThickness );
}


// Dielectrics pressed from several prepregs keep their sublayers
BOOST_AUTO_TEST_CASE( MultiSublayerDielectric )
{
    ApplyCalculatorStackup( readStackup( TWO_SUBLAYERS ), *m_board );

    std::vector<const BOARD_STACKUP_ITEM*> dielectrics = stackupItems( *m_board,
                                                                      BS_ITEM_TYPE_DIELECTRIC );

    BOOST_REQUIRE_EQUAL( dielectrics.size(), 1u );
    BOOST_REQUIRE_EQUAL( dielectrics[0]->GetSublayersCount(), 2 );
    BOOST_CHECK_EQUAL( dielectrics[0]->GetThickness( 0 ), pcbIUScale.mmToIU( 0.218 ) );
    BOOST_CHECK_EQUAL( dielectrics[0]->GetThickness( 1 ), pcbIUScale.mmToIU( 0.0764 ) );
    BOOST_CHECK_EQUAL( dielectrics[0]->GetMaterial( 0 ), wxString( "7628" ) );
    BOOST_CHECK_EQUAL( dielectrics[0]->GetMaterial( 1 ), wxString( "1080" ) );
    BOOST_CHECK_CLOSE( dielectrics[0]->GetEpsilonR( 1 ), 3.91, 1e-9 );
    BOOST_CHECK_EQUAL( m_board->GetCopperLayerCount(), 2 );
}


// A board without a stackup is described by the stackup the editor would give it
BOOST_AUTO_TEST_CASE( DescribeBoardWithoutStackup )
{
    m_board->GetDesignSettings().GetStackupDescriptor().RemoveAll();

    CALCULATOR_STACKUP stackup = readStackup( BoardStackupForCalculator( *m_board ).c_str() );

    int copper = 0;

    for( const CALCULATOR_STACKUP::LAYER& layer : stackup.layers )
    {
        if( layer.copper )
            copper++;
    }

    // The board stackup alternates copper and dielectric, starting with copper
    BOOST_REQUIRE( stackup.layers.size() >= 3u );
    BOOST_CHECK( stackup.layers[0].copper );
    BOOST_CHECK( !stackup.layers[1].copper );
    BOOST_CHECK_EQUAL( copper, m_board->GetCopperLayerCount() );

    // The default stackup carries the editor's default solder mask
    BOOST_CHECK( stackup.hasSolderMask );
    BOOST_CHECK( stackup.maskThickness > 0 );
}


// The net class gets the sizes that were sent and inherits the rest
BOOST_AUTO_TEST_CASE( AddNetclass )
{
    NET_SETTINGS* netSettings = m_board->GetDesignSettings().m_NetSettings.get();
    wxString      error;

    BOOST_CHECK( AddCalculatorNetclass( R"JSON(
        { "name": "100R_diff", "description": "Differential pair",
          "diff_pair_width_mm": 0.1476, "diff_pair_gap_mm": 0.15 } )JSON",
                                       *m_board, error ) );

    std::shared_ptr<NETCLASS> netclass = netSettings->GetNetClassByName( wxS( "100R_diff" ) );

    BOOST_REQUIRE( netclass );
    BOOST_CHECK_EQUAL( netclass->GetDiffPairWidth(), pcbIUScale.mmToIU( 0.1476 ) );
    BOOST_CHECK_EQUAL( netclass->GetDiffPairGap(), pcbIUScale.mmToIU( 0.15 ) );
    BOOST_CHECK( !netclass->HasTrackWidth() );
    BOOST_CHECK( !netclass->HasClearance() );
    BOOST_CHECK_EQUAL( netclass->GetDescription(), wxString( "Differential pair" ) );

    BOOST_CHECK( AddCalculatorNetclass( R"JSON(
        { "name": "50R", "track_width_mm": 0.1684 } )JSON", *m_board, error ) );

    netclass = netSettings->GetNetClassByName( wxS( "50R" ) );

    BOOST_REQUIRE( netclass );
    BOOST_CHECK_EQUAL( netclass->GetTrackWidth(), pcbIUScale.mmToIU( 0.1684 ) );
    BOOST_CHECK( !netclass->HasDiffPairWidth() );

    // A name can only be used once, and a size that makes no sense is ignored
    BOOST_CHECK( !AddCalculatorNetclass( R"JSON( { "name": "50R" } )JSON", *m_board, error ) );
    BOOST_CHECK( !error.empty() );

    BOOST_CHECK( AddCalculatorNetclass( R"JSON(
        { "name": "Zero", "track_width_mm": 0 } )JSON", *m_board, error ) );

    BOOST_CHECK( !netSettings->GetNetClassByName( wxS( "Zero" ) )->HasTrackWidth() );

    BOOST_CHECK( !AddCalculatorNetclass( R"JSON( { "name": "" } )JSON", *m_board, error ) );
    BOOST_CHECK( !AddCalculatorNetclass( "not json", *m_board, error ) );
}


BOOST_AUTO_TEST_SUITE_END()
