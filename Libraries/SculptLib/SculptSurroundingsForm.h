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
#ifndef __SCULPT_SURROUNDINGS_FORM_H__
#define __SCULPT_SURROUNDINGS_FORM_H__
#include "WindowLib/Button.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/TreeTable.h"
#include "WindowLib/WindowTheme.h"
#include "SculptScene.h"


class CSculptPage;


//The Modify tab's rows for the current object while it's one that grows by what's about it (CMeshGenerator::UsesSurroundings): the names of
//its surroundings, Add Object, which is down while the next object clicked is to be one (CSculptSurroundingTool), and Remove, of
//the row selected.  What they do they ask their page to, which makes a step of it.
class CSculptSurroundingsForm : public CGridContainer
{
CONSTRUCTABLE(CSculptSurroundingsForm);
DESTRUCTABLE(CSculptSurroundingsForm);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CSculptInstance>	mpShown;
	Ptr<CTreeTable>			mpTable;
	Ptr<CTreeContainer>		mpTree;  //mpTable's.
	Ptr<CButton>			mpAdd;
	Ptr<CButton>			mpRemove;

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	bool					Show(Ptr<CSculptInstance> pObject);  //False, with no rows, for one that doesn't, or NULL.
	void					SetAdding(bool bAdding);

	Ptr<CTreeTable>			GetTable(void) const;
	Ptr<CTreeContainer>		GetTree(void) const;
	Ptr<CButton>			GetAddButton(void) const;
	Ptr<CButton>			GetRemoveButton(void) const;

	void					AddClicked(void);
	void					RemoveClicked(void);
};


#endif // __SCULPT_SURROUNDINGS_FORM_H__

