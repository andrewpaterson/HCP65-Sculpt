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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Numbers.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptCloneDialog.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


//Sculpt's page with no dialog: it answers Clone Options as it's told to, and counts how many times it was asked.
class CTestSculptClonePage : public CSculptPage
{
CONSTRUCTABLE(CTestSculptClonePage);
DESTRUCTABLE(CTestSculptClonePage);
public:
	bool	mbAnswer;  //False cancels it.
	bool	mbInstance;
	int32	miCopies;
	CChars	mszName;  //Empty for the one it's shown.
	int32	miAsked;
	bool	mbCopiesAsked;
	bool	mbInstanceShown;
	CChars	mszShown;

	void Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours)
	{
		mszName.Init();
		mszShown.Init();
		miAsked = 0;
		mbCopiesAsked = false;
		mbInstanceShown = false;
		Answer(true, false, 1);
		CSculptPage::Init(pWindow, psLook, pFontColours, false);
	}

	void Class(void) override
	{
		CSculptPage::Class();
		U_Bool(mbAnswer);
		U_Bool(mbInstance);
		U_Int32(miCopies);
		U_String(mszName);
		U_Int32(miAsked);
		U_Bool(mbCopiesAsked);
		U_Bool(mbInstanceShown);
		U_String(mszShown);
	}

	void Free(void) override
	{
		mszShown.Kill();
		mszName.Kill();
		CSculptPage::Free();
	}

	void Answer(bool bAnswer, bool bInstance, int32 iCopies)
	{
		mbAnswer = bAnswer;
		mbInstance = bInstance;
		miCopies = iCopies;
	}

protected:
	bool AskCloneOptions(SSculptCloneOptions* psOptions, bool bCopies, bool bName) override
	{
		miAsked++;
		mbCopiesAsked = bCopies;
		mbInstanceShown = psOptions->bInstance;
		mszShown.Set(psOptions->szName.Text());
		AssertTrue(bName == !psOptions->szName.Empty());
		psOptions->bInstance = mbInstance;
		if (bCopies)
		{
			psOptions->iCopies = miCopies;
		}
		if (!mszName.Empty())
		{
			psOptions->szName.Set(mszName.Text());
		}
		return mbAnswer;
	}
};


struct STestSculptClone
{
	Ptr<CWinRefWindowFactory>	pFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CFontColours>			pFontColours;
	Ptr<CWindowTheme>			pTheme;
	SDialogLook					sLook;
	Ptr<CTestSculptClonePage>	pPage;
	Ptr<CCommandSet>			pCommands;

	void	Init(void);
	void	Kill(void);
};


static bool TestSculptCloneTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return iTick < 3;
}


void STestSculptClone::Init(void)
{
	pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptCloneTick, NULL);
	AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
	pPage = OTMalloc<CTestSculptClonePage>(pWindow, &sLook, pFontColours);
	pWindow->SetContainer(pPage);
	pWindow->Layout();
	pCommands = OTMalloc<CCommandSet>();
	pPage->AddCommands(pCommands);
	SculptTestViewFront(pPage);
	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
}


void STestSculptClone::Kill(void)
{
	pCommands = NULL;
	pPage = NULL;
	sLook.Kill();
	pTheme = NULL;
	pFontColours = NULL;
	SculptTestWindowDone(pWindow, pFactory);
}


//////////////////////////////////////////////////////////////////////////
//
// A box a half its size, at a point.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptCloneBox(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pParent, float32 x, float32 y, float32 z)
{
	Ptr<CSculptInstance>	pBox;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sScale;

	pBox = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pParent);
	sPosition.Init(x, y, z);
	sScale.Init(0.5f, 0.5f, 0.5f);
	pPage->PlaceObject(pBox, &sPosition, NULL, &sScale);
	return pBox;
}


static void TestSculptCloneSelect(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond = Ptr<CSculptInstance>())
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OTMalloc<CSculptSelection>();
	pSelection->AddNew(pFirst);
	if (pSecond.IsNotNull())
	{
		pSelection->AddNew(pSecond);
	}
	pPage->Select(pSelection);
	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
}


