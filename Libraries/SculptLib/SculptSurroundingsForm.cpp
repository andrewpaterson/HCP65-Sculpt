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
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "SculptPage.h"
#include "SculptSurrounded.h"
#include "SculptSurroundingsForm.h"


#define SCULPT_SURROUNDINGS_WIDTH	200
#define SCULPT_SURROUNDINGS_ROWS	5		//The most it's high enough for; the rest are scrolled to.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSurroundingsForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	int32	iGap;

	PreInit();
	CGridContainer::Init(pWindow);
	mpcPage = pcPage;
	mpTheme = psLook->pcTheme;
	mpShown = NULL;
	iGap = mpTheme->GetMetric(TM_DialogRowGap);
	mpTable = OTMalloc<CTreeTable>(pWindow, mpTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTable->AddColumn("Surroundings", SCULPT_SURROUNDINGS_WIDTH);
	mpTree = mpTable->GetTree();
	mpAdd = OTMalloc<CButton>(pWindow, mpTheme, "Add Object");
	mpAdd->SetDesiredSize(0, -1);  //So they're as wide as each other.
	mpAdd->SetAlignment(CSH_Stretch, CSV_Center);
	mpAdd->GetClickEvent()->Add(this, &CSculptSurroundingsForm::AddClicked);
	mpRemove = OTMalloc<CButton>(pWindow, mpTheme, "Remove");
	mpRemove->SetDesiredSize(0, -1);
	mpRemove->SetAlignment(CSH_Stretch, CSV_Center);
	mpRemove->GetClickEvent()->Add(this, &CSculptSurroundingsForm::RemoveClicked);
	AddComponent(mpTable, 0, 0, 3, 1, 1, 0);
	AddGap(0, 1, 1, iGap);
	AddComponent(mpAdd, 0, 2, 1, 1, 1, 0);
	AddGap(1, 2, iGap, 1);
	AddComponent(mpRemove, 2, 2, 1, 1, 1, 0);
	SetInsets(4, 0, 4, iGap);
	SetAlignment(CSH_Stretch, CSV_Center);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSurroundingsForm::Class(void)
{
	CGridContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpTheme);
	M_Pointer(mpShown);
	M_Pointer(mpTable);
	M_Pointer(mpTree);
	M_Pointer(mpAdd);
	M_Pointer(mpRemove);
}


void CSculptSurroundingsForm::Free(void) { CGridContainer::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// A row for each of pObject's surroundings, made again only if one would
// say something else, so the row selected stays so.  It's as high as its
// rows, one at least.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSurroundingsForm::Show(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptBase>	pBase;
	int32				iNum;
	int32				iRowHeight;
	int32				i;
	bool				bSame;

	mpShown = NULL;
	if (pObject.IsNull() || !pObject->mpObject->mpBase->UsesSurroundings())
	{
		mpTree->RemoveAllNodes();
		return false;
	}
	mpShown = pObject;
	pBase = pObject->mpObject->mpBase;
	iNum = (int32)pBase->NumReads();
	bSame = (mpTree->NumNodes() == iNum);
	for (i = 0; bSame && (i < iNum); i++)
	{
		bSame = (StringCompare(mpTable->GetCellText(i, 0), pBase->GetReadInstance(i)->mszName.Text()) == 0);
	}
	if (!bSame)
	{
		mpTree->RemoveAllNodes();
		for (i = 0; i < iNum; i++)
		{
			mpTree->AddNode(TREE_NO_NODE, pBase->GetReadInstance(i)->mszName.Text());
		}
	}
	iNum = (iNum < 1) ? 1 : (iNum > SCULPT_SURROUNDINGS_ROWS) ? SCULPT_SURROUNDINGS_ROWS : iNum;
	iRowHeight = (int32)mpTheme->GetFont()->GetLineHeight() + mpTheme->GetMetric(TM_TreeRowPadding);
	mpTable->SetDesiredSize(-1, iRowHeight * (iNum + 2));  //And the caption's.
	return true;
}


void CSculptSurroundingsForm::SetAdding(bool bAdding) { mpAdd->SetHighlighted(bAdding); }
Ptr<CTreeTable> CSculptSurroundingsForm::GetTable(void) const { return mpTable; }
Ptr<CTreeContainer> CSculptSurroundingsForm::GetTree(void) const { return mpTree; }
Ptr<CButton> CSculptSurroundingsForm::GetAddButton(void) const { return mpAdd; }
Ptr<CButton> CSculptSurroundingsForm::GetRemoveButton(void) const { return mpRemove; }
void CSculptSurroundingsForm::AddClicked(void) { mpcPage->AddSurroundingClicked(); }


void CSculptSurroundingsForm::RemoveClicked(void)
{
	int32	iNode;

	iNode = mpTree->GetSelectedNode();
	if (mpShown.IsNotNull() && (iNode != TREE_NO_NODE))
	{
		mpcPage->RemoveSurrounding(mpShown, iNode);
	}
}
