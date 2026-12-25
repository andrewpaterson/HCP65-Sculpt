/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "ThreadLib/Thread.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ProceduralLib/SolidWarp.h"
#include "SculptLib/SculptGeneralPage.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_HISTORY_TEXELS	8.0f	//A unit: every object is made, quickly.


void TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest);
void TestSculptSceneDescribe(Ptr<CSculptScene> pScene, CChars* psz);
void TestSculptSceneFill(Ptr<CSculptPage> pPage, int32 iObjects);


//////////////////////////////////////////////////////////////////////////
//
// Never ticked: the window is laid out, not shown.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptHistoryNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The scene field for field (TestSculptSceneDescribe), then what's made
// of the current object: its mesh's and bake's hashes, at the whole
// density.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptHistoryState(Ptr<CSculptPage> pPage, CChars* psz)
{
	CChars	szMade;

	pPage->BakeFine();
	TestSculptSceneDescribe(pPage->GetScene(), psz);
	szMade.Init();
	TestSculptBaselineLine(pPage, "Current", &szMade);
	psz->Append(szMade);
	szMade.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Undo's name as the menu says it, "" for none.
//
//////////////////////////////////////////////////////////////////////////
static const char* TestSculptHistoryUndoName(Ptr<CSculptPage> pPage)
{
	const char*	szName;

	szName = pPage->GetHistory()->GetUndoName();
	return (szName == NULL) ? "" : szName;
}


//////////////////////////////////////////////////////////////////////////
//
// The graph's edits are steps of the page's history: a setting dragged
// is one, a link taken off and a node added one each, undone and redone
// by the window's commands in the node editor too.  Undone, the material
// has another graph, a copy of the one before, which the editor shows,
// and it's baked.  A step after an undo forgets what was undone.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptHistoryGraph(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CNodeEditor>			pEditor;
		Ptr<CSculptHistory>			pHistory;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CSculptField>			pField;
		Ptr<CNumberField>			pNumber;
		SDialogLook					sLook;
		CChars						szBefore;
		CChars						szNow;
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptHistoryNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_HISTORY_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pEditor = pNodes->GetEditor();
		pHistory = pPage->GetHistory();
		AssertFalse(pHistory->CanUndo());
		AssertFalse(pHistory->CanRedo());
		AssertFalse(pPage->Undo());
		AssertFalse(pPage->Redo());
		AssertString("", TestSculptHistoryUndoName(pPage));
		pGraph = pNodes->GetGraph();
		szBefore.Init();
		TestSculptHistoryState(pPage, &szBefore);

		//The warp's amount changed twice in a moment (a drag): one step.
		for (i = 0; i < pNodes->NumFields(); i++)
		{
			if (StringCompare(pNodes->GetField(i)->GetFieldName(), "mfAmount") == 0)
			{
				pField = pNodes->GetField(i);
				break;
			}
		}
		AssertTrue(pField.IsNotNull());
		pNumber = pField->MakeNumber(pWindow, pTheme, "Amount");
		pNumber->SetValue(0.5);
		pField->NumberChanged(&pNumber);
		pNumber->SetValue(0.25);
		pField->NumberChanged(&pNumber);
		AssertSize(1, pHistory->NumDone());
		AssertString("Setting", TestSculptHistoryUndoName(pPage));
		AssertTrue(pPage->GetCurrent()->mpObject->GetMaterial()->mpGraph == pNodes->GetGraph());

		//Undone: another graph, as the first was, shown and baked.
		AssertTrue(pPage->Undo());
		AssertTrue(pNodes->GetGraph() != pGraph);
		AssertTrue(pPage->GetCurrent()->mpObject->GetMaterial()->mpGraph == pNodes->GetGraph());
		AssertFalse(pNodes->GetGraph()->IsTransient());
		AssertFloat(0.9f, Ptr<CSolidWarp>(pNodes->GetGraph()->GetNode(2)->mpTexture)->mfAmount, 6);
		AssertSize(5, pEditor->NumNodes());
		AssertSize(4, pEditor->NumLinks());
		AssertFalse(pHistory->CanUndo());
		AssertTrue(pHistory->CanRedo());
		AssertString("Setting", pHistory->GetRedoName());
		szNow.Init();
		TestSculptHistoryState(pPage, &szNow);
		AssertString(szBefore.Text(), szNow.Text());

		//Redone and undone by the window's commands in the node editor, and redone again.
		pWindow->GetFocus()->SetFocus(pEditor);
		pWindow->InputCommand(CIC_Redo, true);
		AssertFloat(0.25f, Ptr<CSolidWarp>(pNodes->GetGraph()->GetNode(2)->mpTexture)->mfAmount, 6);
		AssertFalse(pHistory->CanRedo());
		pWindow->InputCommand(CIC_Undo, true);
		AssertFloat(0.9f, Ptr<CSolidWarp>(pNodes->GetGraph()->GetNode(2)->mpTexture)->mfAmount, 6);
		AssertTrue(pHistory->CanRedo());
		pWindow->InputCommand(CIC_Redo, true);
		AssertFloat(0.25f, Ptr<CSolidWarp>(pNodes->GetGraph()->GetNode(2)->mpTexture)->mfAmount, 6);

		//Two settings further apart than the pause are two steps.
		ThreadSleep(SCULPT_UNDO_PAUSE + 50);
		pField = NULL;
		for (i = 0; i < pNodes->NumFields(); i++)
		{
			if (StringCompare(pNodes->GetField(i)->GetFieldName(), "mfAmount") == 0)
			{
				pField = pNodes->GetField(i);
				break;
			}
		}
		pNumber = pField->MakeNumber(pWindow, pTheme, "Amount");
		pNumber->SetValue(0.75);
		pField->NumberChanged(&pNumber);
		AssertSize(2, pHistory->NumDone());

		//A node added, and the Displacement: a step each, named.
		pNodes->AddNodeOf(0);
		AssertSize(6, pEditor->NumNodes());
		AssertString("Add Node", TestSculptHistoryUndoName(pPage));
		ThreadSleep(SCULPT_UNDO_PAUSE + 50);
		pNodes->SetDisplacement(0.5f);
		AssertString("Displacement", TestSculptHistoryUndoName(pPage));
		AssertSize(4, pHistory->NumDone());
		AssertTrue(pPage->Undo());
		AssertFloat(0.0f, pNodes->GetDisplacement(), 6);
		AssertTrue(pPage->Undo());
		AssertSize(5, pEditor->NumNodes());

		//A step after an undo: what was undone (the node added and the Displacement) can't be redone.
		AssertTrue(pHistory->CanRedo());
		pPage->WeatherMaterial();
		AssertString("Weather", TestSculptHistoryUndoName(pPage));
		AssertFalse(pHistory->CanRedo());
		AssertFalse(pPage->Redo());
		AssertSize(3, pHistory->NumSteps());

		//Undone to the start: as it began.
		while (pPage->Undo())
		{
		}
		szNow.Kill();
		szNow.Init();
		TestSculptHistoryState(pPage, &szNow);
		AssertString(szBefore.Text(), szNow.Text());

		szNow.Kill();
		szBefore.Kill();
		pNumber = NULL;
		pField = NULL;
		pGraph = NULL;
		pHistory = NULL;
		pEditor = NULL;
		pNodes = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind of edit recorded, undone, leaves the scene field for field
// as it was and makes the same bytes (the current object's mesh and
// bake), and redone, as it was after: a material's graph, a stack, a
// base, a placement, properties, an object added and one removed, whose
// children are placed in the world and put back.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptHistoryKinds(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptScene>			pScene;
		Ptr<CSculptInstance>		pParent;
		Ptr<CSculptInstance>		pChild;
		SDialogLook					sLook;
		CChars						szBefore;
		CChars						szAfter;
		CChars						szNow;
		SFloat32Vec3				sPosition;
		const char*					szName;
		int32						iKind;
		size						uiObjects;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptHistoryNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_HISTORY_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptSceneFill(pPage, 20);
		pScene = pPage->GetScene();

		//The fill's own editing functions are steps: an object made, placed and flagged, each.
		AssertTrue(pPage->GetHistory()->CanUndo());
		AssertString("Object Properties", TestSculptHistoryUndoName(pPage));

		for (iKind = 0; iKind < 7; iKind++)
		{
			szBefore.Init();
			TestSculptHistoryState(pPage, &szBefore);
			uiObjects = pScene->NumObjects();
			szName = NULL;
			switch (iKind)
			{
			case 0:
				pPage->WeatherMaterial();
				szName = "Weather";
				break;
			case 1:
				AssertTrue(pPage->GetModifierPanel()->AddModifier(SculptTestListed("Edge collapse")));
				szName = "Modifier Stack";
				break;
			case 2:
				SculptTestSetShape(pPage, STS_Box);  //As the panel's change event calls it: Select alone doesn't.
				szName = "Shape";
				break;
			case 3:
				sPosition.Init(5.0f, 6.0f, 7.0f);
				pPage->PlaceObject(pScene->GetObjectAt(3), &sPosition, NULL, NULL);
				szName = "Move";
				break;
			case 4:
				pPage->SetObjectFlags(pScene->GetObjectAt(4), true, true, false, false);
				szName = "Object Properties";
				break;
			case 5:
				pPage->AddObject("Added", pScene->GetObjectAt(2)->mpObject, pScene->GetObjectAt(5));
				AssertSize(uiObjects + 1, pScene->NumObjects());
				szName = "Create";
				break;
			case 6:
				//The fill hangs objects from the one before, but every fourth: the second has children.
				pParent = pScene->GetObjectAt(2);
				pChild = pScene->GetObjectAt(3);
				AssertTrue(pChild->mpParent == pParent);
				AssertTrue(pPage->RemoveObject(pParent));
				AssertSize(uiObjects - 1, pScene->NumObjects());
				AssertTrue(pChild->mpParent.IsNull());
				szName = "Delete";
				break;
			}
			AssertString(szName, TestSculptHistoryUndoName(pPage));
			szAfter.Init();
			TestSculptHistoryState(pPage, &szAfter);
			AssertFalse(szAfter.Equals(szBefore));

			AssertTrue(pPage->Undo());
			szNow.Init();
			TestSculptHistoryState(pPage, &szNow);
			AssertString(szBefore.Text(), szNow.Text());
			AssertSize(uiObjects, pScene->NumObjects());
			szNow.Kill();

			AssertTrue(pPage->Redo());
			szNow.Init();
			TestSculptHistoryState(pPage, &szNow);
			AssertString(szAfter.Text(), szNow.Text());
			szNow.Kill();
			szAfter.Kill();
			szBefore.Kill();
		}

		pParent = NULL;
		pChild = NULL;
		pScene = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//What the test types that a setting can be.
static void TestSculptHistoryKept(Ptr<CSculptGeneralPage> pGeneral)
{
	SSculptSettings	sKept;

	pGeneral->GetSettings(&sKept);
	AssertSize(250, sKept.uiUndoLevels);
	AssertFloat(0.5f, sKept.fGridSpacing, 6);
	AssertFalse(sKept.bBackup);
	AssertInt(4, sKept.iBackupFiles);
	AssertInt(10, sKept.iBackupMinutes);
}


//////////////////////////////////////////////////////////////////////////
//
// The undo levels: past them the oldest steps go, and made smaller they
// go at once.  The step saved at forgotten is unsaved work until the
// next save.  The General page keeps a number from 1 to the most, and
// the settings file keeps it between runs; a file missing, or keeping
// anything else, is the 100 Sculpt starts with.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptHistoryLimit(void)
{
	CFileUtil		cFileUtil;
	const char*		szDirectory;
	CChars			szFile;
	CChars			szScene;
	FILE*			pFile;
	SSculptSettings	sSettings;
	SSculptSettings	sKept;

	szDirectory = "Output" _FS_ "TestSculptHistory";
	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	szFile.Init(szDirectory);
	szFile.Append(_FS_ "Settings.xml");
	szScene.Init(szDirectory);
	szScene.Append(_FS_ "Scene.DRG");

	//The settings file.
	ReadSculptSettings(szFile.Text(), &sSettings);
	AssertSize(SCULPT_UNDO_LEVELS, sSettings.uiUndoLevels);
	sSettings.uiUndoLevels = 250;
	AssertTrue(sSettings.bExplorer);
	AssertFloat(1.0f, sSettings.fGridSpacing, 6);
	AssertTrue(sSettings.bBackup);
	AssertInt(3, sSettings.iBackupFiles);
	AssertInt(5, sSettings.iBackupMinutes);
	sSettings.fGridSpacing = 0.25f;
	sSettings.bBackup = false;
	sSettings.iBackupFiles = 9;
	sSettings.iBackupMinutes = 20;
	sKept = sSettings;
	AssertTrue(WriteSculptSettings(szFile.Text(), &sSettings));
	ReadSculptSettings("", &sSettings);
	AssertSize(SCULPT_UNDO_LEVELS, sSettings.uiUndoLevels);
	ReadSculptSettings(szFile.Text(), &sSettings);
	AssertSize(250, sSettings.uiUndoLevels);
	AssertTrue(sSettings.IsSame(&sKept));
	pFile = fopen(szFile.Text(), "wb");
	fputs("<SculptSettings UndoLevels=\"30\" SceneExplorer=\"false\"/>", pFile);  //As Sculpt wrote it before it kept a layout.
	fclose(pFile);
	ReadSculptSettings(szFile.Text(), &sSettings);
	AssertSize(30, sSettings.uiUndoLevels);
	AssertFalse(sSettings.bExplorer);
	pFile = fopen(szFile.Text(), "wb");
	fputs("<SculptSettings UndoLevels=\"0\" GridSpacing=\"-1\" AutoBackupFiles=\"100\" AutoBackupMinutes=\"0\"/>", pFile);  //As a hand might write it.
	fclose(pFile);
	ReadSculptSettings(szFile.Text(), &sSettings);
	sKept.Init();
	AssertTrue(sSettings.IsSame(&sKept));
	pFile = fopen(szFile.Text(), "wb");
	fputs("not XML at all", pFile);
	fclose(pFile);
	ReadSculptSettings(szFile.Text(), &sSettings);
	AssertSize(SCULPT_UNDO_LEVELS, sSettings.uiUndoLevels);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptHistory>			pHistory;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSettingsDialog>		pDialog;
		Ptr<CSculptGeneralPage>		pGeneral;
		SDialogLook					sLook;
		SFloat32Vec3				sPosition;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptHistoryNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_HISTORY_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pHistory = pPage->GetHistory();
		AssertSize(SCULPT_UNDO_LEVELS, pHistory->GetLimit());

		//Three levels: five moves keep the last three.
		pHistory->SetLimit(3);
		pObject = pPage->AddObject("Moved", pPage->GetCurrent()->mpObject, Ptr<CSculptInstance>());
		for (i = 1; i <= 5; i++)
		{
			sPosition.Init((float32)i, 0, 0);
			pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		}
		AssertSize(3, pHistory->NumSteps());
		AssertSize(3, pHistory->NumDone());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertFalse(pPage->Undo());
		AssertFloat(2.0f, pObject->msPosition.x, 6);
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->Redo());
		AssertFloat(5.0f, pObject->msPosition.x, 6);

		//Saved, then the step saved at forgotten: unsaved work, though undone as far as it goes, until saved again.
		AssertTrue(pPage->Save(szScene.Text()));
		AssertFalse(pPage->IsChanged());
		sPosition.Init(6.0f, 0, 0);
		pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		AssertTrue(pPage->IsChanged());
		AssertTrue(pPage->Undo());
		AssertFalse(pPage->IsChanged());
		AssertTrue(pPage->Redo());
		for (i = 7; i <= 9; i++)
		{
			sPosition.Init((float32)i, 0, 0);
			pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		}
		while (pPage->Undo())
		{
		}
		AssertFloat(6.0f, pObject->msPosition.x, 6);
		AssertTrue(pPage->IsChanged());
		AssertTrue(pPage->Save(szScene.Text()));
		AssertFalse(pPage->IsChanged());

		//Made smaller: the oldest go at once.
		while (pPage->Redo())
		{
		}
		pHistory->SetLimit(1);
		AssertSize(1, pHistory->NumSteps());
		AssertSize(1, pHistory->NumDone());
		AssertTrue(pPage->Undo());
		AssertFalse(pPage->Undo());
		AssertFloat(8.0f, pObject->msPosition.x, 6);

		//Saved at a step since forgotten, and undone to it: nothing to save.
		sPosition.Init(10.0f, 0, 0);
		pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		AssertTrue(pPage->Save(szScene.Text()));
		sPosition.Init(11.0f, 0, 0);
		pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		AssertSize(1, pHistory->NumSteps());
		AssertTrue(pPage->IsChanged());
		AssertTrue(pPage->Undo());
		AssertFloat(10.0f, pObject->msPosition.x, 6);
		AssertFalse(pPage->IsChanged());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->IsChanged());

		//Made smaller with steps undone: those next to be redone are kept, and redone from where they were.
		pHistory->SetLimit(5);
		for (i = 12; i <= 14; i++)
		{
			sPosition.Init((float32)i, 0, 0);
			pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		}
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertFloat(10.0f, pObject->msPosition.x, 6);
		pHistory->SetLimit(2);
		AssertSize(2, pHistory->NumSteps());
		AssertSize(0, pHistory->NumDone());
		AssertTrue(pPage->Redo());
		AssertFloat(11.0f, pObject->msPosition.x, 6);
		AssertTrue(pPage->Redo());
		AssertFloat(12.0f, pObject->msPosition.x, 6);
		AssertFalse(pPage->Redo());

		//The General page shows the settings and keeps what's typed, but for what they can't be.
		sSettings.Init();
		pDialog = OTMalloc<CSettingsDialog>(pWindow, &sLook);
		pGeneral = OTMalloc<CSculptGeneralPage>(pDialog->GetDialog(), &sSettings);
		AssertString("General", pGeneral->GetTitle());
		AssertString("100", pGeneral->GetLevelsField()->GetText());
		AssertString("1", pGeneral->GetSpacingField()->GetText());
		AssertTrue(pGeneral->GetBackupBox()->IsTicked());
		AssertString("3", pGeneral->GetFilesField()->GetText());
		AssertString("5", pGeneral->GetMinutesField()->GetText());
		pGeneral->Keep();
		pGeneral->GetSettings(&sKept);
		AssertTrue(sKept.IsSame(&sSettings));
		pGeneral->GetLevelsField()->SetText("250");
		pGeneral->GetSpacingField()->SetText("0.5");
		pGeneral->GetBackupBox()->SetTicked(false);
		pGeneral->GetFilesField()->SetText("4");
		pGeneral->GetMinutesField()->SetText("10");
		pGeneral->Keep();
		TestSculptHistoryKept(pGeneral);
		pGeneral->GetLevelsField()->SetText("0");
		pGeneral->GetSpacingField()->SetText("0");
		pGeneral->GetFilesField()->SetText("100");
		pGeneral->GetMinutesField()->SetText("-1");
		pGeneral->Keep();
		TestSculptHistoryKept(pGeneral);
		pGeneral->GetLevelsField()->SetText("ten");
		pGeneral->GetSpacingField()->SetText("wide");
		pGeneral->GetFilesField()->SetText("");
		pGeneral->GetMinutesField()->SetText("soon");
		pGeneral->Keep();
		TestSculptHistoryKept(pGeneral);
		pGeneral->GetLevelsField()->SetText("10001");
		pGeneral->GetSpacingField()->SetText("1001");
		pGeneral->Keep();
		TestSculptHistoryKept(pGeneral);

		pGeneral = NULL;
		pDialog = NULL;
		pObject = NULL;
		pHistory = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szScene.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A step holds only what it changed: a move of one object in a scene of
