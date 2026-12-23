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
#ifndef __SCULPT_MATERIAL_LIST_H__
#define __SCULPT_MATERIAL_LIST_H__
#include "StandardLib/Array.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/Form.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/TreeTable.h"
#include "SculptScene.h"


class CSculptPage;


//The scene's materials, in the order they were made, under the Scene Explorer.  What it does it asks its page to:
//
//- The row selected is the material the node editor shows, either changing the other.
//- Enter or a double click types a name in place.
//- The right button's menu, and the menu bar's Materials, make a new one of the six Sculpt has, copy the one shown, delete it,
//  give it to the selected objects and take theirs off them.  Delete deletes it too.
//
//The page says when the materials or the one shown have changed (Changed), and the rows are made again once, before the next
//frame.
class CSculptMaterialList : public CFillContainer
{
CONSTRUCTABLE(CSculptMaterialList);
DESTRUCTABLE(CSculptMaterialList);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CTreeTable>			mpTable;
	Ptr<CTreeContainer>		mpTree;  //mpTable's.
	CArray<CMenuItem>		mapNewItems;  //New Material's, of each menu: each's tag is its starting material.
	bool					mbListChanged;  //Since the rows were made.
	bool					mbShowing;  //The row selected is being made the material shown's, not chosen.

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	void					Changed(bool bList);
	void					Refresh(void);
	void					AddMenu(Ptr<CCommandSet> pCommands);
	void					AddItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands);

	Ptr<CTreeTable>			GetTable(void) const;
	Ptr<CTreeContainer>		GetTree(void) const;

	void					RowSelected(void);
	void					NameTyped(void);
	void					NewClicked(CMenuItem* pcItem);
	void					DeletePressed(void);
};


#endif // __SCULPT_MATERIAL_LIST_H__

