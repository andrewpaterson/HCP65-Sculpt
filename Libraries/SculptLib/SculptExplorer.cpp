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
#include "SculptExplorer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CFillContainer::Init(pWindow);
	mpcPage = pcPage;
	mpTheme = psLook->pcTheme;
	mapObjects.Init();
	mcNodes.Init();
	mbSceneChanged = true;

	mpTable = OTMalloc<CTreeTable>(pWindow, mpTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTable->AddColumn("Name", SCULPT_EXPLORER_NAME_WIDTH, true);
	mpTable->AddColumn("Hide", SCULPT_EXPLORER_HIDE_WIDTH);
	mpTable->AddColumn("Freeze", SCULPT_EXPLORER_WIDTH - SCULPT_EXPLORER_NAME_WIDTH - SCULPT_EXPLORER_HIDE_WIDTH);
	mpTable->GetEditEvent()->Add(this, &CSculptExplorer::NameTyped);
	mpTree = mpTable->GetTree();
	mpTree->SetMultiSelect(true);
	mpTree->SetRowsDraggable(true);
	mpTree->GetSelectionEvent()->Add(this, &CSculptExplorer::RowsSelected);
	mpTree->GetCellCheckedEvent()->Add(this, &CSculptExplorer::CellTicked);
	mpTree->GetDroppedEvent()->Add(this, &CSculptExplorer::RowsDropped);
	AddComponent(mpTable);
	AddInputAction(CIC_Delete, this, &CSculptExplorer::DeletePressed);
	SetDesiredSize(SCULPT_EXPLORER_WIDTH, -1);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::Class(void)
{
	CFillContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpTheme);
	M_Pointer(mpTable);
	M_Pointer(mpTree);
	M_Embedded(mapObjects);
	U_Unknown(CHashMapSculptNodes, mcNodes);
	U_Bool(mbSceneChanged);
}


void CSculptExplorer::Free(void)
{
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
		mpTree->GetCellCheckedEvent()->Remove(this);
		mpTree->GetDroppedEvent()->Remove(this);
	}
	mcNodes.Kill();
	CFillContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection has changed, or with bScene the scene's objects, their
// names, parents or flags.  While it isn't shown it only remembers.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::Changed(bool bScene)
{
	mbSceneChanged |= bScene;
	if (mpcPage->IsExplorerShown())
	{
		mpWindow->Post(this, &CSculptExplorer::Refresh);
	}
}


void CSculptExplorer::Refresh(void)
{
	if (mbSceneChanged)
	{
		mbSceneChanged = false;
		MakeNodes();
	}
	ShowSelection();
}


