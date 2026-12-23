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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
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
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCreate(void)
{
	BeginTests();

	TestSculptCreateEmpty();
	TestSculptCreateDelete();

	TestStatistics();
}

