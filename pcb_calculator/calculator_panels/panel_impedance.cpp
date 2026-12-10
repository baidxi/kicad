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

#include <calculator_panels/panel_impedance.h>

#include <algorithm>
#include <cmath>
#include <utility>

#include <confirm.h>
#include <kiway.h>
#include <kiway_mail.h>
#include <kiway_player.h>
#include <mail_type.h>
#include <pcb_calculator_frame.h>
#include <pcb_calculator_settings.h>
#include <pcb_calculator_utils.h>
#include <stackup_presets.h>
#include <stackup_transfer.h>

#include <wx/msgdlg.h>
#include <wx/settings.h>
#include <wx/utils.h>

namespace
{

// Factors that turn a length in the unit of the length unit choice into millimetres
const double LENGTH_UNIT_MM[] = { 1.0, 1.0e-3, 0.0254, 25.4 };

// Factors that turn a frequency in the unit of the frequency unit choice into hertz
const double FREQUENCY_UNIT_HZ[] = { 1.0e9, 1.0e6, 1.0e3, 1.0 };

// Used for what a fabricator does not publish: the solder mask defaults of the
// transmission line page
constexpr double DEFAULT_MASK_THICKNESS_MM = 0.020;
constexpr double DEFAULT_MASK_EPSILON_R = 3.5;

// The reply of the PCB editor to a request it could serve
const char* const REPLY_SUCCESS = "success";

constexpr int UNIT_COUNT = 4;

// Columns of the stackup grid
constexpr int GRID_LAYER = 0;
constexpr int GRID_TYPE = 1;
constexpr int GRID_MATERIAL = 2;
constexpr int GRID_THICKNESS = 3;
constexpr int GRID_EPSILON_R = 4;
constexpr int GRID_NOTES = 5;

// What the manufacturer setting holds for the custom stackup
const wxChar* const CUSTOM_KEYWORD = wxS( "custom" );

// The custom stackup starts as the usual four layer board
constexpr int FIRST_CUSTOM_COPPER_LAYERS = 4;


wxString formatNumber( double aValue, int aDigits = 4 )
{
    return wxString::Format( wxS( "%.*g" ), aDigits, aValue );
}


/// @return the canonical KiCad name of copper layer @a aIndex, counted from the top.
wxString copperLayerName( int aIndex, int aCount )
{
    if( aIndex == 0 )
        return wxS( "F.Cu" );

    if( aIndex == aCount - 1 )
        return wxS( "B.Cu" );

    return wxString::Format( wxS( "In%d.Cu" ), aIndex );
}


wxString layerTypeName( FAB_LAYER_TYPE aType )
{
    switch( aType )
    {
    case FAB_LAYER_TYPE::COPPER:  return _( "Copper" );
    case FAB_LAYER_TYPE::PREPREG: return _( "Prepreg" );
    case FAB_LAYER_TYPE::CORE:    return _( "Core" );
    }

    return wxEmptyString;
}


wxString modelName( IMPEDANCE_MODEL aModel )
{
    switch( aModel )
    {
    case IMPEDANCE_MODEL::MICROSTRIP: return _( "Microstrip" );
    case IMPEDANCE_MODEL::STRIPLINE:  return _( "Stripline" );
    case IMPEDANCE_MODEL::COPLANAR:   return _( "Coplanar waveguide" );
    }

    return wxEmptyString;
}


wxString unknownName( IMPEDANCE_UNKNOWN aUnknown )
{
    switch( aUnknown )
    {
    case IMPEDANCE_UNKNOWN::WIDTH:     return _( "Trace width" );
    case IMPEDANCE_UNKNOWN::GAP:       return _( "Gap" );
    case IMPEDANCE_UNKNOWN::IMPEDANCE: return _( "Impedance" );
    }

    return wxEmptyString;
}


/// Give the custom stackup the name and the description the page shows for it
void describeCustom( IMPEDANCE_STACKUP& aStackup )
{
    aStackup.source = _( "Custom" );
    aStackup.name = wxString::Format( _( "%d-layer stackup" ), aStackup.copperLayers );
    aStackup.url = wxEmptyString;
    ImpedanceRefreshStackup( aStackup );
}


/// @return the selection of the manufacturer choice that stands for the custom stackup
int customSelection()
{
    return static_cast<int>( FabManufacturers().size() ) + 1;
}

} // namespace


