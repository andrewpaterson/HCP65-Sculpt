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
#ifndef __SCULPT_SCATTER_FORM_H__
#define __SCULPT_SCATTER_FORM_H__
#include "SculptObjectsForm.h"


//The Modify tab's rows for the current object while it's a scatter (CSculptScatterBase): Pick Surface, which says the name of the one it
//has, as Max's pick buttons do, and is down while the next object clicked is to be it (CSculptScatterTool); and what it copies.
class CSculptScatterForm : public CSculptObjectsForm
{
CONSTRUCTABLE(CSculptScatterForm);
DESTRUCTABLE(CSculptScatterForm);
protected:
	Ptr<CButton>			mpPick;

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	bool					Show(Ptr<CSculptInstance> pObject);
	void					SetPicking(bool bPicking);
	Ptr<CButton>			GetPickButton(void) const;

	void					PickClicked(void);
	void					AddClicked(void) override;

protected:
	bool					HasList(CSculptBase* pcBase) override;
	size					NumListed(CSculptBase* pcBase) override;
	Ptr<CSculptInstance>	GetListed(CSculptBase* pcBase, size uiIndex) override;
	void					Remove(size uiIndex) override;
};


#endif // __SCULPT_SCATTER_FORM_H__

