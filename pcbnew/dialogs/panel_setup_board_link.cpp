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

#include "panel_setup_board_link.h"

#include <pcb_edit_frame.h>
#include <board.h>
#include <confirm.h>
#include <kiface_base.h>
#include <pgm_base.h>
#include <project/project_file.h>
#include <settings/settings_manager.h>
#include <wildcards_and_files_ext.h>

#include <wx/filename.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>


PANEL_SETUP_BOARD_LINK::PANEL_SETUP_BOARD_LINK( wxWindow* aParent, PCB_EDIT_FRAME* aFrame ) :
        wxPanel( aParent, wxID_ANY ),
        m_frame( aFrame ),
        m_schematicList( nullptr ),
        m_boardUuid( 0 )
{
    wxBoxSizer* mainSizer = new wxBoxSizer( wxVERTICAL );

    wxStaticText* description = new wxStaticText(
            this, wxID_ANY,
            _( "Select the top-level schematic associated with this PCB. Its subsheets are "
               "included automatically. Only top-level schematics are listed, and each "
               "top-level schematic can be associated with only one PCB." ) );
    description->Wrap( 600 );
    mainSizer->Add( description, 0, wxEXPAND | wxALL, 12 );

    m_schematicList = new wxListBox( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0, nullptr,
                                     wxLB_SINGLE | wxLB_NEEDED_SB );
    mainSizer->Add( m_schematicList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12 );

    SetSizer( mainSizer );

    buildSchematicList();
}


void PANEL_SETUP_BOARD_LINK::buildSchematicList()
{
    PROJECT_FILE& projectFile = m_frame->Prj().GetProjectFile();
    projectFile.EnsureDefaultBoardRegistered();

    m_sheets = projectFile.GetTopLevelSheets();

    if( m_sheets.empty() )
    {
        wxString projectName = m_frame->Prj().GetProjectName();

        if( !projectName.IsEmpty() )
        {
            TOP_LEVEL_SHEET_INFO defaultSheet;
            defaultSheet.uuid = niluuid;
            defaultSheet.name = projectName;
            defaultSheet.filename = projectName + wxS( "." ) + FILEEXT::KiCadSchematicFileExtension;
            m_sheets.push_back( std::move( defaultSheet ) );
        }
    }

    BOARD_INFO* board = projectFile.FindBoard( m_frame->GetBoard()->GetFileName() );

    if( board )
        m_boardUuid = board->uuid;

    m_listToSheet.clear();
    m_schematicList->Clear();

    // First entry clears the association
    m_schematicList->Append( _( "(no associated schematic)" ) );
    m_listToSheet.push_back( -1 );

    int currentIndex = 0;

    for( size_t ii = 0; ii < m_sheets.size(); ++ii )
    {
        const TOP_LEVEL_SHEET_INFO& sheet = m_sheets[ii];
        wxString                    label;

        if( !sheet.name.IsEmpty() && sheet.name != sheet.filename )
            label = sheet.name + wxS( " (" ) + sheet.filename + wxS( ")" );
        else
            label = sheet.filename;

        const BOARD_INFO* usedBy = projectFile.FindBoardForSchematic( sheet.uuid, sheet.filename,
                                                                      m_boardUuid );

        if( usedBy )
            label += wxString::Format( _( " - associated with %s" ), usedBy->name );

        m_schematicList->Append( label );
        m_listToSheet.push_back( static_cast<int>( ii ) );

        if( board )
        {
            bool isCurrent = false;

            if( sheet.uuid != niluuid && board->schematic_uuid != niluuid )
            {
                isCurrent = sheet.uuid == board->schematic_uuid;
            }
            else if( !board->schematic_filename.IsEmpty() )
            {
                wxFileName sheetFn( sheet.filename );
                wxFileName boardSch( board->schematic_filename );
                sheetFn.MakeAbsolute( m_frame->Prj().GetProjectPath() );
                boardSch.MakeAbsolute( m_frame->Prj().GetProjectPath() );
                isCurrent = sheetFn.SameAs( boardSch );
            }

            if( isCurrent )
                currentIndex = static_cast<int>( ii ) + 1;
        }
    }

    m_schematicList->SetSelection( currentIndex );

    if( Kiface().IsSingle() || m_frame->Prj().GetProjectFullName().IsEmpty() )
        m_schematicList->Disable();
}


bool PANEL_SETUP_BOARD_LINK::TransferDataFromWindow()
{
    if( Kiface().IsSingle() || m_frame->Prj().GetProjectFullName().IsEmpty() )
        return true;

    PROJECT_FILE& projectFile = m_frame->Prj().GetProjectFile();
    projectFile.EnsureDefaultBoardRegistered();

    BOARD_INFO* board = projectFile.FindBoard( m_frame->GetBoard()->GetFileName() );

    if( !board )
        return true;

    int  selection = m_schematicList->GetSelection();
    int  sheetIndex = ( selection >= 0 && selection < static_cast<int>( m_listToSheet.size() ) )
                              ? m_listToSheet[selection]
                              : -1;
    bool changed = false;

    if( sheetIndex >= 0 && sheetIndex < static_cast<int>( m_sheets.size() ) )
    {
        const TOP_LEVEL_SHEET_INFO& sheet = m_sheets[sheetIndex];

        if( const BOARD_INFO* usedBy =
                    projectFile.FindBoardForSchematic( sheet.uuid, sheet.filename, board->uuid ) )
        {
            DisplayErrorMessage( this,
                                 wxString::Format( _( "The selected top-level schematic is already "
                                                      "associated with PCB '%s'. Each top-level "
                                                      "schematic can only be associated with one "
                                                      "PCB." ),
                                                   usedBy->name ) );
            return false;
        }

        if( board->schematic_uuid != sheet.uuid || board->schematic_filename != sheet.filename )
        {
            board->schematic_uuid = sheet.uuid;
            board->schematic_filename = sheet.filename;
            changed = true;
        }
    }
    else if( board->schematic_uuid != niluuid || !board->schematic_filename.IsEmpty() )
    {
        board->schematic_uuid = niluuid;
        board->schematic_filename.Clear();
        changed = true;
    }

    if( changed )
        Pgm().GetSettingsManager().SaveProject();

    return true;
}
