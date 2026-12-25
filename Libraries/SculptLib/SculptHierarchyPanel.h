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
#ifndef __SCULPT_HIERARCHY_PANEL_H__
#define __SCULPT_HIERARCHY_PANEL_H__
#include "WindowLib/Button.h"
#include "WindowLib/Form.h"
#include "WindowLib/GridContainer.h"


//The command panel's Hierarchy tab, as 3ds Max's: Affect Pivot Only, which is down while the transform tools move the pivots, Reset
//Pivot and Reset XForm.  Its page listens to their clicks.
//Design page: Docs/sculpt/design.md
class CSculptHierarchyPanel : public CGridContainer
{
CONSTRUCTABLE(CSculptHierarchyPanel);
DESTRUCTABLE(CSculptHierarchyPanel);
protected:
	Ptr<CButton>	mpPivotOnly;
	Ptr<CButton>	mpResetPivot;
	Ptr<CButton>	mpResetXForm;

public:
	void			Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void			Class(void) override;
	void			Free(void) override;

	Ptr<CButton>	GetPivotOnlyButton(void) const;
	Ptr<CButton>	GetResetPivotButton(void) const;
	Ptr<CButton>	GetResetXFormButton(void) const;
};


#endif // __SCULPT_HIERARCHY_PANEL_H__

