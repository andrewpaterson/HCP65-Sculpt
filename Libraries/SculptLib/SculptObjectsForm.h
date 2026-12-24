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
#ifndef __SCULPT_OBJECTS_FORM_H__
#define __SCULPT_OBJECTS_FORM_H__
#include "WindowLib/Button.h"
#include "WindowLib/Form.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/TreeTable.h"
#include "WindowLib/WindowTheme.h"
#include "SculptScene.h"


class CSculptPage;


//The Modify tab's rows for the objects the current object's base has a list of: their names, Add Object, which is down while the next
//object clicked is to be one, and Remove, of the row selected.  What the list is, and what's done, are for the class it's a base of:
//that asks its page, which makes a step of it.  Rows 0 and 1 are left for that class's own.
class CSculptObjectsForm : public CGridContainer
{
CONSTRUCTABLE(CSculptObjectsForm);
DESTRUCTABLE(CSculptObjectsForm);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CSculptInstance>	mpShown;
	Ptr<CTreeTable>			mpTable;
	Ptr<CTreeContainer>		mpTree;  //mpTable's.
	Ptr<CButton>			mpAdd;
	Ptr<CButton>			mpRemove;

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage, const char* szCaption);
	void					Class(void) override;
	void					Free(void) override;

	bool					Show(Ptr<CSculptInstance> pObject);  //False, with no rows, for one with no such list, or NULL.
	void					SetAdding(bool bAdding);

	Ptr<CTreeTable>			GetTable(void) const;
	Ptr<CTreeContainer>		GetTree(void) const;
	Ptr<CButton>			GetAddButton(void) const;
	Ptr<CButton>			GetRemoveButton(void) const;

	virtual void			AddClicked(void);
	void					RemoveClicked(void);

protected:
	virtual bool					HasList(CSculptBase* pcBase);
	virtual size					NumListed(CSculptBase* pcBase);
	virtual Ptr<CSculptInstance>	GetListed(CSculptBase* pcBase, size uiIndex);
	virtual void					Remove(size uiIndex);
};


#endif // __SCULPT_OBJECTS_FORM_H__

