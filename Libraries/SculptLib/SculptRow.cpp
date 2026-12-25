/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SculptLib

Codaphela SculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "SculptNodeRows.h"
#include "SculptRow.h"


void CSculptRow::Init(CSculptNodeRows* pcRows)
{
	PreInit();
	mpcRows = pcRows;
	PostInit();
}


void CSculptRow::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Pointer(mpcRows);
}


void CSculptRow::Free(void) {}
void CSculptRow::RowChanged(void) { mpcRows->RowChanged(this); }