PANEL_IMPEDANCE::PANEL_IMPEDANCE( wxWindow* parent, wxWindowID id, const wxPoint& pos,
                                  const wxSize& size, long style, const wxString& name ) :
        PANEL_IMPEDANCE_BASE( parent, id, pos, size, style, name )
{
    m_choiceFrequencyUnit->Append( wxS( "GHz" ) );
    m_choiceFrequencyUnit->Append( wxS( "MHz" ) );
    m_choiceFrequencyUnit->Append( wxS( "kHz" ) );
    m_choiceFrequencyUnit->Append( wxS( "Hz" ) );
    m_choiceFrequencyUnit->SetSelection( 0 );

    m_choiceLengthUnit->Append( wxS( "mm" ) );
    m_choiceLengthUnit->Append( wxS( "µm" ) );
    m_choiceLengthUnit->Append( wxS( "mil" ) );
    m_choiceLengthUnit->Append( wxS( "inch" ) );
    m_choiceLengthUnit->SetSelection( 0 );

    m_choiceMode->Append( _( "Single-ended" ) );
    m_choiceMode->Append( _( "Differential" ) );
    m_choiceMode->SetSelection( 0 );

    m_choiceSolveFor->Append( unknownName( IMPEDANCE_UNKNOWN::WIDTH ) );
    m_choiceSolveFor->Append( unknownName( IMPEDANCE_UNKNOWN::GAP ) );
    m_choiceSolveFor->Append( unknownName( IMPEDANCE_UNKNOWN::IMPEDANCE ) );
    m_choiceSolveFor->SetSelection( 0 );

    for( int layers = 2; layers <= IMPEDANCE_MAX_COPPER_LAYERS; layers += 2 )
        m_choiceCopperLayers->Append( wxString::Format( wxS( "%d" ), layers ) );

    m_choiceManufacturer->SetToolTip(
            _( "PCB fabricators that publish the layer stackups they build impedance "
               "controlled boards with.  'Current board' shows the stackup of the board "
               "open in the PCB editor, and 'Custom' a stackup of your own." ) );
    m_choiceStackup->SetToolTip(
            _( "The fabricator's build-up: copper layers, prepregs and cores, from the top "
               "of the board to the bottom." ) );
    m_choiceCopperLayers->SetToolTip(
            _( "Copper layers of the custom stackup.  Changing the count keeps the board "
               "thickness, the copper thicknesses and the dielectric next to the outer layers; "
               "the other dielectrics share the thickness that is left." ) );
    m_staticBoardThickness->SetToolTip(
            _( "Finished thickness of the stackup: what the fabricator specifies, or the sum of "
               "its layers for the custom stackup and for the board" ) );
    m_buttonEditAsCustom->SetToolTip(
            _( "Copy the stackup on screen into the custom stackup, where the number of copper "
               "layers and the thickness, the material and the permittivity of every layer can "
               "be changed" ) );
    if( CalculatorRunsStandalone() )
    {
        // Started from the desktop launcher: the calculator is its own process and shares
        // nothing with a running KiCad
        wxString hint = _( "Not available while the calculator runs as a separate program. "
                           "Start it from the PCB editor (Tools > Calculator Tools) to read or "
                           "update the board that is open there" );

        m_buttonLoadFromBoard->SetToolTip( hint );
        m_buttonApplyToBoard->SetToolTip( hint );
        m_buttonAddNetClass->SetToolTip( hint );
    }
    else
    {
        m_buttonLoadFromBoard->SetToolTip(
                _( "Read the stackup of the board open in the PCB editor and calculate on it" ) );
        m_buttonApplyToBoard->SetToolTip(
                _( "Replace the stackup of the board open in the PCB editor with this stackup" ) );
        m_buttonAddNetClass->SetToolTip(
                _( "Add a net class with the calculated trace width, or with the width and the gap "
                   "of the pair, to the open board" ) );
    }

    m_choiceLayer->SetToolTip(
            _( "The copper layer the trace is on.  The copper layers next to it are assumed "
               "to be solid reference planes." ) );
    m_choiceModel->SetToolTip(
            _( "Microstrip: a trace on an outer layer, over a reference plane.\n"
               "Coplanar waveguide: a trace on an outer layer with ground on both sides and "
               "underneath.\n"
               "Stripline: a trace on an inner layer, between two reference planes." ) );
    m_choiceSolveFor->SetToolTip(
            _( "The value to compute.  The rest of the geometry is taken from the inputs" ) );
    m_textImpedance->SetToolTip(
            _( "Characteristic impedance of a single trace, or differential impedance of a "
               "pair, in ohms" ) );
    m_textFrequency->SetToolTip(
            _( "Frequency at which the impedance and the losses are evaluated" ) );
    m_choiceLengthUnit->SetToolTip(
            _( "Unit of the trace width, the gap, the copper thickness and the dielectric "
               "heights" ) );
    m_textGap->SetToolTip(
            _( "Gap between the two traces of a pair, or between the trace and the coplanar "
               "ground" ) );
    m_textCopper->SetToolTip( _( "Thickness of the copper of the signal layer" ) );
    m_textHeightAbove->SetToolTip(
            _( "Thickness of the dielectric between the signal layer and the copper layer "
               "above it" ) );
    m_textHeightBelow->SetToolTip(
            _( "Thickness of the dielectric between the signal layer and the copper layer "
               "below it" ) );
    m_textEpsilonR->SetToolTip(
            _( "Relative permittivity of the dielectric around the trace.  Not every "
               "fabricator publishes it; enter the value the fabricator gives you" ) );
    m_textLossTangent->SetToolTip(
            _( "Dielectric loss tangent.  It changes the losses, not the impedance" ) );
    m_checkSolderMask->SetToolTip(
            _( "Account for the solder mask over the trace.  The fabricator's values are "
               "used when it publishes them" ) );
    m_textMaskThickness->SetToolTip( _( "Thickness of the solder mask over the substrate" ) );
    m_textMaskEpsilonR->SetToolTip( _( "Relative permittivity of the solder mask" ) );
    m_textNetClassName->SetToolTip(
            _( "Name of the net class to add to the open board with the calculated trace "
               "width, or with the width and the gap of the pair" ) );
    m_buttonCalculate->SetToolTip( _( "Compute the value selected in 'Solve for' and show the "
                                      "characteristics of the trace" ) );

    // Whether a PCB editor can be reached changes while the calculator is open, for
    // instance when the board is opened after it
    for( wxButton* button : { m_buttonLoadFromBoard, m_buttonApplyToBoard,
                              m_buttonEditAsCustom, m_buttonAddNetClass } )
    {
        button->Bind( wxEVT_UPDATE_UI, &PANEL_IMPEDANCE::onUpdateBoardButtons, this );
    }

    // The grid lists the stackup, and edits it when it is the custom stackup
    m_stackupGrid->Bind( wxEVT_GRID_CELL_CHANGED, &PANEL_IMPEDANCE::onGridCellChanged, this );
    m_stackupGrid->Bind( wxEVT_GRID_CELL_LEFT_CLICK, &PANEL_IMPEDANCE::onGridCellLeftClick,
                         this );
    m_staticCustomHint->Show( false );

    fillManufacturers();
    updateStackupControls();

    m_textImpedance->SetValue( wxS( "50" ) );
    m_textFrequency->SetValue( wxS( "1" ) );
    m_textGap->SetValue( wxS( "0.15" ) );
    m_textLossTangent->SetValue( wxS( "0.02" ) );
    lengthToControl( *m_textMaskThickness, DEFAULT_MASK_THICKNESS_MM );
    m_textMaskEpsilonR->SetValue( formatNumber( DEFAULT_MASK_EPSILON_R ) );

    // Needed on wxWidgets 3.0 to ensure sizers are correctly set
    GetSizer()->SetSizeHints( this );
}


PANEL_IMPEDANCE::~PANEL_IMPEDANCE()
{
}


void PANEL_IMPEDANCE::ThemeChanged()
{
    // The panel shows no bitmaps
}


void PANEL_IMPEDANCE::LoadSettings( PCB_CALCULATOR_SETTINGS* aCfg )
{
    PCB_CALCULATOR_SETTINGS::CONTROLLED_IMPEDANCE& cfg = aCfg->m_Impedance;

    m_choiceLengthUnit->SetSelection( std::clamp( cfg.length_unit, 0, UNIT_COUNT - 1 ) );
    m_lengthUnit = m_choiceLengthUnit->GetSelection();
    m_choiceFrequencyUnit->SetSelection( std::clamp( cfg.frequency_unit, 0, UNIT_COUNT - 1 ) );
    m_frequencyUnit = m_choiceFrequencyUnit->GetSelection();
    m_textFrequency->SetValue( cfg.frequency );
    m_textImpedance->SetValue( cfg.impedance );
    m_textWidth->SetValue( cfg.width );
    m_textGap->SetValue( cfg.gap );
    m_textLossTangent->SetValue( cfg.loss_tangent );
    m_checkSolderMask->SetValue( cfg.solder_mask != 0 );
    m_choiceMode->SetSelection( std::clamp( cfg.mode, 0, 1 ) );
    m_choiceSolveFor->SetSelection( std::clamp( cfg.solve_for, 0, 2 ) );
    m_textNetClassName->SetValue( cfg.netclass );

    const std::vector<FAB_MANUFACTURER>& fabs = FabManufacturers();
    bool custom = ( cfg.manufacturer == CUSTOM_KEYWORD );
    int  manufacturer = -1;

    for( size_t i = 0; i < fabs.size(); ++i )
    {
        if( fabs[i].name == cfg.manufacturer )
            manufacturer = static_cast<int>( i );
    }

    if( custom )
    {
        m_choiceManufacturer->SetSelection( customSelection() );
        m_custom = cfg.custom;
        showCustomStackup();
    }
    else
    {
        m_choiceManufacturer->SetSelection( manufacturer + 1 );
        fillStackups( cfg.stackup );

        if( manufacturer < 0 )
        {
            // Reading the board fails quietly here: the calculator may well start before any
            // board is open
            loadBoardStackup( false );
        }
        else
        {
            showPresetStackup();
        }
    }

    if( m_stackup.copperLayers > 0 )
        m_choiceLayer->SetSelection( std::clamp( cfg.layer, 0, m_stackup.copperLayers - 1 ) );

    showSolderMask();

    // A fabricator's solder mask permittivity wins over the saved one
    if( m_stackup.maskEpsilonR <= 0.0 )
        m_textMaskEpsilonR->SetValue( cfg.mask_epsilon_r );

    fillModels();

    if( cfg.model >= 0 && cfg.model < static_cast<int>( m_choiceModel->GetCount() ) )
        m_choiceModel->SetSelection( cfg.model );

    updateLayerParameters();
    updateEnables();
}


