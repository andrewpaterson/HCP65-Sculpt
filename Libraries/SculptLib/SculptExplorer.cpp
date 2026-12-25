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
#include "SculptKeys.h"
#include "SculptExplorer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CSculptPaneList::Init(pWindow, psLook, pcPage, SPN_Explorer);
	mapObjects.Init();
	mcNodes.Init();
	mpTable->AddColumn("Name", SCULPT_EXPLORER_NAME_WIDTH, true);
	mpTable->AddColumn("Hide", SCULPT_EXPLORER_HIDE_WIDTH);
	mpTable->AddColumn("Freeze", SCULPT_EXPLORER_FREEZE_WIDTH);
	mpTable->AddColumn("Operation", SCULPT_EXPLORER_WIDTH - SCULPT_EXPLORER_NAME_WIDTH - SCULPT_EXPLORER_HIDE_WIDTH - SCULPT_EXPLORER_FREEZE_WIDTH);
	mpTree->SetMultiSelect(true);
	mpTree->SetRowsDraggable(true);
	mpTree->GetSelectionEvent()->Add(this, &CSculptExplorer::RowsSelected);
	mpTree->GetCellCheckedEvent()->Add(this, &CSculptExplorer::CellTicked);
	mpTree->GetDroppedEvent()->Add(this, &CSculptExplorer::RowsDropped);
	AddInputAction(CIC_Delete, this, &CSculptExplorer::DeletePressed);
	SetDesiredSize(SCULPT_EXPLORER_WIDTH, -1);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::Class(void)
{
	CSculptPaneList::Class();
	M_Embedded(mapObjects);
	U_Unknown(CHashMapSculptNodes, mcNodes);
}


