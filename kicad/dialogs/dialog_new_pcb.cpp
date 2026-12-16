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

#include "dialog_new_pcb.h"

#include <confirm.h>
#include <wildcards_and_files_ext.h>

#include <wx/button.h>
#include <wx/filename.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <cstring>


DIALOG_NEW_PCB::DIALOG_NEW_PCB( wxWindow* aParent, const wxString& aProjectPath,
                                const std::vector<TOP_LEVEL_SHEET_INFO>& aTopLevelSheets,
                                const std::vector<BOARD_INFO>& aExistingBoards ) :
        wxDialog( aParent, wxID_ANY, _( "New PCB" ), wxDefaultPosition, wxDefaultSize,
                  wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER ),
        m_projectPath( aProjectPath ),
        m_topLevelSheets( aTopLevelSheets ),
        m_existingBoards( aExistingBoards ),
        m_nameCtrl( nullptr ),
        m_fileNameText( nullptr ),
        m_schematicList( nullptr )
{
    wxBoxSizer* mainSizer = new wxBoxSizer( wxVERTICAL );

    wxBoxSizer* nameSizer = new wxBoxSizer( wxHORIZONTAL );
    nameSizer->Add( new wxStaticText( this, wxID_ANY, _( "PCB name:" ) ), 0,
                    wxALIGN_CENTER_VERTICAL | wxRIGHT, 8 );

    m_nameCtrl = new wxTextCtrl( this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize );
    nameSizer->Add( m_nameCtrl, 1, wxEXPAND );
    mainSizer->Add( nameSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 12 );

    m_fileNameText = new wxStaticText( this, wxID_ANY, wxEmptyString );
    mainSizer->Add( m_fileNameText, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 12 );

    mainSizer->Add( new wxStaticText( this, wxID_ANY, _( "Associated top-level schematic:" ) ), 0,
                    wxLEFT | wxRIGHT | wxTOP, 12 );

    m_schematicList = new wxListBox( this, wxID_ANY, wxDefaultPosition, wxSize( 420, 160 ),
                                     0, nullptr, wxLB_SINGLE | wxLB_NEEDED_SB );
    mainSizer->Add( m_schematicList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 12 );

    wxString note = _( "Only top-level schematics are listed. Selecting one associates its "
                       "whole sheet hierarchy with this PCB. A top-level schematic can only "
                       "be associated with one PCB." );
    wxStaticText* noteText = new wxStaticText( this, wxID_ANY, note );
    noteText->Wrap( 420 );
    mainSizer->Add( noteText, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 12 );

    wxStdDialogButtonSizer* buttonSizer = new wxStdDialogButtonSizer();
    wxButton*               okButton = new wxButton( this, wxID_OK, _( "OK" ) );
    okButton->SetDefault();
    buttonSizer->AddButton( okButton );
    buttonSizer->AddButton( new wxButton( this, wxID_CANCEL, _( "Cancel" ) ) );
    buttonSizer->Realize();
    mainSizer->Add( buttonSizer, 0, wxEXPAND | wxALL, 12 );

    SetSizer( mainSizer );

    int firstAvailable = wxNOT_FOUND;

    for( size_t ii = 0; ii < m_topLevelSheets.size(); ++ii )
    {
        const TOP_LEVEL_SHEET_INFO& sheet = m_topLevelSheets[ii];
        wxString                    label;

        if( !sheet.name.IsEmpty() && sheet.name != sheet.filename )
            label = sheet.name + wxS( " (" ) + sheet.filename + wxS( ")" );
        else
            label = sheet.filename;

        wxString usedBy;

        if( isSchematicUsed( sheet, &usedBy ) )
            label += wxString::Format( wxS( " - %s" ), usedBy );
        else if( firstAvailable == wxNOT_FOUND )
            firstAvailable = static_cast<int>( ii );

        m_schematicList->Append( label );
    }

    if( firstAvailable != wxNOT_FOUND )
        m_schematicList->SetSelection( firstAvailable );

    m_nameCtrl->Bind( wxEVT_TEXT, [this]( wxCommandEvent& )
                      {
                          updateFileNamePreview();
                      } );

    updateFileNamePreview();

    SetMinSize( wxSize( 470, 360 ) );
    SetSizeHints( wxSize( 500, 400 ) );
    Layout();
    Centre();
}


wxString DIALOG_NEW_PCB::GetBoardFileName() const
{
    if( m_boardName.IsEmpty() )
        return wxString();

    wxFileName fn( m_projectPath, m_boardName, FILEEXT::KiCadPcbFileExtension );
    return fn.GetFullName();
}