//////////////////////////////////////////////////////////////////////////
//
// A node for each of the scene's objects, under its parent's.  Each
// object's children are linked in the scene's order first, as a child may
// come before its parent there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::MakeNodes(void)
{
	Ptr<CSculptScene>		pScene;
	Ptr<CSculptInstance>	pObject;
	CHashMapSculptNodes		cIndices;
	CHashMapSculptNodes		cClosed;
	CArrayInt				aiFirst;  //Each object's first child and last, those of the world after them all,
	CArrayInt				aiLast;
	CArrayInt				aiNext;  //and the next of its parent's children.
	CArrayInt				aiNode;
	int32					iNum;
	int32					iParent;
	int32					iAt;
	int32					iNode;
	int32					i;

	mpTable->EndEdit(false);
	cClosed.Init();
	for (i = 0; i < mpTree->NumNodes(); i++)
	{
		if (mpTree->HasChildren(i) && !mpTree->IsExpanded(i))
		{
			*cClosed.Put(&mapObjects.Get(i)) = i;
		}
	}

	pScene = mpcPage->GetScene();
	iNum = (int32)pScene->NumObjects();
	cIndices.Init();
	aiFirst.Init();
	aiLast.Init();
	aiNext.Init();
	aiNode.Init();
	for (i = 0; i <= iNum; i++)
	{
		aiFirst.Add(-1);
		aiLast.Add(-1);
		aiNext.Add(-1);
		aiNode.Add(TREE_NO_NODE);
		if (i < iNum)
		{
			*cIndices.Put(&pScene->GetObjectAt(i)) = i;
		}
	}
	for (i = 0; i < iNum; i++)
	{
		pObject = pScene->GetObjectAt(i);
		iParent = pObject->mpParent.IsNull() ? iNum : *cIndices.Get(&pObject->mpParent);
		if (aiLast.GetValue(iParent) == -1)
		{
			aiFirst.SetValue(iParent, i);
		}
		else
		{
			aiNext.SetValue(aiLast.GetValue(iParent), i);
		}
		aiLast.SetValue(iParent, i);
	}

	//Down to the first child, else on to the next, of the nearest above that has one.
	mapObjects.RemoveAll();
	mcNodes.ReInit();
	mpTree->RemoveAllNodes();
	iAt = aiFirst.GetValue(iNum);
	while (iAt != -1)
	{
		pObject = pScene->GetObjectAt(iAt);
		iParent = pObject->mpParent.IsNull() ? iNum : *cIndices.Get(&pObject->mpParent);
		iNode = mpTree->AddNode(aiNode.GetValue(iParent), pObject->mszName.Text());
		mpTree->SetCellChecked(iNode, SCULPT_EXPLORER_HIDE_COLUMN, pObject->mbHidden);
		mpTree->SetCellChecked(iNode, SCULPT_EXPLORER_FREEZE_COLUMN, pObject->mbFrozen);
		aiNode.SetValue(iAt, iNode);
		mapObjects.Add(pObject);
		*mcNodes.Put(&pObject) = iNode;
		if (aiFirst.GetValue(iAt) != -1)
		{
			iAt = aiFirst.GetValue(iAt);
			continue;
		}
		while ((iAt != iNum) && (aiNext.GetValue(iAt) == -1))
		{
			pObject = pScene->GetObjectAt(iAt);
			iAt = pObject->mpParent.IsNull() ? iNum : *cIndices.Get(&pObject->mpParent);
		}
		iAt = aiNext.GetValue(iAt);
	}

	mpTree->ExpandAll();
	for (i = 0; i < (int32)cClosed.NumElements(); i++)
	{
		if (mcNodes.HasKey(*cClosed.GetKey(i)))
		{
			mpTree->SetExpanded(*mcNodes.Get(*cClosed.GetKey(i)), false);
		}
	}
	aiNode.Kill();
	aiNext.Kill();
	aiLast.Kill();
	aiFirst.Kill();
	cIndices.Kill();
	cClosed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rows of the page's selection, and the current object's scrolled to.
// Nothing if they are already, as when it was selected here: where a range
// of rows starts is the tree's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::ShowSelection(void)
{
	Ptr<CSculptSelection>	pSelection;
	CArrayInt				aiNodes;
	int32					iNode;
	size					i;

	if (IsSelectionShown())
	{
		return;
	}
	pSelection = mpcPage->GetSelection();
	aiNodes.Init();
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		iNode = FindNode(pSelection->GetObjectAt(i));
		if (iNode != TREE_NO_NODE)
		{
			aiNodes.Add(iNode);
		}
	}
	mpTree->SetSelectedNodes(&aiNodes);
	mpTree->ShowRow(mpTree->GetSelected());
	aiNodes.Kill();
}