void CSculptExplorer::Free(void)
{
	if (mpTree.IsNotNull())
	{
		mpTree->GetCellCheckedEvent()->Remove(this);
		mpTree->GetDroppedEvent()->Remove(this);
	}
	mcNodes.Kill();
	CSculptPaneList::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The scene's objects and their operands: the operands first, so that each
// compound's are before its children, each lot in its own order.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::GetOrdered(CArray<CSculptInstance>* papAll)
{
	CArray<CSculptInstance>	apScene;
	size					i;
	int32					iOperands;

	apScene.Init();
	mpcPage->GetScene()->GetAll(&apScene);
	for (iOperands = 1; iOperands >= 0; iOperands--)
	{
		for (i = 0; i < apScene.NumElements(); i++)
		{
			if (CSculptCompoundBase::IsOperand(&apScene.Get(i)) == (iOperands == 1))
			{
				papAll->Add(apScene.Get(i));
			}
		}
	}
	apScene.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What an operand does; the first is what the rest are done to.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::ShowOperation(int32 iNode, Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptCompoundBase>	pCompound;
	size						uiIndex;

	pCompound = CSculptCompoundBase::Of(&pObject);
	if (pCompound.IsNull())
	{
		return;
	}
	uiIndex = pCompound->FindOperand(&pObject);
	mpTree->SetCellText(iNode, SCULPT_EXPLORER_OPERATION_COLUMN, (uiIndex == 0) ? "First" : gaszSculptOperations[pCompound->GetOperand(uiIndex)->GetOperation()]);
}


void SSculptExplorerLink::Init(void)
{
	iParent = -1;
	iFirst = -1;
	iLast = -1;
	iNext = -1;
	iNode = TREE_NO_NODE;
}


//////////////////////////////////////////////////////////////////////////
//
// A node for each of the scene's objects and operands, under its
// parent's.  Each object's children are linked in order first, as a child
// may come before its parent there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::MakeRows(void)
{
	CArray<CSculptInstance>		apAll;
	CArray<CSculptInstance>		apClosed;
	CArraySculptExplorerLink	asLinks;
	SSculptExplorerLink*		psLink;
	int32						iWorld;
	int32						iAt;
	int32						iNode;
	size						i;

	apClosed.Init();
	GetClosed(&apClosed);
	apAll.Init();
	GetOrdered(&apAll);
	asLinks.Init();
	LinkChildren(&apAll, &asLinks);

	//Down to the first child, else on to the next, of the nearest above that has one.
	mapObjects.RemoveAll();
	mcNodes.ReInit();
	mpTree->RemoveAllNodes();
	iWorld = (int32)apAll.NumElements();
	iAt = asLinks.Get(iWorld)->iFirst;
	while (iAt != -1)
	{
		psLink = asLinks.Get(iAt);
		psLink->iNode = AddRow(apAll.Get(iAt), asLinks.Get(psLink->iParent)->iNode);
		if (psLink->iFirst != -1)
		{
			iAt = psLink->iFirst;
			continue;
		}
		while ((iAt != iWorld) && (asLinks.Get(iAt)->iNext == -1))
		{
			iAt = asLinks.Get(iAt)->iParent;
		}
		iAt = asLinks.Get(iAt)->iNext;
	}

	mpTree->ExpandAll();
	for (i = 0; i < apClosed.NumElements(); i++)
	{
		iNode = FindNode(apClosed.Get(i));
		if (iNode != TREE_NO_NODE)
		{
			mpTree->SetExpanded(iNode, false);
		}
	}
	asLinks.Kill();
	apAll.Kill();
	apClosed.Kill();
}


//The objects whose nodes the user has closed.
void CSculptExplorer::GetClosed(CArray<CSculptInstance>* papClosed)
{
	int32	i;

	for (i = 0; i < mpTree->NumNodes(); i++)
	{
		if (mpTree->HasChildren(i) && !mpTree->IsExpanded(i))
		{
			papClosed->Add(mapObjects.Get(i));
		}
	}
}


void CSculptExplorer::LinkChildren(CArray<CSculptInstance>* papAll, CArraySculptExplorerLink* pasLinks)
{
	CHashMapSculptNodes		cIndices;
	Ptr<CSculptInstance>	pObject;
	SSculptExplorerLink*	psParent;
	int32					iWorld;
	int32					i;

	iWorld = (int32)papAll->NumElements();
	cIndices.Init();
	for (i = 0; i < iWorld; i++)
	{
		pasLinks->Add()->Init();
		*cIndices.Put(&papAll->Get(i)) = i;
	}
	pasLinks->Add()->Init();
	for (i = 0; i < iWorld; i++)
	{
		pObject = papAll->Get(i);
		pasLinks->Get(i)->iParent = pObject->mpParent.IsNull() ? iWorld : *cIndices.Get(&pObject->mpParent);
		psParent = pasLinks->Get(pasLinks->Get(i)->iParent);
		if (psParent->iLast == -1)
		{
			psParent->iFirst = i;
		}
		else
		{
			pasLinks->Get(psParent->iLast)->iNext = i;
		}
		psParent->iLast = i;
	}
	cIndices.Kill();
}


int32 CSculptExplorer::AddRow(Ptr<CSculptInstance> pObject, int32 iParentNode)
{
	int32	iNode;

	iNode = mpTree->AddNode(iParentNode, pObject->mszName.Text());
	mpTree->SetCellChecked(iNode, SCULPT_EXPLORER_HIDE_COLUMN, pObject->mbHidden);
	mpTree->SetCellChecked(iNode, SCULPT_EXPLORER_FREEZE_COLUMN, pObject->mbFrozen);
	ShowOperation(iNode, pObject);
	mapObjects.Add(pObject);
	*mcNodes.Put(&pObject) = iNode;
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows of the page's selection, and the current object's scrolled to.
// Nothing if they are already, as when it was selected here: where a range
// of rows starts is the tree's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::ShowChosen(void)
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
	static const char* const	aszItems[] =
	{
		"Edit.Hide", "Edit.UnhideAll", NULL,
		"Edit.Freeze", "Edit.UnfreezeAll", NULL,
		"Edit.Clone", "Edit.MakeUnique", "Edit.Unlink", "Edit.MakeCompound", "Edit.ExtractOperand", "Edit.Delete", NULL,
		"Edit.ObjectProperties",
	};

	AddSculptMenuItems(mpTree->CreateContextMenu(mpTheme), pCommands, aszItems, sizeof(aszItems) / sizeof(const char*));
}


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


void CSculptExplorer::Rename(int32 iNode, const char* szName) { mpcPage->Rename(mapObjects.Get(iNode), szName); }


void CSculptExplorer::CellTicked(CTreeContainer* pcTree, int32 iNode)
{
	Ptr<CSculptSelection>	pObjects;
	int32					iColumn;

	iColumn = mpTree->GetCheckedColumn();
	pObjects = mpcPage->GetSelection();
	if (!pObjects->Has(mapObjects.Get(iNode)))
	{
		pObjects = OTMalloc<CSculptSelection>(mapObjects.Get(iNode));
	}
	mpcPage->SetObjectsFlag(pObjects, (iColumn == SCULPT_EXPLORER_HIDE_COLUMN) ? SOF_Hidden : SOF_Frozen, mpTree->IsCellChecked(iNode, iColumn));
}


//////////////////////////////////////////////////////////////////////////
//
// The rows selected were dropped on iNode's, TREE_NO_NODE for under them
// all.  Link leaves operands as they are, and nothing can hang from one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExplorer::RowsDropped(CTreeContainer* pcTree, int32 iNode)
{
	Ptr<CSculptInstance>		pOnto;
	Ptr<CSculptInstance>		pDragged;
	Ptr<CSculptCompoundBase>	pCompound;

	pOnto = GetObjectAt(iNode);
	pDragged = mpcPage->GetCurrent();
	if (pOnto.IsNotNull() && pDragged.IsNotNull())
	{
		pCompound = CSculptCompoundBase::Of(&pOnto);
		if (pCompound.IsNotNull() && (pCompound->FindOperand(&pDragged) != ARRAY_ELEMENT_NOT_FOUND))
		{
			mpcPage->MoveOperand(pDragged, pCompound->FindOperand(&pOnto));
			return;
		}
	}
	mpcPage->Link(mpcPage->GetSelection(), pOnto);
}