const TOP_LEVEL_SHEET_INFO* DIALOG_NEW_PCB::GetSelectedSchematic() const
{
    if( m_selectedSchematic < 0 || m_selectedSchematic >= static_cast<int>( m_topLevelSheets.size() ) )
        return nullptr;

    return &m_topLevelSheets[m_selectedSchematic];
}


void DIALOG_NEW_PCB::updateFileNamePreview()
{
    wxString name = m_nameCtrl->GetValue().Strip( wxString::both );

    if( name.EndsWith( wxString( wxS( "." ) ) + FILEEXT::KiCadPcbFileExtension ) )
        name = name.Left( name.Length() - FILEEXT::KiCadPcbFileExtension.length() - 1 );

    if( name.IsEmpty() )
        m_fileNameText->SetLabel( _( "PCB file: (none)" ) );
    else
        m_fileNameText->SetLabel( wxString::Format( _( "PCB file: %s.%s" ), name,
                                                    FILEEXT::KiCadPcbFileExtension ) );

    Layout();
}


bool DIALOG_NEW_PCB::isSchematicUsed( const TOP_LEVEL_SHEET_INFO& aSheet, wxString* aBoardName ) const
{
    auto sameFile = [this]( const wxString& aLeft, const wxString& aRight ) -> bool
    {
        if( aLeft.IsEmpty() || aRight.IsEmpty() )
            return false;

        wxFileName left( aLeft );
        wxFileName right( aRight );

        if( !left.IsAbsolute() )
            left.MakeAbsolute( m_projectPath );

        if( !right.IsAbsolute() )
            right.MakeAbsolute( m_projectPath );

        return left.SameAs( right );
    };

    for( const BOARD_INFO& board : m_existingBoards )
    {
        bool match = false;

        if( aSheet.uuid != niluuid && board.schematic_uuid == aSheet.uuid )
            match = true;
        else if( sameFile( board.schematic_filename, aSheet.filename ) )
            match = true;

        if( match )
        {
            if( aBoardName )
                *aBoardName = wxString::Format( _( "used by %s" ), board.name );

            return true;
        }
    }

    return false;
}


bool DIALOG_NEW_PCB::TransferDataFromWindow()
{
    wxString name = m_nameCtrl->GetValue().Strip( wxString::both );

    if( name.EndsWith( wxString( wxS( "." ) ) + FILEEXT::KiCadPcbFileExtension ) )
        name = name.Left( name.Length() - FILEEXT::KiCadPcbFileExtension.length() - 1 );

    if( name.IsEmpty() )
    {
        DisplayErrorMessage( this, _( "PCB name cannot be empty." ) );
        return false;
    }

    const wxString forbidden = wxFileName::GetForbiddenChars( wxPATH_DOS );

    if( name.find_first_of( forbidden ) != wxString::npos )
    {
        DisplayErrorMessage( this, _( "PCB name contains characters that are not allowed in a file name." ) );
        return false;
    }

    wxFileName boardFn( m_projectPath, name, FILEEXT::KiCadPcbFileExtension );

    if( boardFn.FileExists() )
    {
        DisplayErrorMessage( this, wxString::Format( _( "PCB file '%s' already exists." ),
                                                    boardFn.GetFullName() ) );
        return false;
    }

    for( const BOARD_INFO& board : m_existingBoards )
    {
        wxFileName existing( board.filename );

        if( existing.GetFullName().CmpNoCase( boardFn.GetFullName() ) == 0 )
        {
            DisplayErrorMessage( this, wxString::Format( _( "PCB file '%s' is already registered in this project." ),
                                                        boardFn.GetFullName() ) );
            return false;
        }

        if( board.name.CmpNoCase( name ) == 0 )
        {
            DisplayErrorMessage( this, wxString::Format( _( "A PCB named '%s' already exists in this project." ),
                                                        name ) );
            return false;
        }
    }

    int selection = m_schematicList->GetSelection();

    if( selection != wxNOT_FOUND && selection < static_cast<int>( m_topLevelSheets.size() ) )
    {
        wxString usedBy;

        if( isSchematicUsed( m_topLevelSheets[selection], &usedBy ) )
        {
            DisplayErrorMessage( this, wxString::Format( _( "The selected top-level schematic is already "
                                                            "associated with another PCB (%s). Each top-level "
                                                            "schematic can only be associated with one PCB." ),
                                                        usedBy ) );
            return false;
        }

        m_selectedSchematic = selection;
    }
    else
    {
        m_selectedSchematic = -1;
    }

    m_boardName = name;
    return true;
}
