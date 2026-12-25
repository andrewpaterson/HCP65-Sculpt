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
#include "BaseLib/Numbers.h"
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "ProceduralLib/MeshRock.h"
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshTree.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptCreateTool.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_CREATE_WIDTH	(735 + SCULPT_PANEL_WIDTH)	//Of the window, the dock area's margins and sash 15 of it: the view is as wide as what's dragged in it was measured in.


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

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		AssertSize(0, pPage->GetScene()->NumObjects());
		AssertSize(0, pPage->GetScene()->mpMaterials->NumElements());
		AssertSize(0, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->GetCurrent().IsNull());
		AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
		AssertFalse(pPage->GetBuilder()->IsMaking());
		AssertFalse(pPage->IsChanged());
		AssertFalse(pPage->Undo());
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPage->GetView()->GetDraw()->ZoomExtents();
		pPage->DeleteCommand();
		pPage->SelectAll();
		AssertFalse(pPage->Undo(true));
		szStatus.Init();
		pPage->MakeStatus(&szStatus);
		AssertString("Sculpt: 0 objects", szStatus.Text());
		szStatus.Kill();
		AssertTrue(pPage->Save(szFile));

		//Of one with something in it.
		SculptTestNewScene(pPage, 1);
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertTrue(pPage->GetCurrent() == pPage->GetScene()->GetObjectAt(0));
		eOpen = SOP_None;
		AssertTrue(pPage->Open(szFile, &eOpen));
		AssertInt(SOP_Opened, eOpen);
		AssertSize(0, pPage->GetScene()->NumObjects());
		TestSculptCreateBox(pPage, NULL, 0, 0, 0);
		AssertTrue(pPage->IsChanged());
		pPage->NewScene();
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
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