//////////////////////////////////////////////////////////////////////////
//
// The left button pressed with Shift, at a point of the scene, moved to
// another and, unless bHeld, let go.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptCloneDrag(Ptr<CSculptPage> pPage, SFloat32Vec3 sFrom, SFloat32Vec3 sTo, bool bHeld)
{
	SComponentInputEvent	sEvent;
	SInt32Vec2				sWhere;

	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.bShift = true;
	sWhere = SculptTestWhere(pPage, &sFrom);
	sEvent.x = sWhere.x;
	sEvent.y = sWhere.y;
	pPage->GetView()->PressAction(&sEvent);
	sWhere = SculptTestWhere(pPage, &sTo);
	sEvent.x = sWhere.x;
	sEvent.y = sWhere.y;
	pPage->GetView()->MovementAction(&sEvent);
	if (!bHeld)
	{
		pPage->GetView()->ReleaseAction(&sEvent);
	}
}


//The Modify tab's first setting, the box's length, typed.
static void TestSculptCloneType(Ptr<CSculptPage> pPage, const char* szNumber)
{
	CNumberField*	pcField;

	pcField = dynamic_cast<CNumberField*>(&pPage->GetModifyPanel()->GetStack()->GetParameterField(0));
	pcField->BeginEdit();
	pcField->GetEdit()->SetText(szNumber);
	pcField->EndEdit(true);
}


