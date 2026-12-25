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
#ifndef __SCULPT_TOOLBAR_H__
#define __SCULPT_TOOLBAR_H__
#include "WindowLib/ComboBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Toolbar.h"


class CSculptPage;


//Under the menus, as 3ds Max's main toolbar: Undo and Redo; Select Object, Move, Rotate and Scale, the tool in hand's shown on; and the
//lists of the axes the tools and the status bar's numbers are of, and of what's turned and scaled about.
//
//The buttons are of the page's commands (CSculptPage::AddCommands), which have to have been added.  ShowState has everything on it be as
//the page is, which whoever has it calls as the window ticks.
//Design page: Docs/sculpt/design.md
class CSculptToolbar : public CToolbar
{
CONSTRUCTABLE(CSculptToolbar);
DESTRUCTABLE(CSculptToolbar);
protected:
	CSculptPage*	mpcPage;  //Which outlives it.
	Ptr<CComboBox>	mpAxes;  //ESculptAxes' order.
	Ptr<CComboBox>	mpCentre;  //ESculptCentre's.

public:
	void			Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CCommandSet> pCommands, CSculptPage* pcPage);
	void			Class(void) override;
	void			Free(void) override;

	void			ShowState(void);
	Ptr<CComboBox>	GetAxes(void) const;
	Ptr<CComboBox>	GetCentre(void) const;

	void			AxesChosen(void);
	void			CentreChosen(void);

protected:
	Ptr<CComboBox>	AddList(SDialogLook* psLook, const char* szFirst, const char* szSecond, const char* szToolTip);
};


#endif // __SCULPT_TOOLBAR_H__