bool CSculptExplorer::IsSelectionShown(void)
{
	Ptr<CSculptSelection>	pSelection;
	CArrayInt				aiNodes;
	bool					bShown;
	size					i;

	pSelection = mpcPage->GetSelection();
	aiNodes.Init();
	mpTree->GetSelectedNodes(&aiNodes);
	bShown = aiNodes.NumElements() == pSelection->NumObjects();
	for (i = 0; bShown && (i < aiNodes.NumElements()); i++)
	{
		bShown = pSelection->Has(mapObjects.Get(aiNodes.GetValue(i)));
	}
	aiNodes.Kill();
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// The page's commands for what's hidden and frozen, and Delete, in the
// right button's menu, whose row it selects.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::AddMenu(Ptr<CCommandSet> pCommands)
{
	Ptr<CMenuContainer>	pMenu;

	pMenu = mpTree->CreateContextMenu(mpTheme);
	pMenu->AddItem(pCommands->Find("Edit.Hide"));
	pMenu->AddItem(pCommands->Find("Edit.UnhideAll"));
	pMenu->AddSeparator();
	pMenu->AddItem(pCommands->Find("Edit.Freeze"));
	pMenu->AddItem(pCommands->Find("Edit.UnfreezeAll"));
	pMenu->AddSeparator();
	pMenu->AddItem(pCommands->Find("Edit.Clone"));
	pMenu->AddItem(pCommands->Find("Edit.MakeUnique"));
	pMenu->AddItem(pCommands->Find("Edit.Unlink"));
	pMenu->AddItem(pCommands->Find("Edit.Delete"));
}


Ptr<CTreeTable> CSculptExplorer::GetTable(void) const { return mpTable; }
Ptr<CTreeContainer> CSculptExplorer::GetTree(void) const { return mpTree; }
int32 CSculptExplorer::FindNode(Ptr<CSculptInstance> pObject) { return mcNodes.HasKey(&pObject) ? *mcNodes.Get(&pObject) : TREE_NO_NODE; }
Ptr<CSculptInstance> CSculptExplorer::GetObjectAt(int32 iNode) { return (iNode == TREE_NO_NODE) ? Ptr<CSculptInstance>() : mapObjects.Get(iNode); }
void CSculptExplorer::DeletePressed(void) { mpcPage->DeleteCommand(); }


//////////////////////////////////////////////////////////////////////////
//
// Rows were selected here: the page selects those that can be, the one
// the keys move from being current, and the rows are as it has them after.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::RowsSelected(void)
{
	Ptr<CSculptSelection>	pSelection;
	Ptr<CSculptInstance>	pObject;
	CArrayInt				aiNodes;
	int32					iCurrent;
	size					i;

	iCurrent = mpTree->GetSelectedNode();
	pSelection = OTMalloc<CSculptSelection>();
	aiNodes.Init();
	mpTree->GetSelectedNodes(&aiNodes);
	if (mpTree->IsNodeSelected(iCurrent))
	{
		aiNodes.Add(iCurrent);  //Added again, it's the last.
	}
	for (i = 0; i < aiNodes.NumElements(); i++)
	{
		pObject = mapObjects.Get(aiNodes.GetValue(i));
		if (mpcPage->IsSelectable(pObject))
		{
			pSelection->Add(pObject);
		}
	}
	aiNodes.Kill();
	mpcPage->Select(pSelection);
	Changed(false);
}


void CSculptExplorer::NameTyped(void)
{
	if (mpTable->GetEditedText()[0] != 0)
	{
		mpcPage->Rename(mapObjects.Get(mpTable->GetEditedNode()), mpTable->GetEditedText());
	}
}


void CSculptExplorer::CellTicked(CTreeContainer* pcTree, int32 iNode)
{
	Ptr<CSculptSelection>	pObjects;
	int32					iColumn;

	iColumn = mpTree->GetCheckedColumn();
	pObjects = mpcPage->GetSelection();
	if (!pObjects->Has(mapObjects.Get(iNode)))
	{
		pObjects = OTMalloc<CSculptSelection>();
		pObjects->AddNew(mapObjects.Get(iNode));
	}
	mpcPage->SetObjectsFlag(pObjects, (iColumn == SCULPT_EXPLORER_HIDE_COLUMN) ? SOF_Hidden : SOF_Frozen, mpTree->IsCellChecked(iNode, iColumn));
}


void CSculptExplorer::RowsDropped(CTreeContainer* pcTree, int32 iNode) { mpcPage->Link(mpcPage->GetSelection(), GetObjectAt(iNode)); }