void PANEL_IMPEDANCE::SaveSettings( PCB_CALCULATOR_SETTINGS* aCfg )
{
    PCB_CALCULATOR_SETTINGS::CONTROLLED_IMPEDANCE& cfg = aCfg->m_Impedance;
    int manufacturer = manufacturerIndex();

    if( isCustom() )
    {
        cfg.manufacturer = CUSTOM_KEYWORD;
        cfg.custom = m_stackup;
    }
    else
    {
        cfg.manufacturer = ( manufacturer < 0 ) ? wxString()
                                                : wxString( FabManufacturers()[manufacturer].name );
    }

    cfg.stackup = m_stackup.name;
    cfg.layer = m_choiceLayer->GetSelection();
    cfg.model = m_choiceModel->GetSelection();
    cfg.mode = m_choiceMode->GetSelection();
    cfg.solve_for = m_choiceSolveFor->GetSelection();
    cfg.length_unit = m_choiceLengthUnit->GetSelection();
    cfg.frequency_unit = m_choiceFrequencyUnit->GetSelection();
    cfg.impedance = m_textImpedance->GetValue();
    cfg.frequency = m_textFrequency->GetValue();
    cfg.width = m_textWidth->GetValue();
    cfg.gap = m_textGap->GetValue();
    cfg.loss_tangent = m_textLossTangent->GetValue();
    cfg.solder_mask = m_checkSolderMask->GetValue() ? 1 : 0;
    cfg.mask_epsilon_r = m_textMaskEpsilonR->GetValue();
    cfg.netclass = m_textNetClassName->GetValue();
}


void PANEL_IMPEDANCE::OnManufacturerChanged( wxCommandEvent& event )
{
    if( isCustom() )
    {
        showCustomStackup();
        return;
    }

    if( manufacturerIndex() >= 0 )
    {
        // A fabricator: list its stackups and show the first one, or the one that was shown
        // before the stackup of the board or the custom stackup was
        fillStackups( m_origin == STACKUP_ORIGIN::FABRICATOR ? m_stackup.name : wxString() );
        showPresetStackup();
        return;
    }

    if( loadBoardStackup() )
        return;

    // The board could not be read: keep showing the stackup that was on screen
    if( m_origin == STACKUP_ORIGIN::CUSTOM )
    {
        m_choiceManufacturer->SetSelection( customSelection() );
        return;
    }

    if( m_origin == STACKUP_ORIGIN::FABRICATOR )
    {
        const std::vector<FAB_MANUFACTURER>& fabs = FabManufacturers();

        for( size_t i = 0; i < fabs.size(); ++i )
        {
            if( wxString( fabs[i].name ) == m_stackup.source )
                m_choiceManufacturer->SetSelection( static_cast<int>( i ) + 1 );
        }
    }

    fillStackups( m_stackup.name );
}


void PANEL_IMPEDANCE::OnStackupChanged( wxCommandEvent& event )
{
    if( manufacturerIndex() >= 0 )
        showPresetStackup();
}


void PANEL_IMPEDANCE::OnCopperLayersChanged( wxCommandEvent& event )
{
    if( !isCustom() )
        return;

    // The new stackup keeps what the one on screen had next to its outer copper layers
    m_custom = ImpedanceCustomStackup( m_stackup, selectedCopperLayers() );
    showCustomStackup();
}


void PANEL_IMPEDANCE::OnEditAsCustom( wxCommandEvent& event )
{
    // Going through the message format gives every dielectric a permittivity: the default
    // of the fabricator where it publishes none
    IMPEDANCE_STACKUP custom;

    if( !StackupFromJsonValue( StackupToJsonValue( m_stackup, 0.0 ), custom ) )
        return;

    m_custom = std::move( custom );
    m_choiceManufacturer->SetSelection( customSelection() );
    showCustomStackup();
}


void PANEL_IMPEDANCE::OnLoadFromBoard( wxCommandEvent& event )
{
    m_choiceManufacturer->SetSelection( 0 );
    OnManufacturerChanged( event );
}


void PANEL_IMPEDANCE::OnApplyToBoard( wxCommandEvent& event )
{
    std::string payload = StackupToJson( m_stackup,
                                         DoubleFromString( m_textLossTangent->GetValue() ) );
    wxString    error;

    if( !sendToPcbEditor( MAIL_PCB_SET_STACKUP, payload, error ) )
    {
        DisplayErrorMessage( this, _( "The stackup could not be sent to the PCB editor." ),
                             error );
        return;
    }

    if( payload == REPLY_SUCCESS )
    {
        wxMessageBox( wxString::Format( _( "Stackup '%s' is now the stackup of the board." ),
                                        m_stackup.name ),
                      _( "Stackup Applied" ), wxOK | wxICON_INFORMATION, this );
    }
    else if( !payload.empty() )
    {
        DisplayErrorMessage( this, _( "The PCB editor could not apply the stackup." ),
                             wxString::FromUTF8( payload.c_str() ) );
    }
}


void PANEL_IMPEDANCE::OnLayerChanged( wxCommandEvent& event )
{
    fillModels();
    updateLayerParameters();
    updateEnables();
}


void PANEL_IMPEDANCE::OnModelChanged( wxCommandEvent& event )
{
    updateEnables();
}


void PANEL_IMPEDANCE::OnModeChanged( wxCommandEvent& event )
{
    // The usual targets differ: 50 ohms for a single trace, 100 ohms for a pair
    bool     differential = ( m_choiceMode->GetSelection() == 1 );
    wxString impedance = m_textImpedance->GetValue();

    if( differential && impedance == wxS( "50" ) )
        m_textImpedance->SetValue( wxS( "100" ) );
    else if( !differential && impedance == wxS( "100" ) )
        m_textImpedance->SetValue( wxS( "50" ) );

    updateEnables();
}


