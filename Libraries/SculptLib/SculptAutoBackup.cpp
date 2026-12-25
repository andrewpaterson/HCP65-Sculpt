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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/NamedObjectFile.h"
#include "SculptAutoBackup.h"


//////////////////////////////////////////////////////////////////////////
//
// On, as Sculpt starts, until SetSettings.
//
//////////////////////////////////////////////////////////////////////////
void CSculptAutoBackup::Init(Ptr<CSculptPage> pPage, const char* szFolder)
{
	SSculptSettings	sSettings;

	PreInit();
	mpPage = pPage;
	mszFolder.Init(szFolder);
	miSince = -1;
	mbWritten = false;
	miChanges = 0;
	memset(&msShown, 0, sizeof(msShown));
	sSettings.Init();
	SetSettings(&sSettings);
	PostInit();
}


void CSculptAutoBackup::Class(void)
{
	Transient();  //The program's: never saved.
	M_Pointer(mpPage);
	U_String(mszFolder);
	U_Bool(mbOn);
	U_Int32(miFiles);
	U_Int32(miMinutes);
	U_Int64(miSince);
	U_Bool(mbWritten);
	U_Int64(miChanges);
	U_Data(SSculptShown, msShown);
}


void CSculptAutoBackup::Free(void)
{
	mszFolder.Kill();
}


void CSculptAutoBackup::SetSettings(SSculptSettings* psSettings)
{
	mbOn = psSettings->bBackup;
	miFiles = psSettings->iBackupFiles;
	miMinutes = psSettings->iBackupMinutes;
}


//////////////////////////////////////////////////////////////////////////
//
// One is written if it's time to.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptAutoBackup::Tick(int64 iNow)
{
	int64	iDue;

	if (!IsWanted())
	{
		miSince = -1;
		mpPage->ShowNotice("");
		return -1;
	}
	if (miSince == -1)
	{
		miSince = iNow;
	}
	iDue = miSince + GetInterval();
	if (iNow < iDue)
	{
		return (int32)(iDue - iNow);
	}
	if (mpPage->IsToolPartWay())
	{
		return SCULPT_BACKUP_BUSY;
	}

	if (!Write())
	{
		gcLogger.Warning2(__METHOD__, " Couldn't write a backup in [", mszFolder.Text(), "].", NULL);
		mpPage->ShowNotice("Auto Backup couldn't write its file.");
		miSince = iNow;
		return GetInterval();
	}
	mpPage->ShowNotice("");
	miSince = -1;
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// There's unsaved work, and it isn't what was last backed up.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptAutoBackup::IsWanted(void)
{
	SSculptShown	sShown;

	if (!mbOn || mszFolder.Empty() || !mpPage->IsChanged())
	{
		return false;
	}
	mpPage->GetShown(&sShown);
	return !mbWritten || (mpPage->GetHistory()->GetChanges() != miChanges) || !sShown.IsSame(&msShown);
}


int32 CSculptAutoBackup::GetInterval(void) const { return miMinutes * 60 * 1000; }


//////////////////////////////////////////////////////////////////////////
//
// The scene is written, and then it's the newest, the others moving along.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptAutoBackup::Write(void)
{
	CFileUtil	cFileUtil;
	CChars		szNew;
	CChars		szFrom;
	CChars		szTo;
	bool		bDone;
	int32		i;

	GetFile(0, &szNew);
	cFileUtil.TouchDir(mszFolder.Text());  //False if it's there already: writing says whether it could be made.
	bDone = mpPage->WriteCopy(szNew.Text());
	for (i = miFiles - 1; bDone && (i >= 1); i--)
	{
		GetFile(i, &szFrom);
		GetFile(i + 1, &szTo);
		if (cFileUtil.Exists(szFrom.Text()))
		{
			bDone = cFileUtil.Rename(szFrom.Text(), szTo.Text());
		}
		szTo.Kill();
		szFrom.Kill();
	}
	if (bDone)
	{
		GetFile(1, &szTo);
		bDone = cFileUtil.Rename(szNew.Text(), szTo.Text());
		szTo.Kill();
	}
	if (!bDone && cFileUtil.Exists(szNew.Text()))
	{
		cFileUtil.Delete(szNew.Text());
	}
	szNew.Kill();
	if (bDone)
	{
		mbWritten = true;
		miChanges = mpPage->GetHistory()->GetChanges();
		mpPage->GetShown(&msShown);
	}
	return bDone;
}


//The name of the iFile'th newest, and with 0 of the one being written.
void CSculptAutoBackup::GetFile(int32 iFile, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	char		szName[64];

	snprintf(szName, sizeof(szName), "%s%02d.%s", SCULPT_BACKUP_NAME, iFile, OBJECT_FILE_EXTENSION);
	pszDest->Init(mszFolder);
	cFileUtil.AppendToPath(pszDest, szName);
}

