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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "RenderLib/CookedMesh.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "SculptLib/SculptCreatePanel.h"
#include "SculptLib/SculptCreateTool.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_VIEWS_ERROR		0.1f	//Two pixels of a view a quarter of the window's size.
#define TEST_SCULPT_VIEWS_BORDER	10		//Pixels: more than a popup has about its menu.


static const char*	gaszTestSculptViewsKinds[TTK_Count] = { "Perspective", "Flat", "Top", "Bottom", "Front", "Back", "Left", "Right" };


static SFloat32Vec3 TestSculptViewsPoint(float32 x, float32 y, float32 z)
{
	SFloat32Vec3	sPoint;

	sPoint.Init(x, y, z);
	return sPoint;
}


static SInt32Vec2 TestSculptViewsPixel(int32 x, int32 y)
{
	SInt32Vec2	sPixel;

	sPixel.Init(x, y);
	return sPixel;
}


static bool TestSculptViewsNear(SFloat32Vec3 sFirst, SFloat32Vec3 sSecond)
{
	return (fabsf(sFirst.x - sSecond.x) < TEST_SCULPT_VIEWS_ERROR) && (fabsf(sFirst.y - sSecond.y) < TEST_SCULPT_VIEWS_ERROR) && (fabsf(sFirst.z - sSecond.z) < TEST_SCULPT_VIEWS_ERROR);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a point of the scene is in the view of that number.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 TestSculptViewsWhere(STestSculptStack* ps, size uiView, SFloat32Vec3 sPosition)
{
	Ptr<CSceneView>		pView;
	SRenderLinesView	sView;
	SFloat32Vec3		sPoint;
	float32				fX;
	float32				fY;

	pView = ps->pPage->GetViews()->GetView(uiView);
	pView->GetDraw()->Draw(pView);
	AssertTrue(pView->GetDraw()->GetLinesView(&sView));
	sView.ToView(&sPoint, &sPosition);
	sView.Screen(&fX, &fY, &sPoint);
	return TestSculptViewsPixel((int32)fX, (int32)fY);
}


//////////////////////////////////////////////////////////////////////////
//
// A button of the view of that number, which needn't be the active one:
// 'P' presses the left, 'M' moves with it down, 'R' lets it go, and 'r'
// clicks the right.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsButton(STestSculptStack* ps, size uiView, char cDo, SInt32Vec2 sWhere)
{
	Ptr<CSceneView>			pView;
	SComponentInputEvent	sEvent;

	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = sWhere.x;
	sEvent.y = sWhere.y;
	pView = ps->pPage->GetViews()->GetView(uiView);
	switch (cDo)
	{
	case 'P':
		pView->PressAction(&sEvent);
		break;

	case 'M':
		pView->MovementAction(&sEvent);
		break;

	case 'R':
		pView->ReleaseAction(&sEvent);
		break;

	default:
		pView->RightPressAction(&sEvent);
		pView->RightReleaseAction(&sEvent);
		break;
	}
}


static void TestSculptViewsDrag(STestSculptStack* ps, size uiView, SFloat32Vec3 sFrom, SFloat32Vec3 sTo)
{
	SInt32Vec2	sStart;
	SInt32Vec2	sEnd;

	sStart = TestSculptViewsWhere(ps, uiView, sFrom);
	sEnd = TestSculptViewsWhere(ps, uiView, sTo);
	TestSculptViewsButton(ps, uiView, 'P', sStart);
	TestSculptViewsButton(ps, uiView, 'M', sEnd);
	TestSculptViewsButton(ps, uiView, 'R', sEnd);
}


//The Create tab's button for a primitive, whose tool then makes it.
static void TestSculptViewsMake(STestSculptStack* ps, ESculptPrimitive ePrimitive)
{
	ps->pPage->GetCreatePanel()->GetKindButton(ePrimitive)->Click();
	AssertTrue(dynamic_cast<CSculptCreateTool*>(&ps->pPage->GetTool()) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the view's pixels are all white, as the rectangle being
// dragged is.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptViewsWhite(STestSculptStack* ps, size uiView)
{
	Ptr<CSceneView>	pView;
	Ptr<CImage>		pImage;
	int32			iWhite;
	size			x;
	size			y;

	pView = ps->pPage->GetViews()->GetView(uiView);
	pView->GetDraw()->Draw(pView);
	pImage = pView->GetDraw()->GetImage();
	iWhite = 0;
	for (y = 0; y < pImage->GetHeight(); y++)
	{
		for (x = 0; x < pImage->GetWidth(); x++)
		{
			iWhite += ((SculptTestViewPixel(pImage, (int32)x, (int32)y) & 0xFFFFFF) == 0xFFFFFF) ? 1 : 0;
		}
	}
	return iWhite;
}


//////////////////////////////////////////////////////////////////////////
//
// A box half a unit a side at each of two places that are apart in every
// kind of view.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsBoxes(STestSculptStack* ps, SFloat32Vec3* asPlaces)
{
	Ptr<CSculptInstance>	pBox;
	SFloat32Vec3			sScale;
	size					i;

	sScale.Init(0.5f, 0.5f, 0.5f);
	asPlaces[0].Init(-1.0f, -0.8f, -0.9f);
	asPlaces[1].Init(1.0f, 0.8f, 0.9f);
	for (i = 0; i < 2; i++)
	{
		pBox = ps->Add(SP_Box, Ptr<CSculptMaterial>());
		ps->pPage->PlaceObject(pBox, &asPlaces[i], NULL, &sScale);
	}
	ps->pPage->GetBaker()->BakeFine();
	ps->pPage->SelectNone();
}


//////////////////////////////////////////////////////////////////////////
//
// The page starts as Max does: Top, Front, Left and Perspective, of one
// scene, each with its grid, Perspective active.  No key of a view's is
// another command's.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsStart(void)
{
	const char*				aszKeys[][2] = { { "T", "View.Top" }, { "B", "View.Bottom" }, { "F", "View.Front" }, { "L", "View.Left" }, { "P", "View.Perspective" }, { "U", "View.Orthographic" }, { "G", "View.Grid" }, { "Z", "View.ZoomExtents" }, { "Alt+W", "View.Maximise" }, { "Alt+Z", "View.ZoomExtentsAll" }, { "Shift+Z", "View.Undo" }, { "F3", "View.Wireframe" }, { "F4", "View.EdgedFaces" } };
	ETurntableKind			aeKinds[] = { TTK_Top, TTK_Front, TTK_Left, TTK_Perspective };
	STestSculptStack		s;
	Ptr<CSceneViews>		pViews;
	Ptr<CSceneView>			pView;
	size					i;

	ObjectsInit();
	s.Init();
	pViews = s.pPage->GetViews();
	AssertSize(SCENE_VIEWS_PERSPECTIVE, pViews->GetActiveIndex());
	AssertFalse(pViews->IsOne());
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pView = pViews->GetView(i);
		AssertInt(aeKinds[i], pView->GetDraw()->GetView().eKind);
		AssertTrue(pView->GetDraw()->IsGridShown());
		AssertTrue(pView->GetDraw()->GetViewed() == pViews->GetViewed());
	}
	for (i = 0; i < sizeof(aszKeys) / sizeof(aszKeys[0]); i++)
	{
		AssertTrue(s.pCommands->Find(aszKeys[i][1]).IsNotNull());
		AssertTrue(s.pCommands->FindKeys(aszKeys[i][0], SCENE_VIEW_CONTEXT) == s.pCommands->Find(aszKeys[i][1]));
	}
	AssertTrue(s.pCommands->FindKeys("Control+Shift+Z", SCENE_VIEW_CONTEXT).IsNull());  //The program's Redo.

	pView = NULL;
	pViews = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// In every kind of view, pressed in while another is active: a click and
// a rectangle select, the gizmo moves along an axis of the view's plane,
// and a sphere is made on the view's own grid.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsTools(void)
{
	STestSculptStack			s;
	Ptr<CSceneViews>			pViews;
	Ptr<CSculptInstance>		pBox;
	Ptr<CSculptInstance>		pSphere;
	Ptr<CSculptPrimitiveBase>	pBase;
	STransformGizmo				sGizmo;
	SRenderLinesView			sView;
	SFloat32Vec3				asPlaces[2];
	SFloat32Vec3				sMiddle;
	SFloat32Vec3				sAxis;
	SFloat32Vec3				sFrom;
	SFloat32Vec3				sCentre;
	SFloat32Vec3				sEdge;
	SInt32Vec2					sSize;
	float32						fArm;
	int							iKind;
	size						uiView;
	size						uiOther;
	bool						bFromAbove;

	ObjectsInit();
	s.Init();
	pViews = s.pPage->GetViews();
	TestSculptViewsBoxes(&s, asPlaces);
	pBox = s.pPage->GetScene()->GetObjectAt(1);
	sMiddle = TestSculptViewsPoint(asPlaces[1].x, asPlaces[1].y + 0.25f, asPlaces[1].z);  //Its place is the middle of its base.
	for (iKind = 0; iKind < TTK_Count; iKind++)
	{
		//A flat one that isn't named looks as the one in perspective did.
		uiView = (iKind <= TTK_Flat) ? SCENE_VIEWS_PERSPECTIVE : iKind % SCENE_VIEWS_PERSPECTIVE;
		uiOther = (uiView + 1) % SCENE_VIEWS_NUM;
		pViews->GetView(uiView)->GetDraw()->SetKind((ETurntableKind)iKind);
		AssertInt(iKind, pViews->GetView(uiView)->GetDraw()->GetView().eKind);
		pViews->SetActive(uiOther);
		TestSculptViewsDrag(&s, uiView, sMiddle, sMiddle);
		AssertSize(uiView, pViews->GetActiveIndex());
		AssertSize(1, s.pPage->GetSelection()->NumObjects());
		AssertTrue(s.pPage->GetCurrent() == pBox);

		pViews->SetActive(uiOther);
		sSize = pViews->GetView(uiView)->GetActualSize();
		TestSculptViewsButton(&s, uiView, 'P', TestSculptViewsPixel(2, 2));
		TestSculptViewsButton(&s, uiView, 'M', TestSculptViewsPixel(sSize.x - 3, sSize.y - 3));
		TestSculptViewsButton(&s, uiView, 'R', TestSculptViewsPixel(sSize.x - 3, sSize.y - 3));
		AssertSize(2, s.pPage->GetSelection()->NumObjects());

		//By the axis up the picture: z in one from above or below, else y.
		s.Select(pBox);
		s.pPage->MoveCommand();
		pViews->SetActive(uiOther);
		TestSculptViewsWhere(&s, uiView, asPlaces[1]);
		bFromAbove = (iKind == TTK_Top) || (iKind == TTK_Bottom);
		sAxis = TestSculptViewsPoint(0.0f, bFromAbove ? 0.0f : 1.0f, bFromAbove ? 1.0f : 0.0f);
		AssertTrue(s.pPage->GetGizmo(TG_Move, &sGizmo));
		AssertTrue(pViews->GetView(uiView)->GetDraw()->GetLinesView(&sView));
		AssertTrue(sGizmo.GetArm(&sView, &fArm));
		sFrom = TestSculptViewsPoint(asPlaces[1].x, asPlaces[1].y + sAxis.y * fArm * 0.7f, asPlaces[1].z + sAxis.z * fArm * 0.7f);
		TestSculptViewsDrag(&s, uiView, sFrom, TestSculptViewsPoint(sFrom.x, sFrom.y + sAxis.y, sFrom.z + sAxis.z));
		AssertSize(uiView, pViews->GetActiveIndex());
		AssertTrue(TestSculptViewsNear(TestSculptViewsPoint(asPlaces[1].x, asPlaces[1].y + sAxis.y, asPlaces[1].z + sAxis.z), pBox->msPosition));
		AssertTrue(s.pPage->Undo());
		AssertTrue(TestSculptViewsNear(asPlaces[1], pBox->msPosition));

		pViews->SetActive(uiOther);
		TestSculptViewsMake(&s, SP_Sphere);
		sCentre = TestSculptViewsPoint(0.5f, 0.0f, 0.25f);
		sEdge = TestSculptViewsPoint(1.0f, 0.0f, 0.25f);
		if ((iKind == TTK_Front) || (iKind == TTK_Back))
		{
			sCentre = TestSculptViewsPoint(0.5f, 0.25f, 0.0f);
			sEdge = TestSculptViewsPoint(1.0f, 0.25f, 0.0f);
		}
		else if ((iKind == TTK_Left) || (iKind == TTK_Right))
		{
			sCentre = TestSculptViewsPoint(0.0f, 0.25f, 0.5f);
			sEdge = TestSculptViewsPoint(0.0f, 0.25f, 1.0f);
		}
		TestSculptViewsDrag(&s, uiView, sCentre, sEdge);
		pSphere = s.pPage->GetCurrent();
		if ((s.pPage->GetScene()->NumObjects() != 3) || pSphere.IsNull())
		{
			AssertString("a sphere made", gaszTestSculptViewsKinds[iKind]);
		}
		else
		{
			pBase = pSphere->mpObject->mpBase;
			AssertTrue(TestSculptViewsNear(sCentre, pSphere->msPosition));
			AssertTrue(fabs(pBase->GetValue(0) - 0.5) < TEST_SCULPT_VIEWS_ERROR);
			AssertTrue(s.pPage->Undo());
		}
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		s.pPage->SetTool(NULL);
		s.pPage->SelectNone();
	}

	pBase = NULL;
	pSphere = NULL;
	pBox = NULL;
	pViews = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rectangle dragged is drawn in its own view alone.  A right click
// that makes a view active leaves what's selected and the tool, and the
// next ends the tool.  What Create is part way through in one view is
// dropped when another is made active.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsActivated(void)
{
	STestSculptStack	s;
	Ptr<CSceneViews>	pViews;
	SFloat32Vec3		asPlaces[2];
	int32				aiBefore[SCENE_VIEWS_NUM];
	size				i;

	ObjectsInit();
	s.Init();
	pViews = s.pPage->GetViews();
	TestSculptViewsBoxes(&s, asPlaces);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		aiBefore[i] = TestSculptViewsWhite(&s, i);
	}
	TestSculptViewsButton(&s, 1, 'P', TestSculptViewsPixel(10, 10));
	TestSculptViewsButton(&s, 1, 'M', TestSculptViewsPixel(90, 60));
	AssertTrue(strncmp(s.pPage->GetHelp(), "Let go to select", 16) == 0);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertBool(i == 1, TestSculptViewsWhite(&s, i) > aiBefore[i] + 100);
	}
	TestSculptViewsButton(&s, 1, 'R', TestSculptViewsPixel(90, 60));
	AssertTrue(strncmp(s.pPage->GetHelp(), "Click or drag selects", 21) == 0);

	s.Select(s.pPage->GetScene()->GetObjectAt(0));
	TestSculptViewsMake(&s, SP_Sphere);
	TestSculptViewsButton(&s, 0, 'r', TestSculptViewsPixel(20, 20));
	AssertSize(0, pViews->GetActiveIndex());
	AssertSize(1, s.pPage->GetSelection()->NumObjects());
	AssertTrue(dynamic_cast<CSculptCreateTool*>(&s.pPage->GetTool()) != NULL);
	TestSculptViewsButton(&s, 0, 'r', TestSculptViewsPixel(20, 20));
	AssertTrue(dynamic_cast<CSculptCreateTool*>(&s.pPage->GetTool()) == NULL);

	TestSculptViewsMake(&s, SP_Cylinder);
	TestSculptViewsDrag(&s, 0, TestSculptViewsPoint(0.0f, 0.0f, 0.0f), TestSculptViewsPoint(0.5f, 0.0f, 0.0f));
	AssertSize(3, s.pPage->GetBuilder()->NumPlaced());  //Its height is yet to come.
	AssertSize(2, s.pPage->GetScene()->NumObjects());
	TestSculptViewsButton(&s, 3, 'r', TestSculptViewsPixel(20, 20));
	AssertSize(3, pViews->GetActiveIndex());
	AssertSize(2, s.pPage->GetBuilder()->NumPlaced());
	AssertSize(2, s.pPage->GetScene()->NumObjects());
	AssertTrue(dynamic_cast<CSculptCreateTool*>(&s.pPage->GetTool()) != NULL);
	s.pPage->SetTool(NULL);

	pViews = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The status bar says how far apart the grid's lines are in the active view:
// in a flat one ten times further once they'd be too near.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsGrid(void)
{
	STestSculptStack	s;
	Ptr<CSceneView>		pView;
	STurntable			sView;

	ObjectsInit();
	s.Init();
	s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
	s.pWindow->RunPosted();
	AssertString("Grid 1", s.pPage->GetStatusBar()->GetGrid()->GetText());
	s.pPage->GetViews()->SetActive(0);
	pView = s.pPage->GetView();
	sView = pView->GetDraw()->GetView();
	sView.fDistance *= 10.0f;
	pView->GetDraw()->SetView(&sView);
	pView->GetDraw()->Draw(pView);
	s.pWindow->RunPosted();
	AssertString("Grid 10", s.pPage->GetStatusBar()->GetGrid()->GetText());
	sView.fDistance *= 0.1f;
	pView->GetDraw()->SetView(&sView);
	pView->GetDraw()->Draw(pView);
	s.pWindow->RunPosted();
	AssertString("Grid 1", s.pPage->GetStatusBar()->GetGrid()->GetText());

	pView = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The items of a view's menu that can be used are those from the names, and no
// others.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsMenuHas(Ptr<CMenuContainer> pMenu, const char** pszEnabled, size uiEnabled)
{
	Ptr<CCommand>	pCommand;
	size			uiFound;
	size			i;

	uiFound = 0;
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		pCommand = pMenu->GetItem(i)->GetCommand();
		if (pCommand->IsEnabled() && (uiFound < uiEnabled))
		{
			AssertString(pszEnabled[uiFound], pCommand->GetName());
		}
		uiFound += pCommand->IsEnabled() ? 1 : 0;
	}
	AssertSize(uiEnabled, uiFound);
}


//////////////////////////////////////////////////////////////////////////
//
// What a view's menu can do with nothing, one and several selected.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsMenu(void)
{
	STestSculptStack	s;
	Ptr<CMenuContainer>	pMenu;
	SFloat32Vec3		asPlaces[2];
	const char*			aszNothing[] = { "Edit.SelectObject", "Edit.Move", "Edit.Rotate", "Edit.Scale", "View.Wireframe", "View.Unlit", "View.EdgedFaces" };
	const char*			aszSelected[] = { "Edit.SelectObject", "Edit.Move", "Edit.Rotate", "Edit.Scale", "Edit.Isolate", "Edit.Hide", "Edit.Freeze", "Edit.Clone", "Edit.ObjectProperties", "View.Wireframe", "View.Unlit", "View.EdgedFaces" };
	const char*			aszHidden[] = { "Edit.SelectObject", "Edit.Move", "Edit.Rotate", "Edit.Scale", "Edit.UnhideAll", "View.Wireframe", "View.Unlit", "View.EdgedFaces" };

	ObjectsInit();
	s.Init();
	TestSculptViewsBoxes(&s, asPlaces);
	pMenu = s.pPage->GetView()->GetContextMenu();
	AssertSize(14, pMenu->NumItems());
	s.pPage->SelectNone();
	TestSculptViewsMenuHas(pMenu, aszNothing, 7);
	s.Select(s.pPage->GetScene()->GetObjectAt(0));
	TestSculptViewsMenuHas(pMenu, aszSelected, 12);
	s.pPage->SelectAll();
	AssertSize(2, s.pPage->GetSelection()->NumObjects());
	TestSculptViewsMenuHas(pMenu, aszSelected, 12);
	s.pPage->HideCommand();
	TestSculptViewsMenuHas(pMenu, aszHidden, 8);

	pMenu = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A right click opens the view's menu when it has nothing else to do: with
// Select or a transform tool in hand, but not when it makes the view active,
// ends a tool that doesn't stay, or puts back what's part way.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsRightClick(void)
{
	STestSculptStack	s;
	Ptr<CSceneViews>	pViews;
	Ptr<CMenuContainer>	pMenu;
	SFloat32Vec3		asPlaces[2];
	const char*			aszTools[] = { "Edit.SelectObject", "Edit.Move", "Edit.Rotate", "Edit.Scale" };
	SInt32Vec2			sWhere;
	size				i;

	ObjectsInit();
	s.Init();
	pViews = s.pPage->GetViews();
	TestSculptViewsBoxes(&s, asPlaces);
	sWhere = TestSculptViewsPixel(20, 30);

	TestSculptViewsButton(&s, 1, 'r', sWhere);
	AssertSize(1, pViews->GetActiveIndex());
	pMenu = pViews->GetView(1)->GetContextMenu();
	AssertFalse(pMenu->IsOpen());

	for (i = 0; i < sizeof(aszTools) / sizeof(aszTools[0]); i++)
	{
		AssertTrue(s.pCommands->Run(aszTools[i]));
		TestSculptViewsButton(&s, 1, 'r', sWhere);
		AssertTrue(pMenu->IsOpen());
		AssertTrue(abs(pMenu->GetPosition().x - pViews->GetView(1)->GetPosition().x - sWhere.x) < TEST_SCULPT_VIEWS_BORDER);
		AssertTrue(abs(pMenu->GetPosition().y - pViews->GetView(1)->GetPosition().y - sWhere.y) < TEST_SCULPT_VIEWS_BORDER);
		AssertTrue(s.pCommands->Find(aszTools[i])->IsChecked());
		pMenu->Close();
	}

	//A rectangle being dragged is given up, and so is a box part way, whose tool the next click ends.
	s.pPage->SelectCommand();
	TestSculptViewsButton(&s, 1, 'P', TestSculptViewsPixel(10, 10));
	TestSculptViewsButton(&s, 1, 'M', TestSculptViewsPixel(90, 60));
	TestSculptViewsButton(&s, 1, 'r', TestSculptViewsPixel(90, 60));
	AssertFalse(pMenu->IsOpen());
	TestSculptViewsButton(&s, 1, 'R', TestSculptViewsPixel(90, 60));

	TestSculptViewsMake(&s, SP_Cylinder);
	TestSculptViewsDrag(&s, 1, TestSculptViewsPoint(0.0f, 0.0f, 0.0f), TestSculptViewsPoint(0.5f, 0.0f, 0.0f));
	TestSculptViewsButton(&s, 1, 'r', sWhere);
	AssertFalse(pMenu->IsOpen());
	AssertTrue(dynamic_cast<CSculptCreateTool*>(&s.pPage->GetTool()) != NULL);
	TestSculptViewsButton(&s, 1, 'r', sWhere);
	AssertFalse(pMenu->IsOpen());
	AssertTrue(dynamic_cast<CSculptCreateTool*>(&s.pPage->GetTool()) == NULL);

	//An item clicked is done to what's selected, and the menu closes.
	s.Select(s.pPage->GetScene()->GetObjectAt(0));
	TestSculptViewsButton(&s, 1, 'r', sWhere);
	AssertTrue(pMenu->IsOpen());
	AssertString("Edit.Hide", pMenu->GetItem(5)->GetCommand()->GetName());
	pMenu->Click(pMenu->GetItem(5));
	AssertFalse(pMenu->IsOpen());
	AssertTrue(s.pPage->HasHidden());

	pMenu = NULL;
	pViews = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the view's pixels are the colour, a CSculptInstance's.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptViewsPixels(STestSculptStack* ps, size uiView, ARGB32 uiColour)
{
	Ptr<CSceneView>	pView;
	Ptr<CImage>		pImage;
	uint32			uiPixel;
	int32			iPixels;
	size			x;
	size			y;

	pView = ps->pPage->GetViews()->GetView(uiView);
	pView->GetDraw()->Draw(pView);
	pImage = pView->GetDraw()->GetImage();
	uiPixel = CookedVertexColour(uiColour) & 0xFFFFFF;
	iPixels = 0;
	for (y = 0; y < pImage->GetHeight(); y++)
	{
		for (x = 0; x < pImage->GetWidth(); x++)
		{
			iPixels += ((SculptTestViewPixel(pImage, (int32)x, (int32)y) & 0xFFFFFF) == uiPixel) ? 1 : 0;
		}
	}
	return iPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// An object's edges are its own colour, and white while it's selected,
// in the views that have them alone.  Its mesh has them already.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsEdges(void)
{
	STestSculptStack		s;
	Ptr<CSceneViews>		pViews;
	Ptr<CSculptInstance>	pFirst;
	Ptr<CSculptInstance>	pSecond;
	SFloat32Vec3			asPlaces[2];
	int32					iWhite;

	ObjectsInit();
	s.Init();
	pViews = s.pPage->GetViews();
	TestSculptViewsBoxes(&s, asPlaces);
	pFirst = s.pPage->GetScene()->GetObjectAt(0);
	pSecond = s.pPage->GetScene()->GetObjectAt(1);
	pFirst->muiColour = Set32BitColour((uint8)250, (uint8)40, (uint8)10, (uint8)255);
	pSecond->muiColour = Set32BitColour((uint8)20, (uint8)60, (uint8)240, (uint8)255);
	AssertTrue(s.pPage->GetBuilder()->FindBuilt(pFirst->mpObject)->mpMade->mpCooked->HasEdges());
	AssertSize(12, s.pPage->GetBuilder()->FindBuilt(pFirst->mpObject)->mpMade->mpCooked->NumEdges());
	AssertInt(0, TestSculptViewsPixels(&s, 1, pFirst->muiColour));

	pViews->GetView(1)->GetDraw()->SetShading(RSH_Wireframe);
	AssertTrue(TestSculptViewsPixels(&s, 1, pFirst->muiColour) > 20);
	AssertTrue(TestSculptViewsPixels(&s, 1, pSecond->muiColour) > 20);
	AssertInt(0, TestSculptViewsPixels(&s, 0, pFirst->muiColour));
	iWhite = TestSculptViewsWhite(&s, 1);

	s.Select(pFirst);
	AssertInt(0, TestSculptViewsPixels(&s, 1, pFirst->muiColour));
	AssertTrue(TestSculptViewsPixels(&s, 1, pSecond->muiColour) > 20);
	AssertTrue(TestSculptViewsWhite(&s, 1) > iWhite + 20);

	s.pPage->SelectNone();
	pViews->GetView(1)->GetDraw()->SetShading(RSH_Shaded);
	pViews->GetView(1)->GetDraw()->SetEdgesShown(true);
	AssertTrue(TestSculptViewsPixels(&s, 1, pFirst->muiColour) > 20);

	pFirst = NULL;
	pSecond = NULL;
	pViews = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's shown of the materials is chosen in the menu of any view's
// caption, for all of them, and one is ticked.  The objects are made again
// for it, and it's no step of the history.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsShow(void)
{
	const char*			aszShows[SSH_NumShows] = { "Show.Baked", "Show.Colour", "Show.Height", "Show.Shine", "Show.Gloss", "Show.Glow", "Show.LitBumps", "Show.Normals" };
	STestSculptStack	s;
	Ptr<CMenuContainer>	pMenu;
	Ptr<CMenuItem>		pItem;
	Ptr<CSculptJob>		pShown;
	SFloat32Vec3		asPlaces[2];
	size				uiSteps;
	size				i;
	size				j;

	ObjectsInit();
	s.Init();
	TestSculptViewsBoxes(&s, asPlaces);
	uiSteps = s.pPage->GetHistory()->NumDone();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pMenu = s.pPage->GetViews()->GetCaption(i)->GetContextMenu();
		pItem = pMenu->GetItem(pMenu->NumItems() - 1);
		AssertString("Show", pItem->GetText());
		AssertSize(SSH_NumShows, pItem->GetSubMenu()->NumItems());
		for (j = 0; j < SSH_NumShows; j++)
		{
			AssertTrue(pItem->GetSubMenu()->GetItem(j)->GetCommand() == s.pCommands->Find(aszShows[j]));
		}
	}

	for (i = SSH_NumShows; i-- > 0;)
	{
		pShown = s.pPage->GetBuilder()->FindBuilt(s.pPage->GetScene()->GetObjectAt(0)->mpObject)->mpMade;
		AssertTrue(s.pCommands->Run(aszShows[i]));
		s.pPage->GetBaker()->BakeFine();
		AssertInt((int32)i, s.pPage->GetShow());
		AssertTrue(s.pPage->GetBuilder()->FindBuilt(s.pPage->GetScene()->GetObjectAt(0)->mpObject)->mpMade != pShown);
		for (j = 0; j < SSH_NumShows; j++)
		{
			AssertBool(i == j, s.pCommands->Find(aszShows[j])->IsChecked());
		}
	}
	AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());

	pShown = NULL;
	pItem = NULL;
	pMenu = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//Each view's place, its grid and its shading are as they were kept: the third's grid is the only one hidden, the first is a
//wireframe and the second unlit with edges.
static void TestSculptViewsAre(Ptr<CSceneViews> pViews, STurntable* asKept)
{
	STurntable	sView;
	size		i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		sView = pViews->GetView(i)->GetDraw()->GetView();
		AssertInt(asKept[i].eKind, sView.eKind);
		AssertFloat(asKept[i].fDistance, sView.fDistance, 4);
		AssertFloat3(asKept[i].sTarget, &sView.sTarget, 4);
		AssertBool(i != 2, pViews->GetView(i)->GetDraw()->IsGridShown());
		AssertInt((i == 0) ? RSH_Wireframe : ((i == 1) ? RSH_Unlit : RSH_Shaded), pViews->GetView(i)->GetDraw()->GetShading());
		AssertBool(i == 1, pViews->GetView(i)->GetDraw()->AreEdgesShown());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The views are the scene's: Save keeps them and Open puts them back, and
// New leaves them.  Changing them is no unsaved work.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptViewsKept(void)
{
	STestSculptStack	s;
	CFileUtil			cFileUtil;
	Ptr<CSceneViews>	pViews;
	STurntable			asKept[SCENE_VIEWS_NUM];
	const char*			szDirectory;
	const char*			szFile;
	size				i;

	szDirectory = "Output" _FS_ "TestSculptViews";
	szFile = "Output" _FS_ "TestSculptViews" _FS_ "Views.DRG";
	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	s.Init();
	pViews = s.pPage->GetViews();
	pViews->GetView(0)->GetDraw()->SetKind(TTK_Right);
	pViews->GetView(1)->GetDraw()->Orbit(20, 10);
	pViews->GetView(2)->GetDraw()->Pan(30, 5);
	pViews->GetView(3)->GetDraw()->Zoom(2.0f);
	pViews->GetView(2)->GetDraw()->SetGridShown(false);
	pViews->GetView(0)->GetDraw()->SetShading(RSH_Wireframe);
	pViews->GetView(1)->GetDraw()->SetShading(RSH_Unlit);
	pViews->GetView(1)->GetDraw()->SetEdgesShown(true);
	pViews->SetActive(2);
	pViews->SetOne(true);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		asKept[i] = pViews->GetView(i)->GetDraw()->GetView();
	}
	AssertInt(TTK_Flat, asKept[1].eKind);
	AssertFalse(s.pPage->IsChanged());
	AssertTrue(s.pPage->Save(szFile));

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pViews->GetView(i)->GetDraw()->SetKind(TTK_Bottom);
		pViews->GetView(i)->GetDraw()->SetGridShown(i == 2);
		pViews->GetView(i)->GetDraw()->SetShading((i == 2) ? RSH_Wireframe : RSH_Shaded);
		pViews->GetView(i)->GetDraw()->SetEdgesShown(i == 2);
	}
	pViews->SetOne(false);
	pViews->SetActive(0);
	AssertTrue(s.pPage->Open(szFile));
	AssertSize(2, pViews->GetActiveIndex());
	AssertTrue(pViews->IsOne());
	TestSculptViewsAre(pViews, asKept);

	pViews->SetActive(1);
	s.pPage->NewScene();
	AssertSize(1, pViews->GetActiveIndex());
	AssertTrue(pViews->IsOne());
	TestSculptViewsAre(pViews, asKept);
	AssertFalse(s.pPage->IsChanged());

	pViews = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptViews(void)
{
	BeginTests();
	TestSculptViewsStart();
	TestSculptViewsTools();
	TestSculptViewsActivated();
	TestSculptViewsGrid();
	TestSculptViewsMenu();
	TestSculptViewsRightClick();
	TestSculptViewsEdges();
	TestSculptViewsShow();
	TestSculptViewsKept();
	TestStatistics();
}