//The page's line of help starts with szPrompt.
static void TestSculptCreatePrompt(Ptr<CSculptPage> pPage, const char* szPrompt)
{
	CChars	szHelp;

	szHelp.Fake(pPage->GetHelp());
	AssertTrue(szHelp.StartsWith(szPrompt));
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
// as a pixel is, with its pivot at x, y, z.  A pixel covers more of a face
// seen nearly edge on.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptCreateIs(Ptr<CSculptPage> pPage, const char* szName, float64 fFirst, float64 fSecond, float64 fThird, float32 x, float32 y, float32 z, float32 fPixel = 0.08f)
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
	AssertTrue((float32)sPosition.Magnitude() < fPixel);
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		SculptTestOneView(pPage);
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
// A move to a point with the button up and a click there.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptCreateClick(Ptr<CSculptPage> pPage, float32 x, float32 y, float32 z)
{
	TestSculptCreateMouse(pPage, 'M', x, y, z);
	TestSculptCreateMouse(pPage, 'P', x, y, z);
	TestSculptCreateMouse(pPage, 'R', x, y, z);
}


static void TestSculptCreateType(Ptr<CComponent> pField, const char* szNumber)
{
	CNumberField*	pcField;

	pcField = dynamic_cast<CNumberField*>(&pField);
	pcField->BeginEdit();
	pcField->GetEdit()->SetText(szNumber);
	pcField->EndEdit(true);
}


struct STestSculptCreateKind
{
	ESculptPrimitive	eKind;
	const char*			szName;
	float32				afDrag[2];  //From the origin to this x and z.
	int32				iClicks;
	float32				afClicks[2][3];
	float64				afValues[3];  //The first settings are then these,
	float32				afMost[3];  //and its shape's furthest x, y and z.
};


//////////////////////////////////////////////////////////////////////////
//
// Each of the other kinds is made by its own drag and clicks, and is of
// the settings they show.  What the later steps set follows the drag
// until they do, and a right click before the last makes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateKinds(void)
{
	static const STestSculptCreateKind	asKinds[] =
	{
		{ SP_GeoSphere,	"GeoSphere01",	{ 1.5f, 0 },	0,	{ { 0, 0, 0 }, { 0, 0, 0 } },			{ 1.5, 4, 0 },		{ 1.5f, 1.5f, 1.5f } },
		{ SP_Cylinder,	"Cylinder01",	{ 1.5f, 0 },	1,	{ { 1.5f, 1, 0 }, { 0, 0, 0 } },		{ 1.5, 1, 5 },		{ 1.5f, 1, 1.5f } },
		{ SP_Cone,		"Cone01",		{ 1.5f, 0 },	2,	{ { 1.5f, 1, 0 }, { 0, 1, 0.5f } },		{ 1.5, 0.5, 1 },	{ 1.5f, 1, 1.5f } },
		{ SP_Tube,		"Tube01",		{ 1.5f, 0 },	2,	{ { 1, 0, 0 }, { 1, 0.75f, 0 } },		{ 1.5, 1, 0.75 },	{ 1.5f, 0.75f, 1.5f } },
		{ SP_Tube,		"Tube01",		{ 1, 0 },		2,	{ { 1.5f, 0, 0 }, { 1.5f, 0.75f, 0 } },	{ 1, 1.5, 0.75 },	{ 1.5f, 0.75f, 1.5f } },
		{ SP_Torus,		"Torus01",		{ 1.5f, 0 },	1,	{ { 2, 0, 0 }, { 0, 0, 0 } },			{ 1.5, 0.5, 24 },	{ 2, 0.5f, 2 } },
		{ SP_Torus,		"Torus01",		{ 1.5f, 0 },	1,	{ { 1, 0, 0 }, { 0, 0, 0 } },			{ 1.5, 0.5, 24 },	{ 2, 0.5f, 2 } },
		{ SP_Capsule,	"Capsule01",	{ 0.5f, 0 },	1,	{ { 0.5f, 2, 0 }, { 0, 0, 0 } },		{ 0.5, 2, 1 },		{ 0.5f, 2, 0.5f } },
		{ SP_Plane,		"Plane01",		{ 2, 1 },		0,	{ { 0, 0, 0 }, { 0, 0, 0 } },			{ 1, 2, 4 },		{ 1, 0, 0.5f } },
		{ SP_Disc,		"Disc01",		{ 1.5f, 0 },	0,	{ { 0, 0, 0 }, { 0, 0, 0 } },			{ 1.5, 1, 18 },		{ 1.5f, 0, 1.5f } },
		{ SP_Ring,		"Ring01",		{ 1, 0 },		2,	{ { 1, 1, 0 }, { 1.5f, 1, 0 } },		{ 1, 1.5, 1 },		{ 1.5f, 1, 1.5f } },
	};	const char*					aszAlong[] = { "", "Move to its other radius and click;", "", "Move to its height and click;", "Move to its top's radius and click;", "Move to its thickness and click;" };  //By ESculptCreateAlong.


	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>		pFactory;
		Ptr<CWindow>					pWindow;
		Ptr<CFontColours>				pFontColours;
		Ptr<CWindowTheme>				pTheme;
		Ptr<CSculptPage>				pPage;
		SDialogLook						sLook;
		Ptr<CSculptCreatePanel>			pPanel;
		Ptr<CSculptPrimitiveBase>		pBase;
		const STestSculptCreateKind*	psKind;
		const SSculptPrimitive*			psPrimitive;
		SFloat32Bounds					sBounds;
		size							i;
		int32							k;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		for (i = 0; i < sizeof(asKinds) / sizeof(asKinds[0]); i++)
		{
			psKind = &asKinds[i];
			psPrimitive = GetSculptPrimitive(psKind->eKind);
			AssertInt(psKind->iClicks + 1, psPrimitive->iNumSteps);
			pPage->NewScene();
			pPanel->GetKindButton(psKind->eKind)->Click();
			AssertTrue(pPanel->GetKindButton(psKind->eKind)->IsHighlighted());

			TestSculptCreatePrompt(pPage, GetSculptKind(psKind->eKind).szHelp);
			TestSculptCreateMouse(pPage, 'P', 0, 0, 0);
			TestSculptCreateMouse(pPage, 'M', psKind->afDrag[0], 0, psKind->afDrag[1]);
			TestSculptCreatePrompt(pPage, "Let go at the size it's to be;");
			TestSculptCreateMouse(pPage, 'R', psKind->afDrag[0], 0, psKind->afDrag[1]);
			if (psKind->iClicks > 0)
			{
				AssertSize(0, pPage->GetScene()->NumObjects());
				AssertTrue(TestSculptCreateMaking(pPage).IsNotNull());
				for (k = 1; k < psPrimitive->iNumSteps; k++)
				{
					AssertTrue(fabs(pPanel->GetSettings()->GetParameterValue(psPrimitive->pasSteps[k].iSetting) -
						psPrimitive->pasSteps[k].fBefore * pPanel->GetSettings()->GetParameterValue(0)) < 0.001);
				}
				TestSculptCreateMouse(pPage, 'X', 0, 0, 0);
				AssertTrue(TestSculptCreateMaking(pPage).IsNull());
				AssertSize(0, pPage->GetBuilder()->NumPlaced());
				pPage->GetStatusBar()->Refresh();
				TestSculptCreatePrompt(pPage, GetSculptKind(psKind->eKind).szHelp);
				TestSculptCreateDrag(pPage, 0, 0, psKind->afDrag[0], psKind->afDrag[1]);
			}
			for (k = 0; k < psKind->iClicks; k++)
			{
				AssertSize(0, pPage->GetScene()->NumObjects());
				TestSculptCreatePrompt(pPage, aszAlong[psPrimitive->pasSteps[k + 1].eAlong]);
				TestSculptCreateClick(pPage, psKind->afClicks[k][0], psKind->afClicks[k][1], psKind->afClicks[k][2]);
			}
			AssertSize(1, pPage->GetScene()->NumObjects());
			AssertSize(1, pPage->GetHistory()->NumDone());
			TestSculptCreateIs(pPage, psKind->szName, psKind->afValues[0], psKind->afValues[1], psKind->afValues[2],
				(psKind->eKind == SP_Plane) ? 1.0f : 0.0f, 0, (psKind->eKind == SP_Plane) ? 0.5f : 0.0f);
			pBase = pPage->GetPrimitiveBase();
			AssertInt(psKind->eKind, pBase->GetPrimitive());
			AssertTrue((psKind->eKind < SP_Plane) == pBase->HasInside());
			pBase->MakeShape()->GetBounds(&sBounds);
			AssertTrue(fabsf(sBounds.sMaximum.x - psKind->afMost[0]) < 0.05f);
			AssertTrue(fabsf(sBounds.sMaximum.y - psKind->afMost[1]) < 0.05f);
			AssertTrue(fabsf(sBounds.sMaximum.z - psKind->afMost[2]) < 0.05f);
			AssertTrue(pPage->GetMeshEditor()->GetOutput()->NumFaces() > 0);
			AssertTrue(pPage->Undo());
			AssertSize(0, pPage->GetScene()->NumObjects());
			AssertTrue(pPage->Redo());
		}

		//A cone pulled down hangs under the ground, its top on it.
		pPanel->GetKindButton(SP_Cone)->Click();
		TestSculptCreateDrag(pPage, 0, 0, 1, 0);
		TestSculptCreateClick(pPage, 1, -1, 0);
		TestSculptCreateClick(pPage, 0.5f, 0, 0);
		TestSculptCreateIs(pPage, "Cone01", 1, 0.5, 1, 0, -1, 0);

		//A picture of them all: SCULPT_KINDS_PICTURE=file.
		if (getenv("SCULPT_KINDS_PICTURE") != NULL)
		{
			pPage->NewScene();
			pPanel->GetKindButton(SP_Capsule)->Click();
			pPanel->SetTyping(true);
			for (k = 0; k < SP_NumPrimitives; k++)
			{
				pPanel->ShowKind((ESculptPrimitive)k);
				pPanel->GetPlaceField(0)->SetValue((k % 4) * 3 - 4.5);
				pPanel->GetPlaceField(2)->SetValue((k / 4) * 3 - 5);
				pPanel->GetCreateTypedButton()->Click();
			}
			pPage->SelectNone();
			pWindow->Show();
			SavePNG(pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_KINDS_PICTURE"));
		}

		pBase = NULL;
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
// In a named flat view an object is made on the view's own plane through the
// origin, standing out of it towards the eye, wherever the view is; its
// height is the pointer's way up the picture.  In a flat view turned it's on
// the ground, however far off, and a height is where the pointer is.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateFlat(void)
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
		SFloat4x4					sWorld;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPanel = pPage->GetCreatePanel();
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.sTarget.Init(0.0f, 0.0f, -7.0f);
		sView.fDistance = 10.0f;

		//Front, whose plane is behind its target: across is x and its length down the picture, and up is z.
		sView.SetKind(TTK_Front);
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel->GetKindButton(SP_Box)->Click();
		TestSculptCreateMouse(pPage, 'P', -1, 2, 0);
		TestSculptCreateMouse(pPage, 'M', 0, 1, 0);
		TestSculptCreateMouse(pPage, 'M', 2, 1, 0);
		TestSculptCreateMouse(pPage, 'R', 2, 1, 0);
		TestSculptCreateClick(pPage, 2, 1.5f, 0);
		TestSculptCreateIs(pPage, "Box01", 1, 3, 0.5, 0.5f, 1.5f, 0);
		CSculptBuilder::WorldMatrix(&pPage->GetCurrent(), &sWorld);
		AssertFloat(1, sWorld.x.x, 4);
		AssertFloat(1, sWorld.y.z, 4);
		AssertFloat(-1, sWorld.z.y, 4);

		//Left: across is z, and up is towards the eye, at -x.
		sView.sTarget.Init(300.0f, 0.0f, 0.0f);
		sView.SetKind(TTK_Left);
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel->GetKindButton(SP_Cylinder)->Click();
		TestSculptCreateMouse(pPage, 'P', 0, 1, -1);
		TestSculptCreateMouse(pPage, 'M', 0, 1, -0.5f);
		TestSculptCreateMouse(pPage, 'R', 0, 1, -0.5f);
		TestSculptCreateClick(pPage, 0, 2, -0.5f);
		TestSculptCreateIs(pPage, "Cylinder01", 0.5, 1, 5, 0, 1, -1);
		CSculptBuilder::WorldMatrix(&pPage->GetCurrent(), &sWorld);
		AssertFloat(-1, sWorld.y.x, 4);
		AssertFloat(1, sWorld.x.z, 4);

		//Turned, on the ground, 2,000 from the eye.
		pPage->NewScene();
		sView.sTarget.Init(0.0f, 0.0f, 0.0f);
		sView.SetKind(TTK_Flat);
		sView.fYaw = 0.5f;
		sView.fPitch = 0.4f;
		sView.sTarget.Init(1600.0f, 0.0f, -1200.0f);
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel->GetKindButton(SP_Box)->Click();
		TestSculptCreateDrag(pPage, 1599, -1201, 1601, -1200);
		TestSculptCreateClick(pPage, 1601, 1.5f, -1200);
		TestSculptCreateIs(pPage, "Box01", 1, 2, 1.5, 1600, 0, -1200.5f);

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
// With AutoGrid a drag begun on an object makes one standing on the face
// there, its up out of the face: a box's top, its side, a sphere's side
// and an object that's turned.  A height is along the face's up.  One
// begun on nothing is on the ground, as it is without AutoGrid.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateAutoGrid(void)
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
		SFloat32Vec3				sPosition;
		SFloat32Vec3				sRotation;
		SFloat32Vec3				sUp;
		SFloat4x4					sWorld;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		SculptTestOneView(pPage);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pBox = TestSculptCreateBox(pPage, NULL, 0, 0, 0);
		sPosition.Init(3, 3, 3);
		sRotation.Init(0, 0, 0);
		pPage->PlaceObject(pBox, NULL, NULL, &sPosition);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		AssertFalse(pPanel->IsAutoGrid());

		//Off, a drag from where the box is drawn is on the ground behind it.
		pPanel->GetKindButton(SP_Cylinder)->Click();
		TestSculptCreateMouse(pPage, 'P', 0, 3, 0);
		TestSculptCreateMouse(pPage, 'M', 0.5f, 3, 0);
		AssertTrue(TestSculptCreateMaking(pPage).IsNotNull());
		AssertFloat(0, TestSculptCreateMaking(pPage)->msPosition.y, 4);
		TestSculptCreateMouse(pPage, 'X', 0, 0, 0);

		//On its top.
		pPanel->GetAutoGrid()->Toggle();
		AssertTrue(pPanel->IsAutoGrid());
		TestSculptCreateMouse(pPage, 'P', 0, 3, 0);
		TestSculptCreateMouse(pPage, 'M', 0.5f, 3, 0);
		TestSculptCreateMouse(pPage, 'R', 0.5f, 3, 0);
		TestSculptCreateClick(pPage, 0.5f, 4, 0);
		TestSculptCreateIs(pPage, "Cylinder01", 0.5, 1, 5, 0, 3, 0, 0.18f);
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pPage->GetCurrent()->msRotation, 4);

		//On the side towards the viewer, z: its up is z.
		TestSculptCreateMouse(pPage, 'P', 0, 1, 1.5f);
		TestSculptCreateMouse(pPage, 'M', 0.5f, 1, 1.5f);
		TestSculptCreateMouse(pPage, 'R', 0.5f, 1, 1.5f);
		TestSculptCreateClick(pPage, 0.5f, 1, 2.5f);
		TestSculptCreateIs(pPage, "Cylinder02", 0.5, 1, 5, 0, 1, 1.5f);
		CSculptBuilder::WorldMatrix(&pPage->GetCurrent(), &sWorld);
		AssertFloat(0, sWorld.y.x, 4);
		AssertFloat(0, sWorld.y.y, 4);
		AssertFloat(1, sWorld.y.z, 4);
		AssertFloat(1, sWorld.Determinant(), 4);

		//On the box once it's turned a quarter about y, scaled and mirrored: the same way out.
		AssertTrue(pPage->Undo());  //They'd be in the way.
		AssertTrue(pPage->Undo());
		sRotation.y = N_PI * 0.5f;
		sPosition.Init(-3, 3, 3);
		pPage->PlaceObject(pBox, NULL, &sRotation, &sPosition);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		TestSculptCreateMouse(pPage, 'P', 1, 1, 1.5f);
		TestSculptCreateMouse(pPage, 'M', 1.25f, 1, 1.5f);
		TestSculptCreateMouse(pPage, 'R', 1.25f, 1, 1.5f);
		TestSculptCreateClick(pPage, 1.25f, 1, 2);
		TestSculptCreateIs(pPage, "Cylinder01", 0.25, 0.5, 5, 1, 1, 1.5f);
		CSculptBuilder::WorldMatrix(&pPage->GetCurrent(), &sWorld);
		AssertFloat(1, sWorld.y.z, 4);

		//A sphere's side: out from its middle.
		pPage->NewScene();
		pPanel->GetKindButton(SP_Sphere)->Click();
		TestSculptCreateDrag(pPage, 0, 0, 2, 0);
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel->GetKindButton(SP_Capsule)->Click();
		sUp.Init(0.48f, 0.6f, 0.64f);
		sPosition = sUp * 2.0f;
		TestSculptCreateMouse(pPage, 'P', sPosition.x, sPosition.y, sPosition.z);
		TestSculptCreateMouse(pPage, 'M', sPosition.x + 0.16f, sPosition.y, sPosition.z - 0.12f);
		TestSculptCreateMouse(pPage, 'R', sPosition.x + 0.16f, sPosition.y, sPosition.z - 0.12f);
		TestSculptCreateClick(pPage, sPosition.x + sUp.x, sPosition.y + sUp.y, sPosition.z + sUp.z);
		AssertString("Capsule01", pPage->GetCurrent()->mszName.Text());
		CSculptBuilder::WorldMatrix(&pPage->GetCurrent(), &sWorld);
		AssertTrue(sWorld.y.x * sUp.x + sWorld.y.y * sUp.y + sWorld.y.z * sUp.z > 0.99f);  //The face's, of a sphere of 32.
		AssertTrue(fabsf(pPage->GetCurrent()->msPosition.x - sPosition.x) < 0.05f);
		AssertTrue(fabsf(pPage->GetCurrent()->msPosition.y - sPosition.y) < 0.05f);

		//The ground, from nothing.
		TestSculptCreateDrag(pPage, -3, 1, -2.5f, 1);
		TestSculptCreateClick(pPage, -2.5f, 2, 1);
		TestSculptCreateIs(pPage, "Capsule02", 0.5, 2, 1, -3, 0, 1);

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
// Keyboard Entry: opened by its button once there's a kind, it has where
// and the kind's dimensions, and its Create makes one of those and the
// settings' segments, one step, the settings then being its.  What's
// typed changes nothing until then, and each kind keeps its own.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateTyped(void)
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 560, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		pPanel->GetKindButton(SP_Tube)->Click();
		AssertSize(0, pPanel->GetTypedRows()->NumFields());
		pPanel->GetTypingButton()->Click();
		AssertTrue(pPanel->GetTypingButton()->IsHighlighted());
		AssertSize(3, pPanel->GetTypedRows()->NumFields());

		pPanel->GetPlaceField(0)->SetValue(1);
		pPanel->GetPlaceField(1)->SetValue(2);
		pPanel->GetPlaceField(2)->SetValue(-3);
		TestSculptCreateType(pPanel->GetTypedRows()->GetField(2), "4");
		pPanel->SetSetting(5, 7);
		TestSculptCreateDrag(pPage, 0, 0, 1, 0);  //Part way made, which Create drops.
		AssertTrue(TestSculptCreateMaking(pPage).IsNotNull());
		pPanel->GetCreateTypedButton()->Click();
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		AssertSize(1, pPage->GetHistory()->NumDone());
		TestSculptCreateIs(pPage, "Tube01", 1, 0.5, 4, 1, 2, -3);
		AssertDouble(7, pPage->GetPrimitiveBase()->GetValue(5), 6);
		AssertDouble(4, pPanel->GetSettings()->GetParameterValue(2), 6);
		pFirst = pPage->GetCurrent();

		//Typed after, it's the next one's.
		TestSculptCreateType(pPanel->GetTypedRows()->GetField(0), "2");
		AssertDouble(1, pPage->GetPrimitiveBase()->GetValue(0), 6);
		pPanel->GetCreateTypedButton()->Click();
		TestSculptCreateIs(pPage, "Tube02", 2, 0.5, 4, 1, 2, -3);
		AssertDouble(1, Ptr<CSculptPrimitiveBase>(pFirst->mpObject->mpBase)->GetValue(0), 6);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->GetCurrent() == pFirst);

		pPanel->GetKindButton(SP_Plane)->Click();
		AssertSize(2, pPanel->GetTypedRows()->NumFields());
		pPanel->GetKindButton(SP_Tube)->Click();
		AssertDouble(2, ((CNumberField*)&pPanel->GetTypedRows()->GetField(0))->GetValue(), 6);

		//Taller than the tab, it scrolls.
		pWindow->Layout();
		AssertTrue(pPanel->GetActualSize().y > pPage->GetTabs()->GetActualSize().y);
		pPanel->GetTypingButton()->Click();
		AssertSize(0, pPanel->GetTypedRows()->NumFields());
		AssertFalse(pPanel->GetTypingButton()->IsHighlighted());

		pFirst = NULL;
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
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
				pPage->NewScene();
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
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
		pPage->GetModifyPanel()->GetStack()->SetParameter(1, 12);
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
		AssertString("Moon", pPage->GetModifyPanel()->GetNameRow()->GetNameField()->GetText());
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
		pRow = pPage->GetModifyPanel()->GetNameRow();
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

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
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
		pPage->GetBaker()->SetQueue(pQueue);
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
		while (pPage->GetBuilder()->IsMaking())
		{
			ThreadSleep(1);
			pPage->GetBaker()->ShowBaked();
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
// A generator is made as a primitive is: a rock dragged from its middle
// is one step.  While it's current the tab's settings are its own, a new
// seed one step, and they follow an undo.  Typed, it's made where it's
// said.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreateGenerators(void)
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
		Ptr<CSculptGeneratorBase>	pBase;
		Ptr<CNumberField>			pField;
		Ptr<CMesh>					pMesh;
		SFloat32Bounds				sBounds;
		float64						fRadius;
		int32						iRock;
		int							i;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_CREATE_WIDTH, 700, TestSculptCreateNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->GetView()->GetDraw()->Draw(pPage->GetView());
		pPanel = pPage->GetCreatePanel();
		iRock = SculptGeneratorKind(SG_Rock);
		AssertString("Rock", pPanel->GetKindButton(iRock)->GetCaption());
		pPanel->GetKindButton(iRock)->Click();
		AssertInt(iRock, pPanel->GetKind());
		AssertTrue(pPanel->GetKindButton(iRock)->IsHighlighted());
		AssertSize(MRS_NumSettings, pPanel->GetRows()->NumFields());
		TestSculptCreateDrag(pPage, 0, 0, 1.5f, 0);
		AssertTrue(TestSculptCreateMaking(pPage).IsNull());
		AssertString("Rock01", pPage->GetCurrent()->mszName.Text());
		AssertSize(1, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->GetPrimitiveBase().IsNull());
		pBase = pPage->GetCurrentObject()->mpBase;
		fRadius = pBase->GetValue(MRS_Radius);
		AssertTrue(fabs(fRadius - 1.5) < 0.05);

		pPanel->GetRows()->GetSeedButton(MRS_Seed)->Click();
		AssertSize(2, pPage->GetHistory()->NumDone());
		pBase = pPage->GetCurrentObject()->mpBase;
		AssertDouble(2, pBase->GetValue(MRS_Seed), 6);
		AssertDouble(fRadius, pBase->GetValue(MRS_Radius), 6);
		pField = pPanel->GetRows()->GetField(MRS_Seed);
		AssertDouble(2, pField->GetValue(), 6);
		AssertTrue(pPage->Undo());
		AssertDouble(1, pField->GetValue(), 6);
		pBase = pPage->GetCurrentObject()->mpBase;
		AssertDouble(1, pBase->GetValue(MRS_Seed), 6);

		//A primitive's settings aren't the rock's.
		pPanel->GetKindButton(SP_Sphere)->Click();
		AssertDouble(1, pPanel->GetSettings()->GetParameterValue(0), 6);

		pPanel->GetKindButton(iRock)->Click();
		pPanel->SetTyping(true);
		AssertSize(1, pPanel->GetTypedRows()->NumFields());  //Its radius, its one length.
		pPanel->GetPlaceField(0)->SetValue(-2);
		pPanel->GetCreateTypedButton()->Click();
		AssertString("Rock02", pPage->GetCurrent()->mszName.Text());
		AssertFloat(-2, pPage->GetCurrent()->msPosition.x, 4);
		pBase = pPage->GetCurrentObject()->mpBase;
		AssertDouble(1, pBase->GetValue(MRS_Radius), 6);
		pPanel->SetTyping(false);

		//A tree's joints are a share of how far it's dragged, which its branches reach.
		pPanel->GetKindButton(SculptGeneratorKind(SG_Tree))->Click();
		TestSculptCreateDrag(pPage, 0, 0, 1.5f, 0);
		AssertString("Tree01", pPage->GetCurrent()->mszName.Text());
		pBase = pPage->GetCurrentObject()->mpBase;
		AssertTrue(fabs(pBase->GetValue(MTS_Joint) - 1.5 * 0.043) < 0.003);
		pPage->GetBaker()->BakeFine();
		pMesh = pPage->GetMeshEditor()->GetOutput();
		sBounds.Init();
		for (i = 0; i < pMesh->NumCorners(); i++)
		{
			sBounds.Add(pMesh->GetPosition(i));
		}
		AssertTrue((sBounds.sMaximum.x > 0.9f) && (sBounds.sMaximum.x < 2.0f));

		//A plant's size is how far it's dragged.
		pPanel->GetKindButton(SculptGeneratorKind(SG_Plant))->Click();
		TestSculptCreateDrag(pPage, 0, 0, 0.8f, 0);
		AssertString("Plant01", pPage->GetCurrent()->mszName.Text());
		pBase = pPage->GetCurrentObject()->mpBase;
		AssertTrue(fabs(pBase->GetValue(MPS_Size) - 0.8) < 0.05);

		//A climber's joints are a share of how far it's dragged, as a tree's are.
		pPanel->GetKindButton(SculptGeneratorKind(SG_Climber))->Click();
		TestSculptCreateDrag(pPage, 0, 0, 1.5f, 0);
		AssertString("Climber01", pPage->GetCurrent()->mszName.Text());
		pBase = pPage->GetCurrentObject()->mpBase;
		AssertTrue(fabs(pBase->GetValue(MCS_Joint) - 1.5 * 0.04) < 0.003);

		pMesh = NULL;
		pField = NULL;
		pBase = NULL;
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
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreate(void)
{
	BeginTests();

	TestSculptCreateEmpty();
	TestSculptCreateDelete();
	TestSculptCreateMade();
	TestSculptCreateKinds();
	TestSculptCreateFlat();
	TestSculptCreateAutoGrid();
	TestSculptCreateTyped();
	TestSculptCreateCancelled();
	TestSculptCreateChanged();
	TestSculptCreateGenerators();
	TestSculptCreateThreaded();

	TestStatistics();
}

