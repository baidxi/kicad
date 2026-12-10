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

#ifndef PANEL_IMPEDANCE_H
#define PANEL_IMPEDANCE_H

#include <optional>
#include <string>
#include <vector>

#include "panel_impedance_base.h"
#include <mail_type.h>
#include <stackup_impedance.h>
#include <wx/grid.h>

class KIWAY;
class PCB_CALCULATOR_SETTINGS;


/**
 * Controlled impedance calculator.
 *
 * It takes the stackup a PCB fabricator publishes, the stackup of the board open in the PCB
 * editor, or a stackup of the user's own, and finds the trace width, or the gap of a pair,
 * that gives a target impedance on a signal layer.  The result can be sent back to the PCB
 * editor as the board stackup and as a net class.
 */
class PANEL_IMPEDANCE : public PANEL_IMPEDANCE_BASE
{
public:
    PANEL_IMPEDANCE( wxWindow* parent, wxWindowID id = wxID_ANY,
                     const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize,
                     long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString );
    ~PANEL_IMPEDANCE();

    // Methods from CALCULATOR_PANEL that must be overridden
    void LoadSettings( PCB_CALCULATOR_SETTINGS* aCfg ) override;
    void SaveSettings( PCB_CALCULATOR_SETTINGS* aCfg ) override;
    void ThemeChanged() override;

    void OnManufacturerChanged( wxCommandEvent& event ) override;
    void OnStackupChanged( wxCommandEvent& event ) override;
    void OnCopperLayersChanged( wxCommandEvent& event ) override;
    void OnLoadFromBoard( wxCommandEvent& event ) override;
    void OnApplyToBoard( wxCommandEvent& event ) override;
    void OnEditAsCustom( wxCommandEvent& event ) override;
    void OnLayerChanged( wxCommandEvent& event ) override;
    void OnModelChanged( wxCommandEvent& event ) override;
    void OnModeChanged( wxCommandEvent& event ) override;
    void OnSolveForChanged( wxCommandEvent& event ) override;
    void OnFrequencyUnitChanged( wxCommandEvent& event ) override;
    void OnLengthUnitChanged( wxCommandEvent& event ) override;
    void OnSolderMaskChanged( wxCommandEvent& event ) override;
    void OnCalculate( wxCommandEvent& event ) override;

    /// Keep the buttons that work on the open board usable only while a PCB editor is
    /// reachable, and 'Edit as Custom' while there is a stackup to edit
    void onUpdateBoardButtons( wxUpdateUIEvent& aEvent );
    void OnAddNetClass( wxCommandEvent& event ) override;

private:
    /// Where the stackup on screen comes from
    enum class STACKUP_ORIGIN
    {
        BOARD,      ///< The board open in the PCB editor
        FABRICATOR, ///< A stackup a fabricator publishes
        CUSTOM      ///< The stackup the user builds on the page
    };

    /// Fill the manufacturer choice with the open board, the fabricators and the custom stackup
    void fillManufacturers();

    /// Fill the stackup choice for the selected manufacturer
    void fillStackups( const wxString& aSelectName = wxEmptyString );

    /**
     * Show the stackup of the board open in the PCB editor.
     *
     * @param aReportErrors true to tell the user why the board stackup cannot be read.
     * @return false when the board stackup cannot be read.
     */
    bool loadBoardStackup( bool aReportErrors = true );

    /// Show the stackup of the fabricator preset selected in the stackup choice
    void showPresetStackup();

    /// Show the custom stackup, after building it if the page has not done so yet
    void showCustomStackup();

    /// Make @a aStackup the stackup on screen and refresh every view of it
    void showStackup( IMPEDANCE_STACKUP aStackup, STACKUP_ORIGIN aOrigin );

    /// Adapt the stackup controls to the origin of #m_stackup: the custom stackup is the
    /// one whose copper layer count and layers can be changed
    void updateStackupControls();

    /// Show the finished thickness of #m_stackup next to the copper layer choice
    void showBoardThickness();

