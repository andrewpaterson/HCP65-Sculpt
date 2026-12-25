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
#ifndef __SCULPT_KEYS_H__
#define __SCULPT_KEYS_H__
#include "BaseLib/Chars.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/KeymapPage.h"
#include "WindowLib/MenuContainer.h"


#define SCULPT_KEYMAP_VARIABLE	"HCP65_SCULPT_KEYMAP"	//Names the keymap file in place of the user's, for tests and trying it.
#define SCULPT_USER_DIRECTORY	"HCP65Sculpt"	//The user's settings' folder, in %APPDATA% or ~/.config.
#define SCULPT_KEYMAP_FILE		"Keymap.xml"
#define SCULPT_RECENT_VARIABLE	"HCP65_SCULPT_RECENT"	//Names the recent files' file in place of the user's.
#define SCULPT_RECENT_FILE		"Recent.xml"
#define SCULPT_SETTINGS_VARIABLE	"HCP65_SCULPT_SETTINGS"	//Names the settings' file in place of the user's.
#define SCULPT_SETTINGS_FILE	"Settings.xml"
#define SCULPT_LAYOUT_VARIABLE	"HCP65_SCULPT_LAYOUT"	//Names the layout's file in place of the user's.
#define SCULPT_LAYOUT_FILE		"Layout.xml"
#define SCULPT_BACKUP_VARIABLE	"HCP65_SCULPT_BACKUP"	//Names the backups' folder in place of the user's.
#define SCULPT_BACKUP_FOLDER	"AutoBackup"


//Sculpt's keymap: the groups its Preferences' Keymap page shows the commands in (File, Edit, the view's View and Walk,
//the page's Shape), and the file the keys the user changed are kept in, Sculpt's own, not the HCP65 IDE's.  Beside it
//are the file of File's Open Recent (CSculptFiles), the settings' (CSculptGeneralPage) and the panels' layout (CSculptLayout).
SKeymapGroup*	GetSculptKeymapGroups(size* puiNumGroups);
void			GetSculptKeymapFile(CChars* pszDest);
void			GetSculptRecentFile(CChars* pszDest);
void			GetSculptSettingsFile(CChars* pszDest);
void			GetSculptLayoutFile(CChars* pszDest);
void			GetSculptBackupFolder(CChars* pszDest);
void			GetSculptUserFile(const char* szVariable, const char* szFile, CChars* pszDest);

//Adds the items of the commands named, in their order, to pMenu: a NULL name adds a separator.
void			AddSculptMenuItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands, const char* const* aszNames, size uiNumNames);


#endif // __SCULPT_KEYS_H__

