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
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "SceneViewLib/SceneGuides.h"
#include "SculptHistory.h"
#include "SculptGeneralPage.h"


//The number typed in pcField, if it's from 1 to iMost; else *piNumber stays.
static void KeepWhole(CTextField* pcField, int32 iMost, int32* piNumber)
{
	int32	iTyped;

	iTyped = atoi(pcField->GetText());
	if ((iTyped >= 1) && (iTyped <= iMost))
	{
		*piNumber = iTyped;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The page shows psSettings, those there are now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneralPage::Init(Ptr<CDialog> pDialog, SSculptSettings* psSettings)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	char			szSpacing[32];

	PreInit();
	CSettingsPage::Init();
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();
	msSettings = *psSettings;

	CreateForm(mpBody, pWindow, psLook);
	mpBody->AddDivider("Scene Undo");
	AddWhole(mpLevels, "Levels:", (int32)msSettings.uiUndoLevels);
	mpBody->AddDivider("Home Grid");
	snprintf(szSpacing, sizeof(szSpacing), "%g", msSettings.fGridSpacing);
	mpSpacing = mpBody->AddTextField("Grid spacing:", szSpacing);
	mpBody->AddDivider("Auto Backup");
	mpBackup = mpBody->AddCheckBox("Enable", msSettings.bBackup);
	AddWhole(mpFiles, "Number of files:", msSettings.iBackupFiles);
	AddWhole(mpMinutes, "Interval (minutes):", msSettings.iBackupMinutes);
	PostInit();
}


void CSculptGeneralPage::Class(void)
{
	CSettingsPage::Class();
	M_Pointer(mpLevels);
	M_Pointer(mpSpacing);
	M_Pointer(mpBackup);
	M_Pointer(mpFiles);
	M_Pointer(mpMinutes);
	M_Pointer(mpBody);
	U_Data(SSculptSettings, msSettings);
}


void CSculptGeneralPage::Free(void)
{
	CSettingsPage::Free();
}


void CSculptGeneralPage::AddWhole(Ptr<CTextField>& pField, const char* szLabel, int32 iNumber)
{
	char	szNumber[32];

	snprintf(szNumber, sizeof(szNumber), "%d", iNumber);
	pField = mpBody->AddTextField(szLabel, szNumber);
}


//////////////////////////////////////////////////////////////////////////
//
// OK: each as it's typed, if it's one the setting can be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneralPage::Keep(void)
{
	float32	fSpacing;
	int32	iLevels;

	iLevels = (int32)msSettings.uiUndoLevels;
	KeepWhole(&mpLevels, SCULPT_UNDO_LEVELS_MOST, &iLevels);
	msSettings.uiUndoLevels = (size)iLevels;
	fSpacing = (float32)atof(mpSpacing->GetText());
	if ((fSpacing >= SCULPT_GRID_SPACING_LEAST) && (fSpacing <= SCULPT_GRID_SPACING_MOST))
	{
		msSettings.fGridSpacing = fSpacing;
	}
	msSettings.bBackup = mpBackup->IsTicked();
	KeepWhole(&mpFiles, SCULPT_BACKUP_FILES_MOST, &msSettings.iBackupFiles);
	KeepWhole(&mpMinutes, SCULPT_BACKUP_MINUTES_MOST, &msSettings.iBackupMinutes);
}


const char* CSculptGeneralPage::GetTitle(void) const { return "General"; }
Ptr<CComponent> CSculptGeneralPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CSculptGeneralPage::GetFirstEditor(void) const { return mpLevels; }
void CSculptGeneralPage::GetSettings(SSculptSettings* psDest) const { *psDest = msSettings; }
Ptr<CTextField> CSculptGeneralPage::GetLevelsField(void) const { return mpLevels; }
Ptr<CTextField> CSculptGeneralPage::GetSpacingField(void) const { return mpSpacing; }
Ptr<CCheckBox> CSculptGeneralPage::GetBackupBox(void) const { return mpBackup; }
Ptr<CTextField> CSculptGeneralPage::GetFilesField(void) const { return mpFiles; }
Ptr<CTextField> CSculptGeneralPage::GetMinutesField(void) const { return mpMinutes; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSculptSettings::Init(void)
{
	uiUndoLevels = SCULPT_UNDO_LEVELS;
	fGridSpacing = HOME_GRID_SPACING;
	bBackup = true;
	iBackupFiles = SCULPT_BACKUP_FILES;
	iBackupMinutes = SCULPT_BACKUP_MINUTES;
	bExplorer = true;
}


bool SSculptSettings::IsSame(SSculptSettings* psOther)
{
	return (uiUndoLevels == psOther->uiUndoLevels) && (fGridSpacing == psOther->fGridSpacing) && (bBackup == psOther->bBackup) &&
		   (iBackupFiles == psOther->iBackupFiles) && (iBackupMinutes == psOther->iBackupMinutes) && (bExplorer == psOther->bExplorer);
}


//pcRoot's szName, if it has one from 1 to iMost; else *piDest stays.
static void ReadWhole(CMarkupTag* pcRoot, const char* szName, int32 iMost, int32* piDest)
{
	int32	iNumber;

	if (pcRoot->GetInt32Attribute(szName, &iNumber) && (iNumber >= 1) && (iNumber <= iMost))
	{
		*piDest = iNumber;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What szFile keeps (<SculptSettings UndoLevels="100" GridSpacing="1"
// AutoBackup="true" AutoBackupFiles="3" AutoBackupMinutes="5"/>),
// SceneExplorer="false" being in one of before the panels had a layout file.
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
	float32			fSpacing;
	bool			bIs;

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
			iLevels = (int32)psDest->uiUndoLevels;
			ReadWhole(pcRoot, SCULPT_SETTINGS_UNDO_LEVELS, SCULPT_UNDO_LEVELS_MOST, &iLevels);
			psDest->uiUndoLevels = (size)iLevels;
			if (pcRoot->GetFloat32Attribute(SCULPT_SETTINGS_SPACING, &fSpacing) && (fSpacing >= SCULPT_GRID_SPACING_LEAST) && (fSpacing <= SCULPT_GRID_SPACING_MOST))
			{
				psDest->fGridSpacing = fSpacing;
			}
			if (pcRoot->GetBoolAttribute(SCULPT_SETTINGS_BACKUP, &bIs))
			{
				psDest->bBackup = bIs;
			}
			ReadWhole(pcRoot, SCULPT_SETTINGS_FILES, SCULPT_BACKUP_FILES_MOST, &psDest->iBackupFiles);
			ReadWhole(pcRoot, SCULPT_SETTINGS_MINUTES, SCULPT_BACKUP_MINUTES_MOST, &psDest->iBackupMinutes);
			if (pcRoot->GetBoolAttribute(SCULPT_SETTINGS_EXPLORER, &bIs))
			{
				psDest->bExplorer = bIs;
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
	cWriter.Attribute(SCULPT_SETTINGS_SPACING, psSettings->fGridSpacing);
	cWriter.Attribute(SCULPT_SETTINGS_BACKUP, psSettings->bBackup);
	cWriter.Attribute(SCULPT_SETTINGS_FILES, psSettings->iBackupFiles);
	cWriter.Attribute(SCULPT_SETTINGS_MINUTES, psSettings->iBackupMinutes);
	cWriter.End();
	bResult = cWriter.Write(szFile);
	cWriter.Kill();
	return bResult;
}

