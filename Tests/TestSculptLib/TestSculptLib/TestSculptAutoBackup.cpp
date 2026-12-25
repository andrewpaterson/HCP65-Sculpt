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
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SculptLib/SculptAutoBackup.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_BACKUP_FOLDER	"Output" _FS_ "TestSculptAutoBackup"
#define TEST_SCULPT_BACKUP_WAIT		(SCULPT_BACKUP_MINUTES * 60 * 1000)


//////////////////////////////////////////////////////////////////////////
//
// The folder has uiFiles backups and nothing else, and the iFile'th newest
// is of a scene of uiObjects, 0 for none looked at.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptAutoBackupHas(STestSculptStack* ps, size uiFiles, int32 iFile, size uiObjects)
{
	CFileUtil				cFileUtil;
	CArrayChars				aszFiles;
	CChars					szFile;
	Ptr<CSculptScene>		pWas;

	aszFiles.Init();
	cFileUtil.FindAllFiles(TEST_SCULPT_BACKUP_FOLDER, &aszFiles);
	AssertSize(uiFiles, aszFiles.NumElements());
	aszFiles.Kill();
	if (uiObjects == 0)
	{
		return;
	}
	szFile.Init(TEST_SCULPT_BACKUP_FOLDER _FS_ "AutoBackup0");
	szFile.Append(iFile);
	szFile.Append(".DRG");
	AssertTrue(ps->pPage->Open(szFile.Text()));
	AssertSize(uiObjects, ps->pPage->GetScene()->NumObjects());
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Three in turn: one an interval after the first change, none with nothing
// changed since, and past three the oldest goes.  The scene stays unsaved.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptAutoBackupTurn(void)
{
	STestSculptStack		s;
	Ptr<CSculptAutoBackup>	pBackup;
	SSculptShown			sShown;
	CFileUtil				cFileUtil;
	int64					iNow;
	size					i;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_BACKUP_FOLDER));
	ObjectsInit();
	s.Init();
	s.pPage->GetHistory()->Saved();
	pBackup = OTMalloc<CSculptAutoBackup>(Ptr<CSculptPage>(s.pPage), TEST_SCULPT_BACKUP_FOLDER);
	iNow = 1000;
	AssertInt(-1, pBackup->Tick(iNow));
	iNow += 2 * TEST_SCULPT_BACKUP_WAIT;
	AssertInt(-1, pBackup->Tick(iNow));
	AssertFalse(cFileUtil.Exists(TEST_SCULPT_BACKUP_FOLDER));

	for (i = 1; i <= 4; i++)
	{
		s.Add(SP_Box, Ptr<CSculptMaterial>());
		AssertInt(TEST_SCULPT_BACKUP_WAIT, pBackup->Tick(iNow));
		AssertInt(1, pBackup->Tick(iNow + TEST_SCULPT_BACKUP_WAIT - 1));
		TestSculptAutoBackupHas(&s, i - 1, 0, 0);
		iNow += TEST_SCULPT_BACKUP_WAIT;
		AssertInt(-1, pBackup->Tick(iNow));
		TestSculptAutoBackupHas(&s, (i < 3) ? i : 3, 0, 0);
		AssertTrue(s.pPage->IsChanged());
		iNow += 2 * TEST_SCULPT_BACKUP_WAIT;
		AssertInt(-1, pBackup->Tick(iNow));  //Nothing since.
	}

	//Selecting is no change; undoing is, and so is what's shown.
	s.pPage->SelectNone();
	AssertInt(-1, pBackup->Tick(iNow));
	s.pPage->SetShow(SSH_Normals);
	AssertInt(TEST_SCULPT_BACKUP_WAIT, pBackup->Tick(iNow));
	s.pPage->SetShow(SSH_Baked);
	AssertInt(-1, pBackup->Tick(iNow));
	AssertTrue(s.pPage->Undo());
	AssertInt(TEST_SCULPT_BACKUP_WAIT, pBackup->Tick(iNow));

	//A copy is as Save would write it, and the scene's own settings are as they were.
	s.pPage->SetShow(SSH_Normals);
	iNow += TEST_SCULPT_BACKUP_WAIT;
	AssertInt(-1, pBackup->Tick(iNow));
	s.pPage->GetScene()->GetShown(&sShown);
	AssertInt(SSH_Baked, sShown.iShow);

	//Newest first: the undone scene of three, then those of four and three.
	TestSculptAutoBackupHas(&s, 3, 2, 4);
	TestSculptAutoBackupHas(&s, 3, 3, 3);
	TestSculptAutoBackupHas(&s, 3, 1, 3);
	AssertInt(SSH_Normals, s.pPage->GetShow());

	pBackup = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_BACKUP_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