void PANEL_IMPEDANCE::OnSolveForChanged( wxCommandEvent& event )
{
    updateEnables();
}


void PANEL_IMPEDANCE::OnFrequencyUnitChanged( wxCommandEvent& event )
{
    double frequency = DoubleFromString( m_textFrequency->GetValue() );

    frequency *= FREQUENCY_UNIT_HZ[m_frequencyUnit];
    frequency /= FREQUENCY_UNIT_HZ[m_choiceFrequencyUnit->GetSelection()];
    m_frequencyUnit = m_choiceFrequencyUnit->GetSelection();
    m_textFrequency->SetValue( formatNumber( frequency ) );
}


void PANEL_IMPEDANCE::OnLengthUnitChanged( wxCommandEvent& event )
{
    // Show the lengths that were on screen in the new unit
    for( wxTextCtrl* control : { m_textWidth, m_textGap, m_textCopper, m_textHeightAbove,
                                 m_textHeightBelow, m_textMaskThickness } )
    {
        double millimetres = DoubleFromString( control->GetValue() )
                             * LENGTH_UNIT_MM[m_lengthUnit];

        lengthToControl( *control, millimetres );
    }

    m_lengthUnit = m_choiceLengthUnit->GetSelection();
    fillGrid();
    showBoardThickness();
}


void PANEL_IMPEDANCE::OnSolderMaskChanged( wxCommandEvent& event )
{
    updateEnables();
}


void PANEL_IMPEDANCE::OnCalculate( wxCommandEvent& event )
{
    calculate();
}


void PANEL_IMPEDANCE::OnAddNetClass( wxCommandEvent& event )
{
    if( !m_hasResult )
    {
        wxMessageBox( _( "Calculate a trace before adding its net class." ),
                      _( "Controlled Impedance" ), wxOK | wxICON_WARNING, this );
        return;
    }

    wxString name = m_textNetClassName->GetValue();

    name.Trim( true );
    name.Trim( false );

    if( name.IsEmpty() )
    {
        wxMessageBox( _( "Enter a name for the net class." ), _( "Controlled Impedance" ),
                      wxOK | wxICON_WARNING, this );
        return;
    }

    // The sizes as the page shows them, so the net class is what the user reads off it
    double shownWidth = lengthFromControl( *m_textWidth );
    double shownGap = lengthFromControl( *m_textGap );

    if( !( shownWidth > 0.0 ) || ( m_resultDifferential && !( shownGap > 0.0 ) ) )
    {
        wxMessageBox( _( "The trace width and gap must be greater than zero." ),
                      _( "Controlled Impedance" ), wxOK | wxICON_WARNING, this );
        return;
    }

    int                   layer = m_resultLayer;
    std::optional<double> trackWidth;
    std::optional<double> pairWidth;
    std::optional<double> pairGap;
    wxString              kind;
    int                   unit = m_choiceLengthUnit->GetSelection();
    wxString              unitName = m_choiceLengthUnit->GetStringSelection();
    wxString              width = formatNumber( shownWidth / LENGTH_UNIT_MM[unit] );

    if( m_resultDifferential )
    {
        pairWidth = shownWidth;
        pairGap = shownGap;
        kind = wxString::Format( _( "%s Ω differential pair, %s %s wide, %s %s gap" ),
                                 formatNumber( m_result.impedance ), width, unitName,
                                 formatNumber( shownGap / LENGTH_UNIT_MM[unit] ), unitName );
    }
    else
    {
        trackWidth = shownWidth;
        kind = wxString::Format( _( "%s Ω single-ended trace, %s %s wide" ),
                                 formatNumber( m_result.impedance ), width, unitName );
    }

    wxString description = wxString::Format( _( "%s, on %s (%s %s)" ), kind,
                                             copperLayerName( layer, m_stackup.copperLayers ),
                                             m_stackup.source, m_stackup.name );

    std::string payload = NetclassToJson( name, description, trackWidth, pairWidth, pairGap );
    wxString    error;

    if( !sendToPcbEditor( MAIL_PCB_ADD_NETCLASS, payload, error ) )
    {
        DisplayErrorMessage( this, _( "The net class could not be sent to the PCB editor." ),
                             error );
        return;
    }

    if( payload == REPLY_SUCCESS )
    {
        wxMessageBox( wxString::Format( _( "Net class '%s' was added to the board." ), name ),
                      _( "Net Class Added" ), wxOK | wxICON_INFORMATION, this );
    }
    else if( !payload.empty() )
    {
        DisplayErrorMessage( this, _( "The PCB editor could not add the net class." ),
                             wxString::FromUTF8( payload.c_str() ) );
    }
}


void PANEL_IMPEDANCE::fillManufacturers()
{
    m_choiceManufacturer->Append( _( "Current board" ) );

    for( const FAB_MANUFACTURER& fab : FabManufacturers() )
        m_choiceManufacturer->Append( fab.name );

    m_choiceManufacturer->Append( _( "Custom" ) );
}


void PANEL_IMPEDANCE::fillStackups( const wxString& aSelectName )
{
    m_choiceStackup->Clear();

    int selection = 0;

    if( isCustom() )
    {
        m_choiceStackup->Append( _( "Custom stackup" ) );
    }
    else
    {
        int manufacturer = manufacturerIndex();

        if( manufacturer < 0 )
        {
            m_choiceStackup->Append( m_origin == STACKUP_ORIGIN::BOARD ? m_stackup.name
                                                                       : _( "No board open" ) );
        }
        else
        {
            const FAB_MANUFACTURER& fab = FabManufacturers()[manufacturer];

            for( size_t i = 0; i < fab.stackups.size(); ++i )
            {
                const FAB_STACKUP& preset = fab.stackups[i];

                m_choiceStackup->Append( wxString::Format( wxS( "%s (%s)" ),
                                                           wxString( preset.name ),
                                                           wxString( preset.description ) ) );

                if( !aSelectName.empty() && aSelectName == preset.name )
                    selection = static_cast<int>( i );
            }
        }
    }

    m_choiceStackup->SetSelection( selection );
    fillGrid();
}


bool PANEL_IMPEDANCE::loadBoardStackup( bool aReportErrors )
{
    std::string payload;
    wxString    error;

    if( !sendToPcbEditor( MAIL_PCB_GET_STACKUP, payload, error ) )
    {
        if( aReportErrors )
            DisplayErrorMessage( this, _( "The board stackup could not be read." ), error );

        return false;
    }

    IMPEDANCE_STACKUP stackup;

    if( !StackupFromJson( payload, stackup ) )
    {
        if( aReportErrors )
        {
            DisplayErrorMessage( this, _( "The board stackup could not be read." ),
                                 _( "The PCB editor did not send a usable stackup." ) );
        }

        return false;
    }

    stackup.description = wxString::Format( _( "%d layers, %s mm" ), stackup.copperLayers,
                                            formatNumber( stackup.boardThickness ) );
    showStackup( std::move( stackup ), STACKUP_ORIGIN::BOARD );

    return true;
}


