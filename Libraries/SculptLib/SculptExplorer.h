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
#ifndef __SCULPT_EXPLORER_H__
#define __SCULPT_EXPLORER_H__
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "SculptScene.h"
#include "SculptSelection.h"
#include "SculptTableList.h"


#define SCULPT_EXPLORER_WIDTH			320
#define SCULPT_EXPLORER_NAME_WIDTH		132
#define SCULPT_EXPLORER_HIDE_WIDTH		48
#define SCULPT_EXPLORER_FREEZE_WIDTH	56

#define SCULPT_EXPLORER_HIDE_COLUMN		0	//Of the tree's columns, after the name.
#define SCULPT_EXPLORER_FREEZE_COLUMN	1
#define SCULPT_EXPLORER_OPERATION_COLUMN	2


typedef CHashMapPrimitiveTemplate<CSculptInstance*, int32>	CHashMapSculptNodes;


//How the objects are linked while the tree is made, each by its index.  The world is one more, after them all.  -1 is none.
struct SSculptExplorerLink
{
	int32	iParent;
	int32	iFirst;  //Its first child and its last,
	int32	iLast;
	int32	iNext;  //and the next of its parent's children.
	int32	iNode;  //Its node of the tree, once it has one.

	void Init(void);
};


typedef CArrayTemplate<SSculptExplorerLink>	CArraySculptExplorerLink;


//3ds Max's Scene Explorer: a tree of the scene's objects by their parents, in the order they were made, with ticks for the hidden and
//the frozen.  What it does it asks its page to, which makes a step of it:
//
//- The rows selected are the page's selection, either changing the other.  An object that can't be selected isn't.
//- Enter or a double click types a name in place.
//- A tick hides or freezes the object, or all those selected if it's one of them.
//- Rows dragged onto another are linked to it, and under the last to the world (CSculptPage::Link).
//- A compound's operands (CSculptCompoundBase) come under it before its children, in their order, each saying what it does.  One dragged
//  onto another of the same compound's takes its place in the order (CSculptPage::MoveOperand); no drag makes or ends an operand.
//- Delete deletes what's selected, and the right button's menu has Hide, Freeze and the like.
//
//A node closed stays closed when the tree is made again.
class CSculptExplorer : public CSculptPaneList
{
CONSTRUCTABLE(CSculptExplorer);
DESTRUCTABLE(CSculptExplorer);
protected:
	CArray<CSculptInstance>		mapObjects;  //Each node's object.
	CHashMapSculptNodes			mcNodes;  //Each object's node.

public:
	void						Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void						Class(void) override;
	void						Free(void) override;

	void						AddMenu(Ptr<CCommandSet> pCommands);

	int32						FindNode(Ptr<CSculptInstance> pObject);
	Ptr<CSculptInstance>		GetObjectAt(int32 iNode);

	void						RowsSelected(void);
	void						CellTicked(CTreeContainer* pcTree, int32 iNode);
	void						RowsDropped(CTreeContainer* pcTree, int32 iNode);
	void						DeletePressed(void);

protected:
	void						MakeRows(void) override;
	void						ShowChosen(void) override;
	void						Rename(int32 iNode, const char* szName) override;
	void						GetOrdered(CArray<CSculptInstance>* papAll);
	void						GetClosed(CArray<CSculptInstance>* papClosed);
	void						LinkChildren(CArray<CSculptInstance>* papAll, CArraySculptExplorerLink* pasLinks);
	int32						AddRow(Ptr<CSculptInstance> pObject, int32 iParentNode);
	void						ShowOperation(int32 iNode, Ptr<CSculptInstance> pObject);
	bool						IsSelectionShown(void);
};


#endif // __SCULPT_EXPLORER_H__

