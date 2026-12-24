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
#include "SculptPage.h"
#include "SculptSlotList.h"


#define SCULPT_SLOT_LIST_NAME_WIDTH	90	//The slots' column.  The materials' takes the rest.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotList::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CFillContainer::Init(pWindow);
	mpcPage = pcPage;
	mpTheme = psLook->pcTheme;
	mbShowing = false;
	mpTable = OTMalloc<CTreeTable>(pWindow, mpTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTable->AddColumn("Slot", SCULPT_SLOT_LIST_NAME_WIDTH);
	mpTable->AddColumn("Material", SCULPT_SLOT_LIST_NAME_WIDTH);
	mpTree = mpTable->GetTree();
	mpTree->GetSelectionEvent()->Add(this, &CSculptSlotList::RowSelected);
	AddComponent(mpTable);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


void CSculptSlotList::Class(void)
{
	CFillContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpTheme);
	M_Pointer(mpTable);
	M_Pointer(mpTree);
	U_Bool(mbShowing);
}


void CSculptSlotList::Free(void)
{
	if (mpTree.IsNotNull())
	{
		mpTree->GetSelectionEvent()->Remove(this);
	}
	CFillContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each of pObject's slots, made again only if some row would
// say something else, and iSlot's selected.  It's as high as its rows.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSlotList::Show(Ptr<CSculptInstance> pObject, int32 iSlot)
{
	Ptr<CSculptMaterial>	pMaterial;
	const char*				szMaterial;
	int32					iNumSlots;
	int32					iRowHeight;
	bool					bSame;
	int32					i;

	iNumSlots = pObject.IsNull() ? 1 : pObject->mpObject->NumSlots();
	if (iNumSlots == 1)
	{
		return false;
	}
	mbShowing = true;
	bSame = (mpTree->NumNodes() == iNumSlots);
	for (i = 0; i < iNumSlots; i++)
	{
		pMaterial = pObject->mpObject->GetMaterial(i);
		szMaterial = pMaterial.IsNull() ? "None" : pMaterial->mszName.Text();
		if (i == 0 && !bSame)
		{
			mpTree->RemoveAllNodes();
		}
		if (!bSame)
		{
			mpTree->AddNode(TREE_NO_NODE, pObject->mpObject->mpBase->GetSlotName(i));
			mpTable->SetCellText(i, 1, szMaterial);
		}
		else if (!IsShown(i, pObject->mpObject->mpBase->GetSlotName(i), szMaterial))
		{
			bSame = false;
			i = -1;  //From the first again.
		}
	}
	mpTree->SelectNode(iSlot);
	mbShowing = false;
	iRowHeight = (int32)mpTheme->GetFont()->GetLineHeight() + mpTheme->GetMetric(TM_TreeRowPadding);
	mpTable->SetDesiredSize(-1, iRowHeight * (((iNumSlots < SCULPT_SLOT_LIST_ROWS) ? iNumSlots : SCULPT_SLOT_LIST_ROWS) + 2));  //And the captions'.
	return true;
}


bool CSculptSlotList::IsShown(int32 iRow, const char* szSlot, const char* szMaterial)
{
	return (StringCompare(mpTable->GetCellText(iRow, 0), szSlot) == 0) && (StringCompare(mpTable->GetCellText(iRow, 1), szMaterial) == 0);
}


Ptr<CTreeTable> CSculptSlotList::GetTable(void) const { return mpTable; }
Ptr<CTreeContainer> CSculptSlotList::GetTree(void) const { return mpTree; }


void CSculptSlotList::RowSelected(void)
{
	int32	iNode;

	iNode = mpTree->GetSelectedNode();
	if (!mbShowing && (iNode != TREE_NO_NODE))
	{
		mpcPage->ChooseSlot(iNode);
	}
}
