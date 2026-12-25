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


struct SSculptUserFile
{
	const char*	szVariable;
	const char*	szFile;
};


static const SSculptUserFile	gasSculptUserFiles[SUF_NumFiles] =
{
	{ "HCP65_SCULPT_KEYMAP", "Keymap.xml" },
	{ "HCP65_SCULPT_RECENT", "Recent.xml" },
	{ "HCP65_SCULPT_SETTINGS", "Settings.xml" },
	{ "HCP65_SCULPT_LAYOUT", "Layout.xml" },
	{ "HCP65_SCULPT_BACKUP", "AutoBackup" },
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
// As its variable says if it is set, else in %APPDATA%\HCP65Sculpt, or
// ~/.config/HCP65Sculpt on Linux, as the HCP65 IDE's user files are.
// Empty if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
void GetSculptUserFile(ESculptUserFile eFile, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	const char*	szBase;

	szBase = getenv(gasSculptUserFiles[eFile].szVariable);
	if (szBase != NULL)
	{
		pszDest->Init(szBase);
		return;
	}
	pszDest->Init();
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
	cFileUtil.AppendToPath(pszDest, gasSculptUserFiles[eFile].szFile);
}


const char* GetSculptUserFileVariable(ESculptUserFile eFile) { return gasSculptUserFiles[eFile].szVariable; }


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

