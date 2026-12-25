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


#define SCULPT_USER_DIRECTORY	"HCP65Sculpt"	//The user's settings' folder, in %APPDATA% or ~/.config.


//A file, or a folder, of the user's own, not the HCP65 IDE's.  Each has an environment variable that names another in its place, for tests and
//trying it.
enum ESculptUserFile
{
	SUF_Keymap,		//The keys the user changed,
	SUF_Recent,		//File's Open Recent (CSculptFiles),
	SUF_Settings,	//the settings (CSculptGeneralPage),
	SUF_Layout,		//the panels' layout (CSculptLayout),
	SUF_Backups,	//and Auto Backup's folder (CSculptAutoBackup).

	SUF_NumFiles,
};


void			GetSculptUserFile(ESculptUserFile eFile, CChars* pszDest);
const char*		GetSculptUserFileVariable(ESculptUserFile eFile);


SKeymapGroup*	GetSculptKeymapGroups(size* puiNumGroups);  //What the Preferences' Keymap page shows the commands in.

//Adds the items of the commands named, in their order, to pMenu: a NULL name adds a separator.
void			AddSculptMenuItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands, const char* const* aszNames, size uiNumNames);


#endif // __SCULPT_KEYS_H__

