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
#include <string.h>
#include "BaseLib/DebugOutput.h"
#include "StandardLib/Objects.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_SELECT_SIDE		10		//Objects each way of the grid.
#define TEST_SCULPT_SELECT_APART	0.6f	//Units between them.
#define TEST_SCULPT_SELECT_SCALE	0.15f	//Of the sphere, small enough that none is over another.


//////////////////////////////////////////////////////////////////////////
//
// Never ticked: the window is laid out, not shown.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptSelectNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A grid of uiObjects spheres, iSide across, of one CSculptObject, facing
// the view: the scene's first object is the first of them, at the bottom
// left.  Nothing is selected.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptSelectGrid(Ptr<CSculptPage> pPage, int32 iSide)
{
	Ptr<CSculptInstance>	pFirst;
	Ptr<CSculptInstance>	pObject;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sScale;
	int32					i;

	pPage->SetTexelsPerUnit(4.0f);
	SculptTestViewFront(pPage);
	pFirst = pPage->GetCurrent();
	sScale.Init(TEST_SCULPT_SELECT_SCALE, TEST_SCULPT_SELECT_SCALE, TEST_SCULPT_SELECT_SCALE);
	for (i = 0; i < iSide * iSide; i++)
	{
		pObject = (i == 0) ? pFirst : pPage->AddObject(NULL, pFirst->mpObject, Ptr<CSculptInstance>());
		sPosition.Init(((i % iSide) - (iSide - 1) * 0.5f) * TEST_SCULPT_SELECT_APART, ((i / iSide) - (iSide - 1) * 0.5f) * TEST_SCULPT_SELECT_APART, 0.0f);
		pPage->PlaceObject(pObject, &sPosition, NULL, &sScale);
	}
	pPage->GetBaker()->BakeFine();
	pPage->SelectNone();
	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
}


//////////////////////////////////////////////////////////////////////////
//
// Where the scene's object uiObject's middle is in the view.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 TestSculptSelectWhere(Ptr<CSculptPage> pPage, size uiObject)
{
	return SculptTestWhere(pPage, &pPage->GetScene()->GetObjectAt(uiObject)->msPosition);
}


static void TestSculptSelectClick(Ptr<CSculptPage> pPage, SInt32Vec2 sWhere, bool bControl, bool bAlt)
{
	SculptTestDrag(pPage, sWhere, sWhere, bControl, bAlt);
}


