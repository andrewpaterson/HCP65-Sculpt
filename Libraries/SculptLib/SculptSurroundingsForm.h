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
#include "SculptObjectsForm.h"


//The Modify tab's rows for the current object while it's one that grows by what's about it (CMeshGenerator::UsesSurroundings): its
//surroundings, added to by clicking them (CSculptSurroundingTool).
class CSculptSurroundingsForm : public CSculptObjectsForm
{
CONSTRUCTABLE(CSculptSurroundingsForm);
DESTRUCTABLE(CSculptSurroundingsForm);
public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	void					AddClicked(void) override;

protected:
	bool					HasList(CSculptBase* pcBase) override;
	size					NumListed(CSculptBase* pcBase) override;
	Ptr<CSculptInstance>	GetListed(CSculptBase* pcBase, size uiIndex) override;
	void					Remove(size uiIndex) override;
};


#endif // __SCULPT_SURROUNDINGS_FORM_H__

