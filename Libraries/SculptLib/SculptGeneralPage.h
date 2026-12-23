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
#ifndef __SCULPT_GENERAL_PAGE_H__
#define __SCULPT_GENERAL_PAGE_H__
#include "WindowLib/Dialog.h"
#include "WindowLib/SettingsDialog.h"
#include "WindowLib/TextField.h"


#define SCULPT_SETTINGS_TAG			"SculptSettings"
#define SCULPT_SETTINGS_UNDO_LEVELS	"UndoLevels"
#define SCULPT_SETTINGS_HOME_GRID	"HomeGrid"
#define SCULPT_SETTINGS_EXPLORER	"SceneExplorer"
#define SCULPT_UNDO_LEVELS_MOST		10000	//The most steps Undo Levels may keep.


//What the user's settings file (GetSculptSettingsFile) keeps between runs, whatever the scene.  Init is what Sculpt starts with
//when there's no file, or it doesn't say.
struct SSculptSettings
{
	size	uiUndoLevels;  //1 to SCULPT_UNDO_LEVELS_MOST.
	bool	bHomeGrid;  //The view shows the home grid.
	bool	bExplorer;  //The Scene Explorer is shown.

	void	Init(void);
};


//Preferences' General page, as Max's: Scene Undo's Levels, how many steps of the history are kept (CSculptHistory,
//EditorPlan.txt F5).  OK keeps a number from 1 to SCULPT_UNDO_LEVELS_MOST; anything else keeps what there was.  The
//program sets the history's limit from it and writes it to the user's settings file (WriteSculptSettings), which it
//reads at the start (ReadSculptSettings).
class CSculptGeneralPage : public CSettingsPage
{
CONSTRUCTABLE(CSculptGeneralPage);
DESTRUCTABLE(CSculptGeneralPage);
protected:
	Ptr<CTextField>	mpLevels;
	Ptr<CForm>		mpBody;
	size			muiLevels;

public:
	void			Init(Ptr<CDialog> pDialog, size uiLevels);
	void			Class(void) override;
	void			Free(void) override;

	const char*		GetTitle(void) const override;
	Ptr<CComponent>	GetBody(void) const override;
	Ptr<CComponent>	GetFirstEditor(void) const override;
	void			Keep(void) override;
	size			GetUndoLevels(void) const;
	Ptr<CTextField>	GetLevelsField(void) const;
};


void	ReadSculptSettings(const char* szFile, SSculptSettings* psDest);
bool	WriteSculptSettings(const char* szFile, SSculptSettings* psSettings);


#endif // __SCULPT_GENERAL_PAGE_H__