void PANEL_IMPEDANCE::showPresetStackup()
{
    int manufacturer = manufacturerIndex();

    if( manufacturer < 0 )
        return;

    const FAB_MANUFACTURER& fab = FabManufacturers()[manufacturer];
    int                     selection = m_choiceStackup->GetSelection();

    if( selection < 0 || static_cast<size_t>( selection ) >= fab.stackups.size() )
        return;

    IMPEDANCE_STACKUP stackup;

    ImpedanceStackupFromPreset( fab, fab.stackups[selection], stackup );
    showStackup( std::move( stackup ), STACKUP_ORIGIN::FABRICATOR );
}


void PANEL_IMPEDANCE::showCustomStackup()
{
    // Built the first time the page shows it
    if( m_custom.copperLayers < 2 )
        m_custom = ImpedanceCustomStackup( m_custom, FIRST_CUSTOM_COPPER_LAYERS );

    describeCustom( m_custom );
    showStackup( m_custom, STACKUP_ORIGIN::CUSTOM );
}


void PANEL_IMPEDANCE::showStackup( IMPEDANCE_STACKUP aStackup, STACKUP_ORIGIN aOrigin )
{
    m_stackup = std::move( aStackup );
    m_origin = aOrigin;

    if( aOrigin == STACKUP_ORIGIN::CUSTOM )
        m_custom = m_stackup;

    showSolderMask();
    fillStackups( aOrigin == STACKUP_ORIGIN::FABRICATOR ? m_stackup.name : wxString() );
    fillLayers();
    fillGrid();
    updateLayerParameters();
    updateEnables();
    updateStackupControls();
}


void PANEL_IMPEDANCE::updateStackupControls()
{
    bool custom = ( m_origin == STACKUP_ORIGIN::CUSTOM );
    int  layers = m_stackup.copperLayers;

    // The choice lists even counts only: a stackup with another number of copper layers
    // shows none
    bool listed = ( layers >= 2 && layers % 2 == 0 && layers <= IMPEDANCE_MAX_COPPER_LAYERS );

    m_choiceCopperLayers->SetSelection( listed ? layers / 2 - 1 : wxNOT_FOUND );
    m_choiceCopperLayers->Enable( custom );
    m_copperLayersLabel->Enable( custom );
    m_choiceStackup->Enable( !custom );

    m_stackupGrid->EnableEditing( custom );
    updateGridEditing();

    m_staticCustomHint->Show( custom );
    showEditHint();
    showBoardThickness();
    Layout();
}


void PANEL_IMPEDANCE::showBoardThickness()
{
    wxString text;

    if( m_stackup.copperLayers > 0 )
    {
        int unit = m_choiceLengthUnit->GetSelection();

        text = wxString::Format( _( "Board thickness:  %s %s" ),
                                 formatNumber( m_stackup.boardThickness / LENGTH_UNIT_MM[unit] ),
                                 m_choiceLengthUnit->GetStringSelection() );
    }

    m_staticBoardThickness->SetLabel( text );
}


void PANEL_IMPEDANCE::showEditHint( const wxString& aError )
{
    m_staticCustomHint->SetLabel( aError.empty() ? _( "Click a material, thickness or εr cell to "
                                                      "edit the stackup." )
                                                 : aError );

    // Why the stackup could not take an entry is said in place of the hint
    m_staticCustomHint->SetForegroundColour(
            aError.empty() ? wxSystemSettings::GetColour( wxSYS_COLOUR_WINDOWTEXT )
                           : wxColour( 200, 0, 0 ) );
}


void PANEL_IMPEDANCE::fillLayers()
{
    int previous = m_choiceLayer->GetSelection();

    m_choiceLayer->Clear();

    for( int i = 0; i < m_stackup.copperLayers; ++i )
    {
        m_choiceLayer->Append( wxString::Format( wxS( "L%d  (%s)" ), i + 1,
                                                 copperLayerName( i, m_stackup.copperLayers ) ) );
    }

    m_choiceLayer->SetSelection( std::clamp( previous, 0, m_stackup.copperLayers - 1 ) );
    fillModels();
}


void PANEL_IMPEDANCE::fillModels()
{
    IMPEDANCE_MODEL previous = currentModel();
    int             selection = 0;

    m_models.clear();
    m_choiceModel->Clear();

    if( isOuterLayer() )
    {
        m_models = { IMPEDANCE_MODEL::MICROSTRIP, IMPEDANCE_MODEL::COPLANAR };
        m_choiceModel->Append( modelName( IMPEDANCE_MODEL::MICROSTRIP ) );
        m_choiceModel->Append( modelName( IMPEDANCE_MODEL::COPLANAR ) );

        if( previous == IMPEDANCE_MODEL::COPLANAR )
            selection = 1;
    }
    else
    {
        m_models = { IMPEDANCE_MODEL::STRIPLINE };
        m_choiceModel->Append( modelName( IMPEDANCE_MODEL::STRIPLINE ) );
    }

    m_choiceModel->SetSelection( selection );
}


void PANEL_IMPEDANCE::fillGrid()
{
    // The thicknesses are shown in the selected length unit
    wxString thicknessLabel = wxString::Format( _( "Thickness (%s)" ),
                                                m_choiceLengthUnit->GetStringSelection() );

    m_stackupGrid->SetColLabelValue( GRID_THICKNESS, thicknessLabel );

    int extra = m_stackupGrid->GetNumberRows() - static_cast<int>( m_stackup.layers.size() );

    if( extra > 0 )
        m_stackupGrid->DeleteRows( 0, extra );
    else if( extra < 0 )
        m_stackupGrid->AppendRows( -extra );

    double unit = LENGTH_UNIT_MM[m_choiceLengthUnit->GetSelection()];
    int    copper = 0;

    for( size_t row = 0; row < m_stackup.layers.size(); ++row )
    {
        const IMPEDANCE_LAYER& layer = m_stackup.layers[row];
        wxString               name;

        if( layer.type == FAB_LAYER_TYPE::COPPER )
        {
            name = wxString::Format( wxS( "L%d  (%s)" ), copper + 1,
                                     copperLayerName( copper, m_stackup.copperLayers ) );
            copper++;
        }
        else
        {
            name = wxString::Format( wxS( "L%d / L%d" ), copper, copper + 1 );
        }

        wxString permittivity;
        wxString notes;

        if( layer.type == FAB_LAYER_TYPE::COPPER )
        {
            permittivity = wxS( "-" );
        }
        else if( layer.epsilonR > 0.0 )
        {
            permittivity = formatNumber( layer.epsilonR );
        }
        else
        {
            permittivity = wxString::Format( wxS( "%s *" ),
                                             formatNumber( m_stackup.defaultEpsilonR ) );
            notes = wxString::Format( _( "Not published by %s; %s assumed" ), m_stackup.source,
                                      formatNumber( m_stackup.defaultEpsilonR ) );
        }

        m_stackupGrid->SetCellValue( static_cast<int>( row ), GRID_LAYER, name );
        m_stackupGrid->SetCellValue( static_cast<int>( row ), GRID_TYPE,
                                     layerTypeName( layer.type ) );
        // Copper has no material of its own, whatever brought the stackup
        m_stackupGrid->SetCellValue( static_cast<int>( row ), GRID_MATERIAL,
                                     layer.type == FAB_LAYER_TYPE::COPPER ? wxString( wxS( "-" ) )
                                                                          : layer.material );
        m_stackupGrid->SetCellValue( static_cast<int>( row ), GRID_THICKNESS,
                                     formatNumber( layer.thickness / unit ) );
        m_stackupGrid->SetCellValue( static_cast<int>( row ), GRID_EPSILON_R, permittivity );
        m_stackupGrid->SetCellValue( static_cast<int>( row ), GRID_NOTES, notes );
    }

    updateGridEditing();
}


