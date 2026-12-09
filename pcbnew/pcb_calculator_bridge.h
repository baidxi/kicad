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

#ifndef PCB_CALCULATOR_BRIDGE_H
#define PCB_CALCULATOR_BRIDGE_H

#include <string>
#include <vector>
#include <wx/string.h>

class BOARD;
class PCB_EDIT_FRAME;

/// A stackup as the PCB calculator sends it for #MAIL_PCB_SET_STACKUP
struct CALCULATOR_STACKUP
{
    /// One copper layer, or one dielectric, of the stackup
    struct LAYER
    {
        /// One dielectric sublayer
        struct SUBLAYER
        {
            int      thickness;   ///< internal units
            wxString material;
            double   epsilonR;
            double   lossTangent;
        };

        bool                   copper = false;
        int                    thickness = 0;   ///< internal units, copper layers only
        bool                   core = false;    ///< dielectrics only
        std::vector<SUBLAYER>  sublayers;       ///< dielectrics only
    };

    std::vector<LAYER> layers;            ///< Top of the board to bottom
    bool               hasSolderMask = false;
    int                maskThickness = 0; ///< internal units
    double             maskEpsilonR = 0.0;
    bool               impedanceControlled = true;
};

/**
 * Answer #MAIL_PCB_GET_STACKUP: describe the stackup of @a aBoard for the PCB calculator.
 *
 * A board without a stackup is described by the stackup the editor would give it.
 */
std::string BoardStackupForCalculator( const BOARD& aBoard );

/**
 * Read the stackup of a #MAIL_PCB_SET_STACKUP request.
 *
 * @param aJson is the request.
 * @param aStackup receives the stackup.
 * @param aError receives the reason of a failure.
 * @return false unless copper layers and dielectrics alternate, with copper on the outside
 *         of the board, and every thickness and permittivity is positive.
 */
bool ReadCalculatorStackup( const std::string& aJson, CALCULATOR_STACKUP& aStackup,
                            wxString& aError );

/**
 * Make @a aStackup the stackup of @a aBoard without asking the user anything.
 *
 * The copper layer count follows the stackup.  Nothing is removed from copper layers that
 * disappear; #ApplyStackupFromCalculator() takes care of that before calling this.  The
 * board keeps its silk screen, solder mask and paste entries, and the finish and edge
 * settings of its stackup.
 */
void ApplyCalculatorStackup( const CALCULATOR_STACKUP& aStackup, BOARD& aBoard );

/**
 * Serve #MAIL_PCB_SET_STACKUP: make the stackup the calculator sent the stackup of the
 * board of @a aFrame.
 *
 * Items on copper layers that disappear are deleted, after asking the user.
 *
 * @param aError receives the reason of a failure.  It stays empty when the user declines
 *               the change.
 * @return true when the stackup was replaced.
 */
bool ApplyStackupFromCalculator( PCB_EDIT_FRAME& aFrame, const std::string& aJson,
                                 wxString& aError );

/**
 * Add the net class of a #MAIL_PCB_ADD_NETCLASS request to the project of @a aBoard.
 *
 * Only the trace sizes the request carries are set; the net class inherits the rest.  A
 * size that is not positive is ignored.
 *
 * @param aError receives the reason of a failure.
 * @return true when the net class was added.
 */
bool AddCalculatorNetclass( const std::string& aJson, BOARD& aBoard, wxString& aError );

/**
 * Serve #MAIL_PCB_ADD_NETCLASS: add the net class the calculator sent to the project of
 * the board of @a aFrame, and make the editor pick it up.
 *
 * @param aError receives the reason of a failure.
 * @return true when the net class was added.
 */
bool AddNetclassFromCalculator( PCB_EDIT_FRAME& aFrame, const std::string& aJson,
                                wxString& aError );

#endif // PCB_CALCULATOR_BRIDGE_H