// The settings' number of files and interval, none when it's off or there's
// nowhere, and none while a tool's part way through something.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptAutoBackupSettings(void)
{
	STestSculptStack		s;
	Ptr<CSculptAutoBackup>	pBackup;
	Ptr<CSculptAutoBackup>	pNowhere;
	SSculptSettings			sSettings;
	SComponentInputEvent	sEvent;
	CFileUtil				cFileUtil;
	int32					i;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_BACKUP_FOLDER));
	ObjectsInit();
	s.Init();
	pBackup = OTMalloc<CSculptAutoBackup>(Ptr<CSculptPage>(s.pPage), TEST_SCULPT_BACKUP_FOLDER);
	pNowhere = OTMalloc<CSculptAutoBackup>(Ptr<CSculptPage>(s.pPage), "");
	sSettings.Init();
	sSettings.bBackup = false;
	pBackup->SetSettings(&sSettings);
	s.Add(SP_Box, Ptr<CSculptMaterial>());
	AssertInt(-1, pBackup->Tick(0));
	AssertInt(-1, pNowhere->Tick(0));

	sSettings.bBackup = true;
	sSettings.iBackupFiles = 1;
	sSettings.iBackupMinutes = 1;
	pBackup->SetSettings(&sSettings);
	for (i = 0; i < 2; i++)
	{
		s.Add(SP_Box, Ptr<CSculptMaterial>());
		AssertInt(60000, pBackup->Tick(i * 60000));
		AssertInt(-1, pBackup->Tick((i + 1) * 60000));
		TestSculptAutoBackupHas(&s, 1, 0, 0);
	}

	//A rectangle being dragged.
	s.Add(SP_Box, Ptr<CSculptMaterial>());
	s.pPage->SetTool(NULL);
	AssertInt(60000, pBackup->Tick(120000));
	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = 2;
	sEvent.y = 2;
	s.pPage->GetView()->PressAction(&sEvent);
	sEvent.x = 40;
	sEvent.y = 40;
	s.pPage->GetView()->MovementAction(&sEvent);
	AssertTrue(s.pPage->IsToolPartWay());
	AssertInt(SCULPT_BACKUP_BUSY, pBackup->Tick(180000));
	s.pPage->GetView()->ReleaseAction(&sEvent);
	AssertFalse(s.pPage->IsToolPartWay());
	AssertInt(-1, pBackup->Tick(180001));
	TestSculptAutoBackupHas(&s, 1, 1, 4);

	pNowhere = NULL;
	pBackup = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_BACKUP_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
// One that can't be written, a file being where its folder would: the line
// of help says so until one is, at the next interval.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptAutoBackupFails(void)
{
	STestSculptStack		s;
	Ptr<CSculptAutoBackup>	pBackup;
	CFileUtil				cFileUtil;
	CChars					szHelp;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_BACKUP_FOLDER));
	cFileUtil.TouchDir("Output");
	AssertTrue(cFileUtil.WritePrivate(TEST_SCULPT_BACKUP_FOLDER, "A file", 6));
	ObjectsInit();
	s.Init();
	pBackup = OTMalloc<CSculptAutoBackup>(Ptr<CSculptPage>(s.pPage), TEST_SCULPT_BACKUP_FOLDER);
	s.Add(SP_Box, Ptr<CSculptMaterial>());
	AssertInt(TEST_SCULPT_BACKUP_WAIT, pBackup->Tick(0));
	AssertInt(TEST_SCULPT_BACKUP_WAIT, pBackup->Tick(TEST_SCULPT_BACKUP_WAIT));
	szHelp.Fake(s.pPage->GetHelp());
	AssertTrue(szHelp.StartsWith("Auto Backup couldn't write its file.  "));
	AssertTrue(s.pPage->IsChanged());

	AssertTrue(cFileUtil.Delete(TEST_SCULPT_BACKUP_FOLDER));
	AssertInt(1, pBackup->Tick(2 * TEST_SCULPT_BACKUP_WAIT - 1));
	AssertInt(-1, pBackup->Tick(2 * TEST_SCULPT_BACKUP_WAIT));
	szHelp.Fake(s.pPage->GetHelp());
	AssertFalse(szHelp.Contains("Auto Backup"));
	TestSculptAutoBackupHas(&s, 1, 1, 1);

	pBackup = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_BACKUP_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
// The home grid's spacing is every view's.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptAutoBackupGrid(void)
{
	STestSculptStack	s;
	size				i;

	ObjectsInit();
	s.Init();
	s.pPage->SetGridSpacing(2.5f);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		s.pPage->GetViews()->SetActive(i);
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		AssertTrue(fmod(s.pPage->GetView()->GetDraw()->GetGridShown(), 2.5f) < 0.001f);
	}
	s.pWindow->RunPosted();
	AssertString("Grid 2.5", s.pPage->GetStatusBar()->GetGrid()->GetText());
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptAutoBackup(void)
{
	BeginTests();
	TestSculptAutoBackupTurn();
	TestSculptAutoBackupSettings();
	TestSculptAutoBackupFails();
	TestSculptAutoBackupGrid();

	TestStatistics();
}

