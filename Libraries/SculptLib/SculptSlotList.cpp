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


#define SCULPT_SLOT_LIST_ROWS	6	//The most it shows without scrolling.
#define SCULPT_SLOT_LIST_NAME_WIDTH	90	//The slots' column.  The materials' takes the rest.
#define SCULPT_SLOT_LIST_NAME		0	//Of the table's columns.
#define SCULPT_SLOT_LIST_MATERIAL	1


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotList::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CSculptTableList::Init(pWindow, psLook, pcPage);
	mpTable->AddColumn("Slot", SCULPT_SLOT_LIST_NAME_WIDTH);
	mpTable->AddColumn("Material", SCULPT_SLOT_LIST_NAME_WIDTH);
	mpTree->GetSelectionEvent()->Add(this, &CSculptSlotList::RowSelected);
	PostInit();
}


void CSculptSlotList::Class(void) { CSculptTableList::Class(); }
void CSculptSlotList::Free(void) { CSculptTableList::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// A row for each of pObject's slots, made again only if some row would
// say something else, and iSlot's selected.  It's as high as its rows.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSlotList::Show(Ptr<CSculptInstance> pObject, int32 iSlot)
{
	int32	iNumSlots;
	bool	bSame;
	int32	i;

	iNumSlots = pObject.IsNull() ? 1 : pObject->mpObject->NumSlots();
	if (iNumSlots == 1)
	{
		return false;
	}
	mbShowing = true;
	bSame = (mpTree->NumNodes() == iNumSlots);
	for (i = 0; bSame && (i < iNumSlots); i++)
	{
		bSame = IsShown(i, &pObject->mpObject);
	}
	if (!bSame)
	{
		mpTree->RemoveAllNodes();
		for (i = 0; i < iNumSlots; i++)
		{
			mpTree->AddNode(TREE_NO_NODE, pObject->mpObject->mpBase->GetSlotName(i));
			mpTable->SetCellText(i, SCULPT_SLOT_LIST_MATERIAL, GetMaterialName(&pObject->mpObject, i));
		}
	}
	mpTree->SelectNode(iSlot);
	mbShowing = false;
	SetSculptRowsHigh(mpTable, mpTheme, iNumSlots, SCULPT_SLOT_LIST_ROWS);
	return true;
}


const char* CSculptSlotList::GetMaterialName(CSculptObject* pcObject, int32 iSlot)
{
	Ptr<CSculptMaterial>	pMaterial;

	pMaterial = pcObject->GetMaterial(iSlot);
	return pMaterial.IsNull() ? "None" : pMaterial->mszName.Text();
}


bool CSculptSlotList::IsShown(int32 iSlot, CSculptObject* pcObject)
{
	return (StringCompare(mpTable->GetCellText(iSlot, SCULPT_SLOT_LIST_NAME), pcObject->mpBase->GetSlotName(iSlot)) == 0) &&
			(StringCompare(mpTable->GetCellText(iSlot, SCULPT_SLOT_LIST_MATERIAL), GetMaterialName(pcObject, iSlot)) == 0);
}


void CSculptSlotList::RowSelected(void)
{
	int32	iNode;

	iNode = mpTree->GetSelectedNode();
	if (!mbShowing && (iNode != TREE_NO_NODE))
	{
		mpcPage->ChooseSlot(iNode);
	}
}