static Ptr<CSculptBuilt> TestSculptCloneBuilt(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject)
{
	return pPage->GetBuilder()->FindBuilt(pObject->mpObject);
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Clone: where the original is, selected, with the next name and
// everything else the original's.  A copy changed leaves its original as
// it was, and an instance changed changes both.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCloneKinds(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptPage>		pPage;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pCopy;
		Ptr<CSculptInstance>	pInstance;
		Ptr<CSculptBuilt>		pBuilt;
		SFloat32Vec3			sRotation;
		size					uiSteps;

		sTest.Init();
		pPage = sTest.pPage;
		pBox = TestSculptCloneBox(pPage, NULL, 1, 2, 3);
		sRotation.Init(0.1f, 0.2f, 0.3f);
		pPage->PlaceObject(pBox, NULL, &sRotation, NULL);
		TestSculptCloneSelect(pPage, pBox);
		pPage->SetSelectedColour(Set32BitColour((uint8)10, (uint8)20, (uint8)30));
		pPage->GetBaker()->BakeFine();
		pBox->msPivotPosition.Init(0, 1, 0);
		uiSteps = pPage->GetHistory()->NumDone();

		//A copy: its mesh is the one there was, and nothing's asked for.
		pPage->CloneCommand();
		AssertInt(1, sTest.pPage->miAsked);
		AssertFalse(sTest.pPage->mbCopiesAsked);
		AssertString("Box02", sTest.pPage->mszShown.Text());
		AssertSize(2, pPage->GetScene()->NumObjects());
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertString("Clone", pPage->GetHistory()->GetUndoName());
		pCopy = pPage->GetCurrent();
		AssertTrue(pCopy == pPage->GetScene()->GetObjectAt(1));
		AssertSize(1, pPage->GetSelection()->NumObjects());
		AssertString("Box02", pCopy->mszName.Text());
		AssertFloat3(pBox->msPosition, &pCopy->msPosition, 6);
		AssertFloat3(pBox->msRotation, &pCopy->msRotation, 6);
		AssertFloat3(pBox->msScale, &pCopy->msScale, 6);
		AssertFloat3(pBox->msPivotPosition, &pCopy->msPivotPosition, 6);
		AssertInt((int32)pBox->muiColour, (int32)pCopy->muiColour);
		AssertFalse(pCopy->mpObject == pBox->mpObject);
		AssertTrue(pCopy->mpObject->mpBase == pBox->mpObject->mpBase);
		pBuilt = TestSculptCloneBuilt(pPage, pCopy);
		AssertFalse(pBuilt == TestSculptCloneBuilt(pPage, pBox));
		AssertTrue(pBuilt->mbMeshShown);
		AssertTrue(pBuilt->mpMade == TestSculptCloneBuilt(pPage, pBox)->mpMade);
		AssertSize(0, pPage->GetBuilder()->NumMaking());
		AssertFalse(pPage->GetModifyPanel()->IsUniqueShown());

		//Changed, only it is.
		TestSculptCloneType(pPage, "5");
		AssertDouble(5, Ptr<CSculptPrimitiveBase>(pCopy->mpObject->mpBase)->GetValue(0), 6);
		AssertDouble(1, Ptr<CSculptPrimitiveBase>(pBox->mpObject->mpBase)->GetValue(0), 6);
		pPage->GetBaker()->BakeFine();
		AssertFalse(pBuilt->mpMade == TestSculptCloneBuilt(pPage, pBox)->mpMade);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertTrue(pPage->GetCurrent() == pBox);
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		AssertTrue(pPage->Redo());
		AssertSize(2, pPage->GetScene()->NumObjects());
		AssertTrue(TestSculptCloneBuilt(pPage, pCopy)->mbMeshShown);
		AssertTrue(pPage->Undo());

		//An instance, given a name.
		sTest.pPage->mszName.Set("Crate 7");
		sTest.pPage->Answer(true, true, 1);
		pPage->CloneCommand();
		AssertFalse(sTest.pPage->mbInstanceShown);
		pInstance = pPage->GetCurrent();
		AssertString("Crate 7", pInstance->mszName.Text());
		AssertTrue(pInstance->mpObject == pBox->mpObject);
		AssertSize(1, pPage->GetBuilder()->NumBuilt());
		AssertTrue(pPage->GetModifyPanel()->IsUniqueShown());
		TestSculptCloneType(pPage, "4");
		AssertDouble(4, Ptr<CSculptPrimitiveBase>(pBox->mpObject->mpBase)->GetValue(0), 6);
		AssertTrue(pPage->Undo());

		//The next is asked with what was answered last, and cancelled it's as if it hadn't been.
		uiSteps = pPage->GetHistory()->NumSteps();
		sTest.pPage->Answer(false, false, 1);
		pPage->CloneCommand();
		AssertTrue(sTest.pPage->mbInstanceShown);
		AssertString("Crate 08", sTest.pPage->mszShown.Text());
		AssertSize(2, pPage->GetScene()->NumObjects());
		AssertSize(2, pPage->GetBuilder()->NumPlaced());
		AssertSize(uiSteps, pPage->GetHistory()->NumSteps());
		AssertFalse(pPage->IsCloning());

		//Undone, there's no other for it to be an instance of.
		TestSculptCloneSelect(pPage, pBox);
		AssertTrue(pPage->GetModifyPanel()->IsUniqueShown());
		AssertTrue(pPage->Undo());
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertFalse(pPage->GetModifyPanel()->IsUniqueShown());

		pBuilt = NULL;
		pInstance = NULL;
		pCopy = NULL;
		pBox = NULL;
		pPage = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A drag with Shift draws clones and leaves what's selected where it is.
// Let go it asks, and makes as many as it's told, each as much further
// along: one step.  A right click part way, or Cancel, leaves nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCloneDrags(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptPage>		pPage;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pClone;
		SComponentInputEvent	sEvent;
		SFloat32Vec3			sStep;
		SFloat32Vec3			sAt;
		CChars					szName;
		float32					fTurn;
		float32					fScale;
		size					uiSteps;
		size					i;

		sTest.Init();
		pPage = sTest.pPage;
		pBox = TestSculptCloneBox(pPage, NULL, 0, 0, 0);
		pPage->GetBaker()->BakeFine();
		TestSculptCloneSelect(pPage, pBox);
		AssertTrue(sTest.pCommands->Run("Edit.Move"));
		AssertTrue(sTest.pCommands->Run("Edit.SelectionLock"));  //So a drag that starts anywhere is of the box, over the ground.
		uiSteps = pPage->GetHistory()->NumSteps();

		//Held, a clone is drawn and is in no scene; a right click puts it all back.
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1, 0, 0), true);
		AssertTrue(pPage->IsCloning());
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertSize(2, pPage->GetBuilder()->NumPlaced());
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pBox->msPosition, 6);
		AssertTrue(pPage->GetBuilder()->GetPlaced(1)->mpInstance->msPosition.x > 0.5f);
		AssertTrue(pPage->GetBuilder()->GetPlaced(1)->mbInScene);
		memset(&sEvent, 0, sizeof(sEvent));
		pPage->GetView()->RightPressAction(&sEvent);
		pPage->GetView()->RightReleaseAction(&sEvent);
		pPage->GetView()->ReleaseAction(&sEvent);
		AssertFalse(pPage->IsCloning());
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		AssertSize(uiSteps, pPage->GetHistory()->NumSteps());
		sTest.pWindow->Show();
		AssertInt(0, sTest.pPage->miAsked);

		//Five copies: the window's next tick asks.
		sTest.pPage->Answer(true, false, 5);
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1, 0, 0), false);
		AssertInt(0, sTest.pPage->miAsked);
		AssertSize(1, pPage->GetScene()->NumObjects());
		sStep = pPage->GetBuilder()->GetPlaced(1)->mpInstance->msPosition;
		pPage->GetBaker()->BakeFine();  //What the page has posted is taken back, but not this.
		sTest.pWindow->Show();
		AssertInt(1, sTest.pPage->miAsked);
		AssertTrue(sTest.pPage->mbCopiesAsked);
		AssertSize(6, pPage->GetScene()->NumObjects());
		AssertSize(6, pPage->GetBuilder()->NumPlaced());
		AssertSize(5, pPage->GetSelection()->NumObjects());
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pBox->msPosition, 6);
		for (i = 1; i <= 5; i++)
		{
			pClone = pPage->GetScene()->GetObjectAt(i);
			sAt = sStep * (float32)i;
			AssertFloat3(sAt, &pClone->msPosition, 4);
			szName.Init("Box0");
			szName.Append((int32)i + 1);
			AssertString(szName.Text(), pClone->mszName.Text());
			szName.Kill();
			AssertTrue(TestSculptCloneBuilt(pPage, pClone)->mbMeshShown);
		}
		AssertSize(6, pPage->GetBuilder()->NumBuilt());
		AssertTrue(pPage->Undo());
		AssertSize(1, pPage->GetScene()->NumObjects());
		AssertTrue(pPage->GetCurrent() == pBox);

		//Cancel leaves nothing.
		sTest.pPage->Answer(false, false, 5);
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1, 0, 0), false);
		sTest.pWindow->Show();
		AssertInt(2, sTest.pPage->miAsked);
		AssertSize(1, pPage->GetBuilder()->NumPlaced());

		//Neither does an undo before the answer, which there's then nobody to ask for.
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1, 0, 0), false);
		pPage->Undo(true);
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		sTest.pWindow->Show();
		AssertInt(2, sTest.pPage->miAsked);
		AssertTrue(pPage->Redo(true));
		AssertFalse(pPage->IsSelectionLocked());  //Nothing was selected for a moment.
		AssertTrue(sTest.pCommands->Run("Edit.SelectionLock"));

		//Turned: each is as much further round, by what the first was.
		sTest.pPage->Answer(true, true, 3);
		AssertTrue(sTest.pCommands->Run("Edit.Rotate"));
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1.6f, 0, 0), false);
		sTest.pWindow->Show();
		AssertSize(4, pPage->GetScene()->NumObjects());
		fTurn = pPage->GetScene()->GetObjectAt(1)->msRotation.y;
		AssertTrue(fabsf(fTurn) > 0.05f);
		AssertFloat(2.0f * fTurn, pPage->GetScene()->GetObjectAt(2)->msRotation.y, 4);
		AssertFloat(3.0f * fTurn, pPage->GetScene()->GetObjectAt(3)->msRotation.y, 4);
		AssertSize(1, pPage->GetBuilder()->NumBuilt());
		AssertTrue(pPage->Undo());

		//Scaled: each is as many times as large as the one before.
		AssertTrue(sTest.pCommands->Run("Edit.Scale"));
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-2, 0.3f, 0), false);
		sTest.pWindow->Show();
		AssertSize(4, pPage->GetScene()->NumObjects());
		fScale = pPage->GetScene()->GetObjectAt(1)->msScale.x / 0.5f;
		AssertTrue(fScale > 1.05f);
		AssertFloat(0.5f * fScale * fScale, pPage->GetScene()->GetObjectAt(2)->msScale.x, 3);
		AssertFloat(0.5f * fScale * fScale * fScale, pPage->GetScene()->GetObjectAt(3)->msScale.x, 3);
		AssertTrue(pPage->Undo());

		//Pivots alone aren't cloned: Shift is nothing to them.
		AssertTrue(sTest.pCommands->Run("Edit.Move"));
		pPage->SetPivotOnly(true);
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1, 0, 0), false);
		AssertFalse(pPage->IsCloning());
		AssertString("Move Pivot", pPage->GetHistory()->GetUndoName());
		pPage->SetPivotOnly(false);

		pClone = NULL;
		pBox = NULL;
		pPage = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// As many copies as can be asked for: all drawn, none made again, one step.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCloneMany(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptPage>		pPage;
		Ptr<CSculptInstance>	pBox;
		size					i;
		bool					bDrawn;
		int64					iTime;

		sTest.Init();
		pPage = sTest.pPage;
		pBox = TestSculptCloneBox(pPage, NULL, 0, 0, 0);
		pPage->GetBaker()->BakeFine();
		TestSculptCloneSelect(pPage, pBox);
		AssertTrue(sTest.pCommands->Run("Edit.Move"));
		AssertTrue(sTest.pCommands->Run("Edit.SelectionLock"));
		sTest.pPage->Answer(true, false, SCULPT_CLONES_MOST);
		TestSculptCloneDrag(pPage, SFloat32Vec3(-2, 0, 0), SFloat32Vec3(-1, 0, 0), false);
		iTime = GetDebugMicroseconds();
		pPage->AskForClones();
		if (getenv("SCULPT_CLONE_TIMES") != NULL)
		{
			printf("cloned in %d ms\n", (int)((GetDebugMicroseconds() - iTime) / 1000));
		}
		AssertSize(SCULPT_CLONES_MOST + 1, pPage->GetScene()->NumObjects());
		AssertSize(0, pPage->GetBuilder()->NumMaking());
		bDrawn = true;
		for (i = 0; i < pPage->GetBuilder()->NumPlaced(); i++)
		{
			bDrawn = bDrawn && pPage->GetBuilder()->GetPlaced(i)->mbInScene;
		}
		AssertTrue(bDrawn);
		iTime = GetDebugMicroseconds();
		AssertTrue(pPage->Undo());
		if (getenv("SCULPT_CLONE_TIMES") != NULL)
		{
			printf("undone in %d ms\n", (int)((GetDebugMicroseconds() - iTime) / 1000));
		}
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		AssertSize(1, pPage->GetBuilder()->NumBuilt());

		pBox = NULL;
		pPage = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two selected, one under the other: its clone is under the other's clone
