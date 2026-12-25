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
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "BaseLib/Numbers.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_TRANSFORM_DEGREES	(N_PI / 180.0f)


//////////////////////////////////////////////////////////////////////////
//
// Never ticked: the window is laid out, not shown.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptTransformNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// uiBoxes boxes of one CSculptObject, a half their size, two units apart
// along x from the middle on, seen from the front with nothing selected.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptTransformBoxes(Ptr<CSculptPage> pPage, size uiBoxes)
{
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sScale;
	size					i;

	pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
	sScale.Init(0.5f, 0.5f, 0.5f);
	for (i = 0; i < uiBoxes; i++)
	{
		pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
		sPosition.Init((float32)i * 2.0f, 0.0f, 0.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, &sScale);
	}
	pPage->GetBaker()->BakeFine();
	pPage->SelectNone();
	SculptTestViewFront(pPage);
	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
}


static void TestSculptTransformSelect(Ptr<CSculptPage> pPage, int32 iFirst, int32 iSecond)
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OTMalloc<CSculptSelection>();
	pSelection->Add(pPage->GetScene()->GetObjectAt(iFirst));
	if (iSecond >= 0)
	{
		pSelection->Add(pPage->GetScene()->GetObjectAt(iSecond));
	}
	pPage->Select(pSelection);
}


