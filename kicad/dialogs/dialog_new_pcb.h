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

#pragma once

#include <wx/dialog.h>
#include <project/project_file.h>

#include <vector>

class wxListBox;
class wxStaticText;
class wxTextCtrl;


/**
 * Dialog for creating a new PCB in the current project.
 *
 * The user enters a board name and may associate the board with one top-level
 * schematic of the project.  Sub-sheets are implicitly part of the selected
 * top-level schematic and are not listed.
 */
class DIALOG_NEW_PCB : public wxDialog
{
public:
    DIALOG_NEW_PCB( wxWindow* aParent, const wxString& aProjectPath,
                    const std::vector<TOP_LEVEL_SHEET_INFO>& aTopLevelSheets,
                    const std::vector<BOARD_INFO>& aExistingBoards );

    /**
     * Return the board name entered by the user after the dialog was accepted.
     */
    wxString GetBoardName() const { return m_boardName; }

    /**
     * Return the board file name, relative to the project directory.
     */
    wxString GetBoardFileName() const;

    /**
     * Return the selected top-level schematic, or nullptr when no schematic was selected.
     */
    const TOP_LEVEL_SHEET_INFO* GetSelectedSchematic() const;

private:
    bool TransferDataFromWindow() override;

    void updateFileNamePreview();

    bool isSchematicUsed( const TOP_LEVEL_SHEET_INFO& aSheet, wxString* aBoardName ) const;

    wxString                          m_projectPath;
    std::vector<TOP_LEVEL_SHEET_INFO> m_topLevelSheets;
    std::vector<BOARD_INFO>           m_existingBoards;

    wxTextCtrl* m_nameCtrl;
    wxStaticText* m_fileNameText;
    wxListBox*  m_schematicList;

    wxString    m_boardName;
    int         m_selectedSchematic = -1;
};
