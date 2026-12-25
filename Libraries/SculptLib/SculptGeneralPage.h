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
#define SCULPT_SETTINGS_EXPLORER	"SceneExplorer"
#define SCULPT_SETTINGS_SPACING		"GridSpacing"
#define SCULPT_SETTINGS_BACKUP		"AutoBackup"
#define SCULPT_SETTINGS_FILES		"AutoBackupFiles"
#define SCULPT_SETTINGS_MINUTES		"AutoBackupMinutes"
#define SCULPT_UNDO_LEVELS_MOST		10000	//The most steps Undo Levels may keep.
#define SCULPT_GRID_SPACING_LEAST	0.001f	//The home grid's, in units.
#define SCULPT_GRID_SPACING_MOST	1000.0f
#define SCULPT_BACKUP_FILES			3		//Max's three files, every five minutes.
#define SCULPT_BACKUP_FILES_MOST	99		//As Max's.
#define SCULPT_BACKUP_MINUTES		5
#define SCULPT_BACKUP_MINUTES_MOST	1440	//A day.


//What the user's settings file (GetSculptSettingsFile) keeps between runs, whatever the scene.  Init is what Sculpt starts with
//when there's no file, or it doesn't say.
struct SSculptSettings
{
	size	uiUndoLevels;  //1 to SCULPT_UNDO_LEVELS_MOST.
	float32	fGridSpacing;  //SCULPT_GRID_SPACING_LEAST to SCULPT_GRID_SPACING_MOST.
	bool	bBackup;  //Unsaved work is backed up (CSculptAutoBackup),
	int32	iBackupFiles;  //in this many files, 1 to SCULPT_BACKUP_FILES_MOST,
	int32	iBackupMinutes;  //this often, 1 to SCULPT_BACKUP_MINUTES_MOST.
	bool	bExplorer;  //The Scene Explorer is shown, for a user with no layout file: read from a file of before there was one, and not written.

	void	Init(void);
	bool	IsSame(SSculptSettings* psOther);
};


//Preferences' General page: Scene Undo's Levels, how many steps of the history are kept (CSculptHistory), the home grid's
//spacing, and Auto Backup's Enable, number of files and interval, as Max's Preferences has them.  OK keeps each number that's one
//its setting can be; for anything else there's what there was.  The program does as they say and writes them to the user's
//settings file (WriteSculptSettings), which it reads at the start (ReadSculptSettings).
//Design page: Docs/sculpt/design.md
class CSculptGeneralPage : public CSettingsPage
{
CONSTRUCTABLE(CSculptGeneralPage);
DESTRUCTABLE(CSculptGeneralPage);
protected:
	Ptr<CTextField>	mpLevels;
	Ptr<CTextField>	mpSpacing;
	Ptr<CCheckBox>	mpBackup;
	Ptr<CTextField>	mpFiles;
	Ptr<CTextField>	mpMinutes;
	Ptr<CForm>		mpBody;
	SSculptSettings	msSettings;

public:
	void			Init(Ptr<CDialog> pDialog, SSculptSettings* psSettings);
	void			Class(void) override;
	void			Free(void) override;

	const char*		GetTitle(void) const override;
	Ptr<CComponent>	GetBody(void) const override;
	Ptr<CComponent>	GetFirstEditor(void) const override;
	void			Keep(void) override;
	void			GetSettings(SSculptSettings* psDest) const;

	Ptr<CTextField>	GetLevelsField(void) const;
	Ptr<CTextField>	GetSpacingField(void) const;
	Ptr<CCheckBox>	GetBackupBox(void) const;
	Ptr<CTextField>	GetFilesField(void) const;
	Ptr<CTextField>	GetMinutesField(void) const;

protected:
	void			AddWhole(Ptr<CTextField>& pField, const char* szLabel, int32 iNumber);
};


void	ReadSculptSettings(const char* szFile, SSculptSettings* psDest);
bool	WriteSculptSettings(const char* szFile, SSculptSettings* psSettings);


#endif // __SCULPT_GENERAL_PAGE_H__