// and moves with it.  One whose parent isn't selected is under its parent.
// Unlink leaves a child where it is.  A child that's before its parent in
// the scene's list is drawn under it again when both are put back.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCloneLinked(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptPage>		pPage;
		Ptr<CSculptInstance>	pChild;
		Ptr<CSculptInstance>	pParent;
		Ptr<CSculptInstance>	pChildClone;
		Ptr<CSculptInstance>	pParentClone;
		SFloat4x4				sWas;
		SFloat4x4				sNow;
		size					i;

		sTest.Init();
		pPage = sTest.pPage;
		pChild = TestSculptCloneBox(pPage, NULL, 1, 1, 0);
		pParent = TestSculptCloneBox(pPage, NULL, 0, 0, 0);
		AssertTrue(pPage->Link(pChild, pParent));
		CSculptBuilder::WorldMatrix(&pChild, &sWas);

		sTest.pPage->Answer(true, false, 1);
		TestSculptCloneSelect(pPage, pChild, pParent);
		pPage->CloneCommand();
		AssertSize(4, pPage->GetScene()->NumObjects());
		pChildClone = pPage->GetSelection()->GetObjectAt(0);
		pParentClone = pPage->GetSelection()->GetObjectAt(1);
		AssertString("Box03", pChildClone->mszName.Text());
		AssertString("Box04", pParentClone->mszName.Text());
		AssertTrue(pChildClone->mpParent == pParentClone);
		AssertTrue(pParentClone->mpParent.IsNull());
		CSculptBuilder::WorldMatrix(&pChildClone, &sNow);
		AssertFloat(sWas.pos.x, sNow.pos.x, 5);
		AssertTrue(pPage->GetBuilder()->FindPlaced(pChildClone)->GetConnection()->mpParent ==
			pPage->GetBuilder()->FindPlaced(pParentClone)->GetConnection());

		//Deleted and put back, it hangs where it did.
		pPage->DeleteCommand();
		AssertSize(2, pPage->GetBuilder()->NumPlaced());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->GetBuilder()->FindPlaced(pChildClone)->GetConnection()->mpParent ==
			pPage->GetBuilder()->FindPlaced(pParentClone)->GetConnection());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->GetBuilder()->FindPlaced(pChildClone)->GetConnection()->mpParent ==
			pPage->GetBuilder()->FindPlaced(pParentClone)->GetConnection());
		AssertTrue(pPage->Undo());

		TestSculptCloneSelect(pPage, pChild);
		pPage->CloneCommand();
		AssertTrue(pPage->GetCurrent()->mpParent == pParent);
		AssertTrue(pPage->Undo());

		//Unlink.
		TestSculptCloneSelect(pPage, pParent);
		AssertFalse(sTest.pCommands->Run("Edit.Unlink"));
		TestSculptCloneSelect(pPage, pChild);
		AssertTrue(sTest.pCommands->Run("Edit.Unlink"));
		AssertTrue(pChild->mpParent.IsNull());
		AssertString("Unlink", pPage->GetHistory()->GetUndoName());
		CSculptBuilder::WorldMatrix(&pChild, &sNow);
		for (i = 0; i < 16; i++)
		{
			AssertFloat((&sWas.x.x)[i], (&sNow.x.x)[i], 5);
		}
		AssertTrue(pPage->Undo());
		AssertTrue(pChild->mpParent == pParent);

		pParentClone = NULL;
		pChildClone = NULL;
		pParent = NULL;
		pChild = NULL;
		pPage = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Make Unique: an instance has its own, drawn as it was with nothing made
