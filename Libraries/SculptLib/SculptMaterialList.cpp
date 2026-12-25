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
	CSculptPaneList::Init(pWindow, psLook, pcPage, SPN_Materials);
	mapNewItems.Init();
	mpTable->AddColumn("Material", SCULPT_EXPLORER_WIDTH, true);
	mpTree->GetSelectionEvent()->Add(this, &CSculptMaterialList::RowSelected);
	AddInputAction(CIC_Delete, this, &CSculptMaterialList::DeletePressed);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialList::Class(void)
{
	CSculptPaneList::Class();
	M_Embedded(mapNewItems);
}


void CSculptMaterialList::Free(void)
{
	size	i;

	for (i = 0; i < mapNewItems.NumElements(); i++)
	{
		if (mapNewItems.Get(i).IsNotNull())
		{
			mapNewItems.Get(i)->GetClickEvent()->Remove(this);
		}
	}
	CSculptPaneList::Free();
}


void CSculptMaterialList::MakeRows(void)
{
	Ptr<CSculptScene>	pScene;
	size				i;

	pScene = mpcPage->GetScene();
	mpTree->RemoveAllNodes();
	for (i = 0; i < pScene->NumMaterials(); i++)
	{
		mpTree->AddNode(TREE_NO_NODE, pScene->GetMaterialAt(i)->mszName.Text());
	}
}


void CSculptMaterialList::ShowChosen(void)
{
	Ptr<CSculptScene>	pScene;
	int32				iNode;
	size				i;

	pScene = mpcPage->GetScene();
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
}


void CSculptMaterialList::Rename(int32 iNode, const char* szName) { mpcPage->RenameMaterial(mpcPage->GetScene()->GetMaterialAt(iNode), szName); }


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
// What can be done with materials, put in pMenu: New Material's, by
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