void PANEL_IMPEDANCE::updateGridEditing()
{
    bool custom = ( m_origin == STACKUP_ORIGIN::CUSTOM );

    for( size_t row = 0; row < m_stackup.layers.size(); ++row )
    {
        bool dielectric = ( m_stackup.layers[row].type != FAB_LAYER_TYPE::COPPER );

        // The custom stackup takes the thickness of every layer, and the material and the
        // permittivity of its dielectrics
        for( int col : { GRID_LAYER, GRID_TYPE, GRID_MATERIAL, GRID_THICKNESS, GRID_EPSILON_R,
                         GRID_NOTES } )
        {
            bool editable = custom
                            && ( col == GRID_THICKNESS
                                 || ( dielectric && ( col == GRID_MATERIAL
                                                      || col == GRID_EPSILON_R ) ) );

            m_stackupGrid->SetReadOnly( static_cast<int>( row ), col, !editable );
        }
    }
}


void PANEL_IMPEDANCE::onGridCellLeftClick( wxGridEvent& aEvent )
{
    // The grid opens an editor on a double click or a key only
    if( m_origin == STACKUP_ORIGIN::CUSTOM
        && !m_stackupGrid->IsReadOnly( aEvent.GetRow(), aEvent.GetCol() ) )
    {
        m_stackupGrid->EnableCellEditControl();
    }

    aEvent.Skip();
}


void PANEL_IMPEDANCE::onGridCellChanged( wxGridEvent& aEvent )
{
    int row = aEvent.GetRow();
    int col = aEvent.GetCol();

    aEvent.Skip();

    if( m_origin != STACKUP_ORIGIN::CUSTOM )
        return;

    // Once the grid has closed the editor of the cell
    CallAfter( [this, row, col]() { takeGridValue( row, col ); } );
}


void PANEL_IMPEDANCE::takeGridValue( int aRow, int aCol )
{
    if( m_origin != STACKUP_ORIGIN::CUSTOM || aRow < 0
        || static_cast<size_t>( aRow ) >= m_stackup.layers.size() )
    {
        return;
    }

    IMPEDANCE_LAYER& layer = m_stackup.layers[aRow];
    wxString        text = m_stackupGrid->GetCellValue( aRow, aCol ).Trim( true ).Trim( false );
    wxString        error;

    if( aCol == GRID_MATERIAL )
    {
        layer.material = text;
    }
    else if( aCol == GRID_THICKNESS )
    {
        double thickness = DoubleFromString( text )
                           * LENGTH_UNIT_MM[m_choiceLengthUnit->GetSelection()];

        if( thickness >= IMPEDANCE_MIN_LAYER_THICKNESS_MM
            && thickness <= IMPEDANCE_MAX_LAYER_THICKNESS_MM )
        {
            layer.thickness = thickness;
        }
        else
        {
            error = wxString::Format( _( "The thickness must be between %s and %s mm." ),
                                      formatNumber( IMPEDANCE_MIN_LAYER_THICKNESS_MM ),
                                      formatNumber( IMPEDANCE_MAX_LAYER_THICKNESS_MM ) );
        }
    }
    else if( aCol == GRID_EPSILON_R )
    {
        double epsilonR = DoubleFromString( text );

        if( epsilonR > 0.0 && epsilonR <= IMPEDANCE_MAX_EPSILON_R )
            layer.epsilonR = epsilonR;
        else
        {
            error = wxString::Format( _( "The permittivity must be above 0 and at most %s." ),
                                      formatNumber( IMPEDANCE_MAX_EPSILON_R ) );
        }
    }
    else
    {
        return;
    }

    if( !error.empty() )
        wxBell();

    // The grid shows the stackup as it is now: with the entry, or with the value it replaces
    ImpedanceRefreshStackup( m_stackup );
    m_custom = m_stackup;
    fillGrid();
    showEditHint( error );
    showBoardThickness();
    updateLayerParameters();
    updateEnables();
    Layout();
}


void PANEL_IMPEDANCE::updateLayerParameters()
{
    int                 layer = m_choiceLayer->GetSelection();
    IMPEDANCE_DIELECTRIC above, below;

    if( !ImpedanceLayerDielectrics( m_stackup.layers, layer, m_stackup.defaultEpsilonR, above,
                                    below ) )
    {
        return;
    }

    // The copper of the signal layer
    int copper = -1;

    for( const IMPEDANCE_LAYER& candidate : m_stackup.layers )
    {
        if( candidate.type == FAB_LAYER_TYPE::COPPER && ++copper == layer )
        {
            lengthToControl( *m_textCopper, candidate.thickness );
            break;
        }
    }

    lengthToControl( *m_textHeightAbove, above.thickness );
    lengthToControl( *m_textHeightBelow, below.thickness );

    double thickness = above.thickness + below.thickness;

    if( thickness > 0.0 )
    {
        m_textEpsilonR->SetValue( formatNumber( ( above.thickness * above.epsilonR
                                                  + below.thickness * below.epsilonR )
                                                / thickness ) );
    }

    m_hasResult = false;
    m_staticResults->SetLabel( wxEmptyString );
}


void PANEL_IMPEDANCE::showSolderMask()
{
    if( m_stackup.maskThickness > 0.0 && m_stackup.maskEpsilonR > 0.0 )
    {
        lengthToControl( *m_textMaskThickness, m_stackup.maskThickness );
        m_textMaskEpsilonR->SetValue( formatNumber( m_stackup.maskEpsilonR ) );
    }
    else
    {
        lengthToControl( *m_textMaskThickness, DEFAULT_MASK_THICKNESS_MM );
        m_textMaskEpsilonR->SetValue( formatNumber( DEFAULT_MASK_EPSILON_R ) );
    }
}