// again, and what hangs from it still does.  Of a whole set of instances
// each ends with its own, and the last keeps the one there was.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCloneUnique(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptPage>		pPage;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pInstance;
		Ptr<CSculptInstance>	pChild;
		Ptr<CSculptObject>		pShared;
		Ptr<CSculptObject>		pOwn;

		sTest.Init();
		pPage = sTest.pPage;
		pBox = TestSculptCloneBox(pPage, NULL, 0, 0, 0);
		pPage->GetBaker()->BakeFine();
		sTest.pPage->Answer(true, true, 1);
		TestSculptCloneSelect(pPage, pBox);
		AssertFalse(sTest.pCommands->Run("Edit.MakeUnique"));
		pPage->CloneCommand();
		pInstance = pPage->GetCurrent();
		pChild = TestSculptCloneBox(pPage, pInstance, 2, 0, 0);
		pShared = pBox->mpObject;

		TestSculptCloneSelect(pPage, pInstance);
		AssertTrue(pPage->GetModifyPanel()->IsUniqueShown());
		pPage->GetModifyPanel()->GetUniqueButton()->Click();
		AssertFalse(pPage->GetModifyPanel()->IsUniqueShown());
		pOwn = pInstance->mpObject;
		AssertFalse(pOwn == pShared);
		AssertTrue(pBox->mpObject == pShared);
		AssertString("Make Unique", pPage->GetHistory()->GetUndoName());
		AssertTrue(TestSculptCloneBuilt(pPage, pInstance)->mbMeshShown);
		AssertTrue(TestSculptCloneBuilt(pPage, pInstance)->mpMade == TestSculptCloneBuilt(pPage, pBox)->mpMade);
		AssertTrue(pPage->GetBuilder()->FindPlaced(pInstance)->mbInScene);
		AssertTrue(pPage->GetMeshEditor() == TestSculptCloneBuilt(pPage, pInstance)->mpEditor);
		AssertTrue(pPage->GetBuilder()->FindPlaced(pChild)->GetConnection()->mpParent == pPage->GetBuilder()->FindPlaced(pInstance)->GetConnection());

		//Changed after, only it is; undone, both are the one again.
		TestSculptCloneType(pPage, "5");
		AssertDouble(1, Ptr<CSculptPrimitiveBase>(pBox->mpObject->mpBase)->GetValue(0), 6);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertTrue(pInstance->mpObject == pShared);
		AssertSize(2, pPage->GetBuilder()->NumBuilt());  //The box's and the child's.
		AssertTrue(pPage->GetModifyPanel()->IsUniqueShown());
		AssertTrue(pPage->GetBuilder()->FindPlaced(pInstance)->mbInScene);
		AssertTrue(pPage->Redo());
		AssertTrue(pInstance->mpObject == pOwn);
		AssertTrue(pPage->Undo());

		//Both at once.
		TestSculptCloneSelect(pPage, pBox, pInstance);
		AssertTrue(sTest.pCommands->Run("Edit.MakeUnique"));
		AssertFalse(pBox->mpObject == pShared);
		AssertTrue(pInstance->mpObject == pShared);
		AssertFalse(sTest.pCommands->Run("Edit.MakeUnique"));
		AssertFalse(pPage->MakeUnique(pPage->GetSelection()));
		AssertTrue(pPage->Undo());
		AssertTrue(pBox->mpObject == pShared);

		pOwn = NULL;
		pShared = NULL;
		pChild = NULL;
		pInstance = NULL;
		pBox = NULL;
		pPage = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each command is greyed with nothing to act on, and isn't with something.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptCloneEnabled(Ptr<CCommandSet> pCommands, const char* szEnabled)
{
	static const char*	aszCommands[] = { "Edit.Delete", "Edit.Clone", "Edit.MakeUnique", "Edit.Unlink", "Edit.SelectAll", "Edit.SelectNone",
		"Edit.SelectInvert", "Edit.SelectionLock", "Edit.Isolate", "Edit.Hide", "Edit.UnhideAll", "Edit.Freeze", "Edit.UnfreezeAll" };
	CChars				szFound;
	size				i;

	AssertSize(sizeof(aszCommands) / sizeof(aszCommands[0]), StrLen(szEnabled));
	szFound.Init();
	for (i = 0; i < sizeof(aszCommands) / sizeof(aszCommands[0]); i++)
	{
		szFound.Append(pCommands->Find(aszCommands[i])->IsEnabled() ? '1' : '0');
	}
	AssertString(szEnabled, szFound.Text());
	szFound.Kill();
}


