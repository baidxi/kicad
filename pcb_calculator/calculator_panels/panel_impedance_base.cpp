///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-0-g80c4cb6)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

#include "panel_impedance_base.h"

///////////////////////////////////////////////////////////////////////////

PANEL_IMPEDANCE_BASE::PANEL_IMPEDANCE_BASE( wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name ) : CALCULATOR_PANEL( parent, id, pos, size, style, name )
{
	wxBoxSizer* bSizerMain;
	bSizerMain = new wxBoxSizer( wxVERTICAL );

	wxStaticBoxSizer* sbSizerStackup;
	sbSizerStackup = new wxStaticBoxSizer( new wxStaticBox( this, wxID_ANY, _("Stackup") ), wxVERTICAL );

	wxFlexGridSizer* fgSizerStackup;
	fgSizerStackup = new wxFlexGridSizer( 0, 2, 4, 0 );
	fgSizerStackup->AddGrowableCol( 1 );
	fgSizerStackup->SetFlexibleDirection( wxBOTH );
	fgSizerStackup->SetNonFlexibleGrowMode( wxFLEX_GROWMODE_SPECIFIED );

	m_manufacturerLabel = new wxStaticText( sbSizerStackup->GetStaticBox(), wxID_ANY, _("Manufacturer:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_manufacturerLabel->Wrap( -1 );
	fgSizerStackup->Add( m_manufacturerLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceManufacturerChoices;
	m_choiceManufacturer = new wxChoice( sbSizerStackup->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceManufacturerChoices, 0 );
	m_choiceManufacturer->SetSelection( 0 );
	fgSizerStackup->Add( m_choiceManufacturer, 0, wxEXPAND, 5 );

	m_stackupLabel = new wxStaticText( sbSizerStackup->GetStaticBox(), wxID_ANY, _("Stackup:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_stackupLabel->Wrap( -1 );
	fgSizerStackup->Add( m_stackupLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceStackupChoices;
	m_choiceStackup = new wxChoice( sbSizerStackup->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceStackupChoices, 0 );
	m_choiceStackup->SetSelection( 0 );
	fgSizerStackup->Add( m_choiceStackup, 0, wxEXPAND, 5 );

	m_copperLayersLabel = new wxStaticText( sbSizerStackup->GetStaticBox(), wxID_ANY, _("Copper layers:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_copperLayersLabel->Wrap( -1 );
	fgSizerStackup->Add( m_copperLayersLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxBoxSizer* bSizerCopperLayers;
	bSizerCopperLayers = new wxBoxSizer( wxHORIZONTAL );

	wxArrayString m_choiceCopperLayersChoices;
	m_choiceCopperLayers = new wxChoice( sbSizerStackup->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceCopperLayersChoices, 0 );
	m_choiceCopperLayers->SetSelection( 0 );
	bSizerCopperLayers->Add( m_choiceCopperLayers, 0, wxRIGHT, 12 );

	m_staticBoardThickness = new wxStaticText( sbSizerStackup->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	m_staticBoardThickness->Wrap( -1 );
	bSizerCopperLayers->Add( m_staticBoardThickness, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL, 5 );


	fgSizerStackup->Add( bSizerCopperLayers, 0, wxEXPAND, 5 );


	sbSizerStackup->Add( fgSizerStackup, 0, wxEXPAND|wxALL, 5 );

	wxBoxSizer* bSizerStackupButtons;
	bSizerStackupButtons = new wxBoxSizer( wxHORIZONTAL );

	m_buttonLoadFromBoard = new wxButton( sbSizerStackup->GetStaticBox(), wxID_ANY, _("Load from Board"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerStackupButtons->Add( m_buttonLoadFromBoard, 0, wxRIGHT, 5 );

	m_buttonApplyToBoard = new wxButton( sbSizerStackup->GetStaticBox(), wxID_ANY, _("Apply to Board"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerStackupButtons->Add( m_buttonApplyToBoard, 0, wxRIGHT, 5 );

	m_buttonEditAsCustom = new wxButton( sbSizerStackup->GetStaticBox(), wxID_ANY, _("Edit as Custom"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerStackupButtons->Add( m_buttonEditAsCustom, 0, wxALL, 5 );


	sbSizerStackup->Add( bSizerStackupButtons, 0, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 5 );

	m_staticCustomHint = new wxStaticText( sbSizerStackup->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	m_staticCustomHint->Wrap( -1 );
	sbSizerStackup->Add( m_staticCustomHint, 0, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 5 );

	m_stackupGrid = new wxGrid( sbSizerStackup->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, 0 );

	// Grid
	m_stackupGrid->CreateGrid( 0, 6 );
	m_stackupGrid->EnableEditing( false );
	m_stackupGrid->EnableGridLines( true );
	m_stackupGrid->EnableDragGridSize( false );
	m_stackupGrid->SetMargins( 0, 0 );

	// Columns
	m_stackupGrid->SetColSize( 0, 95 );
	m_stackupGrid->SetColSize( 1, 80 );
	m_stackupGrid->SetColSize( 2, 170 );
	m_stackupGrid->SetColSize( 3, 120 );
	m_stackupGrid->SetColSize( 4, 60 );
	m_stackupGrid->SetColSize( 5, 330 );
	m_stackupGrid->EnableDragColMove( false );
	m_stackupGrid->EnableDragColSize( true );
	m_stackupGrid->SetColLabelValue( 0, _("Layer") );
	m_stackupGrid->SetColLabelValue( 1, _("Type") );
	m_stackupGrid->SetColLabelValue( 2, _("Material") );
	m_stackupGrid->SetColLabelValue( 3, _("Thickness") );
	m_stackupGrid->SetColLabelValue( 4, _("εr") );
	m_stackupGrid->SetColLabelValue( 5, _("Notes") );
	m_stackupGrid->SetColLabelSize( 30 );
	m_stackupGrid->SetColLabelAlignment( wxALIGN_CENTER, wxALIGN_CENTER );

	// Rows
	m_stackupGrid->EnableDragRowSize( false );
	m_stackupGrid->SetRowLabelSize( 0 );
	m_stackupGrid->SetRowLabelAlignment( wxALIGN_LEFT, wxALIGN_CENTER );

	// Label Appearance

	// Cell Defaults
	m_stackupGrid->SetDefaultCellAlignment( wxALIGN_LEFT, wxALIGN_CENTER );
	sbSizerStackup->Add( m_stackupGrid, 1, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 5 );


	bSizerMain->Add( sbSizerStackup, 1, wxEXPAND|wxALL, 5 );

	wxBoxSizer* bSizerMiddle;
	bSizerMiddle = new wxBoxSizer( wxHORIZONTAL );

	wxStaticBoxSizer* sbSizerParams;
	sbSizerParams = new wxStaticBoxSizer( new wxStaticBox( this, wxID_ANY, _("Parameters") ), wxVERTICAL );

	wxFlexGridSizer* fgSizerParams;
	fgSizerParams = new wxFlexGridSizer( 0, 2, 4, 0 );
	fgSizerParams->AddGrowableCol( 1 );
	fgSizerParams->SetFlexibleDirection( wxBOTH );
	fgSizerParams->SetNonFlexibleGrowMode( wxFLEX_GROWMODE_SPECIFIED );

	m_layerLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Signal layer:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_layerLabel->Wrap( -1 );
	fgSizerParams->Add( m_layerLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceLayerChoices;
	m_choiceLayer = new wxChoice( sbSizerParams->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceLayerChoices, 0 );
	m_choiceLayer->SetSelection( 0 );
	fgSizerParams->Add( m_choiceLayer, 0, wxEXPAND, 5 );

	m_modelLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Model:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_modelLabel->Wrap( -1 );
	fgSizerParams->Add( m_modelLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceModelChoices;
	m_choiceModel = new wxChoice( sbSizerParams->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceModelChoices, 0 );
	m_choiceModel->SetSelection( 0 );
	fgSizerParams->Add( m_choiceModel, 0, wxEXPAND, 5 );

	m_modeLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Mode:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_modeLabel->Wrap( -1 );
	fgSizerParams->Add( m_modeLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceModeChoices;
	m_choiceMode = new wxChoice( sbSizerParams->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceModeChoices, 0 );
	m_choiceMode->SetSelection( 0 );
	fgSizerParams->Add( m_choiceMode, 0, wxEXPAND, 5 );

	m_solveForLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Solve for:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_solveForLabel->Wrap( -1 );
	fgSizerParams->Add( m_solveForLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceSolveForChoices;
	m_choiceSolveFor = new wxChoice( sbSizerParams->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceSolveForChoices, 0 );
	m_choiceSolveFor->SetSelection( 0 );
	fgSizerParams->Add( m_choiceSolveFor, 0, wxEXPAND, 5 );

	m_impedanceLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Impedance (Ω):"), wxDefaultPosition, wxDefaultSize, 0 );
	m_impedanceLabel->Wrap( -1 );
	fgSizerParams->Add( m_impedanceLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textImpedance = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, _("50"), wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textImpedance, 0, wxEXPAND, 5 );

	m_frequencyLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Frequency:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_frequencyLabel->Wrap( -1 );
	fgSizerParams->Add( m_frequencyLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxBoxSizer* bSizerFrequency;
	bSizerFrequency = new wxBoxSizer( wxHORIZONTAL );

	m_textFrequency = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, _("1"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerFrequency->Add( m_textFrequency, 1, wxEXPAND|wxRIGHT, 5 );

	wxArrayString m_choiceFrequencyUnitChoices;
	m_choiceFrequencyUnit = new wxChoice( sbSizerParams->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceFrequencyUnitChoices, 0 );
	m_choiceFrequencyUnit->SetSelection( 0 );
	bSizerFrequency->Add( m_choiceFrequencyUnit, 0, wxALL, 5 );


	fgSizerParams->Add( bSizerFrequency, 0, wxEXPAND, 5 );

	m_lengthUnitLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Length unit:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_lengthUnitLabel->Wrap( -1 );
	fgSizerParams->Add( m_lengthUnitLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	wxArrayString m_choiceLengthUnitChoices;
	m_choiceLengthUnit = new wxChoice( sbSizerParams->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceLengthUnitChoices, 0 );
	m_choiceLengthUnit->SetSelection( 0 );
	fgSizerParams->Add( m_choiceLengthUnit, 0, wxEXPAND, 5 );

	m_widthLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Trace width:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_widthLabel->Wrap( -1 );
	fgSizerParams->Add( m_widthLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textWidth = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textWidth, 0, wxEXPAND, 5 );

	m_gapLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Gap:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_gapLabel->Wrap( -1 );
	fgSizerParams->Add( m_gapLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textGap = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textGap, 0, wxEXPAND, 5 );

	m_copperLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Copper thickness:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_copperLabel->Wrap( -1 );
	fgSizerParams->Add( m_copperLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textCopper = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textCopper, 0, wxEXPAND, 5 );

	m_heightAboveLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Height to plane above:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_heightAboveLabel->Wrap( -1 );
	fgSizerParams->Add( m_heightAboveLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textHeightAbove = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textHeightAbove, 0, wxEXPAND, 5 );

	m_heightBelowLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Height to plane below:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_heightBelowLabel->Wrap( -1 );
	fgSizerParams->Add( m_heightBelowLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textHeightBelow = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textHeightBelow, 0, wxEXPAND, 5 );

	m_epsilonRLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Dielectric εr:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_epsilonRLabel->Wrap( -1 );
	fgSizerParams->Add( m_epsilonRLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textEpsilonR = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textEpsilonR, 0, wxEXPAND, 5 );

	m_lossTangentLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Loss tangent:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_lossTangentLabel->Wrap( -1 );
	fgSizerParams->Add( m_lossTangentLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textLossTangent = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textLossTangent, 0, wxEXPAND, 5 );

	m_solderMaskLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Solder mask:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_solderMaskLabel->Wrap( -1 );
	fgSizerParams->Add( m_solderMaskLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_checkSolderMask = new wxCheckBox( sbSizerParams->GetStaticBox(), wxID_ANY, _("Apply solder mask correction"), wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_checkSolderMask, 0, wxEXPAND, 5 );

	m_maskThicknessLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Mask thickness:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_maskThicknessLabel->Wrap( -1 );
	fgSizerParams->Add( m_maskThicknessLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textMaskThickness = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textMaskThickness, 0, wxEXPAND, 5 );

	m_maskEpsilonRLabel = new wxStaticText( sbSizerParams->GetStaticBox(), wxID_ANY, _("Mask εr:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_maskEpsilonRLabel->Wrap( -1 );
	fgSizerParams->Add( m_maskEpsilonRLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textMaskEpsilonR = new wxTextCtrl( sbSizerParams->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerParams->Add( m_textMaskEpsilonR, 0, wxEXPAND, 5 );


	sbSizerParams->Add( fgSizerParams, 0, wxEXPAND|wxALL, 5 );

	wxBoxSizer* bSizerCalculate;
	bSizerCalculate = new wxBoxSizer( wxHORIZONTAL );

	m_buttonCalculate = new wxButton( sbSizerParams->GetStaticBox(), wxID_ANY, _("Calculate"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerCalculate->Add( m_buttonCalculate, 0, wxALIGN_CENTER_HORIZONTAL, 5 );


	sbSizerParams->Add( bSizerCalculate, 0, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 5 );


	bSizerMiddle->Add( sbSizerParams, 0, wxEXPAND|wxRIGHT, 5 );

	wxStaticBoxSizer* sbSizerResults;
	sbSizerResults = new wxStaticBoxSizer( new wxStaticBox( this, wxID_ANY, _("Results") ), wxVERTICAL );

	m_staticResults = new wxStaticText( sbSizerResults->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	m_staticResults->Wrap( -1 );
	sbSizerResults->Add( m_staticResults, 1, wxEXPAND|wxALL, 5 );

	m_resultsSeparator = new wxStaticLine( sbSizerResults->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL );
	sbSizerResults->Add( m_resultsSeparator, 0, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 5 );

	wxFlexGridSizer* fgSizerNetClass;
	fgSizerNetClass = new wxFlexGridSizer( 0, 2, 4, 0 );
	fgSizerNetClass->AddGrowableCol( 1 );
	fgSizerNetClass->SetFlexibleDirection( wxBOTH );
	fgSizerNetClass->SetNonFlexibleGrowMode( wxFLEX_GROWMODE_SPECIFIED );

	m_netClassNameLabel = new wxStaticText( sbSizerResults->GetStaticBox(), wxID_ANY, _("Net class name:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_netClassNameLabel->Wrap( -1 );
	fgSizerNetClass->Add( m_netClassNameLabel, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL|wxRIGHT, 8 );

	m_textNetClassName = new wxTextCtrl( sbSizerResults->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerNetClass->Add( m_textNetClassName, 0, wxEXPAND, 5 );


	sbSizerResults->Add( fgSizerNetClass, 0, wxEXPAND|wxALL, 5 );

	m_buttonAddNetClass = new wxButton( sbSizerResults->GetStaticBox(), wxID_ANY, _("Add Net Class to Board"), wxDefaultPosition, wxDefaultSize, 0 );
	sbSizerResults->Add( m_buttonAddNetClass, 0, wxALIGN_RIGHT|wxLEFT|wxRIGHT|wxBOTTOM, 5 );


	bSizerMiddle->Add( sbSizerResults, 1, wxEXPAND, 5 );


	bSizerMain->Add( bSizerMiddle, 0, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 5 );


	this->SetSizer( bSizerMain );
	this->Layout();
	bSizerMain->Fit( this );

	// Connect Events
	m_choiceManufacturer->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnManufacturerChanged ), NULL, this );
	m_choiceStackup->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnStackupChanged ), NULL, this );
	m_choiceCopperLayers->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnCopperLayersChanged ), NULL, this );
	m_buttonLoadFromBoard->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnLoadFromBoard ), NULL, this );
	m_buttonApplyToBoard->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnApplyToBoard ), NULL, this );
	m_buttonEditAsCustom->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnEditAsCustom ), NULL, this );
	m_choiceLayer->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnLayerChanged ), NULL, this );
	m_choiceModel->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnModelChanged ), NULL, this );
	m_choiceMode->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnModeChanged ), NULL, this );
	m_choiceSolveFor->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnSolveForChanged ), NULL, this );
	m_choiceFrequencyUnit->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnFrequencyUnitChanged ), NULL, this );
	m_choiceLengthUnit->Connect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnLengthUnitChanged ), NULL, this );
	m_checkSolderMask->Connect( wxEVT_COMMAND_CHECKBOX_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnSolderMaskChanged ), NULL, this );
	m_buttonCalculate->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnCalculate ), NULL, this );
	m_buttonAddNetClass->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnAddNetClass ), NULL, this );
}

PANEL_IMPEDANCE_BASE::~PANEL_IMPEDANCE_BASE()
{
	// Disconnect Events
	m_choiceManufacturer->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnManufacturerChanged ), NULL, this );
	m_choiceStackup->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnStackupChanged ), NULL, this );
	m_choiceCopperLayers->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnCopperLayersChanged ), NULL, this );
	m_buttonLoadFromBoard->Disconnect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnLoadFromBoard ), NULL, this );
	m_buttonApplyToBoard->Disconnect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnApplyToBoard ), NULL, this );
	m_buttonEditAsCustom->Disconnect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnEditAsCustom ), NULL, this );
	m_choiceLayer->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnLayerChanged ), NULL, this );
	m_choiceModel->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnModelChanged ), NULL, this );
	m_choiceMode->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnModeChanged ), NULL, this );
	m_choiceSolveFor->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnSolveForChanged ), NULL, this );
	m_choiceFrequencyUnit->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnFrequencyUnitChanged ), NULL, this );
	m_choiceLengthUnit->Disconnect( wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnLengthUnitChanged ), NULL, this );
	m_checkSolderMask->Disconnect( wxEVT_COMMAND_CHECKBOX_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnSolderMaskChanged ), NULL, this );
	m_buttonCalculate->Disconnect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnCalculate ), NULL, this );
	m_buttonAddNetClass->Disconnect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( PANEL_IMPEDANCE_BASE::OnAddNetClass ), NULL, this );

}
