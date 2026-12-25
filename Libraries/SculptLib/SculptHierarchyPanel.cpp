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
#include "StandardLib/Objects.h"
#include "WindowLib/Label.h"
#include "WindowLib/Window.h"
#include "SculptButtons.h"
#include "SculptHierarchyPanel.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptHierarchyPanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	Ptr<CForm>	pRows;

	PreInit();
	CGridContainer::Init(pWindow);
	mpPivotOnly = CreateSculptButton(pWindow, psLook, "Affect Pivot Only");
	mpResetPivot = CreateSculptButton(pWindow, psLook, "Reset Pivot");
	mpResetXForm = CreateSculptButton(pWindow, psLook, "Reset XForm");
	pRows = OTMalloc<CForm>(pWindow, psLook);
	pRows->AddDivider("Adjust Pivot");
	pRows->AddRow(NULL, mpPivotOnly);
	pRows->AddRow(NULL, mpResetPivot);
	pRows->AddDivider("Adjust Transform");
	pRows->AddRow(NULL, mpResetXForm);
	AddComponent(pRows, 0, 0, 1, 1, 1, 0);
	AddComponent(OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), ""), 0, 1, 1, 1, 1, 1);  //What room is left is under the rows.
	SetInsets(4, 6, 4, 6);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


void CSculptHierarchyPanel::Class(void)
{
	CGridContainer::Class();
	M_Pointer(mpPivotOnly);
	M_Pointer(mpResetPivot);
	M_Pointer(mpResetXForm);
}


void CSculptHierarchyPanel::Free(void) { CGridContainer::Free(); }
Ptr<CButton> CSculptHierarchyPanel::GetPivotOnlyButton(void) const { return mpPivotOnly; }
Ptr<CButton> CSculptHierarchyPanel::GetResetPivotButton(void) const { return mpResetPivot; }
Ptr<CButton> CSculptHierarchyPanel::GetResetXFormButton(void) const { return mpResetXForm; }