void TestSculptCloneCommands(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptPage>		pPage;
		Ptr<CSculptInstance>	pBox;

		sTest.Init();
		pPage = sTest.pPage;
		AssertTrue(sTest.pCommands->FindKeys("Control+V", SCENE_VIEW_CONTEXT) == sTest.pCommands->Find("Edit.Clone"));
		AssertTrue(sTest.pCommands->FindKeys("Control+V", NULL).IsNull());  //A text field's elsewhere.
		TestSculptCloneEnabled(sTest.pCommands, "0000000000000");
		pBox = TestSculptCloneBox(pPage, NULL, 0, 0, 0);
		TestSculptCloneEnabled(sTest.pCommands, "0000101000000");
		TestSculptCloneSelect(pPage, pBox);
		TestSculptCloneEnabled(sTest.pCommands, "1100111111010");
		sTest.pPage->Answer(true, true, 1);
		AssertTrue(sTest.pCommands->Run("Edit.Clone"));
		AssertTrue(pPage->Link(pPage->GetCurrent(), pBox));
		TestSculptCloneEnabled(sTest.pCommands, "1111111111010");
		AssertTrue(sTest.pCommands->Run("Edit.Hide"));
		TestSculptCloneEnabled(sTest.pCommands, "0000101000100");
		AssertTrue(sTest.pCommands->Run("Edit.UnhideAll"));
		TestSculptCloneSelect(pPage, pBox);
		AssertTrue(sTest.pCommands->Run("Edit.Isolate"));
		AssertTrue(sTest.pCommands->Run("Edit.Freeze"));
		TestSculptCloneEnabled(sTest.pCommands, "0000101010001");  //Isolate ends what it began.

		pBox = NULL;
		pPage = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//Clicks OK at the dialog's first tick.
struct STestSculptCloneClick
{
	Ptr<CDialog>	pDialog;

	void Tick(void) { pDialog->OKClicked(); }
};


//////////////////////////////////////////////////////////////////////////
//
// Clone Options: what it shows is what it was given, and it gives back
// what's chosen.  OK does nothing with a number there can't be.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCloneDialog(void)
{
	ObjectsInit();
	{
		STestSculptClone		sTest;
		Ptr<CSculptCloneDialog>	pDialog;
		SSculptCloneOptions		sOptions;
		STestSculptCloneClick	sClick;
		size					i;
		static const char*		aszWrong[] = { "0", "-1", "", "x", "1001" };

		sTest.Init();
		sOptions.Init();
		sOptions.bInstance = true;
		sOptions.iCopies = 3;
		sOptions.szName.Set("Box02");
		pDialog = OTMalloc<CSculptCloneDialog>(sTest.pWindow, &sTest.sLook, &sOptions, true, true);
		AssertInt(1, pDialog->GetKindBox()->GetSelected());
		AssertString("3", pDialog->GetCopiesField()->GetText());
		AssertString("Box02", pDialog->GetNameField()->GetText());
		if (getenv("SCULPT_CLONE_PICTURE") != NULL)
		{
			sClick.pDialog = pDialog->GetDialog();
			pDialog->GetDialog()->SetTicker(&sClick, &STestSculptCloneClick::Tick);
			AssertTrue(pDialog->Show());
			SavePNG(pDialog->GetDialog()->GetWindow()->GetCanvas()->ReadPixels(), getenv("SCULPT_CLONE_PICTURE"));
			pDialog->GetDialog()->ClearTicker();
			sClick.pDialog = NULL;
		}
		for (i = 0; i < sizeof(aszWrong) / sizeof(aszWrong[0]); i++)
		{
			pDialog->GetCopiesField()->SetText(aszWrong[i]);
			AssertFalse(pDialog->Approve());
		}
		pDialog->GetCopiesField()->SetText("1000");
		pDialog->GetKindBox()->Select(0);
		pDialog->GetNameField()->SetText("Crate");
		sClick.pDialog = pDialog->GetDialog();
		pDialog->GetDialog()->SetTicker(&sClick, &STestSculptCloneClick::Tick);
		AssertTrue(pDialog->Show());
		pDialog->GetDialog()->ClearTicker();
		sClick.pDialog = NULL;
		pDialog->Get(&sOptions);
		AssertFalse(sOptions.bInstance);
		AssertInt(1000, sOptions.iCopies);
		AssertString("Crate", sOptions.szName.Text());
		pDialog->GetNameField()->SetText("");
		pDialog->Get(&sOptions);
		AssertString("Crate", sOptions.szName.Text());

		//Edit's, of several.
		sOptions.iCopies = 1;
		pDialog = OTMalloc<CSculptCloneDialog>(sTest.pWindow, &sTest.sLook, &sOptions, false, false);
		AssertTrue(pDialog->GetCopiesField().IsNull());
		AssertTrue(pDialog->GetNameField().IsNull());
		AssertTrue(pDialog->Approve());
		pDialog->Get(&sOptions);
		AssertInt(1, sOptions.iCopies);

		pDialog = NULL;
		sOptions.Kill();
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptClone(void)
{
	BeginTests();

	TestSculptCloneKinds();
	TestSculptCloneDrags();
	TestSculptCloneMany();
	TestSculptCloneLinked();
	TestSculptCloneUnique();
	TestSculptCloneCommands();
	TestSculptCloneDialog();

	TestStatistics();
}