void PANEL_IMPEDANCE::updateEnables()
{
    IMPEDANCE_MODEL  model = currentModel();
    bool             differential = ( m_choiceMode->GetSelection() == 1 );
    bool             needsGap = differential || ( model == IMPEDANCE_MODEL::COPLANAR );
    int              layer = m_choiceLayer->GetSelection();
    bool             top = ( layer == 0 );
    bool             bottom = ( layer == m_stackup.copperLayers - 1 );
    bool             masked = m_checkSolderMask->GetValue();

    // An outer layer has a plane on one side only
    m_textHeightAbove->Enable( !top );
    m_textHeightBelow->Enable( !bottom );
    m_heightAboveLabel->Enable( !top );
    m_heightBelowLabel->Enable( !bottom );

    m_gapLabel->Enable( needsGap );
    m_textGap->Enable( needsGap );

    // Without a gap there is nothing to solve the gap for
    if( !needsGap && unknown() == IMPEDANCE_UNKNOWN::GAP )
        m_choiceSolveFor->SetSelection( 0 );

    m_maskThicknessLabel->Enable( masked );
    m_textMaskThickness->Enable( masked );
    m_maskEpsilonRLabel->Enable( masked );
    m_textMaskEpsilonR->Enable( masked );
}


void PANEL_IMPEDANCE::onUpdateBoardButtons( wxUpdateUIEvent& aEvent )
{
    // What counts is a PCB editor in this process, not how the program was started: a
    // board editor started on its own hosts the calculator just as well.
    KIWAY* kiway = getKiway();
    bool   reachable = kiway && kiway->Player( FRAME_PCB_EDITOR, false );

    if( aEvent.GetEventObject() == m_buttonEditAsCustom )
    {
        aEvent.Enable( m_origin != STACKUP_ORIGIN::CUSTOM && m_stackup.copperLayers >= 2 );
    }
    else if( aEvent.GetEventObject() == m_buttonApplyToBoard )
    {
        aEvent.Enable( reachable && m_origin != STACKUP_ORIGIN::BOARD
                       && m_stackup.copperLayers > 0 );
    }
    else
    {
        aEvent.Enable( reachable );
    }
}


std::optional<IMPEDANCE_INPUT> PANEL_IMPEDANCE::readInput()
{
    IMPEDANCE_INPUT input;

    input.model = currentModel();
    input.mode = ( m_choiceMode->GetSelection() == 1 ) ? IMPEDANCE_MODE::DIFFERENTIAL
                                                       : IMPEDANCE_MODE::SINGLE_ENDED;
    input.copperThickness = lengthFromControl( *m_textCopper ) * 1.0e-3;
    input.heightAbove = lengthFromControl( *m_textHeightAbove ) * 1.0e-3;
    input.height = lengthFromControl( *m_textHeightBelow ) * 1.0e-3;

    // A trace on the bottom layer has its plane above it
    if( m_choiceLayer->GetSelection() == m_stackup.copperLayers - 1 )
        input.height = input.heightAbove;

    input.width = lengthFromControl( *m_textWidth ) * 1.0e-3;
    input.gap = lengthFromControl( *m_textGap ) * 1.0e-3;
    input.epsilonR = DoubleFromString( m_textEpsilonR->GetValue() );
    input.lossTangent = DoubleFromString( m_textLossTangent->GetValue() );
    input.frequency = DoubleFromString( m_textFrequency->GetValue() )
                      * FREQUENCY_UNIT_HZ[m_choiceFrequencyUnit->GetSelection()];
    input.impedance = DoubleFromString( m_textImpedance->GetValue() );
    input.solderMask = m_checkSolderMask->GetValue();
    input.maskThickness = lengthFromControl( *m_textMaskThickness ) * 1.0e-3;
    input.maskEpsilonR = DoubleFromString( m_textMaskEpsilonR->GetValue() );

    auto fail = [&]( const wxString& aMessage ) -> std::optional<IMPEDANCE_INPUT>
    {
        wxMessageBox( aMessage, _( "Controlled Impedance" ), wxOK | wxICON_WARNING, this );
        return std::nullopt;
    };

    IMPEDANCE_UNKNOWN   unknown = this->unknown();
    IMPEDANCE_MODEL     model = input.model;

    if( !( input.copperThickness > 0.0 ) )
        return fail( _( "The copper thickness must be greater than zero." ) );

    if( !( input.height > 0.0 ) )
        return fail( _( "The dielectric height must be greater than zero." ) );

    if( model == IMPEDANCE_MODEL::STRIPLINE && !( input.heightAbove > 0.0 ) )
        return fail( _( "The dielectric height must be greater than zero." ) );

    if( !( input.epsilonR > 0.0 ) )
        return fail( _( "The dielectric permittivity must be greater than zero." ) );

    if( !( input.lossTangent >= 0.0 ) )
        return fail( _( "The loss tangent cannot be negative." ) );

    if( !( input.frequency > 0.0 ) )
        return fail( _( "The frequency must be greater than zero." ) );

    if( unknown != IMPEDANCE_UNKNOWN::IMPEDANCE && !( input.impedance > 0.0 ) )
        return fail( _( "The impedance must be greater than zero." ) );

    if( unknown != IMPEDANCE_UNKNOWN::WIDTH && !( input.width > 0.0 ) )
        return fail( _( "The trace width must be greater than zero." ) );

    bool needsGap = ( input.mode == IMPEDANCE_MODE::DIFFERENTIAL )
                    || ( model == IMPEDANCE_MODEL::COPLANAR );

    if( needsGap && unknown != IMPEDANCE_UNKNOWN::GAP && !( input.gap > 0.0 ) )
        return fail( _( "The gap must be greater than zero." ) );

    if( input.solderMask && ( !( input.maskThickness > 0.0 ) || !( input.maskEpsilonR > 0.0 ) ) )
        return fail( _( "The solder mask thickness and permittivity must be greater than zero." ) );

    return input;
}


void PANEL_IMPEDANCE::calculate()
{
    std::optional<IMPEDANCE_INPUT> input = readInput();

    if( !input )
        return;

    IMPEDANCE_RESULT result = ImpedanceSynthesize( *input, unknown() );

    if( result.ok )
    {
        switch( unknown() )
        {
        case IMPEDANCE_UNKNOWN::WIDTH:
            lengthToControl( *m_textWidth, result.width * 1.0e3 );
            break;

        case IMPEDANCE_UNKNOWN::GAP:
            lengthToControl( *m_textGap, result.gap * 1.0e3 );
            break;

        case IMPEDANCE_UNKNOWN::IMPEDANCE:
            m_textImpedance->ChangeValue( formatNumber( result.impedance ) );
            break;
        }

        if( m_textNetClassName->GetValue().IsEmpty() )
        {
            bool differential = ( input->mode == IMPEDANCE_MODE::DIFFERENTIAL );

            m_textNetClassName->SetValue( wxString::Format( wxS( "%sR%s" ),
                                                            formatNumber( result.impedance ),
                                                            differential ? wxS( "_diff" )
                                                                         : wxEmptyString ) );
        }
    }

    m_result = result;
    m_hasResult = result.ok;
    m_resultDifferential = ( input->mode == IMPEDANCE_MODE::DIFFERENTIAL );
    m_resultLayer = m_choiceLayer->GetSelection();
    showResult( result, *input );
}


