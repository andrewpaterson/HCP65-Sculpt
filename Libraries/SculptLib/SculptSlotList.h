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
#include "SculptScene.h"
#include "SculptTableList.h"


#define SCULPT_SLOT_LIST_ROWS	6	//The most it shows without scrolling.


//The Modify tab's rows for the current object's material slots, while its base has several (CSculptBase::NumSlots): each slot's name
//and the material it has.  The row selected is the page's slot (CSculptPage::ChooseSlot): the node editor shows its material, and
//Assign Material and Take Material Off are of it.
class CSculptSlotList : public CSculptTableList
{
CONSTRUCTABLE(CSculptSlotList);
DESTRUCTABLE(CSculptSlotList);

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	bool					Show(Ptr<CSculptInstance> pObject, int32 iSlot);  //False, with no rows, for one of one slot, or NULL.

	void					RowSelected(void);

protected:
	const char*				GetMaterialName(CSculptObject* pcObject, int32 iSlot);
	bool					IsShown(int32 iSlot, CSculptObject* pcObject);
};


#endif // __SCULPT_SLOT_LIST_H__

