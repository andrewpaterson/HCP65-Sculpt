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
#include "WindowLib/Window.h"
#include "SculptButtons.h"
#include "SculptJob.h"
#include "SculptPage.h"
#include "SculptModifyPanel.h"


//////////////////////////////////////////////////////////////////////////
//
// Its rows but for the name's and the stack are put in by ShowRow.
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifyPanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	int32	iGap;

	PreInit();
	CGridContainer::Init(pWindow);
	mpcPage = pcPage;
	iGap = psLook->pcTheme->GetMetric(TM_DialogRowGap);
	mpNameRow = OTMalloc<CSculptNameRow>(pWindow, psLook);
	mpUnique = CreateSculptButton(pWindow, psLook, "Make Unique");
	mpUniqueRow = OTMalloc<CGridContainer>(pWindow);
	mpUniqueRow->AddComponent(mpUnique, 0, 0, 1, 1, 1, 0);
	mpUniqueRow->AddGap(0, 1, 1, iGap);
	mpUniqueRow->SetInsets(4, 0, 4, 0);
	mpUniqueRow->SetAlignment(CSH_Stretch, CSV_Center);
	mpOperand = OTMalloc<CSculptOperandForm>(pWindow, psLook, pcPage);
	mpSlots = OTMalloc<CSculptSlotList>(pWindow, psLook, pcPage);
	mpSlots->SetInsets(4, 0, 4, iGap);
	mpSurroundings = OTMalloc<CSculptSurroundingsForm>(pWindow, psLook, pcPage);
	mpPresets = OTMalloc<CSculptPresetForm>(pWindow, psLook);
	mpPresets->SetInsets(4, 0, 4, iGap);
	mpScatter = OTMalloc<CSculptScatterForm>(pWindow, psLook, pcPage);
	mpTile = OTMalloc<CSculptTileForm>(pWindow, psLook);
	mpStack = OTMalloc<CModifierStackPanel>(pWindow, psLook);
	mpStack->SetFixed(SCULPT_SHAPE_MODIFIERS, SCULPT_BAKE_MODIFIERS);
	mpStack->SetInstanced(false);  //Each CSculptObject keeps its own.
	mpStack->SetCountsShown(false);  //They'd make the mesh with the page's stack, which the queue makes.

	AddComponent(mpNameRow, 0, SMR_Name, 1, 1, 1, 0);
	AddGap(0, SMR_NameGap, 1, iGap);
	AddComponent(mpStack, 0, SMR_Stack, 1, 1, 1, 1);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifyPanel::Class(void)
{
	CGridContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpNameRow);
	M_Pointer(mpUniqueRow);
	M_Pointer(mpUnique);
	M_Pointer(mpOperand);
	M_Pointer(mpSlots);
	M_Pointer(mpSurroundings);
	M_Pointer(mpPresets);
	M_Pointer(mpScatter);
	M_Pointer(mpTile);
	M_Pointer(mpStack);
}


void CSculptModifyPanel::Free(void) { CGridContainer::Free(); }


void CSculptModifyPanel::ShowRows(void)
{
	Ptr<CSculptInstance>	pCurrent;

	pCurrent = mpcPage->GetCurrent();
	ShowRow(mpUniqueRow, SMR_Unique, mpcPage->HasInstances());
	ShowOperand();
	ShowSlots();
	ShowRow(mpSurroundings, SMR_Surroundings, mpSurroundings->Show(pCurrent));
	ShowRow(mpPresets, SMR_Presets, mpPresets->Show(pCurrent.IsNull() ? SCULPT_NO_KIND : pCurrent->mpObject->mpBase->GetKind()));
	ShowRow(mpScatter, SMR_Scatter, mpScatter->Show(pCurrent));
	ShowTile();
}


void CSculptModifyPanel::ShowOperand(void) { ShowRow(mpOperand, SMR_Operand, mpOperand->Show(mpcPage->GetCurrent())); }
void CSculptModifyPanel::ShowSlots(void) { ShowRow(mpSlots, SMR_Slots, mpSlots->Show(mpcPage->GetCurrent(), mpcPage->GetCurrentSlot())); }


//////////////////////////////////////////////////////////////////////////
//
// The lines of whether the current object, a tile, repeats, and what of
// its material doesn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifyPanel::ShowTile(void)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptGraph>	pGraph;
	bool				bShown;

	pObject = mpcPage->GetCurrentObject();
	bShown = false;
	if (pObject.IsNotNull())
	{
		pGraph = mpcPage->GetGraph(pObject->GetMaterial());
		bShown = pGraph.IsNotNull() && mpTile->Show(&pObject->mpBase, pGraph->GetSurface());
	}
	ShowRow(mpTile, SMR_Tile, bShown);
}


void CSculptModifyPanel::ShowTool(void)
{
	mpOperand->SetAdding(mpcPage->IsPicking(SPK_Operand));
	mpSurroundings->SetAdding(mpcPage->IsPicking(SPK_Surrounding));
	mpScatter->SetAdding(mpcPage->IsPicking(SPK_Copied));
	mpScatter->SetPicking(mpcPage->IsPicking(SPK_Surface));
}


//////////////////////////////////////////////////////////////////////////
//
// pRow is in the panel, at eRow, or isn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifyPanel::ShowRow(Ptr<CComponent> pRow, ESculptModifyRow eRow, bool bShown)
{
	if (bShown == pRow->GetParent().IsNotNull())
	{
		return;
	}
	if (bShown)
	{
		pRow->MoveToWindow(mpWindow);  //The panel may have been floated while the row wasn't in it.
		AddComponent(pRow, 0, eRow, 1, 1, 1, 0);
	}
	else
	{
		RemoveComponent(pRow);
	}
	LayoutChanged();
}


bool CSculptModifyPanel::IsUniqueShown(void) { return mpUniqueRow->GetParent().IsNotNull(); }
Ptr<CSculptNameRow> CSculptModifyPanel::GetNameRow(void) const { return mpNameRow; }
Ptr<CButton> CSculptModifyPanel::GetUniqueButton(void) const { return mpUnique; }
Ptr<CSculptOperandForm> CSculptModifyPanel::GetOperandForm(void) const { return mpOperand; }
Ptr<CSculptSlotList> CSculptModifyPanel::GetSlotList(void) const { return mpSlots; }
Ptr<CSculptSurroundingsForm> CSculptModifyPanel::GetSurroundingsForm(void) const { return mpSurroundings; }
Ptr<CSculptPresetForm> CSculptModifyPanel::GetPresetForm(void) const { return mpPresets; }
Ptr<CSculptScatterForm> CSculptModifyPanel::GetScatterForm(void) const { return mpScatter; }
Ptr<CSculptTileForm> CSculptModifyPanel::GetTileForm(void) const { return mpTile; }
Ptr<CModifierStackPanel> CSculptModifyPanel::GetStack(void) const { return mpStack; }