// 1,000 makes no more objects than in a scene of 1, and takes no longer
// to undo, give or take the clock.  One placement of 1,000 objects is
// one step, undone and redone whole.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptHistoryMany(void)
{
	size	auiMade[2];
	int64	aiTime[2];
	int32	iScene;

	for (iScene = 0; iScene < 2; iScene++)
	{
		ObjectsInit();
		{
			Ptr<CWinRefWindowFactory>	pFactory;
			Ptr<CWindow>				pWindow;
			Ptr<CFontColours>			pFontColours;
			Ptr<CWindowTheme>			pTheme;
			Ptr<CSculptPage>			pPage;
			Ptr<CSculptObject>			pObject;
			Ptr<CSculptInstance>		pInstance;
			Ptr<CSculptPlaceEdit>		pEdit;
			SDialogLook					sLook;
			SFloat32Vec3				sPosition;
			size						uiBefore;
			int64						iStart;
			int32						iObjects;
			int32						i;

			pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptHistoryNoTick, NULL);
			AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
			pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
			pPage->SetTexelsPerUnit(TEST_SCULPT_HISTORY_TEXELS);
			pWindow->SetContainer(pPage);
			pWindow->Layout();

			//1, or 1,000, objects of the first object's CSculptObject: made once.
			pObject = pPage->GetCurrent()->mpObject;
			iObjects = (iScene == 0) ? 1 : 1000;
			for (i = 0; i < iObjects; i++)
			{
				pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
			}
			AssertSize((size)iObjects + 1, pPage->GetScene()->NumObjects());
			pPage->GetHistory()->Clear();  //So that no step is forgotten as the move is made, in either.

			//One object moved, and undone.
			uiBefore = gcObjects.NumMemoryIndexes();
			sPosition.Init(1.0f, 2.0f, 3.0f);
			pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
			auiMade[iScene] = gcObjects.NumMemoryIndexes() - uiBefore;
			iStart = GetDebugTickCount();
			for (i = 0; i < 100; i++)
			{
				AssertTrue(pPage->Undo());
				AssertTrue(pPage->Redo());
			}
			aiTime[iScene] = GetDebugTickCount() - iStart;
			AssertFloat(1.0f, pInstance->msPosition.x, 6);

			if (iScene == 1)
			{
				//Every object moved at once: one step of one edit.
				pEdit = OLMalloc<CSculptPlaceEdit>(LT_Transient);
				for (i = 1; i <= iObjects; i++)
				{
					sPosition.Init((float32)i, 0, 0);
					pEdit->Add(pPage->GetScene()->GetObjectAt(i), &sPosition, NULL, NULL);
				}
				uiBefore = pPage->GetHistory()->NumDone();
				pPage->PlaceObjects(pEdit, "Move");
				AssertSize(uiBefore + 1, pPage->GetHistory()->NumDone());
				AssertFloat(1000.0f, pPage->GetScene()->GetObjectAt(1000)->msPosition.x, 6);
				AssertTrue(pPage->Undo());
				AssertFloat(0.0f, pPage->GetScene()->GetObjectAt(999)->msPosition.x, 6);
				AssertFloat(1.0f, pInstance->msPosition.x, 6);
				AssertTrue(pPage->Redo());
				AssertFloat(500.0f, pPage->GetScene()->GetObjectAt(500)->msPosition.x, 6);
			}

			pEdit = NULL;
			pInstance = NULL;
			pObject = NULL;
			pPage = NULL;
			sLook.Kill();
			pTheme = NULL;
			pFontColours = NULL;
			SculptTestWindowDone(pWindow, pFactory);
		}
		AssertTrue(ORoot()->RemoveAll());
		ObjectsFlush();
		ObjectsKill();
	}
	AssertSize(auiMade[0], auiMade[1]);
	AssertTrue(aiTime[1] <= aiTime[0] * 4 + 200);  //30 ms alone (2026-12-23), and more while the machine is busy.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const char* TestSculptHistoryStepName(Ptr<CSculptPage> pPage, bool bRedo)
{
	const char*	szName;

	szName = bRedo ? pPage->GetHistory()->GetRedoName(true) : pPage->GetHistory()->GetUndoName(true);
	return (szName == NULL) ? "" : szName;
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the objects selected, in order.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptSelected(Ptr<CSculptPage> pPage, CChars* psz)
{
	Ptr<CSculptSelection>	pSelection;
	size					i;

	psz->Clear();
	pSelection = pPage->GetSelection();
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		psz->Append(pSelection->GetObjectAt(i)->mszName);
		psz->Append(' ');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Selecting is a step Undo passes over and Undo Step doesn't, as
// LogiCim's: a run of selections and edits undone and redone both ways,
// what's selected and what's shown put back each time.  It's never
// unsaved work, nor counted by the limit.  An object deleted, hidden or
// frozen isn't selected, and is again when that's undone.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptHistorySelect(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptHistory>			pHistory;
		Ptr<CSculptSelection>		pSelection;
		Ptr<CSculptInstance>		apObjects[3];
		SDialogLook					sLook;
		SFloat32Vec3				sPosition;
		CChars						szSelected;
		size						i;

		szSelected.Init();
		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptHistoryNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(4.0f);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pHistory = pPage->GetHistory();

		//New's sphere is selected, with no step.  Two more made aren't.
		apObjects[0] = pPage->GetCurrent();
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 ", szSelected.Text());
		AssertFalse(pHistory->CanUndo(true));
		apObjects[1] = pPage->AddObject("B", OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Box), OPMalloc<CSculptModifiers>(), apObjects[0]->mpObject->GetMaterial()), Ptr<CSculptInstance>());
		apObjects[2] = pPage->AddObject("C", OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 ", szSelected.Text());
		pHistory->Saved();
		AssertFalse(pPage->IsChanged());

		//Selecting the same again is no step; adding one selects it last, so it's the current one.
		pSelection = OTMalloc<CSculptSelection>(pPage->GetSelection());
		AssertFalse(pPage->Select(pSelection));
		pSelection->Add(apObjects[1]);
		AssertTrue(pPage->Select(pSelection));
		AssertTrue(pPage->GetCurrent() == apObjects[1]);
		pPage->SelectAll();
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 B C ", szSelected.Text());
		AssertTrue(pPage->GetCurrent() == apObjects[2]);
		AssertTrue(pPage->GetCurrentMaterial().IsNull());
		AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
		pPage->SelectNone();
		AssertTrue(pPage->GetCurrent().IsNull());
		AssertTrue(pPage->GetMeshEditor().IsNull());
		pPage->SelectInvert();
		AssertSize(3, pPage->GetSelection()->NumObjects());
		pPage->SelectInvert();
		AssertSize(0, pPage->GetSelection()->NumObjects());
		AssertFalse(pPage->IsChanged());
		AssertString("Select", TestSculptHistoryStepName(pPage, false));
		AssertString("Create", TestSculptHistoryUndoName(pPage));

		//Selections (5 steps), a move, and two selections: Undo goes back to before the move, Redo to just after it.
		pSelection = OTMalloc<CSculptSelection>();
		pSelection->Add(apObjects[0]);
		AssertTrue(pPage->Select(pSelection));
		sPosition.Init(3.0f, 0.0f, 0.0f);
		pPage->PlaceObject(apObjects[0], &sPosition, NULL, NULL);
		AssertTrue(pPage->IsChanged());
		pPage->SelectAll();
		pPage->SelectNone();
		AssertSize(11, pHistory->NumDone());
		AssertTrue(pPage->Undo());
		AssertSize(8, pHistory->NumDone());
		AssertFloat(0.0f, apObjects[0]->msPosition.x, 5);
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 ", szSelected.Text());
		AssertFalse(pPage->IsChanged());
		AssertTrue(pPage->Redo());
		AssertSize(9, pHistory->NumDone());
		AssertFloat(3.0f, apObjects[0]->msPosition.x, 5);
		AssertTrue(pPage->IsChanged());

		//Undo Step and Redo Step go one by one, the selecting too; Redo with only selecting left does it all.
		AssertString("Select", TestSculptHistoryStepName(pPage, true));
		AssertTrue(pPage->Redo(true));
		AssertSize(3, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->Undo(true));
		AssertSize(1, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->Redo());
		AssertSize(11, pHistory->NumDone());
		AssertSize(0, pPage->GetSelection()->NumObjects());
		AssertFalse(pPage->Redo(true));

		//The step after an undo forgets what was undone, though it only selects.
		AssertTrue(pPage->Undo());
		pPage->SelectAll();
		AssertFalse(pHistory->CanRedo(true));

		//Hidden, it's selected no more, and can't be; undone it is again.  Frozen the same, and deleted.
		pPage->SetObjectFlags(apObjects[2], true, false, true, true);
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 B ", szSelected.Text());
		pPage->SelectNone();
		pPage->SelectAll();
		AssertSize(2, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->Undo());
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 B C ", szSelected.Text());
		pPage->SetObjectFlags(apObjects[1], false, true, true, true);
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 C ", szSelected.Text());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->RemoveObject(apObjects[2]));
		AssertTrue(pPage->GetCurrent() == apObjects[1]);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->GetCurrent() == apObjects[2]);
		TestSculptSelected(pPage, &szSelected);
		AssertString("Sphere01 B C ", szSelected.Text());

		//The limit counts changes: two are kept, however many selections come after.  With only selecting left there's no Undo.
		pPage->PlaceObject(apObjects[1], &sPosition, NULL, NULL);
		pPage->PlaceObject(apObjects[2], &sPosition, NULL, NULL);
		pHistory->SetLimit(2);
		for (i = 0; i < 10; i++)
		{
			pPage->SelectNone();
			pPage->SelectAll();
		}
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertFalse(pPage->Undo());

		//Selections past their own limit let the oldest go, and Undo Step still puts back what was before each left.
		pPage->SelectNone();
		for (i = 0; i < SCULPT_SELECT_STEPS + 5; i++)
		{
			pPage->SelectInvert();
		}
		AssertSize(SCULPT_SELECT_STEPS, pHistory->NumSteps());
		AssertSize(SCULPT_SELECT_STEPS, pHistory->NumDone());
		AssertSize(3, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->Undo(true));
		AssertSize(0, pPage->GetSelection()->NumObjects());

		for (i = 0; i < 3; i++)
		{
			apObjects[i] = NULL;
		}
		pSelection = NULL;
		pHistory = NULL;
		pPage = NULL;
		szSelected.Kill();
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


void TestSculptHistory(void)
{
	BeginTests();

	TestSculptHistoryGraph();
	TestSculptHistoryKinds();
	TestSculptHistoryLimit();
	TestSculptHistorySelect();
	TestSculptHistoryMany();

	TestStatistics();
}