void PANEL_IMPEDANCE::showResult( const IMPEDANCE_RESULT& aResult, const IMPEDANCE_INPUT& aInput )
{
    int      layer = m_choiceLayer->GetSelection();
    bool     differential = ( aInput.mode == IMPEDANCE_MODE::DIFFERENTIAL );
    bool     needsGap = differential || ( aInput.model == IMPEDANCE_MODEL::COPLANAR );
    int      unit = m_choiceLengthUnit->GetSelection();
    wxString unitName = m_choiceLengthUnit->GetStringSelection();
    wxString text;

    text << m_stackup.source << wxS( " " ) << m_stackup.name << wxS( ": " )
         << m_stackup.description << wxS( "\n" );
    text << wxString::Format( _( "Layer %s, %s, %s\n" ),
                              copperLayerName( layer, m_stackup.copperLayers ),
                              modelName( aInput.model ),
                              differential ? _( "differential pair" ) : _( "single-ended" ) );

    if( !aResult.ok )
    {
        if( std::isfinite( aResult.minImpedance ) && std::isfinite( aResult.maxImpedance ) )
        {
            text << wxS( "\n" )
                 << wxString::Format( _( "No %s gives %s Ω on this layer.  The impedance "
                                         "ranges from %s Ω to %s Ω." ),
                                      unknownName( unknown() ).Lower(),
                                      formatNumber( aInput.impedance ),
                                      formatNumber( aResult.minImpedance ),
                                      formatNumber( aResult.maxImpedance ) );
        }
        else
        {
            text << wxS( "\n" ) << _( "The trace cannot be evaluated with these values." );
        }
    }
    else
    {
        text << wxS( "\n" )
             << wxString::Format( _( "%s:  %s Ω\n" ),
                                  differential ? _( "Differential impedance" )
                                               : _( "Characteristic impedance" ),
                                  formatNumber( aResult.impedance, 5 ) )
             << wxString::Format( _( "Trace width:  %s %s\n" ),
                                  formatNumber( aResult.width * 1.0e3 / LENGTH_UNIT_MM[unit] ),
                                  unitName );

        if( needsGap )
        {
            text << wxString::Format( _( "Gap:  %s %s\n" ),
                                      formatNumber( aResult.gap * 1.0e3 / LENGTH_UNIT_MM[unit] ),
                                      unitName );
        }

        text << wxString::Format( _( "Effective permittivity:  %s\n" ),
                                  formatNumber( aResult.epsilonEff ) )
             << wxString::Format( _( "Propagation delay:  %s ps/mm\n" ),
                                  formatNumber( aResult.propDelay ) )
             << wxString::Format( _( "Loss at %s %s:  %s dB/mm conductor, %s dB/mm dielectric" ),
                                  m_textFrequency->GetValue(),
                                  m_choiceFrequencyUnit->GetStringSelection(),
                                  formatNumber( aResult.conductorLoss ),
                                  formatNumber( aResult.dielectricLoss ) );
    }

    // Say so when a permittivity had to be assumed
    IMPEDANCE_DIELECTRIC above, below;
    bool                 assumed = false;

    if( ImpedanceLayerDielectrics( m_stackup.layers, layer, m_stackup.defaultEpsilonR, above,
                                   below ) )
    {
        assumed = !above.published || !below.published;
    }

    if( assumed )
    {
        text << wxS( "\n\n" )
             << wxString::Format( _( "%s does not publish permittivities.  %s, the KiCad "
                                     "default for FR-4, is used; enter the value the "
                                     "fabricator gives you" ),
                                  m_stackup.source, formatNumber( m_stackup.defaultEpsilonR ) );
    }

    m_staticResults->SetLabel( text );
    Layout();
}


bool PANEL_IMPEDANCE::sendToPcbEditor( MAIL_T aMail, std::string& aPayload, wxString& aError )
{
    KIWAY* kiway = getKiway();

    // What counts is a PCB editor in this process, not how the program was started: a
    // board editor running as its own process hosts the calculator just as well.
    if( !kiway || !kiway->Player( FRAME_PCB_EDITOR, false ) )
    {
        if( CalculatorRunsStandalone() )
        {
            aError = _( "The calculator is running as a separate program, so it cannot reach a "
                        "board.\nStart it from the PCB editor (Tools > Calculator Tools) to read "
                        "or update the board that is open there." );
        }
        else
        {
            aError = _( "No board is open in the PCB editor.  Open the board first." );
        }

        return false;
    }

    kiway->ExpressMail( FRAME_PCB_EDITOR, aMail, aPayload, this );
    return true;
}


KIWAY* PANEL_IMPEDANCE::getKiway()
{
    KIWAY_PLAYER* frame = dynamic_cast<KIWAY_PLAYER*>( wxGetTopLevelParent( this ) );

    if( frame )
        return &frame->Kiway();

    return nullptr;
}


IMPEDANCE_MODEL PANEL_IMPEDANCE::currentModel() const
{
    int selection = m_choiceModel->GetSelection();

    if( m_models.empty() || selection < 0 || static_cast<size_t>( selection ) >= m_models.size() )
        return IMPEDANCE_MODEL::MICROSTRIP;

    return m_models[selection];
}


IMPEDANCE_UNKNOWN PANEL_IMPEDANCE::unknown() const
{
    switch( m_choiceSolveFor->GetSelection() )
    {
    case 1:  return IMPEDANCE_UNKNOWN::GAP;
    case 2:  return IMPEDANCE_UNKNOWN::IMPEDANCE;
    default: return IMPEDANCE_UNKNOWN::WIDTH;
    }
}


int PANEL_IMPEDANCE::manufacturerIndex() const
{
    int selection = m_choiceManufacturer->GetSelection();

    return ( selection <= 0 || isCustom() ) ? -1 : selection - 1;
}


bool PANEL_IMPEDANCE::isCustom() const
{
    return m_choiceManufacturer->GetSelection() == customSelection();
}


int PANEL_IMPEDANCE::selectedCopperLayers() const
{
    int selection = m_choiceCopperLayers->GetSelection();

    return ( selection == wxNOT_FOUND ) ? 0 : 2 * ( selection + 1 );
}


bool PANEL_IMPEDANCE::isOuterLayer() const
{
    int layer = m_choiceLayer->GetSelection();

    return layer == 0 || layer == m_stackup.copperLayers - 1;
}


double PANEL_IMPEDANCE::lengthFromControl( const wxTextCtrl& aControl ) const
{
    int selection = m_choiceLengthUnit->GetSelection();

    return DoubleFromString( aControl.GetValue() ) * LENGTH_UNIT_MM[selection];
}


void PANEL_IMPEDANCE::lengthToControl( wxTextCtrl& aControl, double aLengthMm ) const
{
    int selection = m_choiceLengthUnit->GetSelection();

    aControl.SetValue( formatNumber( aLengthMm / LENGTH_UNIT_MM[selection] ) );
}