//An object given a place of nine numbers and a pivot of six, its rotations in degrees.
static void TestSculptTransformPlace(Ptr<CSculptPage> pPage, int32 iObject, const float32* afPlace)
{
	SSculptPlace	sPlace;
	float32			fTurn;

	fTurn = TEST_TRANSFORM_DEGREES;
	sPlace.sPosition.Init(afPlace[0], afPlace[1], afPlace[2]);
	sPlace.sRotation.Init(afPlace[3] * fTurn, afPlace[4] * fTurn, afPlace[5] * fTurn);
	sPlace.sScale.Init(afPlace[6], afPlace[7], afPlace[8]);
	sPlace.sPivotPosition.Init(afPlace[9], afPlace[10], afPlace[11]);
	sPlace.sPivotRotation.Init(afPlace[12] * fTurn, afPlace[13] * fTurn, afPlace[14] * fTurn);
	pPage->ApplyPlace(pPage->GetScene()->GetObjectAt(iObject), &sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Four points of an object in the world, its middle and one along each of
// its axes, which are where it is whatever way it got there.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptTransformPoints(Ptr<CSculptInstance> pObject, SFloat32Vec3* asPoints)
{
	SFloat4x4		sWorld;
	SFloat32Vec3	sPoint;
	int32			i;

	CSculptBuilder::WorldMatrix(&pObject, &sWorld);
	for (i = 0; i < 4; i++)
	{
		sPoint.Init((i == 1) ? 1.0f : 0.0f, (i == 2) ? 1.0f : 0.0f, (i == 3) ? 1.0f : 0.0f);
		Float32Vec3TransformCoord(&asPoints[i], &sPoint, &sWorld);
	}
}


static SFloat32Vec3 TestSculptTransformPivot(Ptr<CSculptInstance> pObject)
{
	SFloat4x4		sWorld;
	SFloat32Vec3	sPivot;

	CSculptBuilder::WorldMatrix(&pObject, &sWorld);
	Float32Vec3TransformCoord(&sPivot, &pObject->msPivotPosition, &sWorld);
	return sPivot;
}


static SSculptTransformBy TestSculptTransformBy(ESculptAxes eAxes, ESculptCentre eCentre, SFloat32Vec3 sMiddle, bool bPivot)
{
	SSculptTransformBy	sBy;

	sBy.eAxes = eAxes;
	sBy.eCentre = eCentre;
	sBy.sMiddle = sMiddle;
	sBy.bPivot = bPivot;
	return sBy;
}


//////////////////////////////////////////////////////////////////////////
//
// Every point of an object goes where the move, the turn or the scale says,
// under nothing, under a parent turned and scaled, and under one that
// mirrors; about its pivot, moved and turned, and about a middle; and
// comes back.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTransformPlaces(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSculptTransform>		pTransform;
		SSculptTransformBy			sBy;
		SSculptMoved				sLast;
		SSculptPlace				sWas;
		SSculptPlace				sNow;
		SFloat32Vec3				asWas[4];
		SFloat32Vec3				asNow[4];
		SFloat32Vec3				asAxes[3];
		SFloat32Vec3				sMiddle;
		SFloat32Vec3				sPivot;
		SFloat32Vec3				sCentre;
		SFloat32Vec3				sAmount;
		SFloat32Vec3				sFrom;
		SFloat32Vec3				sTo;
		SFloat32Vec3				sAxis;
		SFloat32Vec3				sRotation;
		SFloat4x4					sTurn;
		float32						fRadians;
		int32						iParent;
		int32						iAxis;
		int32						iBy;
		int32						i;
		int32						j;
		//No parent but one of nothing, one turned and scaled, and one that mirrors as well.
		const float32				aafParents[3][15] = { { 0, 0, 0, 0, 0, 0, 1, 1, 1 }, { 1, 2, 3, 20, 50, -70, 2, 2, 2 }, { -1, 0, 2, 40, -30, 10, -0.5f, 0.5f, 0.5f } };
		const float32				afPlace[15] = { 0.5f, 1, -1, 30, -20, 65, 0.5f, 1.5f, 1, 0.4f, -0.3f, 0.8f, 15, 25, -35 };

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptTransformNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptTransformBoxes(pPage, 3);
		pObject = pPage->GetScene()->GetObjectAt(1);
		pPage->Link(pObject, pPage->GetScene()->GetObjectAt(0));
		TestSculptTransformSelect(pPage, 1, -1);
		sMiddle.Init(2.0f, -1.0f, 0.5f);
		fRadians = 0.7f;
		for (iParent = 0; iParent < 3; iParent++)
		{
			TestSculptTransformPlace(pPage, 0, aafParents[iParent]);
			TestSculptTransformPlace(pPage, 1, afPlace);
			sWas.Get(&pObject);
			TestSculptTransformPoints(pObject, asWas);
			sPivot = TestSculptTransformPivot(pObject);
			for (iBy = 0; iBy < 4; iBy++)
			{
				sBy = TestSculptTransformBy((iBy % 2 == 0) ? SA_World : SA_Local, (iBy < 2) ? SC_Pivot : SC_Selection, sMiddle, false);
				sCentre = (iBy < 2) ? sPivot : sMiddle;
				pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
				AssertSize(1, pTransform->NumObjects());
				sLast.Describe(&pObject, false);
				sFrom = sLast.sPivot;
				sLast.GetAxes(asAxes);
				AssertFloat3(sPivot, &sFrom, 4);
				if (sBy.eAxes == SA_World)
				{
					asAxes[0].Init(1.0f, 0.0f, 0.0f);
					asAxes[1].Init(0.0f, 1.0f, 0.0f);
					asAxes[2].Init(0.0f, 0.0f, 1.0f);
				}

				sAmount.Init(1.0f, -2.0f, 0.5f);
				pTransform->Move(&pPage, &sAmount);
				TestSculptTransformPoints(pObject, asNow);
				for (i = 0; i < 4; i++)
				{
					sTo = asWas[i] + asAxes[0] * 1.0f - asAxes[1] * 2.0f + asAxes[2] * 0.5f;
					AssertFloat3(sTo, &asNow[i], 4);
				}

				//By each of the axes, and about one of the world's that's no axis.
				for (iAxis = -1; iAxis < 3; iAxis++)
				{
					sAxis.Init(0.6f, 0.0f, 0.8f);
					pTransform->Turn(&pPage, iAxis, &sAxis, fRadians);
					sAxis = (iAxis < 0) ? sAxis : asAxes[iAxis];
					Float4x4RotationVector(&sTurn, &sAxis, fRadians);
					TestSculptTransformPoints(pObject, asNow);
					for (i = 0; i < 4; i++)
					{
						sFrom = asWas[i] - sCentre;
						Float32Vec3TransformNormal(&sTo, &sFrom, &sTurn);
						sTo += sCentre;
						AssertFloat3(sTo, &asNow[i], 4);
					}
				}

				//The three alike: every point's further from the middle.
				sAmount.Init(1.5f, 1.5f, 1.5f);
				pTransform->Scale(&pPage, &sAmount);
				TestSculptTransformPoints(pObject, asNow);
				for (i = 0; i < 4; i++)
				{
					sTo = sCentre + (asWas[i] - sCentre) * 1.5f;
					AssertFloat3(sTo, &asNow[i], 4);
				}

				//None of it was a step, and it all goes back.
				pTransform->Restore(&pPage);
				sNow.Get(&pObject);
				AssertTrue(sNow.IsSame(&sWas));
				AssertTrue(pTransform->MakeEdit().IsNull());
			}
		}

		//One axis of its own is scaled alone, about the pivot, when the pivot isn't turned.
		sWas.sPivotRotation.Init(0.0f, 0.0f, 0.0f);
		pPage->ApplyPlace(pObject, &sWas);
		TestSculptTransformPoints(pObject, asWas);
		sBy = TestSculptTransformBy(SA_Local, SC_Pivot, sMiddle, false);
		pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
		sAmount.Init(1.0f, 2.0f, 1.0f);
		pTransform->Scale(&pPage, &sAmount);
		sPivot.Init(0.5f, 3.0f, 1.0f);
		AssertFloat3(sPivot, &pObject->msScale, 4);
		sPivot = TestSculptTransformPivot(pObject);
		TestSculptTransformPoints(pObject, asNow);
		sTo = asWas[0] + (asWas[1] - asWas[0]) * sWas.sPivotPosition.x + (asWas[2] - asWas[0]) * sWas.sPivotPosition.y + (asWas[3] - asWas[0]) * sWas.sPivotPosition.z;
		AssertFloat3(sTo, &sPivot, 4);
		pTransform->Restore(&pPage);

		//Its numbers in the world, set and read, one at a time.
		sBy = TestSculptTransformBy(SA_World, SC_Pivot, sMiddle, false);
		for (iParent = 0; iParent < 3; iParent++)
		{
			TestSculptTransformPlace(pPage, 0, aafParents[iParent]);
			TestSculptTransformPlace(pPage, 1, afPlace);
			sPivot = TestSculptTransformPivot(pObject);
			pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
			pTransform->SetPosition(&pPage, 1, 7.0f);
			sTo = TestSculptTransformPivot(pObject);
			AssertFloat3(SFloat32Vec3(sPivot.x, 7.0f, sPivot.z), &sTo, 4);
			pTransform->Restore(&pPage);
			sLast.Describe(&pObject, false);
			sLast.GetNumbers(TG_Rotate, &sRotation);
			for (j = 0; j < 3; j++)
			{
				pTransform->SetRotation(&pPage, j, 0.3f);
				pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
				(&sRotation.x)[j] = 0.3f;
				sLast.Describe(&pObject, false);
				sLast.GetNumbers(TG_Rotate, &sTo);
				AssertFloat3(sRotation, &sTo, 3);
				sTo = TestSculptTransformPivot(pObject);
				AssertFloat3(sPivot, &sTo, 4);
			}
			pTransform->SetScale(&pPage, 2, 4.0f);
			AssertFloat(4.0f, pObject->msScale.z, 6);
			sTo = TestSculptTransformPivot(pObject);
			AssertFloat3(sPivot, &sTo, 4);
		}

		//Turned on past a quarter, and past a whole turn, an angle doesn't jump.
		pObject = pPage->GetScene()->GetObjectAt(2);
		TestSculptTransformSelect(pPage, 2, -1);
		pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
		pTransform->Turn(&pPage, 1, NULL, 170.0f * TEST_TRANSFORM_DEGREES);
		AssertFloat3(SFloat32Vec3(0.0f, 170.0f * TEST_TRANSFORM_DEGREES, 0.0f), &pObject->msRotation, 4);
		pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
		pTransform->Turn(&pPage, 1, NULL, 170.0f * TEST_TRANSFORM_DEGREES);
		AssertFloat3(SFloat32Vec3(0.0f, 340.0f * TEST_TRANSFORM_DEGREES, 0.0f), &pObject->msRotation, 4);
		pTransform = OTMalloc<CSculptTransform>(pPage->GetSelection(), &sBy);
		pTransform->Turn(&pPage, 1, NULL, 40.0f * TEST_TRANSFORM_DEGREES);
		AssertFloat3(SFloat32Vec3(0.0f, 380.0f * TEST_TRANSFORM_DEGREES, 0.0f), &pObject->msRotation, 4);

		pTransform = NULL;
		pObject = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pivot alone: it goes, the object stays, and both ways it's what the
// next turn is about.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTransformPivotOnly(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSculptHistory>			pHistory;
		SFloat32Vec3				asWas[4];
		SFloat32Vec3				asNow[4];
		SFloat32Vec3				sPivot;
		SFloat32Vec3				sNumbers;
		STransformGizmo				sGizmo;
		size						uiSteps;
		int32						i;
		const float32				afParent[15] = { 1, 2, 3, 20, 50, -70, 2, 2, 2 };
		const float32				afPlace[15] = { 0.5f, 1, -1, 30, -20, 65, 0.5f, 1.5f, 1 };

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptTransformNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptTransformBoxes(pPage, 2);
		pObject = pPage->GetScene()->GetObjectAt(1);
		pHistory = pPage->GetHistory();
		pPage->Link(pObject, pPage->GetScene()->GetObjectAt(0));
		TestSculptTransformPlace(pPage, 0, afParent);
		TestSculptTransformPlace(pPage, 1, afPlace);
		TestSculptTransformSelect(pPage, 1, -1);
		TestSculptTransformPoints(pObject, asWas);

		//The Hierarchy tab's button: the numbers are the pivot's, and set it.
		pPage->GetTabs()->Select(pPage->GetTabs()->GetTab(2));
		pPage->GetHierarchyPanel()->GetPivotOnlyButton()->GetClickEvent()->Call(&pPage->GetHierarchyPanel()->GetPivotOnlyButton());
		AssertTrue(pPage->IsPivotOnly());
		AssertTrue(pPage->GetHierarchyPanel()->GetPivotOnlyButton()->IsHighlighted());
		pPage->MoveCommand();
		AssertTrue(strncmp(pPage->GetHelp(), "Drag moves the pivot, and the object stays;", 43) == 0);
		uiSteps = pHistory->NumDone();
		pPage->SetTransformNumber(0, 5.0f);
		pPage->SetTransformNumber(1, 6.0f);
		pPage->SetTransformNumber(2, 7.0f);
		sPivot = TestSculptTransformPivot(pObject);
		AssertFloat3(SFloat32Vec3(5.0f, 6.0f, 7.0f), &sPivot, 3);
		AssertTrue(pPage->GetTransformNumbers(&sNumbers));
		AssertFloat3(SFloat32Vec3(5.0f, 6.0f, 7.0f), &sNumbers, 3);
		AssertString("Move Pivot", pHistory->GetUndoName());
		AssertSize(uiSteps + 1, pHistory->NumDone());
		pPage->RotateCommand();
		pPage->SetTransformNumber(0, 0.0f);
		pPage->SetTransformNumber(1, 0.0f);
		pPage->SetTransformNumber(2, 0.0f);
		AssertString("Rotate Pivot", pHistory->GetUndoName());
		TestSculptTransformPoints(pObject, asNow);
		for (i = 0; i < 4; i++)
		{
			AssertFloat3(asWas[i], &asNow[i], 6);
		}

		//Its axes are the world's now, which are what's its own.  Scaling does nothing to a pivot.
		pPage->SetTransformAxes(SA_Local);
		AssertTrue(pPage->GetGizmo(TG_Move, &sGizmo));
		AssertFloat3(SFloat32Vec3(5.0f, 6.0f, 7.0f), &sGizmo.sCentre, 3);
		AssertFloat3(SFloat32Vec3(1.0f, 0.0f, 0.0f), &sGizmo.asAxes[0], 4);
		AssertFloat3(SFloat32Vec3(0.0f, 1.0f, 0.0f), &sGizmo.asAxes[1], 4);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 1.0f), &sGizmo.asAxes[2], 4);
		pPage->ScaleCommand();
		AssertTrue(strncmp(pPage->GetHelp(), "A pivot has no size to scale;", 29) == 0);
		uiSteps = pHistory->NumDone();
		pPage->SetTransformNumber(0, 300.0f);
		AssertSize(uiSteps, pHistory->NumDone());

		//Another tab ends it, and the object turns about the pivot.
		pPage->GetTabs()->Select(pPage->GetTabs()->GetTab(1));
		AssertFalse(pPage->IsPivotOnly());
		AssertFalse(pPage->GetHierarchyPanel()->GetPivotOnlyButton()->IsHighlighted());
		AssertTrue(strncmp(pPage->GetHelp(), "Drag scales, with Shift clones;", 31) == 0);
		pPage->RotateCommand();
		pPage->SetTransformNumber(1, 90.0f);
		AssertString("Rotate", pHistory->GetUndoName());
		sPivot = TestSculptTransformPivot(pObject);
		AssertFloat3(SFloat32Vec3(5.0f, 6.0f, 7.0f), &sPivot, 3);
		TestSculptTransformPoints(pObject, asNow);
		for (i = 0; i < 4; i++)
		{
			AssertFloat(5.0f + (asWas[i].z - 7.0f), asNow[i].x, 3);
			AssertFloat(asWas[i].y, asNow[i].y, 3);
			AssertFloat(7.0f - (asWas[i].x - 5.0f), asNow[i].z, 3);
		}

		//Reset, the object staying, as a step; and nothing to do again.
		uiSteps = pHistory->NumDone();
		TestSculptTransformPoints(pObject, asWas);
		pPage->GetHierarchyPanel()->GetResetPivotButton()->GetClickEvent()->Call(&pPage->GetHierarchyPanel()->GetResetPivotButton());
		AssertString("Reset Pivot", pHistory->GetUndoName());
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pObject->msPivotPosition, 6);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pObject->msPivotRotation, 6);
		TestSculptTransformPoints(pObject, asNow);
		AssertFloat3(asWas[3], &asNow[3], 6);
		pPage->ResetPivot();
		AssertSize(uiSteps + 1, pHistory->NumDone());
		AssertTrue(pPage->Undo());
		sPivot = TestSculptTransformPivot(pObject);
		AssertFloat3(SFloat32Vec3(5.0f, 6.0f, 7.0f), &sPivot, 3);

		pHistory = NULL;
		pObject = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The gizmo dragged in the view.  Seen from the front the picture's right
