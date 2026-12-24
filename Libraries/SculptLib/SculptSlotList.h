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
#ifndef __SCULPT_SLOT_LIST_H__
#define __SCULPT_SLOT_LIST_H__
#include "WindowLib/FillContainer.h"
#include "WindowLib/Form.h"
#include "WindowLib/TreeTable.h"
#include "SculptScene.h"


#define SCULPT_SLOT_LIST_ROWS	6	//The most it shows without scrolling.


class CSculptPage;


//The Modify tab's rows for the current object's material slots, while its base has several (CSculptBase::NumSlots): each slot's name
//and the material it has.  The row selected is the page's slot (CSculptPage::ChooseSlot): the node editor shows its material, and
//Assign Material and Take Material Off are of it.
class CSculptSlotList : public CFillContainer
{
CONSTRUCTABLE(CSculptSlotList);
DESTRUCTABLE(CSculptSlotList);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CTreeTable>			mpTable;
	Ptr<CTreeContainer>		mpTree;  //mpTable's.
	bool					mbShowing;  //The rows are being made, or the page's slot selected, which isn't the user's choice.

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	bool					Show(Ptr<CSculptInstance> pObject, int32 iSlot);  //False, with no rows, for one of one slot, or NULL.

	Ptr<CTreeTable>			GetTable(void) const;
	Ptr<CTreeContainer>		GetTree(void) const;

	void					RowSelected(void);

protected:
	bool					IsShown(int32 iRow, const char* szSlot, const char* szMaterial);
};


#endif // __SCULPT_SLOT_LIST_H__

