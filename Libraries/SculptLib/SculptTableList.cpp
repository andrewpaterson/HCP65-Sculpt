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
#include "SculptTableList.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTableList::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CFillContainer::Init(pWindow);
	mpcPage = pcPage;
	mpTheme = psLook->pcTheme;
	mbShowing = false;
	mpTable = OTMalloc<CTreeTable>(pWindow, mpTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTree = mpTable->GetTree();
	AddComponent(mpTable);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


void CSculptTableList::Class(void)
{
	CFillContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpTheme);
	M_Pointer(mpTable);
	M_Pointer(mpTree);
	U_Bool(mbShowing);
}


void CSculptTableList::Free(void)
{
	if (mpTree.IsNotNull())
	{
		mpTree->GetSelectionEvent()->Remove(this);
	}
	CFillContainer::Free();
}


Ptr<CTreeTable> CSculptTableList::GetTable(void) const { return mpTable; }
Ptr<CTreeContainer> CSculptTableList::GetTree(void) const { return mpTree; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPaneList::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage, ESculptPane ePane)
{
	PreInit();
	CSculptTableList::Init(pWindow, psLook, pcPage);
	mePane = ePane;
	mbListChanged = true;
	mpTable->GetEditEvent()->Add(this, &CSculptPaneList::NameTyped);
	PostInit();
}


void CSculptPaneList::Class(void)
{
	CSculptTableList::Class();
	U_Enum(mePane);
	U_Bool(mbListChanged);
}


void CSculptPaneList::Free(void)
{
	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	if (mpTable.IsNotNull())
	{
		mpTable->GetEditEvent()->Remove(this);
	}
	CSculptTableList::Free();
}


//While it isn't shown it only remembers.
void CSculptPaneList::Changed(bool bList)
{
	mbListChanged |= bList;
	if (mpcPage->GetLayout().IsNotNull() && mpcPage->GetLayout()->IsShown(mePane))
	{
		mpWindow->Post(this, &CSculptPaneList::Refresh);
	}
}


void CSculptPaneList::Refresh(void)
{
	mbShowing = true;
	if (mbListChanged)
	{
		mbListChanged = false;
		mpTable->EndEdit(false);
		MakeRows();
	}
	ShowChosen();
	mbShowing = false;
}


//A name with nothing typed leaves the one there was.
void CSculptPaneList::NameTyped(void)
{
	if (mpTable->GetEditedText()[0] != '\0')
	{
		Rename(mpTable->GetEditedNode(), mpTable->GetEditedText());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pTable is as high as iRows rows, or the iMost it shows without scrolling,
// and its captions.
//
//////////////////////////////////////////////////////////////////////////
void SetSculptRowsHigh(Ptr<CTreeTable> pTable, Ptr<CWindowTheme> pTheme, int32 iRows, int32 iMost)
{
	int32	iRowHeight;

	iRowHeight = (int32)pTheme->GetFont()->GetLineHeight() + pTheme->GetMetric(TM_TreeRowPadding);
	pTable->SetDesiredSize(-1, iRowHeight * (((iRows < iMost) ? iRows : iMost) + 2));
}