// is x and its up is y.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 TestSculptTransformWhere(Ptr<CSculptPage> pPage, float32 x, float32 y, float32 z)
{
	SFloat32Vec3	sPoint;

	sPoint.Init(x, y, z);
	return SculptTestWhere(pPage, &sPoint);
}


//How long the gizmo's axes are, in the world, for one at a point.
static float32 TestSculptTransformArm(Ptr<CSculptPage> pPage, ETransformGizmo eKind)
{
	STransformGizmo		sGizmo;
	SRenderLinesView	sView;
	float32				fArm;

	AssertTrue(pPage->GetGizmo(eKind, &sGizmo));
	AssertTrue(pPage->GetView()->GetDraw()->GetLinesView(&sView));
	AssertTrue(sGizmo.GetArm(&sView, &fArm));
	return fArm;
}


static void TestSculptTransformHover(Ptr<CSculptPage> pPage, SInt32Vec2 sWhere)
{
	SComponentInputEvent	sEvent;

	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = sWhere.x;
	sEvent.y = sWhere.y;
	pPage->GetView()->MovementAction(&sEvent);
}


void TestSculptTransformDrags(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		CChars						szHelp;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptInstance>		pThird;
		Ptr<CSculptHistory>			pHistory;
		Ptr<CCommandSet>			pCommands;
		CSculptTransformTool*		pcTool;
		SComponentInputEvent		sEvent;
		SInt32Vec2					sFrom;
		SInt32Vec2					sTo;
		SFloat32Vec3				sMiddle;
		float32						fRadius;
		float32						fArm;
		size						uiSteps;
		size						i;
		const char*					aszKeys[][2] = { { "Q", "Edit.SelectObject" }, { "W", "Edit.Move" }, { "E", "Edit.Rotate" }, { "R", "Edit.Scale" } };

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptTransformNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		SculptTestOneView(pPage);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptTransformBoxes(pPage, 3);
		pFirst = pPage->GetScene()->GetObjectAt(0);
		pSecond = pPage->GetScene()->GetObjectAt(1);
		pThird = pPage->GetScene()->GetObjectAt(2);
		pHistory = pPage->GetHistory();
		pCommands = OTMalloc<CCommandSet>();
		pPage->AddCommands(pCommands);
		for (i = 0; i < 4; i++)
		{
			AssertTrue(pCommands->FindKeys(aszKeys[i][0], SCENE_VIEW_CONTEXT) == pCommands->Find(aszKeys[i][1]));
			AssertTrue(pCommands->FindKeys(aszKeys[i][0], NULL).IsNull());
			AssertTrue(pCommands->Run(aszKeys[i][1]));
			AssertTrue(pCommands->Find(aszKeys[i][1])->IsChecked());
			AssertFalse(pCommands->Find(aszKeys[(i + 1) % 4][1])->IsChecked());
		}

		//With nothing selected there's no gizmo, and a click selects as ever; the tool stays through a right click.
		AssertTrue(pCommands->Run("Edit.Move"));
		pcTool = dynamic_cast<CSculptTransformTool*>(&pPage->GetTool());
		AssertTrue(pcTool != NULL);
		sFrom = TestSculptTransformWhere(pPage, 0.0f, 0.1f, 0.0f);
		SculptTestDrag(pPage, sFrom, sFrom, false, false);
		AssertTrue(pPage->GetCurrent() == pFirst);
		memset(&sEvent, 0, sizeof(sEvent));
		pPage->GetView()->RightPressAction(&sEvent);
		pPage->GetView()->RightReleaseAction(&sEvent);
		AssertTrue(&pPage->GetTool() == pcTool);

		//The arrow the pointer's over is lit.
		fArm = TestSculptTransformArm(pPage, TG_Move);
		sFrom = TestSculptTransformWhere(pPage, 0.7f * fArm, 0.0f, 0.0f);
		TestSculptTransformHover(pPage, sFrom);
		AssertInt(TRANSFORM_GIZMO_X, pcTool->GetHot());
		TestSculptTransformHover(pPage, TestSculptTransformWhere(pPage, 0.0f, 0.7f * fArm, 0.0f));
		AssertInt(TRANSFORM_GIZMO_Y, pcTool->GetHot());
		TestSculptTransformHover(pPage, TestSculptTransformWhere(pPage, 0.0f, -3.0f * fArm, 0.0f));
		AssertInt(TRANSFORM_GIZMO_NONE, pcTool->GetHot());

		//Dragged along x and a little up it goes along x alone: one step.
		uiSteps = pHistory->NumDone();
		sTo = TestSculptTransformWhere(pPage, 0.7f * fArm + 1.0f, 0.3f, 0.0f);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertFloat3(SFloat32Vec3(1.0f, 0.0f, 0.0f), &pFirst->msPosition, 1);
		AssertFloat(0.0f, pFirst->msPosition.y, 6);
		AssertSize(uiSteps + 1, pHistory->NumDone());
		AssertString("Move", pHistory->GetUndoName());
		AssertTrue(pPage->Undo());
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 6);
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->Undo());

		//The corner between x and y goes along both.
		sFrom = TestSculptTransformWhere(pPage, 0.35f * fArm, 0.35f * fArm, 0.0f);
		sTo = TestSculptTransformWhere(pPage, 0.35f * fArm - 1.0f, 0.35f * fArm + 1.0f, 0.0f);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertFloat3(SFloat32Vec3(-1.0f, 1.0f, 0.0f), &pFirst->msPosition, 1);
		AssertTrue(pPage->Undo());

		//A right click part way puts it back, and is no step.
		uiSteps = pHistory->NumSteps();
		sEvent.x = sFrom.x;
		sEvent.y = sFrom.y;
		pPage->GetView()->PressAction(&sEvent);
		sEvent.x = sTo.x;
		sEvent.y = sTo.y;
		pPage->GetView()->MovementAction(&sEvent);
		AssertFloat(-1.0f, pFirst->msPosition.x, 1);
		szHelp.Fake(pPage->GetHelp());
		AssertTrue(szHelp.StartsWith("Let go to leave it so; right click puts it back."));
		pPage->GetView()->RightPressAction(&sEvent);
		szHelp.Fake(pPage->GetHelp());
		AssertTrue(szHelp.StartsWith("Drag moves"));
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 6);
		pPage->GetView()->RightReleaseAction(&sEvent);
		pPage->GetView()->MovementAction(&sEvent);
		pPage->GetView()->ReleaseAction(&sEvent);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 6);
		AssertSize(uiSteps, pHistory->NumSteps());
		AssertTrue(&pPage->GetTool() == pcTool);

		//Something else puts it back part way, the button still down: the rest of the drag does nothing.
		sEvent.x = sFrom.x;
		sEvent.y = sFrom.y;
		pPage->GetView()->PressAction(&sEvent);
		sEvent.x = sTo.x;
		sEvent.y = sTo.y;
		pPage->GetView()->MovementAction(&sEvent);
		AssertFloat(-1.0f, pFirst->msPosition.x, 1);
		pPage->SetTransformAxes(pPage->GetTransformAxes());
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 6);
		sEvent.x += 20;
		pPage->GetView()->MovementAction(&sEvent);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 6);
		pPage->GetView()->ReleaseAction(&sEvent);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 6);
		AssertSize(uiSteps, pHistory->NumSteps());
		AssertTrue(pPage->GetCurrent() == pFirst);

		//Another object dragged is selected and goes, by the part used last: the corner between x and y.
		uiSteps = pHistory->NumDone();
		sFrom = TestSculptTransformWhere(pPage, 2.0f, 0.1f, 0.0f);
		sTo = TestSculptTransformWhere(pPage, 2.0f, 1.1f, 0.0f);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertTrue(pPage->GetCurrent() == pSecond);
		AssertSize(1, pPage->GetSelection()->NumObjects());
		AssertFloat3(SFloat32Vec3(2.0f, 1.0f, 0.0f), &pSecond->msPosition, 1);
		AssertSize(uiSteps + 2, pHistory->NumDone());
		AssertTrue(pPage->Undo(true));
		AssertFloat3(SFloat32Vec3(2.0f, 0.0f, 0.0f), &pSecond->msPosition, 6);

		//A drag from where nothing is selects what's inside it.
		sFrom = TestSculptTransformWhere(pPage, -1.0f, -1.5f, 0.0f);
		sTo = TestSculptTransformWhere(pPage, 2.8f, 1.5f, 0.0f);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertSize(2, pPage->GetSelection()->NumObjects());

		//Two selected have it at their middle, and both go.
		AssertInt(SC_Selection, pPage->GetTransformCentre());
		AssertTrue(pPage->GetFocus(&sMiddle, &fRadius));
		sFrom = TestSculptTransformWhere(pPage, sMiddle.x, sMiddle.y + 0.7f * fArm, 0.0f);
		sTo = TestSculptTransformWhere(pPage, sMiddle.x, sMiddle.y + 0.7f * fArm + 1.0f, 0.0f);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertFloat3(SFloat32Vec3(0.0f, 1.0f, 0.0f), &pFirst->msPosition, 1);
		AssertFloat3(SFloat32Vec3(2.0f, 1.0f, 0.0f), &pSecond->msPosition, 1);
		AssertTrue(pPage->Undo());

		//Locked, a drag from anywhere is of them.
		pPage->SetSelectionLocked(true);
		sFrom = TestSculptTransformWhere(pPage, -1.0f, -1.5f, 0.0f);
		sTo = TestSculptTransformWhere(pPage, -1.0f, -0.5f, 0.0f);
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertFloat3(SFloat32Vec3(0.0f, 1.0f, 0.0f), &pFirst->msPosition, 1);
		AssertTrue(pPage->Undo());
		pPage->SetSelectionLocked(false);

		//Turned about their middle by the outer ring, a quarter: dragged up at its right, from z towards the eye.
		AssertTrue(pCommands->Run("Edit.Rotate"));
		sFrom = TestSculptTransformWhere(pPage, sMiddle.x + 1.15f * TestSculptTransformArm(pPage, TG_Rotate), sMiddle.y, sMiddle.z);
		sTo = sFrom;
		sTo.y -= 126;
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertString("Rotate", pHistory->GetUndoName());
		AssertFloat(sMiddle.x + sMiddle.y, pFirst->msPosition.x, 1);
		AssertFloat(sMiddle.y - 1.0f, pFirst->msPosition.y, 1);
		AssertFloat(sMiddle.y + 1.0f, pSecond->msPosition.y, 1);
		AssertFloat(N_PI * 0.5f, pFirst->msRotation.z, 1);
		AssertTrue(pPage->Undo());

		//Each about its own pivot: neither goes anywhere.
		pPage->SetTransformCentre(SC_Pivot);
		fArm = TestSculptTransformArm(pPage, TG_Rotate);
		sFrom = TestSculptTransformWhere(pPage, 2.0f + 1.15f * fArm, 0.0f, 0.0f);
		sTo = sFrom;
		sTo.y -= 126;
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertFloat3(SFloat32Vec3(2.0f, 0.0f, 0.0f), &pSecond->msPosition, 5);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pFirst->msPosition, 5);
		AssertFloat(N_PI * 0.5f, pFirst->msRotation.z, 1);
		AssertFloat(N_PI * 0.5f, pSecond->msRotation.z, 1);

		//Turned, its own x is up the picture: Scale's is there, and it alone gets longer.
		AssertTrue(pCommands->Run("Edit.Scale"));
		pPage->SetTransformAxes(SA_Local);
		TestSculptTransformSelect(pPage, 1, -1);
		sFrom = TestSculptTransformWhere(pPage, 2.0f, fArm * 0.8f, 0.0f);
		sTo = sFrom;
		sTo.y -= 80;
		SculptTestDrag(pPage, sFrom, sTo, false, false);
		AssertString("Scale", pHistory->GetUndoName());
		AssertFloat3(SFloat32Vec3(1.0f, 0.5f, 0.5f), &pSecond->msScale, 2);
		AssertFloat3(SFloat32Vec3(0.5f, 0.5f, 0.5f), &pFirst->msScale, 5);

		//One under another, both selected: it goes with it, once.
		pPage->Link(pThird, pFirst);
		pPage->SetTransformAxes(SA_World);
		TestSculptTransformSelect(pPage, 0, 2);
		sMiddle = TestSculptTransformPivot(pThird);
		AssertTrue(pCommands->Run("Edit.Move"));
		pPage->SetTransformNumber(1, 3.0f);
		AssertFloat(3.0f, pFirst->msPosition.y, 4);
		sMiddle.y += 3.0f;
		AssertFloat3(sMiddle, &(sMiddle = TestSculptTransformPivot(pThird)), 4);

		//Undone part way through a drag, the drag is dropped.
		sEvent.x = sFrom.x;
		pPage->SelectNone();
		TestSculptTransformSelect(pPage, 1, -1);
		fArm = TestSculptTransformArm(pPage, TG_Move);
		sFrom = TestSculptTransformWhere(pPage, 2.0f + 0.7f * fArm, 0.0f, 0.0f);
		sEvent.x = sFrom.x;
		sEvent.y = sFrom.y;
		pPage->GetView()->PressAction(&sEvent);
		sEvent.x += 50;
		pPage->GetView()->MovementAction(&sEvent);
		AssertTrue(pSecond->msPosition.x > 2.1f);
		AssertTrue(pPage->Undo());
		AssertFloat(2.0f, pSecond->msPosition.x, 5);

		pCommands = NULL;
		pHistory = NULL;
		pFirst = NULL;
		pSecond = NULL;
		pThird = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The status bar's numbers and lists.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptTransformNumbers(Ptr<CSculptPage> pPage, float64 x, float64 y, float64 z)
{
	pPage->GetStatusBar()->Refresh();
	AssertDouble(x, pPage->GetStatusBar()->GetNumber(0)->GetValue(), 3);
	AssertDouble(y, pPage->GetStatusBar()->GetNumber(1)->GetValue(), 3);
	AssertDouble(z, pPage->GetStatusBar()->GetNumber(2)->GetValue(), 3);
}