//////////////////////////////////////////////////////////////////////////
//
// The objects selected are those numbered in szExpected, in that order:
// "37 38 ".
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptSelectIs(Ptr<CSculptPage> pPage, const char* szExpected)
{
	CChars	szSelected;
	size	i;
	size	j;

	szSelected.Init();
	for (i = 0; i < pPage->GetSelection()->NumObjects(); i++)
	{
		for (j = 0; pPage->GetScene()->GetObjectAt(j) != pPage->GetSelection()->GetObjectAt(i); j++) {}
		szSelected.Append((int)j);
		szSelected.Append(' ');
	}
	AssertString(szExpected, szSelected.Text());
	szSelected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many lines the brackets of what's selected are.
//
//////////////////////////////////////////////////////////////////////////
static size TestSculptSelectBrackets(Ptr<CSculptPage> pPage)
{
	Ptr<CRenderLines>	pLines;
	SRenderLinesView	sView;

	AssertTrue(pPage->GetView()->GetDraw()->GetLinesView(&sView));
	pLines = OTMalloc<CRenderLines>(false);
	pPage->GetBuilder()->AddBrackets(&pLines, &sView);
	return pLines->NumLines();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the view's pixels are as white as lines are.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptSelectWhite(Ptr<CSculptPage> pPage)
{
	Ptr<CImage>	pImage;
	SInt32Vec2	sSize;
	int32		iWhite;
	int32		x;
	int32		y;

	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
	pImage = pPage->GetView()->GetDraw()->GetImage();
	sSize = pPage->GetView()->GetActualSize();
	iWhite = 0;
	for (y = 0; y < sSize.y; y++)
	{
		for (x = 0; x < sSize.x; x++)
		{
			iWhite += (SculptTestViewPixel(pImage, x, y) == 0xffffff) ? 1 : 0;
		}
	}
	return iWhite;
}


//////////////////////////////////////////////////////////////////////////
//
// Selecting by a click and by a rectangle in a scene of a hundred, alone,
// added and taken out; a hidden and a frozen object passed over; and the
// brackets round what's selected.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSelectInView(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptInstance>		pFront;
		SDialogLook					sLook;
		SComponentInputEvent		sEvent;
		SFloat32Vec3				sPosition;
		SFloat32Vec3				sScale;
		SInt32Vec2					sNothing;
		SInt32Vec2					sFrom;
		SInt32Vec2					sTo;
		STurntable					sView;
		int32						iWhite;
		size						uiSteps;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptSelectNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		SculptTestOneView(pPage);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptSelectGrid(pPage, TEST_SCULPT_SELECT_SIDE);
		AssertSize(100, pPage->GetScene()->NumObjects());

		//A click selects what's under it, alone; the Modify tab shows the one selected last.
		sNothing.Init(3, 3);
		uiSteps = pPage->GetHistory()->NumDone();
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 37), false, false);
		TestSculptSelectIs(pPage, "37 ");
		AssertTrue(pPage->GetMeshEditor().IsNotNull());
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 52), false, false);
		TestSculptSelectIs(pPage, "52 ");
		AssertSize(uiSteps + 2, pPage->GetHistory()->NumDone());

		//Control adds, and takes out one that is; Alt takes out.  Either on nothing changes nothing.
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 5), true, false);
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 6), true, false);
		TestSculptSelectIs(pPage, "52 5 6 ");
		AssertTrue(pPage->GetCurrent() == pPage->GetScene()->GetObjectAt(6));
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 5), true, false);
		TestSculptSelectIs(pPage, "52 6 ");
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 6), false, true);
		TestSculptSelectIs(pPage, "52 ");
		uiSteps = pPage->GetHistory()->NumDone();
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 7), false, true);
		TestSculptSelectClick(pPage, sNothing, true, false);
		TestSculptSelectClick(pPage, sNothing, false, true);
		TestSculptSelectIs(pPage, "52 ");
		AssertSize(uiSteps, pPage->GetHistory()->NumDone());

		//A click on nothing selects nothing, and a second is no step.
		TestSculptSelectClick(pPage, sNothing, false, false);
		TestSculptSelectClick(pPage, sNothing, false, false);
		TestSculptSelectIs(pPage, "");
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());

		//A rectangle, whichever way it's dragged, selects what it meets, those half in it too.
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 22), TestSculptSelectWhere(pPage, 34), false, false);
		TestSculptSelectIs(pPage, "22 23 24 32 33 34 ");
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 34), TestSculptSelectWhere(pPage, 23), false, false);
		TestSculptSelectIs(pPage, "23 24 33 34 ");
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 34), TestSculptSelectWhere(pPage, 36), true, false);
		TestSculptSelectIs(pPage, "23 24 33 34 35 36 ");
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 24), TestSculptSelectWhere(pPage, 35), false, true);
		TestSculptSelectIs(pPage, "23 33 36 ");
		sFrom = TestSculptSelectWhere(pPage, 0);
		sTo = TestSculptSelectWhere(pPage, 11);
		sFrom.Init((sFrom.x * 3 + sTo.x) / 4 + 2, (sFrom.y * 3 + sTo.y) / 4);
		SculptTestDrag(pPage, sFrom, TestSculptSelectWhere(pPage, 1), false, false);
		AssertTrue(pPage->GetSelection()->Has(pPage->GetScene()->GetObjectAt(1)));

		//Drawn while it's dragged; the right button lets go of it, and selects nothing.
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 0), false, false);
		iWhite = TestSculptSelectWhite(pPage);
		sFrom.Init(5, 5);
		sTo.Init(205, 25);
		memset(&sEvent, 0, sizeof(sEvent));
		sEvent.x = sFrom.x;
		sEvent.y = sFrom.y;
		pPage->GetView()->PressAction(&sEvent);
		sEvent.x = sTo.x;
		sEvent.y = sTo.y;
		pPage->GetView()->MovementAction(&sEvent);
		AssertTrue(TestSculptSelectWhite(pPage) >= iWhite + 2 * (200 + 20) - 4);
		pPage->GetView()->RightPressAction(&sEvent);
		pPage->GetView()->RightReleaseAction(&sEvent);
		pPage->GetView()->ReleaseAction(&sEvent);
		AssertInt(iWhite, TestSculptSelectWhite(pPage));
		TestSculptSelectIs(pPage, "0 ");

		//A frozen object is drawn but picked through; so is a hidden one, which isn't.  A rectangle passes over both.
		pFront = pPage->AddObject("Front", pPage->GetScene()->GetObjectAt(0)->mpObject, Ptr<CSculptInstance>());
		sPosition = pPage->GetScene()->GetObjectAt(55)->msPosition;
		sPosition.z = 0.5f;
		sScale = pPage->GetScene()->GetObjectAt(55)->msScale;
		pPage->PlaceObject(pFront, &sPosition, NULL, &sScale);
		pPage->GetBaker()->BakeFine();
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 55), false, false);
		TestSculptSelectIs(pPage, "100 ");
		pPage->SetObjectFlags(pFront, false, true, true, true);
		TestSculptSelectIs(pPage, "");
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 55), false, false);
		TestSculptSelectIs(pPage, "55 ");
		AssertTrue(pPage->PickObject(TestSculptSelectWhere(pPage, 55).x, TestSculptSelectWhere(pPage, 55).y) == pFront);
		pPage->SetObjectFlags(pFront, true, false, true, true);
		pPage->SetObjectFlags(pPage->GetScene()->GetObjectAt(56), false, true, true, true);
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 54), TestSculptSelectWhere(pPage, 57), false, false);
		TestSculptSelectIs(pPage, "54 55 57 ");
		pPage->SelectAll();
		AssertSize(99, pPage->GetSelection()->NumObjects());

		//Brackets: 24 lines each, seen, and none with nothing selected or for one out of the view.
		AssertSize(99 * 24, TestSculptSelectBrackets(pPage));
		pPage->SelectNone();
		AssertSize(0, TestSculptSelectBrackets(pPage));
		iWhite = TestSculptSelectWhite(pPage);
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 44), false, false);
		AssertSize(24, TestSculptSelectBrackets(pPage));
		AssertTrue(TestSculptSelectWhite(pPage) > iWhite + 20);
		sPosition.Init(40.0f, 0.0f, 0.0f);
		pPage->PlaceObject(pPage->GetScene()->GetObjectAt(44), &sPosition, NULL, NULL);
		AssertSize(0, TestSculptSelectBrackets(pPage));
		AssertInt(iWhite, TestSculptSelectWhite(pPage));
		sPosition.Init(0.0f, 0.0f, 12.0f);
		pPage->PlaceObject(pPage->GetScene()->GetObjectAt(44), &sPosition, NULL, NULL);
		AssertSize(0, TestSculptSelectBrackets(pPage));  //Behind the eye.

		//With the eye in an object's box, what of it is before the eye is what a rectangle meets: all of the view.
		sScale.Init(6.0f, 6.0f, 6.0f);
		sPosition.Init(0.0f, 0.0f, 10.0f);
		pPage->PlaceObject(pPage->GetScene()->GetObjectAt(44), &sPosition, NULL, &sScale);
		pPage->SelectNone();
		sFrom.Init(3, 3);
		sTo.Init(9, 9);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		TestSculptSelectIs(pPage, "44 ");

		//Turned, the brackets and what a rectangle meets follow the view.
		pPage->Undo();
		pPage->Undo();
		pPage->Undo();
		pPage->Undo();
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.fYaw = 3.14159265f;
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		AssertTrue(TestSculptSelectWhere(pPage, 0).x > TestSculptSelectWhere(pPage, 9).x);
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 20), false, false);
		TestSculptSelectIs(pPage, "20 ");
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 20), TestSculptSelectWhere(pPage, 31), false, false);
		TestSculptSelectIs(pPage, "20 21 30 31 ");

		pFront = NULL;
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
// The selection lock, under which clicks and rectangles select nothing
// else; Isolate, which shows only what's selected and leaves the objects'
// hidden flags alone; and Zoom Extents and orbiting about what's selected.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSelectWorkedOn(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptScene>			pScene;
		Ptr<CSceneCanvasDraw>		pDraw;
		Ptr<CCommandSet>			pCommands;
		Ptr<CSculptInstance>		pAdded;
		SDialogLook					sLook;
		STurntable					sBefore;
		STurntable					sAfter;
		SInt32Vec2					sWhere;
		SInt32Vec2					sNow;
		SInt32Vec2					sSize;
		uint32						uiBackground;
		size						uiSteps;
		const char*					aszKeys[][2] = { { "Control+A", "Edit.SelectAll" }, { "Control+D", "Edit.SelectNone" }, { "Control+I", "Edit.SelectInvert" }, { "Space", "Edit.SelectionLock" }, { "Alt+Q", "Edit.Isolate" } };
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptSelectNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptSelectGrid(pPage, TEST_SCULPT_SELECT_SIDE);
		pScene = pPage->GetScene();
		pDraw = pPage->GetView()->GetDraw();
		pCommands = OTMalloc<CCommandSet>();
		pPage->AddCommands(pCommands);
		for (i = 0; i < sizeof(aszKeys) / sizeof(aszKeys[0]); i++)
		{
			AssertTrue(pCommands->FindKeys(aszKeys[i][0], SCENE_VIEW_CONTEXT) == pCommands->Find(aszKeys[i][1]));
			AssertTrue(pCommands->FindKeys(aszKeys[i][0], NULL).IsNull());  //Over the view alone: elsewhere they're a text field's.
		}

		//Neither can be run with nothing selected.
		AssertFalse(pCommands->Run("Edit.SelectionLock"));
		AssertFalse(pPage->IsSelectionLocked());
		AssertFalse(pCommands->Run("Edit.Isolate"));
		AssertFalse(pPage->IsIsolated());

		//Locked, the view selects nothing else; Edit does, and selecting nothing ends it.
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 20), false, false);
		AssertTrue(pCommands->Run("Edit.SelectionLock"));
		AssertTrue(pPage->IsSelectionLocked());
		AssertTrue(pCommands->Find("Edit.SelectionLock")->IsChecked());
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 50), false, false);
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 50), true, false);
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 0), TestSculptSelectWhere(pPage, 55), false, false);
		TestSculptSelectIs(pPage, "20 ");
		pPage->SelectAll();
		AssertSize(100, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->IsSelectionLocked());
		pPage->SelectNone();
		AssertFalse(pPage->IsSelectionLocked());
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 50), false, false);
		TestSculptSelectIs(pPage, "50 ");

		//Isolated, only the two selected are drawn, picked and selected by any means, and it's no step.
		pPage->SetObjectFlags(pScene->GetObjectAt(3), true, false, true, true);
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 44), TestSculptSelectWhere(pPage, 45), false, false);
		uiSteps = pPage->GetHistory()->NumDone();
		AssertTrue(pCommands->Run("Edit.Isolate"));
		AssertTrue(pPage->IsIsolated());
		AssertTrue(pCommands->Find("Edit.Isolate")->IsChecked());
		AssertSize(uiSteps, pPage->GetHistory()->NumDone());
		for (i = 0; i < 100; i++)
		{
			AssertBool(i == 3, pScene->GetObjectAt(i)->mbHidden);
			AssertBool((i == 44) || (i == 45), pPage->GetBuilder()->FindPlaced(pScene->GetObjectAt(i))->mpDrawn->IsShown());
		}
		pDraw->Draw(pPage->GetView());
		uiBackground = SculptTestViewPixel(pDraw->GetImage(), 0, 0);
		sWhere = TestSculptSelectWhere(pPage, 50);
		AssertInt(uiBackground, SculptTestViewPixel(pDraw->GetImage(), sWhere.x, sWhere.y));
		sWhere = TestSculptSelectWhere(pPage, 44);
		AssertTrue(SculptTestViewPixel(pDraw->GetImage(), sWhere.x, sWhere.y) != uiBackground);
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 50), false, false);
		TestSculptSelectIs(pPage, "");
		pPage->SelectAll();
		TestSculptSelectIs(pPage, "44 45 ");
		pPage->SelectNone();
		SculptTestDrag(pPage, TestSculptSelectWhere(pPage, 0), TestSculptSelectWhere(pPage, 99), false, false);
		TestSculptSelectIs(pPage, "44 45 ");

		//Changing a flag of one set aside doesn't show it; an object made is shown.  Ended, all are but the hidden one.
		pPage->SetObjectFlags(pScene->GetObjectAt(7), false, false, false, true);
		AssertFalse(pPage->GetBuilder()->FindPlaced(pScene->GetObjectAt(7))->mpDrawn->IsShown());
		pAdded = pPage->AddObject("Added", pScene->GetObjectAt(0)->mpObject, Ptr<CSculptInstance>());
		AssertTrue(pPage->GetBuilder()->FindPlaced(pAdded)->mpDrawn->IsShown());
		AssertTrue(pPage->RemoveObject(pAdded));
		pAdded = NULL;
		AssertTrue(pCommands->Run("Edit.Isolate"));
		AssertFalse(pPage->IsIsolated());
		for (i = 0; i < 100; i++)
		{
			AssertBool(i != 3, pPage->GetBuilder()->FindPlaced(pScene->GetObjectAt(i))->mpDrawn->IsShown());
		}

		//Z fits the one selected in the middle of the view, near enough to be large and not cut by the near plane.
		pPage->SelectNone();
		TestSculptSelectClick(pPage, TestSculptSelectWhere(pPage, 88), false, false);
		sBefore = pDraw->GetView();
		AssertTrue(pCommands->Run("View.ZoomExtents"));
		sAfter = pDraw->GetView();
		AssertFloat3(pScene->GetObjectAt(88)->msPosition, &sAfter.sTarget, 3);
		AssertTrue(sAfter.fDistance < sBefore.fDistance * 0.2f);
		AssertFloat(sBefore.fYaw, sAfter.fYaw, 5);
		pDraw->Draw(pPage->GetView());
		sSize = pPage->GetView()->GetActualSize();
		sWhere = TestSculptSelectWhere(pPage, 88);
		AssertTrue((abs(sWhere.x - sSize.x / 2) <= 1) && (abs(sWhere.y - sSize.y / 2) <= 1));
		AssertTrue(SculptTestViewPixel(pDraw->GetImage(), sSize.x / 2, sSize.y / 2) != uiBackground);
		AssertTrue(abs(TestSculptSelectWhere(pPage, 87).x - sWhere.x) > sSize.y / 2);  //As large as fits: the next is half the view away.
		AssertTrue(pPage->PickObject(sWhere.x, sWhere.y) == pScene->GetObjectAt(88));

		//Orbiting turns about it, wherever it is in the view; with nothing selected, about what's looked at.
		pDraw->SetView(&sBefore);
		sWhere = TestSculptSelectWhere(pPage, 88);
		pDraw->Orbit(60, 25);
		sNow = TestSculptSelectWhere(pPage, 88);
		AssertTrue((abs(sNow.x - sWhere.x) <= 1) && (abs(sNow.y - sWhere.y) <= 1));
		sWhere = TestSculptSelectWhere(pPage, 11);
		pDraw->Orbit(60, 25);
		sNow = TestSculptSelectWhere(pPage, 11);
		AssertTrue(abs(sNow.x - sWhere.x) > 5);
		pPage->SelectNone();
		sBefore = pDraw->GetView();
		pDraw->Orbit(60, 25);
		sAfter = pDraw->GetView();
		AssertFloat3(sBefore.sTarget, &sAfter.sTarget, 4);
		AssertTrue(pCommands->Run("View.ZoomExtents"));
		sAfter = pDraw->GetView();
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &sAfter.sTarget, 2);
		AssertTrue(sAfter.fDistance > 5.0f);

		//Another scene isn't isolated.
		pPage->SelectAll();
		AssertTrue(pCommands->Run("Edit.Isolate"));
		SculptTestNewScene(pPage, 0);
		AssertFalse(pPage->IsIsolated());

		pCommands = NULL;
		pDraw = NULL;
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


