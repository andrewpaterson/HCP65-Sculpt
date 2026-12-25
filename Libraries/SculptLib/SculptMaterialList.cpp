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
#include "SculptPage.h"
#include "SculptStartingMaterials.h"
#include "SculptMaterialList.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CFillContainer::Init(pWindow);
	mpcPage = pcPage;
	mpTheme = psLook->pcTheme;
	mapNewItems.Init();
	mbListChanged = true;
	mbShowing = false;

	mpTable = OTMalloc<CTreeTable>(pWindow, mpTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTable->AddColumn("Material", SCULPT_EXPLORER_WIDTH, true);
	mpTable->GetEditEvent()->Add(this, &CSculptMaterialList::NameTyped);
	mpTree = mpTable->GetTree();
	mpTree->GetSelectionEvent()->Add(this, &CSculptMaterialList::RowSelected);
	AddComponent(mpTable);
	AddInputAction(CIC_Delete, this, &CSculptMaterialList::DeletePressed);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::Class(void)
{
	CFillContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpTheme);
	M_Pointer(mpTable);
	M_Pointer(mpTree);
	M_Embedded(mapNewItems);
	U_Bool(mbListChanged);
	U_Bool(mbShowing);
}


void CSculptMaterialList::Free(void)
{
	size	i;

	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	if (mpTable.IsNotNull())
	{
		mpTable->GetEditEvent()->Remove(this);
	}
	if (mpTree.IsNotNull())
	{
		mpTree->GetSelectionEvent()->Remove(this);
	}
	for (i = 0; i < mapNewItems.NumElements(); i++)
	{
		if (mapNewItems.Get(i).IsNotNull())
		{
			mapNewItems.Get(i)->GetClickEvent()->Remove(this);
		}
	}
	CFillContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The material shown has changed, or with bList the scene's materials or
// their names.  While it isn't shown it only remembers.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::Changed(bool bList)
{
	mbListChanged |= bList;
	if (mpcPage->GetLayout().IsNotNull() && mpcPage->GetLayout()->IsShown(SPN_Materials))
	{
		mpWindow->Post(this, &CSculptMaterialList::Refresh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each of the scene's materials, if they have changed, and the
// one shown selected.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::Refresh(void)
{
	Ptr<CSculptScene>		pScene;
	int32					iNode;
	size					i;

	mbShowing = true;
	pScene = mpcPage->GetScene();
	if (mbListChanged)
	{
		mbListChanged = false;
		mpTable->EndEdit(false);
		mpTree->RemoveAllNodes();
		for (i = 0; i < pScene->NumMaterials(); i++)
		{
			mpTree->AddNode(TREE_NO_NODE, pScene->GetMaterialAt(i)->mszName.Text());
		}
	}

	iNode = TREE_NO_NODE;
	for (i = 0; i < pScene->NumMaterials(); i++)
	{
		if (pScene->GetMaterialAt(i) == mpcPage->GetMaterial())
		{
			iNode = (int32)i;
		}
	}
	mpTree->SelectNode(iNode);
	mpTree->ShowRow(mpTree->GetSelected());
	mbShowing = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The right button's menu, whose row it selects.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::AddMenu(Ptr<CCommandSet> pCommands)
{
	AddItems(mpTree->CreateContextMenu(mpTheme), pCommands);
}


//////////////////////////////////////////////////////////////////////////
//
// What can be done with materials, put in pMenu: New Material's six, by
// each item's own click event, as a sub menu's item click event isn't
// called when it's opened from another menu, and the page's commands.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::AddItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands)
{
	Ptr<CMenuContainer>	pNew;
	Ptr<CMenuItem>		pItem;
	size				i;

	pNew = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	for (i = 0; i < NumStartingMaterials(); i++)
	{
		pItem = pNew->AddItem(GetStartingMaterialName(i));
		pItem->SetTag((int32)i);
		pItem->GetClickEvent()->Add(this, &CSculptMaterialList::NewClicked);
		mapNewItems.Add(pItem);
	}
	pMenu->AddItem("New Material", NULL, pNew);
	pMenu->AddItem(pCommands->Find("Material.Copy"));
	pMenu->AddItem(pCommands->Find("Material.Delete"));
	pMenu->AddSeparator();
	pMenu->AddItem(pCommands->Find("Material.Assign"));
	pMenu->AddItem(pCommands->Find("Material.TakeOff"));
}


Ptr<CTreeTable> CSculptMaterialList::GetTable(void) const { return mpTable; }
Ptr<CTreeContainer> CSculptMaterialList::GetTree(void) const { return mpTree; }
void CSculptMaterialList::NewClicked(CMenuItem* pcItem) { mpcPage->NewMaterial((size)pcItem->GetTag()); }


void CSculptMaterialList::DeletePressed(void)
{
	if (mpcPage->HasMaterial())
	{
		mpcPage->DeleteMaterialCommand();
	}
}


void CSculptMaterialList::RowSelected(void)
{
	int32	iNode;

	if (mbShowing)
	{
		return;
	}
	iNode = mpTree->GetSelectedNode();
	mpcPage->ChooseMaterial((iNode == TREE_NO_NODE) ? Ptr<CSculptMaterial>() : mpcPage->GetScene()->GetMaterialAt(iNode));
}


void CSculptMaterialList::NameTyped(void)
{
	if (mpTable->GetEditedText()[0] != 0)
	{
		mpcPage->RenameMaterial(mpcPage->GetScene()->GetMaterialAt(mpTable->GetEditedNode()), mpTable->GetEditedText());
	}
}