    /// Show the hint under the buttons, or @a aError in its place
    void showEditHint( const wxString& aError = wxEmptyString );

    /// Fill the signal layer choice with the copper layers of #m_stackup
    void fillLayers();

    /// List the transmission line models that apply to the selected signal layer
    void fillModels();

    /// List the layers of #m_stackup in the grid
    void fillGrid();

    /// Make the cells of the custom stackup that can be changed editable, and no other
    void updateGridEditing();

    /// Take the value entered in cell @a aRow, @a aCol of the grid into the custom stackup
    void takeGridValue( int aRow, int aCol );

    /// The user clicked a cell of the grid
    void onGridCellLeftClick( wxGridEvent& aEvent );

    /// The user changed a cell of the grid
    void onGridCellChanged( wxGridEvent& aEvent );

    /// Show the solder mask of #m_stackup, or the default one, in the inputs
    void showSolderMask();

    /// Copy the copper thickness and the dielectrics of the signal layer into the inputs
    void updateLayerParameters();

    /// Enable the inputs that make sense for the selected layer, model and unknown
    void updateEnables();

    /// Read the inputs.  @return nullopt, after telling the user, when one is not usable.
    std::optional<IMPEDANCE_INPUT> readInput();

    /// Run the calculation for the inputs and show its result
    void calculate();

    /// Show @a aResult, or the reason it failed, in the results area
    void showResult( const IMPEDANCE_RESULT& aResult, const IMPEDANCE_INPUT& aInput );

    /**
     * Pass a request to the PCB editor.
     *
     * @param aPayload carries the request and brings back the reply: "success", the reason
     *                 of a failure, or empty when the user declined the change.
     * @param aError receives the reason the request could not be sent: no PCB editor is
     *                 reachable in this process.
     * @return true when the PCB editor answered.
     */
    bool sendToPcbEditor( MAIL_T aMail, std::string& aPayload, wxString& aError );

    /// @return the KIWAY of the calculator, or nullptr when the panel is not in a KiCad program
    KIWAY* getKiway();

    /// @return the transmission line model selected in the model choice
    IMPEDANCE_MODEL currentModel() const;

    /// @return the impedance to aim for, or the impedance of the trace, in ohms
    IMPEDANCE_UNKNOWN unknown() const;

    /// @return the index of the fabricator selected in the manufacturer choice, or -1 for
    ///         the stackup of the open board or the custom stackup
    int manufacturerIndex() const;

    /// @return true when the custom stackup is selected in the manufacturer choice
    bool isCustom() const;

    /// @return the number of copper layers selected in the copper layer choice, or 0
    int selectedCopperLayers() const;

    /// @return true when the signal layer is on the outside of the board
    bool isOuterLayer() const;

    /// @return the text of a length field in millimetres, or 0 when it cannot be read
    double lengthFromControl( const wxTextCtrl& aControl ) const;

    /// Show a length given in millimetres in a length field
    void lengthToControl( wxTextCtrl& aControl, double aLengthMm ) const;

    IMPEDANCE_STACKUP         m_stackup;
    STACKUP_ORIGIN            m_origin = STACKUP_ORIGIN::FABRICATOR; ///< Where #m_stackup is from
    IMPEDANCE_STACKUP         m_custom;   ///< The stackup the user builds, empty until first shown
    std::vector<IMPEDANCE_MODEL> m_models;            ///< Models listed in the model choice
    IMPEDANCE_RESULT          m_result;               ///< The last calculation
    bool                      m_hasResult = false;    ///< #m_result solved the unknown
    bool                      m_resultDifferential = false; ///< #m_result is for a pair
    int                       m_resultLayer = 0;     ///< Copper layer #m_result is for
    int                       m_lengthUnit = 0;      ///< Selection of the length unit choice
    int                       m_frequencyUnit = 0;   ///< Selection of the frequency unit choice
};

#endif // PANEL_IMPEDANCE_H