//What the report's tick works on.
struct STestSculptSelectFrames
{
	CSculptPage*	pcPage;  //Held by the test.
	int64			iTicked;
	int64			aiFrames[2];  //Microseconds of twenty frames, with nothing selected and with everything.
};


//////////////////////////////////////////////////////////////////////////
//
// Every tick draws the view again: the first few aren't timed, then
// twenty with nothing selected and twenty with everything.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptSelectFramesTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptSelectFrames*	psTest;
	int64						iNow;

	psTest = (STestSculptSelectFrames*)pvData;
	iNow = GetDebugMicroseconds();
	if ((iTick > 5) && (iTick <= 25))
	{
		psTest->aiFrames[0] += iNow - psTest->iTicked;
	}
	else if (iTick > 30)
	{
		psTest->aiFrames[1] += iNow - psTest->iTicked;
	}
	if (iTick == 25)
	{
		psTest->pcPage->SelectAll();
	}
	psTest->pcPage->GetView()->GetDraw()->SceneChanged(NULL);
	psTest->iTicked = GetDebugMicroseconds();
	return iTick < 50;
}


//////////////////////////////////////////////////////////////////////////
//
// Prints how long a click on an object takes to select it, a different one
// each time, and a rectangle round the whole grid to select them all, of
// twenty each.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptSelectReportClicks(Ptr<CSculptPage> pPage)
{
	SInt32Vec2	sWhere;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int64		iStart;
	int64		iClicks;
	int64		iRectangles;
	size		uiNumObjects;
	size		i;

	uiNumObjects = pPage->GetScene()->NumObjects();
	iClicks = 0;
	for (i = 0; i < 20; i++)
	{
		sWhere = TestSculptSelectWhere(pPage, i * 50);
		iStart = GetDebugMicroseconds();
		TestSculptSelectClick(pPage, sWhere, false, false);
		iClicks += GetDebugMicroseconds() - iStart;
		AssertSize(1, pPage->GetSelection()->NumObjects());
	}

	sFrom = TestSculptSelectWhere(pPage, 0);
	sTo = TestSculptSelectWhere(pPage, uiNumObjects - 1);
	sFrom.x -= 6;
	sFrom.y += 6;
	sTo.x += 6;
	sTo.y -= 6;
	iRectangles = 0;
	for (i = 0; i < 20; i++)
	{
		pPage->SelectNone();
		iStart = GetDebugMicroseconds();
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		iRectangles += GetDebugMicroseconds() - iStart;
		AssertSize(uiNumObjects, pPage->GetSelection()->NumObjects());
	}
	printf("%d objects: %.2f ms a click, %.2f ms a rectangle round them all\n", (int32)uiNumObjects, iClicks / 20000.0f, iRectangles / 20000.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_SELECT_REPORT set, prints a frame's time with 1,024 objects
// and none of them selected, and with all, drawn by each renderer, and a
// click's and a rectangle's (TestSculptSelectReportClicks).
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSelectReport(void)
{
	size	uiRenderer;

	if (getenv("SCULPT_SELECT_REPORT") == NULL)
	{
		return;
	}
	for (uiRenderer = 0; uiRenderer < 2; uiRenderer++)
	{
		ObjectsInit();
		{
			Ptr<CWinRefWindowFactory>	pFactory;
			Ptr<CWindow>				pWindow;
			Ptr<CFontColours>			pFontColours;
			Ptr<CWindowTheme>			pTheme;
			Ptr<CSculptPage>			pPage;
			SDialogLook					sLook;
			STestSculptSelectFrames		sTest;

			memset(&sTest, 0, sizeof(sTest));
			pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptSelectFramesTick, &sTest);
			AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
			pPage = SculptTestPage(pWindow, &sLook, pFontColours, uiRenderer == 1);
			SculptTestOneView(pPage);
			sTest.pcPage = &pPage;
			pWindow->SetContainer(pPage);
			pWindow->Layout();
			TestSculptSelectGrid(pPage, 32);
			pWindow->Show();
			AssertSize(1024, pPage->GetSelection()->NumObjects());
			printf("%-11s 1024 objects: %.1f ms a frame with none selected, %.1f ms with all\n", (uiRenderer == 1) ? "Vulkan" : "rasteriser", sTest.aiFrames[0] / 20000.0f, sTest.aiFrames[1] / 20000.0f);
			TestSculptSelectReportClicks(pPage);
			fflush(stdout);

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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSelect(void)
{
	BeginTests();

	TestSculptSelectInView();
	TestSculptSelectWorkedOn();
	TestSculptSelectReport();

	TestStatistics();
}

