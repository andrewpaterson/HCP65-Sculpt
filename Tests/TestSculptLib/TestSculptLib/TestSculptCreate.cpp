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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptCreateTool.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


static bool TestSculptCreateNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A box a unit each way of a new CSculptObject, its base's middle at x,
// y, z from its parent.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptCreateBox(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pParent, float32 x, float32 y, float32 z)
{
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	SFloat32Vec3			sPosition;

	pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
	pInstance = pPage->AddObject(NULL, pObject, pParent);
	sPosition.Init(x, y, z);
	pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// The page starts with an empty scene, which is drawn, saved and opened;
// File's New makes one of a scene that isn't, and it has no undo.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateEmpty(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptEmpty";
	char		szFile[] = "Output" _FS_ "SculptEmpty" _FS_ "Empty.DRG";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		CChars						szStatus;
		ESculptOpen					eOpen;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		AssertSize(0, pPage->GetScene()->NumObjects());
		AssertSize(0, pPage->GetScene()->mpMaterials->NumElements());
		AssertSize(0, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->GetCurrent().IsNull());
		AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
		AssertFalse(pPage->IsBaking());
		AssertFalse(pPage->IsChanged());
		AssertFalse(pPage->Undo());
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPage->GetView()->GetDraw()->ZoomExtents();
		pPage->DeleteCommand();
		pPage->Clear();
		pPage->SelectAll();
		AssertFalse(pPage->Undo(true));
		szStatus.Init();
		pPage->MakeStatus(&szStatus, false);
		AssertString("Sculpt: 0 objects", szStatus.Text());
		szStatus.Kill();
		AssertTrue(pPage->Save(szFile));

		//Of one with something in it.
		pPage->NewScene(1);
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertTrue(pPage->GetCurrent() == pPage->GetScene()->GetObjectAt(0));
		eOpen = SOP_None;
		AssertTrue(pPage->Open(szFile, &eOpen));
		AssertInt(SOP_Opened, eOpen);
		AssertSize(0, pPage->GetScene()->NumObjects());
		TestSculptCreateBox(pPage, NULL, 0, 0, 0);
		AssertTrue(pPage->IsChanged());
		pPage->NewScene(SCULPT_EMPTY_SCENE);
		AssertSize(0, pPage->GetScene()->NumObjects());
		AssertSize(0, pPage->GetBuilder()->NumPlaced());
		AssertFalse(pPage->IsChanged());
		AssertFalse(pPage->Undo());

		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Delete takes every selected object away as one step.  A child
// of one that isn't selected stays where it is, in the world; a chain of
// them goes whole.  Undone, each is where it was in the list, under its
// parent, and selected.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateDelete(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CCommandSet>			pCommands;
		Ptr<CSculptInstance>		apObjects[6];
		Ptr<CSculptSelection>		pSelection;
		SDialogLook					sLook;
		SFloat4x4					sWorld;
		size						uiSteps;
		size						i;
		size						k;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pCommands = OTMalloc<CCommandSet>();
		pPage->AddCommands(pCommands);
		AssertTrue(pCommands->FindKeys("Delete", SCENE_VIEW_CONTEXT) == pCommands->Find("Edit.Delete"));
		AssertTrue(pCommands->FindKeys("Delete", NULL).IsNull());  //Elsewhere it's a text field's, or the node editor's.

		//0; 1, with 2 under it, and 3 under that; 4 under 0; 5.
		apObjects[0] = TestSculptCreateBox(pPage, NULL, 1, 0, 0);
		apObjects[1] = TestSculptCreateBox(pPage, NULL, 10, 0, 0);
		apObjects[2] = TestSculptCreateBox(pPage, apObjects[1], 0, 2, 0);
		apObjects[3] = TestSculptCreateBox(pPage, apObjects[2], 0, 0, 3);
		apObjects[4] = TestSculptCreateBox(pPage, apObjects[0], 0, 0, 5);
		apObjects[5] = TestSculptCreateBox(pPage, NULL, 20, 0, 0);
		pSelection = OTMalloc<CSculptSelection>();
		pSelection->Add(apObjects[2]);
		pSelection->Add(apObjects[0]);
		pSelection->Add(apObjects[1]);
		AssertTrue(pPage->Select(pSelection));
		AssertTrue(pPage->GetCurrent() == apObjects[1]);

		uiSteps = pPage->GetHistory()->NumDone();
		pPage->DeleteCommand();
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		for (k = 0; k < 2; k++)
		{
			AssertSize(3, pPage->GetScene()->NumObjects());
			AssertSize(3, pPage->GetBuilder()->NumPlaced());
			AssertTrue(pPage->GetScene()->GetObjectAt(0) == apObjects[3]);
			AssertTrue(pPage->GetScene()->GetObjectAt(1) == apObjects[4]);
			AssertTrue(pPage->GetScene()->GetObjectAt(2) == apObjects[5]);
			AssertSize(0, pPage->GetSelection()->NumObjects());
			AssertTrue(pPage->GetCurrent().IsNull());
			AssertTrue(apObjects[3]->mpParent.IsNull());
			AssertTrue(apObjects[4]->mpParent.IsNull());
			AssertFloat3(SFloat32Vec3(10, 2, 3), &apObjects[3]->msPosition, 4);
			AssertFloat3(SFloat32Vec3(1, 0, 5), &apObjects[4]->msPosition, 4);

			AssertTrue(pPage->Undo());
			AssertSize(6, pPage->GetScene()->NumObjects());
			for (i = 0; i < 6; i++)
			{
				AssertTrue(pPage->GetScene()->GetObjectAt(i) == apObjects[i]);
			}
			AssertTrue(apObjects[2]->mpParent == apObjects[1]);
			AssertTrue(apObjects[3]->mpParent == apObjects[2]);
			AssertTrue(apObjects[4]->mpParent == apObjects[0]);
			AssertFloat3(SFloat32Vec3(0, 0, 3), &apObjects[3]->msPosition, 4);
			CSculptBuilder::WorldMatrix(&apObjects[3], &sWorld);
			AssertFloat(10, sWorld.pos.x, 4);
			AssertFloat(2, sWorld.pos.y, 4);
			AssertFloat(3, sWorld.pos.z, 4);
			AssertSize(3, pPage->GetSelection()->NumObjects());
			AssertTrue(pPage->GetCurrent() == apObjects[1]);
			AssertTrue(pPage->Redo());
		}

		//With nothing selected there's nothing to delete, and no step.
		uiSteps = pPage->GetHistory()->NumDone();
		pPage->DeleteCommand();
		AssertSize(uiSteps, pPage->GetHistory()->NumDone());
		pPage->SelectAll();
		pPage->DeleteCommand();
		AssertSize(0, pPage->GetScene()->NumObjects());
		AssertSize(0, pPage->GetBuilder()->NumBuilt());

		for (i = 0; i < 6; i++)
		{
			apObjects[i] = NULL;
		}
		pSelection = NULL;
		pCommands = NULL;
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
// The mouse at the point x, y, z of the scene, in the view: 'P' the left
// button pressed there, 'M' the pointer moved to it, 'R' the left button
// let go, 'X' a right click.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptCreateMouse(Ptr<CSculptPage> pPage, char cDo, float32 x, float32 y, float32 z, bool bControl = false)
{
	SComponentInputEvent	sEvent;
	SFloat32Vec3			sPoint;
	SInt32Vec2				sWhere;

	sPoint.Init(x, y, z);
	sWhere = SculptTestWhere(pPage, &sPoint);
	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = sWhere.x;
	sEvent.y = sWhere.y;
	sEvent.bControl = bControl;
	switch (cDo)
	{
	case 'P':
		pPage->GetView()->PressAction(&sEvent);
		break;
	case 'M':
		pPage->GetView()->MovementAction(&sEvent);
		break;
	case 'R':
		pPage->GetView()->ReleaseAction(&sEvent);
		break;
	case 'X':
		pPage->GetView()->RightPressAction(&sEvent);
		pPage->GetView()->RightReleaseAction(&sEvent);
		break;
	}
}


static void TestSculptCreateDrag(Ptr<CSculptPage> pPage, float32 x1, float32 z1, float32 x2, float32 z2, bool bControl = false)
{
	TestSculptCreateMouse(pPage, 'P', x1, 0, z1, bControl);
	TestSculptCreateMouse(pPage, 'M', (x1 + x2) * 0.5f, 0, (z1 + z2) * 0.5f, bControl);
	TestSculptCreateMouse(pPage, 'M', x2, 0, z2, bControl);
	TestSculptCreateMouse(pPage, 'R', x2, 0, z2, bControl);
}


static Ptr<CSculptInstance> TestSculptCreateMaking(Ptr<CSculptPage> pPage)
{
	CSculptCreateTool*	pcTool;

	pcTool = dynamic_cast<CSculptCreateTool*>(&pPage->GetTool());
	return (pcTool == NULL) ? Ptr<CSculptInstance>() : pcTool->GetMaking();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object is of a primitive of these first settings, as near
// as a pixel is, with its pivot at x, y, z.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptCreateIs(Ptr<CSculptPage> pPage, const char* szName, float64 fFirst, float64 fSecond, float64 fThird, float32 x, float32 y, float32 z)
{
	Ptr<CSculptPrimitiveBase>	pBase;
	SFloat32Vec3				sPosition;

	AssertTrue(pPage->GetCurrent().IsNotNull());
	AssertString(szName, pPage->GetCurrent()->mszName.Text());
	pBase = pPage->GetPrimitiveBase();
	AssertTrue(pBase.IsNotNull());
	AssertTrue(fabs(fFirst - pBase->GetValue(0)) < 0.05);
	AssertTrue(fabs(fSecond - pBase->GetValue(1)) < 0.05);
	AssertTrue(fabs(fThird - pBase->GetValue(2)) < 0.05);
	sPosition = pPage->GetCurrent()->msPosition;
	sPosition.x -= x;
	sPosition.y -= y;
	sPosition.z -= z;
	AssertTrue((float32)sPosition.Magnitude() < 0.05f);
}


//////////////////////////////////////////////////////////////////////////
//
// A box: its base dragged on the ground, then its height by moving with
// the button up, and a click.  Nothing is the scene's until then, and it
// is one step; the tool stays for another.  With Control the base is a
// square, and a height pulled down is a box below the ground.  A sphere
// is one drag from its middle.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateMade(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptCreatePanel>		pPanel;
		Ptr<CSculptInstance>		pBox;
		Ptr<CMesh>					pMesh;
		STurntable					sView;
		size						uiObject;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		AssertInt(-1, pPanel->GetKind());
		AssertSize(0, pPanel->GetRows()->NumFields());
		AssertString("Box", pPanel->GetKindButton(SP_Box)->GetCaption());
		pPanel->GetKindButton(SP_Box)->Click();
		AssertInt(SP_Box, pPanel->GetKind());
		AssertSize(6, pPanel->GetRows()->NumFields());
		AssertTrue(pPanel->GetKindButton(SP_Box)->IsHighlighted());
		AssertFalse(pPanel->GetKindButton(SP_Sphere)->IsHighlighted());
		AssertString("Drag a box's base, with Control a square, then move to its height and click; right click ends.  Middle drag pans, Alt turns, Control+Alt zooms; wheel zooms.", pPage->GetHelp());

		//Its base.
		pPanel->SetSetting(3, 2);  //Segments it's to have.
		TestSculptCreateMouse(pPage, 'P', -1, 0, -0.5f);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		TestSculptCreateMouse(pPage, 'M', 0, 0, 0);
		pBox = TestSculptCreateMaking(pPage);
		AssertTrue(pBox.IsNotNull());
		TestSculptCreateMouse(pPage, 'M', 1, 0, 1);
		TestSculptCreateMouse(pPage, 'R', 1, 0, 1);
		AssertTrue(TestSculptCreateMaking(pPage) == pBox);
		AssertDouble(MESH_SHAPE_SMALLEST_LENGTH, pPanel->GetSettings()->GetParameterValue(2), 6);  //Flat, until it has one.
		AssertSize(0, pPage->GetScene()->NumObjects());
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		AssertSize(0, pPage->GetHistory()->NumDone());

		//Its height, which the rollout follows.
		TestSculptCreateMouse(pPage, 'M', 1, 0.75f, 1);
		AssertTrue(fabs(((CNumberField*)&pPanel->GetRows()->GetField(2))->GetValue() - 0.75) < 0.05);
		TestSculptCreateMouse(pPage, 'M', 1, 1.5f, 1);
		TestSculptCreateMouse(pPage, 'P', 1, 1.5f, 1);
		TestSculptCreateMouse(pPage, 'R', 1, 1.5f, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertTrue(pPage->GetCurrent() == pBox);
		TestSculptCreateIs(pPage, "Box01", 1.5, 2, 1.5, 0, 0, 0.25f);
		AssertDouble(2, pPage->GetPrimitiveBase()->GetValue(3), 6);
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertSize(1, pPage->GetSelection()->NumObjects());
		AssertSize(1, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->GetCurrentMaterial().IsNull());
		AssertInt(SculptObjectColour(0), pBox->muiColour);
		pMesh = pPage->GetMeshEditor()->GetOutput();
		AssertTrue(pMesh.IsNotNull());
		AssertInt(20, pMesh->NumFaces());  //Twelve, and the length's two segments halve four sides.
		pMesh = NULL;

		//The button up, nothing follows the pointer now.  Another, a square one downwards.
		TestSculptCreateMouse(pPage, 'M', 3, 0, 0);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		TestSculptCreateDrag(pPage, 2, 1, 1.5f, -1, true);
		TestSculptCreateMouse(pPage, 'M', 0, -0.5f, -1);
		TestSculptCreateMouse(pPage, 'P', 0, -0.5f, -1);
		TestSculptCreateMouse(pPage, 'R', 0, -0.5f, -1);
		AssertString("Box02", pPage->GetCurrent()->mszName.Text());
		AssertDouble(pPage->GetPrimitiveBase()->GetValue(0), pPage->GetPrimitiveBase()->GetValue(1), 6);
		AssertTrue(fabs(pPage->GetPrimitiveBase()->GetValue(0) - 2) < 0.05);
		AssertTrue(pPage->GetCurrent()->msPosition.y < 0);
		AssertFloat((float32)-pPage->GetPrimitiveBase()->GetValue(2), pPage->GetCurrent()->msPosition.y, 5);
		AssertInt(SculptObjectColour(1), pPage->GetCurrent()->muiColour);

		//Undone, one at a time, with what was selected; and done again.
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->GetCurrent() == pBox);
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->GetCurrent().IsNull());
		AssertSize(0, pPage->GetBuilder()->NumPlaced());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->GetCurrent() == pBox);
		AssertTrue(pPage->GetBuilder()->FindBuilt(pBox->mpObject)->mbMeshShown);

		//A sphere, the other button being chosen.
		pPanel->GetKindButton(SP_Sphere)->Click();
		AssertTrue(pPanel->GetKindButton(SP_Sphere)->IsHighlighted());
		AssertFalse(pPanel->GetKindButton(SP_Box)->IsHighlighted());
		AssertSize(2, pPanel->GetRows()->NumFields());
		TestSculptCreateDrag(pPage, -2, 0, -2, 1.5f);
		TestSculptCreateIs(pPage, "Sphere01", 1.5, 32, 0, -2, 0, 0);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());

		//SCULPT_CREATE_PICTURE=file saves the window as it now is, to look at.
		if (getenv("SCULPT_CREATE_PICTURE") != NULL)
		{
			pWindow->Show();
			SavePNG(pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_CREATE_PICTURE"));
		}

		//Straight down, a height is the pointer's way up the picture.
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.sTarget.Init(0, 0, 0);
		sView.fYaw = 0;
		sView.fPitch = 1.57f;
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel->GetKindButton(SP_Box)->Click();
		TestSculptCreateDrag(pPage, -1, -1, 1, 1);
		TestSculptCreateMouse(pPage, 'M', 1, 0, 0.25f);
		TestSculptCreateMouse(pPage, 'P', 1, 0, 0.25f);
		TestSculptCreateIs(pPage, "Box02", 2, 2, 0.75, 0, 0, 0);
		TestSculptCreateMouse(pPage, 'R', 1, 0, 0.25f);
		TestSculptCreateDrag(pPage, -1, -1, 1, 1);
		TestSculptCreateMouse(pPage, 'P', 1, 0, 1.75f);
		TestSculptCreateMouse(pPage, 'R', 1, 0, 1.75f);
		TestSculptCreateIs(pPage, "Box03", 2, 2, 0.75, 0, -0.75f, 0);
		uiObject = pPage->GetScene()->NumObjects();
		AssertSize(4, uiObject);

		pBox = NULL;
		pPanel = NULL;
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
// A right click part way, at the base or at the height, makes nothing and
// leaves the tool; another ends it.  So do a click with no drag, a drag
// from the sky and one with no width.  The button again, another tab and
// a new scene end it too, dropping what's part way.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateCancelled(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptCreatePanel>		pPanel;
		STurntable					sView;
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		pPanel->GetKindButton(SP_Box)->Click();

		TestSculptCreateMouse(pPage, 'P', 0, 0, 0);
		TestSculptCreateMouse(pPage, 'M', 1, 0, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNotNull());
		TestSculptCreateMouse(pPage, 'X', 1, 0, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertTrue(pPanel->GetKindButton(SP_Box)->IsHighlighted());
		TestSculptCreateMouse(pPage, 'M', 2, 0, 1);
		TestSculptCreateMouse(pPage, 'R', 2, 0, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());

		TestSculptCreateDrag(pPage, 0, 0, 1, 1);
		TestSculptCreateMouse(pPage, 'M', 1, 1, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNotNull());
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		TestSculptCreateMouse(pPage, 'X', 1, 1, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertSize(0, pPage->GetBuilder()->NumPlaced());
		AssertTrue(pPanel->GetKindButton(SP_Box)->IsHighlighted());
		TestSculptCreateMouse(pPage, 'M', 1, 2, 1);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());

		//Nothing to make.
		TestSculptCreateMouse(pPage, 'P', 0, 0, 0);
		TestSculptCreateMouse(pPage, 'R', 0, 0, 0);
		TestSculptCreateMouse(pPage, 'M', 1, 0, 0);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.sTarget.Init(0, 0, 0);
		sView.fYaw = 0;
		sView.fPitch = 1.57f;
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		TestSculptCreateDrag(pPage, 0, 0, 0, 1);  //Straight along z: no width.
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertSize(0, pPage->GetBuilder()->NumPlaced());
		SculptTestViewFront(pPage);  //Along the ground, which nothing in the view is on above the horizon.
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		TestSculptCreateMouse(pPage, 'P', 0, 2, 0);
		TestSculptCreateMouse(pPage, 'M', 1, 1, 0);
		TestSculptCreateMouse(pPage, 'R', 1, 1, 0);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertSize(0, pPage->GetBuilder()->NumPlaced());
		AssertSize(0, pPage->GetHistory()->NumDone());

		TestSculptCreateMouse(pPage, 'X', 1, 1, 0);
		AssertFalse(pPanel->GetKindButton(SP_Box)->IsHighlighted());
		AssertTrue(dynamic_cast<CSculptSelectTool*>(&pPage->GetTool()) != NULL);

		//Ended part way by the button, by the Modify tab and by a new scene.
		pPage->GetView()->GetDraw()->ResetView();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		for (i = 0; i < 3; i++)
		{
			pPage->GetTabs()->Select((size)0);
			pPanel->GetKindButton(SP_Box)->Click();
			TestSculptCreateDrag(pPage, 0, 0, 1, 1);
			AssertTrue(TestSculptCreateMaking(pPage).IsNotNull());
			AssertSize(1, pPage->GetBuilder()->NumPlaced());
			switch (i)
			{
			case 0:
				pPanel->GetKindButton(SP_Box)->Click();
				break;
			case 1:
				pPage->GetTabs()->Select((size)1);
				break;
			case 2:
				pPage->NewScene(SCULPT_EMPTY_SCENE);
				break;
			}
			AssertSize(0, pPage->GetBuilder()->NumPlaced());
			AssertFalse(pPanel->GetKindButton(SP_Box)->IsHighlighted());
			AssertTrue(dynamic_cast<CSculptSelectTool*>(&pPage->GetTool()) != NULL);
			TestSculptCreateMouse(pPage, 'M', 2, 1, 1);
			AssertSize(0, pPage->GetBuilder()->NumPlaced());
		}

		pPanel = NULL;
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
// The Create tab's settings are the object's it made last while that's
// current: one dragged is one step.  Once another is current they're only
// the next one's.  The name typed is the current object's and the colour
// is every selected one's, in both tabs, each one step, undone.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateChanged(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptCreatePanel>		pPanel;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptSelection>		pBoth;
		Ptr<CNumberField>			pField;
		Ptr<CSculptNameRow>			pRow;
		float64						fRadius;
		size						uiSteps;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		pRow = pPanel->GetNameRow();
		AssertFalse(pRow->IsRowShown(0));
		pPanel->GetKindButton(SP_Sphere)->Click();
		TestSculptCreateDrag(pPage, 0, 0, 1, 0);
		pFirst = pPage->GetCurrent();
		fRadius = pPage->GetPrimitiveBase()->GetValue(0);
		uiSteps = pPage->GetHistory()->NumDone();
		pField = Ptr<CNumberField>(dynamic_cast<CNumberField*>(&pPanel->GetRows()->GetField(0)));
		pField->ActivateComponent(0, 5);
		for (i = 10; i <= 100; i += 10)
		{
			pField->ContDragSelect(i, 5);
		}
		pField->StopDragSelect(100, 5);
		AssertTrue(pPage->GetPrimitiveBase()->GetValue(0) > fRadius + 0.1);
		AssertDouble(pField->GetValue(), pPage->GetPrimitiveBase()->GetValue(0), 6);
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertDouble(fRadius, pPage->GetPrimitiveBase()->GetValue(0), 6);
		AssertDouble(fRadius, pField->GetValue(), 6);
		pPage->GetModifierPanel()->SetParameter(1, 12);
		AssertDouble(12, pPage->GetPrimitiveBase()->GetValue(1), 6);

		//Nothing current: the settings are the next one's, which has them.
		pPage->SelectNone();
		AssertFalse(pRow->IsRowShown(0));
		pField = Ptr<CNumberField>(dynamic_cast<CNumberField*>(&pPanel->GetRows()->GetField(1)));
		uiSteps = pPage->GetHistory()->NumDone();
		pField->ActivateComponent(0, 5);
		pField->ContDragSelect(40, 5);
		pField->StopDragSelect(40, 5);
		AssertSize(uiSteps, pPage->GetHistory()->NumDone());
		AssertTrue(pField->GetValue() > 12);
		TestSculptCreateDrag(pPage, 2, 0, 3, 0);
		pSecond = pPage->GetCurrent();
		AssertDouble(pField->GetValue(), pPage->GetPrimitiveBase()->GetValue(1), 6);
		AssertDouble(12, Ptr<CSculptPrimitiveBase>(pFirst->mpObject->mpBase)->GetValue(1), 6);

		//Its name, typed: one step.  One with no letters isn't taken.
		AssertTrue(pRow->IsRowShown(0));
		AssertString("Sphere02", pRow->GetNameField()->GetText());
		uiSteps = pPage->GetHistory()->NumDone();
		pRow->GetNameField()->SetText("Mo");
		pRow->GetNameField()->SetText("");
		pRow->GetNameField()->SetText("Moon");
		AssertString("Moon", pSecond->mszName.Text());
		AssertString("Moon", pPage->GetNameRow()->GetNameField()->GetText());
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertString("Rename", pPage->GetHistory()->GetUndoName());
		AssertTrue(pPage->Undo());
		AssertString("Sphere02", pSecond->mszName.Text());
		AssertString("Sphere02", pRow->GetNameField()->GetText());

		//The colour of both, from the Modify tab's row.
		pBoth = OTMalloc<CSculptSelection>();
		pBoth->Add(pFirst);
		pBoth->Add(pSecond);
		AssertTrue(pPage->Select(pBoth));
		pRow = pPage->GetNameRow();
		AssertInt(SculptObjectColour(1) & 0xffffff, pRow->GetColour() & 0xffffff);
		uiSteps = pPage->GetHistory()->NumDone();
		pRow->GetColourField()->OpenPicker();
		pRow->GetColourField()->GetPicker()->GetHex()->SetText("FF0000");
		pRow->GetColourField()->GetPicker()->GetHex()->SetText("0000FF");
		pRow->GetColourField()->ClosePicker();
		AssertInt(0xff0000, pFirst->muiColour & 0xffffff);  //Blue: red is the low byte.
		AssertInt(0xff0000, pSecond->muiColour & 0xffffff);
		AssertInt(0xff0000, pPanel->GetNameRow()->GetColour() & 0xffffff);
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertInt(SculptObjectColour(0), pFirst->muiColour);
		AssertInt(SculptObjectColour(1), pSecond->muiColour);
		AssertInt(SculptObjectColour(1) & 0xffffff, pRow->GetColour() & 0xffffff);

		pBoth = NULL;
		pRow = NULL;
		pField = NULL;
		pFirst = NULL;
		pSecond = NULL;
		pPanel = NULL;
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
// Made on the queue's thread, as Sculpt makes them: each is drawn once
// it's made, and one dropped part way isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateThreaded(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptQueue>			pQueue;
		Ptr<CSculptInstance>		pMaking;
		size						uiThreadErrors;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		uiThreadErrors = ObjectsNumThreadErrors();
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start());
		pPage->SetQueue(pQueue);
		for (i = 0; i < 8; i++)
		{
			pPage->GetCreatePanel()->GetKindButton((i % 2 == 0) ? SP_Box : SP_Sphere)->Click();
			TestSculptCreateDrag(pPage, i - 4.0f, 0, i - 3.5f, 0.5f);
			if (i % 2 == 0)
			{
				TestSculptCreateMouse(pPage, 'M', i - 3.5f, 0.5f, 0.5f);
				pMaking = TestSculptCreateMaking(pPage);
				TestSculptCreateMouse(pPage, (i % 4 == 0) ? 'P' : 'X', i - 3.5f, 1, 0.5f);
				TestSculptCreateMouse(pPage, 'R', i - 3.5f, 1, 0.5f);
				AssertTrue((i % 4 == 0) == (pPage->GetCurrent() == pMaking));
			}
		}
		AssertSize(6, pPage->GetScene()->NumObjects());
		while (pPage->IsBaking())
		{
			ThreadSleep(1);
			pPage->ShowBaked();
		}
		AssertSize(6, pPage->GetBuilder()->NumPlaced());
		for (i = 0; i < 6; i++)
		{
			AssertTrue(pPage->GetBuilder()->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject)->mbMeshShown);
		}
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());

		pMaking = NULL;
		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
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
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreate(void)
{
	BeginTests();

	TestSculptCreateEmpty();
	TestSculptCreateDelete();
	TestSculptCreateMade();
	TestSculptCreateCancelled();
	TestSculptCreateChanged();
	TestSculptCreateThreaded();

	TestStatistics();
}