static void TestSculptTransformType(Ptr<CSculptPage> pPage, int32 iAxis, const char* szNumber)
{
	Ptr<CNumberField>	pNumber;

	pNumber = pPage->GetStatusBar()->GetNumber(iAxis);
	pNumber->BeginEdit();
	pNumber->GetEdit()->SetText(szNumber);
	pNumber->EndEdit(true);
}


void TestSculptTransformStatusBar(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptStatusBar>		pBar;
		Ptr<CNumberField>			pNumber;
		Ptr<CSculptHistory>			pHistory;
		size						uiSteps;
		int							x;
		int							y;

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptTransformNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptTransformBoxes(pPage, 2);
		pFirst = pPage->GetScene()->GetObjectAt(0);
		pSecond = pPage->GetScene()->GetObjectAt(1);
		pBar = pPage->GetStatusBar();
		pHistory = pPage->GetHistory();
		AssertTrue(pBar->GetPosition().y > pPage->GetView()->GetPosition().y + pPage->GetView()->GetActualSize().y);
		TestSculptTransformNumbers(pPage, 0.0, 0.0, 0.0);
		TestSculptTransformType(pPage, 0, "4");  //Of nothing.
		TestSculptTransformNumbers(pPage, 0.0, 0.0, 0.0);

		//The one selected last's, and typed each selected one's.  They're shown when the posted refresh runs.
		TestSculptTransformSelect(pPage, 0, 1);
		pWindow->RunPosted();
		AssertDouble(2.0, pBar->GetNumber(0)->GetValue(), 3);
		uiSteps = pHistory->NumDone();
		TestSculptTransformType(pPage, 1, "1.5");
		AssertFloat3(SFloat32Vec3(0.0f, 1.5f, 0.0f), &pFirst->msPosition, 5);
		AssertFloat3(SFloat32Vec3(2.0f, 1.5f, 0.0f), &pSecond->msPosition, 5);
		AssertSize(uiSteps + 1, pHistory->NumDone());
		TestSculptTransformNumbers(pPage, 2.0, 1.5, 0.0);

		//Degrees, and percent, by the tool.
		pPage->RotateCommand();
		TestSculptTransformNumbers(pPage, 0.0, 0.0, 0.0);
		TestSculptTransformType(pPage, 1, "120");
		AssertFloat(120.0f * TEST_TRANSFORM_DEGREES, pFirst->msRotation.y, 4);
		TestSculptTransformNumbers(pPage, 0.0, 120.0, 0.0);
		pPage->ScaleCommand();
		TestSculptTransformNumbers(pPage, 50.0, 50.0, 50.0);
		TestSculptTransformType(pPage, 2, "200");
		AssertFloat3(SFloat32Vec3(0.5f, 0.5f, 2.0f), &pSecond->msScale, 5);
		TestSculptTransformType(pPage, 2, "0");
		AssertTrue(pSecond->msScale.z > 0.0f);
		pPage->SelectCommand();
		TestSculptTransformNumbers(pPage, 2.0, 1.5, 0.0);

		//Along its own axes: how much further.  Its x, turned 120 degrees about y, is (-0.5, 0, -0.866).
		TestSculptTransformSelect(pPage, 1, -1);
		pPage->SetTransformAxes(SA_Local);
		TestSculptTransformNumbers(pPage, 0.0, 0.0, 0.0);
		TestSculptTransformType(pPage, 0, "2");
		AssertFloat3(SFloat32Vec3(1.0f, 1.5f, -1.732f), &pSecond->msPosition, 3);
		TestSculptTransformNumbers(pPage, 0.0, 0.0, 0.0);
		TestSculptTransformType(pPage, 0, "-2");
		AssertFloat3(SFloat32Vec3(2.0f, 1.5f, 0.0f), &pSecond->msPosition, 4);
		pBar->Refresh();

		//Dragged, it goes as far as the number says, once, through whatever refreshes come, in one step; then it's 0 again.
		pNumber = pBar->GetNumber(0);
		pHistory->Clear();
		x = pNumber->GetPosition().x + 5;
		y = pNumber->GetPosition().y + 5;
		pNumber->ActivateComponent(x, y);
		pNumber->ContDragSelect(x + 50, y);
		pBar->Refresh();
		pNumber->ContDragSelect(x + 100, y);
		pBar->Refresh();
		AssertDouble(1.0, pNumber->GetValue(), 3);
		AssertFloat3(SFloat32Vec3(1.5f, 1.5f, -0.866f), &pSecond->msPosition, 3);
		pNumber->StopDragSelect(x + 100, y);
		AssertSize(1, pHistory->NumDone());
		TestSculptTransformNumbers(pPage, 0.0, 0.0, 0.0);
		AssertTrue(pPage->Undo());
		AssertFloat3(SFloat32Vec3(2.0f, 1.5f, 0.0f), &pSecond->msPosition, 4);

		pNumber = NULL;
		pBar = NULL;
		pHistory = NULL;
		pFirst = NULL;
		pSecond = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// SCULPT_TRANSFORM_PICTURE=start saves the window with each of the three
// gizmos on a turned box, to look at: start0.png to start2.png.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTransformPictures(void)
{
	if (getenv("SCULPT_TRANSFORM_PICTURE") == NULL)
	{
		return;
	}
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CCommandSet>			pCommands;
		SDialogLook					sLook;
		STurntable					sView;
		char						szFile[512];
		int32						i;
		const float32				afPlace[15] = { 0, 0.5f, 0, 0, 30, 0, 1, 1, 1 };

		pWindow = SculptTestWindow(pFactory, 1280, 720, TestSculptTransformNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pCommands = OTMalloc<CCommandSet>();
		pPage->AddCommands(pCommands);
		pPage->KeysChanged();
		pWindow->Layout();
		TestSculptTransformBoxes(pPage, 2);
		TestSculptTransformPlace(pPage, 0, afPlace);
		TestSculptTransformSelect(pPage, 0, -1);
		pPage->GetView()->GetDraw()->SetGridShown(true);
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.fYaw = 0.5f;
		sView.fPitch = 0.4f;
		sView.fDistance = 6.0f;
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetTabs()->Select(pPage->GetTabs()->GetTab(2));
		for (i = 0; i < 3; i++)
		{
			pPage->SetTransformAxes((i == 0) ? SA_World : SA_Local);
			pPage->SetTool(OTMalloc<CSculptTransformTool>((ETransformGizmo)i));
			pWindow->RunPosted();
			pWindow->Show();
			snprintf(szFile, sizeof(szFile), "%s%d.png", getenv("SCULPT_TRANSFORM_PICTURE"), i);
			AssertTrue(SavePNG(pWindow->GetCanvas()->ReadPixels(), szFile));
		}
		pCommands = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A thousand objects moved: how long one movement of the pointer takes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTransformMany(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptTransform>		pTransform;
		STransformGizmo				sGizmo;
		SFloat32Vec3				sDistances;
		CTimer						cTimer;
		float64						fMade;
		float64						fMoved;
		float64						fGizmo;

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptTransformNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptTransformBoxes(pPage, 1000);
		pPage->SelectAll();
		cTimer.Init();
		pTransform = pPage->MakeTransform();
		cTimer.Update();
		fMade = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		sDistances.Init(0.0f, 1.0f, 0.0f);
		pTransform->Move(&pPage, &sDistances);
		cTimer.Update();
		fMoved = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		AssertTrue(pPage->GetGizmo(TG_Move, &sGizmo));
		cTimer.Update();
		fGizmo = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		cTimer.Kill();
		AssertSize(1000, pTransform->NumObjects());
		AssertFloat(1.0f, pPage->GetScene()->GetObjectAt(999)->msPosition.y, 5);
		if (getenv("SCULPT_TRANSFORM_REPORT") != NULL)
		{
			printf("1000 objects: transform made %.2f ms, moved %.2f ms, gizmo %.2f ms\n", fMade, fMoved, fGizmo);
		}

		pTransform = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTransform(void)
{
	BeginTests();

	TestSculptTransformPlaces();
	TestSculptTransformPivotOnly();
	TestSculptTransformDrags();
	TestSculptTransformStatusBar();
	TestSculptTransformPictures();
	TestSculptTransformMany();

	TestStatistics();
}

