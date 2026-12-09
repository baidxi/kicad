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

#ifndef STACKUP_TRANSFER_H
#define STACKUP_TRANSFER_H

#include <optional>
#include <string>

#include <nlohmann/json.hpp>

#include <stackup_impedance.h>

/**
 * Serialise @a aStackup for #MAIL_PCB_SET_STACKUP.
 *
 * The PCB editor replaces the stackup of the open board with the result.  Copper layers
 * and dielectrics are listed in board order; consecutive dielectric layers between two
 * copper layers become the sublayers of one dielectric.  The solder mask is sent when
 * its parameters are known.
 *
 * @param aLossTangent is the loss tangent stored for every dielectric.
 */
std::string StackupToJson( const IMPEDANCE_STACKUP& aStackup, double aLossTangent );

/**
 * Serialise @a aStackup the way #StackupToJson() does, as a JSON value.  The calculator
 * settings keep the custom stackup in this form.
 *
 * A dielectric without a permittivity gets the default of @a aStackup, so the result can
 * be turned back into a stackup with a permittivity on every layer.
 */
nlohmann::json StackupToJsonValue( const IMPEDANCE_STACKUP& aStackup, double aLossTangent );

/**
 * Read the reply to #MAIL_PCB_GET_STACKUP, the stackup of the board open in the PCB editor.
 *
 * @param aJson is the reply.
 * @param aStackup receives the stackup.
 * @return false if the reply does not describe a stackup.
 */
bool StackupFromJson( const std::string& aJson, IMPEDANCE_STACKUP& aStackup );

/**
 * Read a stackup from @a aJson, a value #StackupToJsonValue() returned.
 *
 * @param aStackup receives the stackup.
 * @return false if @a aJson does not describe a stackup.
 */
bool StackupFromJsonValue( const nlohmann::json& aJson, IMPEDANCE_STACKUP& aStackup );

/**
 * Serialise a net class request for #MAIL_PCB_ADD_NETCLASS.
 *
 * The PCB editor adds a net class with the given trace sizes.  A size that is not set is
 * left to the board default.
 *
 * @param aTrackWidthMm is the trace width for single ended nets.
 * @param aDiffPairWidthMm and aDiffPairGapMm are the width and the gap of differential pairs.
 */
std::string NetclassToJson( const wxString& aName, const wxString& aDescription,
                            std::optional<double> aTrackWidthMm,
                            std::optional<double> aDiffPairWidthMm,
                            std::optional<double> aDiffPairGapMm );

#endif // STACKUP_TRANSFER_H
