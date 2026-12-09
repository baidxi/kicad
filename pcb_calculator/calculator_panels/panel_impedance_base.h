///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-0-g80c4cb6)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include "calculator_panels/calculator_panel.h"
#include <wx/string.h>
#include <wx/stattext.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/grid.h>
#include <wx/statbox.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/statline.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class PANEL_IMPEDANCE_BASE
///////////////////////////////////////////////////////////////////////////////
class PANEL_IMPEDANCE_BASE : public CALCULATOR_PANEL
{
	private:

	protected:
		wxStaticText* m_manufacturerLabel;
		wxChoice* m_choiceManufacturer;
		wxStaticText* m_stackupLabel;
		wxChoice* m_choiceStackup;
		wxStaticText* m_copperLayersLabel;
		wxChoice* m_choiceCopperLayers;
		wxStaticText* m_staticBoardThickness;
		wxButton* m_buttonLoadFromBoard;
		wxButton* m_buttonApplyToBoard;
		wxButton* m_buttonEditAsCustom;
		wxStaticText* m_staticCustomHint;
		wxGrid* m_stackupGrid;
		wxStaticText* m_layerLabel;
		wxChoice* m_choiceLayer;
		wxStaticText* m_modelLabel;
		wxChoice* m_choiceModel;
		wxStaticText* m_modeLabel;
		wxChoice* m_choiceMode;
		wxStaticText* m_solveForLabel;
		wxChoice* m_choiceSolveFor;
		wxStaticText* m_impedanceLabel;
		wxTextCtrl* m_textImpedance;
		wxStaticText* m_frequencyLabel;
		wxTextCtrl* m_textFrequency;
		wxChoice* m_choiceFrequencyUnit;
		wxStaticText* m_lengthUnitLabel;
		wxChoice* m_choiceLengthUnit;
		wxStaticText* m_widthLabel;
		wxTextCtrl* m_textWidth;
		wxStaticText* m_gapLabel;
		wxTextCtrl* m_textGap;
		wxStaticText* m_copperLabel;
		wxTextCtrl* m_textCopper;
		wxStaticText* m_heightAboveLabel;
		wxTextCtrl* m_textHeightAbove;
		wxStaticText* m_heightBelowLabel;
		wxTextCtrl* m_textHeightBelow;
		wxStaticText* m_epsilonRLabel;
		wxTextCtrl* m_textEpsilonR;
		wxStaticText* m_lossTangentLabel;
		wxTextCtrl* m_textLossTangent;
		wxStaticText* m_solderMaskLabel;
		wxCheckBox* m_checkSolderMask;
		wxStaticText* m_maskThicknessLabel;
		wxTextCtrl* m_textMaskThickness;
		wxStaticText* m_maskEpsilonRLabel;
		wxTextCtrl* m_textMaskEpsilonR;
		wxButton* m_buttonCalculate;
		wxStaticText* m_staticResults;
		wxStaticLine* m_resultsSeparator;
		wxStaticText* m_netClassNameLabel;
		wxTextCtrl* m_textNetClassName;
		wxButton* m_buttonAddNetClass;

		// Virtual event handlers, override them in your derived class
		virtual void OnManufacturerChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnStackupChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnCopperLayersChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnLoadFromBoard( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnApplyToBoard( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnEditAsCustom( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnLayerChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnModelChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnModeChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnSolveForChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnFrequencyUnitChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnLengthUnitChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnSolderMaskChanged( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnCalculate( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnAddNetClass( wxCommandEvent& event ) { event.Skip(); }


	public:

		PANEL_IMPEDANCE_BASE( wxWindow* parent, wxWindowID id = wxID_ANY, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize( -1,-1 ), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString );

		~PANEL_IMPEDANCE_BASE();

};

