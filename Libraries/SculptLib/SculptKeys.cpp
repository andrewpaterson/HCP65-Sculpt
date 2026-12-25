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
#include "BaseLib/FileUtil.h"
#include "SculptKeys.h"


static SKeymapGroup	gasSculptKeymapGroups[] =
{
	{ "File", "File" },
	{ "Edit", "Edit" },
	{ "View", "3D View" },
	{ "Show", "Shown of the Materials" },
	{ "Walk", "Walking" },
	{ "Material", "Materials" },
};


//////////////////////////////////////////////////////////////////////////
//
// The Keymap page's groups, in the order it shows them.
//
//////////////////////////////////////////////////////////////////////////
SKeymapGroup* GetSculptKeymapGroups(size* puiNumGroups)
{
	*puiNumGroups = sizeof(gasSculptKeymapGroups) / sizeof(gasSculptKeymapGroups[0]);
	return gasSculptKeymapGroups;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's keymap file, the recent files', the settings' and the
// panels' layout's, and the backups' folder (GetSculptUserFile).
//
//////////////////////////////////////////////////////////////////////////
void GetSculptKeymapFile(CChars* pszDest) { GetSculptUserFile(SCULPT_KEYMAP_VARIABLE, SCULPT_KEYMAP_FILE, pszDest); }
void GetSculptRecentFile(CChars* pszDest) { GetSculptUserFile(SCULPT_RECENT_VARIABLE, SCULPT_RECENT_FILE, pszDest); }
void GetSculptSettingsFile(CChars* pszDest) { GetSculptUserFile(SCULPT_SETTINGS_VARIABLE, SCULPT_SETTINGS_FILE, pszDest); }
void GetSculptLayoutFile(CChars* pszDest) { GetSculptUserFile(SCULPT_LAYOUT_VARIABLE, SCULPT_LAYOUT_FILE, pszDest); }
void GetSculptBackupFolder(CChars* pszDest) { GetSculptUserFile(SCULPT_BACKUP_VARIABLE, SCULPT_BACKUP_FOLDER, pszDest); }


//////////////////////////////////////////////////////////////////////////
//
// A file of the user's: szVariable's value if it is set, else szFile in
// %APPDATA%\HCP65Sculpt, or ~/.config/HCP65Sculpt on Linux, as the HCP65
// IDE's user files are.  Empty if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
void GetSculptUserFile(const char* szVariable, const char* szFile, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	const char*	szBase;

	pszDest->Init();
	if (getenv(szVariable) != NULL)
	{
		pszDest->Set(getenv(szVariable));
		return;
	}
#ifdef _WIN32
	szBase = getenv("APPDATA");
	if (szBase != NULL)
	{
		pszDest->Set(szBase);
	}
#else
	szBase = getenv("HOME");
	if (szBase != NULL)
	{
		pszDest->Set(szBase);
		cFileUtil.AppendToPath(pszDest, ".config");
	}
#endif
	if (pszDest->Empty())
	{
		return;
	}
	cFileUtil.AppendToPath(pszDest, SCULPT_USER_DIRECTORY);
	cFileUtil.AppendToPath(pszDest, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSculptMenuItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands, const char* const* aszNames, size uiNumNames)
{
	size	i;

	for (i = 0; i < uiNumNames; i++)
	{
		if (aszNames[i] == NULL)
		{
			pMenu->AddSeparator();
		}
		else
		{
			pMenu->AddItem(pCommands->Find(aszNames[i]));
		}
	}
}

