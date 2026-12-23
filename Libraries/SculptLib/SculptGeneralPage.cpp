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
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "SculptHistory.h"
#include "SculptGeneralPage.h"


//////////////////////////////////////////////////////////////////////////
//
// The page shows uiLevels, the history's limit now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneralPage::Init(Ptr<CDialog> pDialog, size uiLevels)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	CChars			szNumber;

	PreInit();
	CSettingsPage::Init();
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();
	muiLevels = uiLevels;

	szNumber.Init();
	szNumber.Append((uint32)uiLevels);
	OTMallocHeld<CTextField>(mpLevels, pWindow, psLook->pcTheme, szNumber.Text());
	mpLevels->SetAlignment(CSH_Stretch, CSV_Center);
	szNumber.Kill();

	CreateForm(mpBody, pWindow, psLook);
	mpBody->AddRow(NULL, mpBody->CreateLabel("Scene Undo:", false));
	mpBody->AddRow("Levels:", mpLevels);
	PostInit();
}


void CSculptGeneralPage::Class(void)
{
	CSettingsPage::Class();
	M_Pointer(mpLevels);
	M_Pointer(mpBody);
	U_Size(muiLevels);
}


void CSculptGeneralPage::Free(void)
{
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// OK: the number typed, if it's from 1 to SCULPT_UNDO_LEVELS_MOST.
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneralPage::Keep(void)
{
	int		iLevels;

	iLevels = atoi(mpLevels->GetText());
	if ((iLevels >= 1) && (iLevels <= SCULPT_UNDO_LEVELS_MOST))
	{
		muiLevels = (size)iLevels;
	}
}


const char* CSculptGeneralPage::GetTitle(void) const { return "General"; }
Ptr<CComponent> CSculptGeneralPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CSculptGeneralPage::GetFirstEditor(void) const { return mpLevels; }
size CSculptGeneralPage::GetUndoLevels(void) const { return muiLevels; }
Ptr<CTextField> CSculptGeneralPage::GetLevelsField(void) const { return mpLevels; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSculptSettings::Init(void)
{
	uiUndoLevels = SCULPT_UNDO_LEVELS;
	bHomeGrid = true;
	bExplorer = true;
}


//////////////////////////////////////////////////////////////////////////
//
// What szFile keeps (<SculptSettings UndoLevels="100" HomeGrid="true" SceneExplorer="true"/>).
// Each is what Sculpt starts with if the file isn't there, can't be read,
// or doesn't keep a value the setting can have.
//
//////////////////////////////////////////////////////////////////////////
void ReadSculptSettings(const char* szFile, SSculptSettings* psDest)
{
	CXMLFile		cFile;
	CFileUtil		cFileUtil;
	CChars			szName;
	CChars			szDirectory;
	CMarkupTag*		pcRoot;
	int32			iLevels;
	bool			bShown;

	psDest->Init();
	if ((szFile == NULL) || (szFile[0] == '\0') || !cFileUtil.Exists(szFile))
	{
		return;
	}
	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szFile, &szName, &szDirectory);
	if (szDirectory.Empty())
	{
		szDirectory.Set(".");
	}
	cFile.Init();
	if (cFile.Read(szName.Text(), szDirectory.Text()) && cFile.mcMarkup.mpcDoc)
	{
		pcRoot = cFile.mcMarkup.mpcDoc->GetRootTag();
		if (pcRoot && (StringCompare(pcRoot->GetName(), SCULPT_SETTINGS_TAG) == 0))
		{
			if (pcRoot->GetInt32Attribute(SCULPT_SETTINGS_UNDO_LEVELS, &iLevels) && (iLevels >= 1) && (iLevels <= SCULPT_UNDO_LEVELS_MOST))
			{
				psDest->uiUndoLevels = (size)iLevels;
			}
			if (pcRoot->GetBoolAttribute(SCULPT_SETTINGS_HOME_GRID, &bShown))
			{
				psDest->bHomeGrid = bShown;
			}
			if (pcRoot->GetBoolAttribute(SCULPT_SETTINGS_EXPLORER, &bShown))
			{
				psDest->bExplorer = bShown;
			}
		}
	}
	cFile.Kill();
	szDirectory.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The settings written to szFile, its folder made if need be.  False if
// it couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool WriteSculptSettings(const char* szFile, SSculptSettings* psSettings)
{
	CXMLWriter	cWriter;
	CFileUtil	cFileUtil;
	bool		bResult;

	cFileUtil.TouchDir(szFile, true);
	cWriter.Init();
	cWriter.Begin(SCULPT_SETTINGS_TAG);
	cWriter.Attribute(SCULPT_SETTINGS_UNDO_LEVELS, (int32)psSettings->uiUndoLevels);
	cWriter.Attribute(SCULPT_SETTINGS_HOME_GRID, psSettings->bHomeGrid);
	cWriter.Attribute(SCULPT_SETTINGS_EXPLORER, psSettings->bExplorer);
	cWriter.End();
	bResult = cWriter.Write(szFile);
	cWriter.Kill();
	return bResult;
}

