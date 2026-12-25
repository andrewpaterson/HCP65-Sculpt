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
#include "SculptLib/SculptCloneDialog.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


struct STestSculptOperands
{
	Ptr<CWinRefWindowFactory>	pFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CFontColours>			pFontColours;
	Ptr<CWindowTheme>			pTheme;
	SDialogLook					sLook;
	Ptr<CSculptPage>			pPage;

	void	Init(void);
	void	Kill(void);
};


static bool TestSculptOperandsNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


void STestSculptOperands::Init(void)
{
	pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptOperandsNoTick, NULL);
	AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
	pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
	pWindow->SetContainer(pPage);
	pWindow->Layout();
	SculptTestViewFront(pPage);
	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
}


void STestSculptOperands::Kill(void)
{
	pPage = NULL;
	sLook.Kill();
	pTheme = NULL;
	pFontColours = NULL;
	SculptTestWindowDone(pWindow, pFactory);
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere of a radius, at a point, of the scene.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptOperandsSphere(Ptr<CSculptPage> pPage, float64 fRadius, float32 x, float32 y = 0.0f)
{
	Ptr<CMeshModifier>		pSettings;
	Ptr<CSculptInstance>	pSphere;
	SFloat32Vec3			sPosition;

	pSettings = GetSculptPrimitive(SP_Sphere)->fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fRadius);
	pSphere = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere, &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), NULL);
	sPosition.Init(x, y, 0);
	pPage->PlaceObject(pSphere, &sPosition, NULL, NULL);
	return pSphere;
}


static void TestSculptOperandsSelect(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond = Ptr<CSculptInstance>())
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OTMalloc<CSculptSelection>();
	pSelection->AddNew(pFirst);
	if (pSecond.IsNotNull())
	{
		pSelection->AddNew(pSecond);
	}
	pPage->Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// A compound of spheres of radius 1 at -0.5 and 0.5, and of 0.5 at 0, 1.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptOperandsThree(Ptr<CSculptPage> pPage)
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OTMalloc<CSculptSelection>();
	pSelection->AddNew(TestSculptOperandsSphere(pPage, 1.0, 0.5f));
	pSelection->AddNew(TestSculptOperandsSphere(pPage, 0.5, 0.0f, 1.0f));
	pSelection->AddNew(TestSculptOperandsSphere(pPage, 1.0, -0.5f));
	pPage->Select(pSelection);
	AssertTrue(pPage->MakeCompound() == NULL);
	return pPage->GetCurrent();
}


static CSculptCompoundBase* TestSculptOperandsBase(Ptr<CSculptInstance> pCompound)
{
	return dynamic_cast<CSculptCompoundBase*>(&pCompound->mpObject->mpBase);
}


//The compound's operands' names, in order, with a space between.
static void TestSculptOperandsNames(Ptr<CSculptInstance> pCompound, const char* szExpected)
{
	CSculptCompoundBase*	pcBase;
	CChars					szNames;
	size					i;

	pcBase = TestSculptOperandsBase(pCompound);
	szNames.Init();
	for (i = 0; i < pcBase->NumOperands(); i++)
	{
		if (i > 0)
		{
			szNames.Append(' ');
		}
		szNames.Append(pcBase->GetOperand(i)->mpInstance->mszName.Text());
		AssertPointer(&pCompound, &pcBase->GetOperand(i)->mpInstance->mpParent);
	}
	AssertString(szExpected, szNames.Text());
	szNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The shape last made of pObject, in its own space, goes from the one
// corner to the other, across and up.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptOperandsIs(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject, float32 fLeft, float32 fBottom, float32 fRight, float32 fTop)
{
	Ptr<CSculptBuilt>	pBuilt;

	pBuilt = pPage->GetBuilder()->FindBuilt(pObject->mpObject);
	AssertTrue(pBuilt.IsNotNull());
	AssertFloat(fLeft, pBuilt->msBounds.sMinimum.x, 4);
	AssertFloat(fBottom, pBuilt->msBounds.sMinimum.y, 4);
	AssertFloat(fRight, pBuilt->msBounds.sMaximum.x, 4);
	AssertFloat(fTop, pBuilt->msBounds.sMaximum.y, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// How high the mesh made of pObject goes.  A half space doesn't cut a
// shape's bounds, only the shape.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestSculptOperandsTop(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject)
{
	Ptr<CMesh>	pMesh;
	float32		fTop;
	int			i;

	pMesh = pPage->GetBuilder()->FindBuilt(pObject->mpObject)->mpEditor->GetOutput();
	AssertTrue(pMesh->NumCorners() > 0);
	fTop = -1000.0f;
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		if (pMesh->GetPosition(i)->y > fTop)
		{
			fTop = pMesh->GetPosition(i)->y;
		}
	}
	return fTop;
}


static void TestSculptOperandsAt(Ptr<CSculptInstance> pObject, float32 x, float32 y)
{
	SFloat4x4	sWorld;

	CSculptBuilder::WorldMatrix(&pObject, &sWorld);
	AssertFloat(x, sWorld.pos.x, 4);
	AssertFloat(y, sWorld.pos.y, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// What's selected is made a compound, where the current object is and with
// its material, and each stays where it was: one step.  A child of an
// operand hangs from the compound.  What can't be an operand changes
// nothing, and says why.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsMake(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptInstance>		pChild;
		Ptr<CSculptInstance>		pPlane;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptMaterial>		pMaterial;
		SFloat32Vec3				sPosition;
		size						uiSteps;

		s.Init();
		AssertTrue(s.pPage->MakeCompound() != NULL);  //Of nothing.

		pFirst = TestSculptOperandsSphere(s.pPage, 1.0, -0.5f);
		pSecond = TestSculptOperandsSphere(s.pPage, 0.5, 1.0f, 1.0f);
		pChild = TestSculptOperandsSphere(s.pPage, 0.25, 3.0f);
		AssertTrue(s.pPage->Link(pChild, pSecond));
		pMaterial = s.pPage->NewMaterial(0);
		TestSculptOperandsSelect(s.pPage, pFirst, pSecond);
		s.pPage->AssignMaterial(pMaterial, s.pPage->GetSelection());
		uiSteps = s.pPage->GetHistory()->NumDone();

		AssertTrue(s.pPage->MakeCompound() == NULL);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertString("Create Compound", s.pPage->GetHistory()->GetUndoName());
		pCompound = s.pPage->GetCurrent();
		AssertString("Compound01", pCompound->mszName.Text());
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		AssertPointer(&pChild, &s.pPage->GetScene()->GetObjectAt(0));
		AssertPointer(&pCompound, &s.pPage->GetScene()->GetObjectAt(1));
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01");  //The current one, chosen last, first.
		AssertPointer(&pMaterial, &pCompound->mpObject->GetMaterial());
		AssertTrue(pFirst->mpObject->GetMaterial().IsNull());
		AssertPointer(&pCompound, &pChild->mpParent);
		TestSculptOperandsAt(pCompound, 1.0f, 1.0f);
		TestSculptOperandsAt(pFirst, -0.5f, 0.0f);
		TestSculptOperandsAt(pSecond, 1.0f, 1.0f);
		TestSculptOperandsAt(pChild, 3.0f, 0.0f);
		TestSculptOperandsIs(s.pPage, pCompound, -2.5f, -2.0f, 0.5f, 0.5f);
		AssertSize(4, s.pPage->GetBuilder()->NumPlaced());
		AssertTrue(s.pPage->GetBuilder()->FindPlaced(pCompound)->mbInScene);
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pFirst)->mbInScene);  //Only the compound is drawn.
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pSecond)->mbInScene);

		AssertTrue(s.pPage->Undo());
		AssertSize(3, s.pPage->GetScene()->NumObjects());
		AssertPointer(&pFirst, &s.pPage->GetScene()->GetObjectAt(0));
		AssertPointer(&pSecond, &s.pPage->GetScene()->GetObjectAt(1));
		AssertPointer(&pSecond, &pChild->mpParent);
		AssertPointer(&pMaterial, &pFirst->mpObject->GetMaterial());
		AssertTrue(pFirst->mpParent.IsNull());
		AssertSize(2, s.pPage->GetSelection()->NumObjects());
		TestSculptOperandsAt(pFirst, -0.5f, 0.0f);
		AssertSize(3, s.pPage->GetBuilder()->NumPlaced());
		AssertTrue(s.pPage->GetBuilder()->FindPlaced(pFirst)->mbInScene);
		AssertTrue(s.pPage->Redo());
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01");
		TestSculptOperandsIs(s.pPage, pCompound, -2.5f, -2.0f, 0.5f, 0.5f);
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pFirst)->mbInScene);

		//Another added to it, which its child would be: that hangs from the world, as the compound can't hang from itself.
		AssertTrue(s.pPage->AddOperand(pCompound, pChild) == NULL);
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01 Sphere03");
		TestSculptOperandsAt(pChild, 3.0f, 0.0f);
		TestSculptOperandsIs(s.pPage, pCompound, -2.5f, -2.0f, 2.25f, 0.5f);
		AssertTrue(s.pPage->AddOperand(pCompound, pChild) != NULL);  //It's one already.
		AssertTrue(s.pPage->Undo());
		AssertSize(2, s.pPage->GetScene()->NumObjects());

		//What can't be one.
		uiSteps = s.pPage->GetHistory()->NumSteps();
		AssertTrue(s.pPage->AddOperand(pCompound, pCompound) != NULL);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumSteps());
		pPlane = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Plane), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), NULL);
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.pPage->AddOperand(pCompound, pPlane) != NULL);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		TestSculptOperandsSelect(s.pPage, pPlane);
		AssertTrue(s.pPage->MakeCompound() != NULL);
		TestSculptOperandsSelect(s.pPage, pChild);
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.pPage->GetModifyPanel()->GetStack()->AddModifier(SculptTestListed("Edge collapse")));
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.pPage->AddOperand(pCompound, pChild) != NULL);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->AddOperand(pCompound, pChild) == NULL);
		AssertTrue(s.pPage->Undo());

		//The compound moved takes them with it, and isn't made again.
		uiSteps = s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject)->muiAsked;
		sPosition.Init(4, 0, 0);
		s.pPage->PlaceObject(pCompound, &sPosition, NULL, NULL);
		TestSculptOperandsAt(pFirst, 2.5f, -1.0f);
		AssertSize(uiSteps, s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject)->muiAsked);

		pMaterial = NULL;
		pCompound = NULL;
		pPlane = NULL;
		pChild = NULL;
		pSecond = NULL;
		pFirst = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An operand moved, given other settings, another operation, another blend
// or another place in the order makes its compound again, each a step
// that's undone.  Two moved together make it once.  An operand is given no
// material and no modifier.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsChange(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSmall;
		Ptr<CSculptInstance>		pThird;
		Ptr<CSculptBuilt>			pBuilt;
		Ptr<CSculptPlaceEdit>		pEdit;
		Ptr<CSculptMaterial>		pMaterial;
		CNumberField*				pcField;
		SFloat32Vec3				sPosition;
		size						uiAsked;
		size						uiOne;
		size						uiSteps;

		s.Init();
		pCompound = TestSculptOperandsThree(s.pPage);
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01 Sphere02");
		pFirst = TestSculptOperandsBase(pCompound)->GetOperand(0)->mpInstance;
		pThird = TestSculptOperandsBase(pCompound)->GetOperand(1)->mpInstance;
		pSmall = TestSculptOperandsBase(pCompound)->GetOperand(2)->mpInstance;
		pBuilt = s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);

		//Moved.
		uiAsked = pBuilt->muiAsked;
		sPosition.Init(0.5f, 2.0f, 0);
		s.pPage->PlaceObject(pSmall, &sPosition, NULL, NULL);
		uiOne = pBuilt->muiAsked - uiAsked;
		AssertTrue(uiOne > 0);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 2.5f);
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);
		AssertTrue(s.pPage->Redo());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 2.5f);

		//Two together.
		pEdit = OTMalloc<CSculptPlaceEdit>();
		sPosition.Init(0.5f, 3.0f, 0);
		pEdit->Add(pSmall, &sPosition, NULL, NULL);
		sPosition.Init(3.0f, 0, 0);
		pEdit->Add(pThird, &sPosition, NULL, NULL);
		uiAsked = pBuilt->muiAsked;
		s.pPage->PlaceObjects(pEdit, "Move");
		pEdit = NULL;
		AssertSize(uiOne, pBuilt->muiAsked - uiAsked);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 4.0f, 3.5f);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);

		//Its radius typed in the Modify tab, which has its settings while it's selected.
		TestSculptOperandsSelect(s.pPage, pSmall);
		AssertPointer(&pSmall, &s.pPage->GetCurrent());
		pcField = dynamic_cast<CNumberField*>(&s.pPage->GetModifyPanel()->GetStack()->GetParameterField(0));
		AssertTrue(pcField != NULL);
		pcField->BeginEdit();
		pcField->GetEdit()->SetText("0.75");
		pcField->EndEdit(true);
		TestSculptOperandsIs(s.pPage, pSmall, -0.75f, -0.75f, 0.75f, 0.75f);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.75f);
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);

		//What it does.
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_Subtraction, SCULPT_OPERAND_BLEND));
		AssertString("Operation", s.pPage->GetHistory()->GetUndoName());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.0f);
		AssertFalse(s.pPage->SetOperation(pSmall, SOO_Subtraction, SCULPT_OPERAND_BLEND));
		AssertFalse(s.pPage->SetOperation(pCompound, SOO_Subtraction, SCULPT_OPERAND_BLEND));
		AssertTrue(s.pPage->SetOperation(pThird, SOO_Intersection, SCULPT_OPERAND_BLEND));
		TestSculptOperandsIs(s.pPage, pCompound, 0.0f, -1.0f, 1.0f, 1.0f);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);

		//A blend dragged is one step.
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_SmoothUnion, 0.25f));
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_SmoothUnion, 0.375f));
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_SmoothUnion, 0.5f));
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertString("Blend Radius", s.pPage->GetHistory()->GetUndoName());
		AssertFloat(0.5f, TestSculptOperandsBase(pCompound)->GetOperand(2)->mfBlend, 4);
		AssertTrue(s.pPage->Undo());
		AssertFloat(0.25f, TestSculptOperandsBase(pCompound)->GetOperand(2)->mfBlend, 4);
		AssertTrue(s.pPage->Undo());

		//Their order.
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_Subtraction, SCULPT_OPERAND_BLEND));
		AssertTrue(s.pPage->MoveOperand(pSmall, 0));  //The first, so what the others are joined to.
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere03 Sphere01");
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);
		AssertFalse(s.pPage->MoveOperand(pSmall, 0));
		AssertFalse(s.pPage->MoveOperand(pCompound, 0));
		AssertTrue(s.pPage->MoveOperand(pSmall, 77));
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01 Sphere02");
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere03 Sphere01");
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());

		//No material, and no modifiers.
		pMaterial = s.pPage->NewMaterial(0);
		TestSculptOperandsSelect(s.pPage, pSmall);
		s.pPage->ChooseMaterial(pMaterial);
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertFalse(s.pPage->CanAssignMaterial());
		s.pPage->AssignMaterialCommand();
		AssertTrue(pSmall->mpObject->GetMaterial().IsNull());
		s.pPage->GetModifyPanel()->GetStack()->AddModifier(SculptTestListed("Edge collapse"));
		AssertInt(0, pSmall->mpObject->mpModifiers->NumModifiers());
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		TestSculptOperandsSelect(s.pPage, pSmall, pCompound);
		s.pPage->ChooseMaterial(pMaterial);
		AssertTrue(s.pPage->CanAssignMaterial());
		s.pPage->AssignMaterialCommand();
		AssertTrue(pSmall->mpObject->GetMaterial().IsNull());
		AssertTrue(pCompound->mpObject->GetMaterial().IsNotNull());

		//Hidden, it still cuts and joins; shown with the rest.
		TestSculptOperandsSelect(s.pPage, pSmall);
		s.pPage->HideCommand();
		AssertTrue(pSmall->mbHidden);
		AssertTrue(s.pPage->HasHidden());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);
		s.pPage->UnhideAllCommand();
		AssertFalse(pSmall->mbHidden);
		AssertFalse(s.pPage->HasHidden());

		//Isolated by one of its operands, the compound is shown.
		TestSculptOperandsSphere(s.pPage, 1.0, 5.0f);
		TestSculptOperandsSelect(s.pPage, pSmall);
		s.pPage->IsolateCommand();
		AssertTrue(s.pPage->IsIsolated());
		AssertTrue(s.pPage->GetBuilder()->FindPlaced(pCompound)->IsShown());
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(s.pPage->GetScene()->GetObjectAt(1))->IsShown());

		pMaterial = NULL;
		pBuilt = NULL;
		pThird = NULL;
		pSmall = NULL;
		pFirst = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An operand extracted is the scene's again, where it was; deleted, it's
// out of its compound; a compound deleted takes its operands.  A half
// space cuts, can't be extracted, and alone makes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsExtract(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pSmall;
		Ptr<CSculptInstance>		pHalf;
		Ptr<CSculptSelection>		pAll;
		SFloat32Vec3				sPosition;
		SFloat32Vec3				sRotation;
		size						uiSteps;
		size						i;

		s.Init();
		pCompound = TestSculptOperandsThree(s.pPage);
		pSmall = TestSculptOperandsBase(pCompound)->GetOperand(2)->mpInstance;
		sPosition.Init(2.0f, 3.0f, 0.0f);
		sRotation.Init(0.0f, 0.0f, 1.57079633f);
		s.pPage->PlaceObject(pCompound, &sPosition, &sRotation, NULL);
		TestSculptOperandsAt(pSmall, 1.0f, 3.5f);  //0.5, 1 from it, turned a quarter.
		TestSculptOperandsSelect(s.pPage, pCompound);
		AssertFalse(s.pPage->HasOperand());
		AssertFalse(s.pPage->ExtractOperands(s.pPage->GetSelection()));
		TestSculptOperandsSelect(s.pPage, pSmall);
		AssertTrue(s.pPage->HasOperand());
		s.pPage->ExtractCommand();
		AssertString("Extract Operand", s.pPage->GetHistory()->GetUndoName());
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01");
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		AssertPointer(&pSmall, &s.pPage->GetScene()->GetObjectAt(1));
		AssertTrue(pSmall->mpParent.IsNull());
		AssertPointer(&pSmall, &s.pPage->GetCurrent());
		TestSculptOperandsAt(pSmall, 1.0f, 3.5f);
		AssertTrue(s.pPage->GetBuilder()->FindPlaced(pSmall)->mbInScene);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.0f);
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01 Sphere02");
		AssertPointer(&pSmall, &s.pPage->GetCurrent());
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pSmall)->mbInScene);
		TestSculptOperandsAt(pSmall, 1.0f, 3.5f);

		//Deleted.
		s.pPage->DeleteCommand();
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01");
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(0, s.pPage->GetSelection()->NumObjects());
		AssertSize(3, s.pPage->GetBuilder()->NumPlaced());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.0f);
		AssertTrue(s.pPage->Undo());
		AssertSize(4, s.pPage->GetBuilder()->NumPlaced());
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);

		//With its compound, which goes with all its operands.
		TestSculptOperandsSelect(s.pPage, pSmall, pCompound);
		s.pPage->DeleteCommand();
		AssertSize(0, s.pPage->GetScene()->NumObjects());
		AssertSize(0, s.pPage->GetBuilder()->NumPlaced());
		AssertSize(0, s.pPage->GetBuilder()->NumBuilt());
		AssertTrue(s.pPage->Undo());
		AssertSize(4, s.pPage->GetBuilder()->NumPlaced());
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01 Sphere02");
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 1.5f);

		//A half space: what's above it is cut off.
		pHalf = s.pPage->AddHalfSpace(pCompound);
		AssertPointer(&pHalf, &s.pPage->GetCurrent());
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01 Sphere02 Half Space01");
		AssertTrue(fabsf(TestSculptOperandsTop(s.pPage, pCompound)) < 0.01f);
		AssertFalse(s.pPage->HasOperand());
		AssertFalse(s.pPage->ExtractOperands(s.pPage->GetSelection()));
		sPosition.Init(0.0f, 0.5f, 0.0f);
		s.pPage->PlaceObject(pHalf, &sPosition, NULL, NULL);
		AssertTrue(fabsf(TestSculptOperandsTop(s.pPage, pCompound) - 0.5f) < 0.01f);

		//Alone it has no ends, and nothing is made of the compound; nor of one of nothing.
		pAll = OTMalloc<CSculptSelection>();
		for (i = 0; i < 3; i++)
		{
			pAll->AddNew(TestSculptOperandsBase(pCompound)->GetOperand(i)->mpInstance);
		}
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.pPage->RemoveObjects(pAll));
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		TestSculptOperandsNames(pCompound, "Half Space01");
		AssertFalse(s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject)->mbMeshShown);
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		TestSculptOperandsSelect(s.pPage, pHalf);
		s.pPage->DeleteCommand();
		TestSculptOperandsNames(pCompound, "");
		AssertFalse(s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject)->mbMeshShown);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject)->mbMeshShown);
		AssertTrue(fabsf(TestSculptOperandsTop(s.pPage, pCompound) - 0.5f) < 0.01f);

		pAll = NULL;
		pHalf = NULL;
		pSmall = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


static void TestSculptOperandsClones(Ptr<CSculptPage> pPage, bool bInstance, int32 iCopies)
{
	SSculptCloneOptions	sOptions;

	pPage->BeginClones();
	sOptions.Init();
	sOptions.bInstance = bInstance;
	sOptions.iCopies = iCopies;
	pPage->KeepClones(&sOptions);
	sOptions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A compound cloned, asked for as a copy or an instance, has clones of its
// operands, with names of their own, and what's done to either's changes
// the other in nothing.  An operand cloned is another operand, after it.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsClone(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pClone;
		Ptr<CSculptInstance>		pSmall;
		SFloat32Vec3				sPosition;

		s.Init();
		pCompound = TestSculptOperandsThree(s.pPage);
		pSmall = TestSculptOperandsBase(pCompound)->GetOperand(2)->mpInstance;
		TestSculptOperandsSelect(s.pPage, pSmall, pCompound);  //The operand goes with it.
		TestSculptOperandsClones(s.pPage, true, 1);
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		pClone = s.pPage->GetCurrent();
		AssertPointer(&pClone, &s.pPage->GetScene()->GetObjectAt(1));
		AssertString("Compound02", pClone->mszName.Text());
		TestSculptOperandsNames(pClone, "Sphere04 Sphere05 Sphere06");
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere01 Sphere02");
		AssertTrue(pClone->mpObject != pCompound->mpObject);
		AssertSize(8, s.pPage->GetBuilder()->NumPlaced());
		TestSculptOperandsIs(s.pPage, pClone, -1.0f, -1.0f, 2.0f, 1.5f);

		sPosition.Init(0.5f, 2.0f, 0);
		s.pPage->PlaceObject(pSmall, &sPosition, NULL, NULL);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 2.5f);
		TestSculptOperandsIs(s.pPage, pClone, -1.0f, -1.0f, 2.0f, 1.5f);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(4, s.pPage->GetBuilder()->NumPlaced());
		pClone = NULL;

		//An operand, twice.
		AssertTrue(s.pPage->MoveOperand(pSmall, 1));
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_Subtraction, 0.125f));
		TestSculptOperandsSelect(s.pPage, pSmall);
		TestSculptOperandsClones(s.pPage, true, 2);
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(5, TestSculptOperandsBase(pCompound)->NumOperands());
		AssertPointer(&pSmall, &TestSculptOperandsBase(pCompound)->GetOperand(1)->mpInstance);
		pClone = TestSculptOperandsBase(pCompound)->GetOperand(2)->mpInstance;
		AssertPointer(&s.pPage->GetSelection()->GetObjectAt(0), &pClone);
		AssertPointer(&s.pPage->GetSelection()->GetObjectAt(1), &TestSculptOperandsBase(pCompound)->GetOperand(3)->mpInstance);
		AssertInt(SOO_Subtraction, TestSculptOperandsBase(pCompound)->GetOperand(2)->GetOperation());
		AssertFloat(0.125f, TestSculptOperandsBase(pCompound)->GetOperand(2)->mfBlend, 4);
		AssertTrue(pClone->mpObject != pSmall->mpObject);  //Copies, though instances were asked for.
		AssertSize(6, s.pPage->GetBuilder()->NumPlaced());
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pClone)->mbInScene);
		AssertTrue(s.pPage->SetOperation(pClone, SOO_Union, 0.125f));
		sPosition.Init(0.5f, 3.0f, 0);
		s.pPage->PlaceObject(pClone, &sPosition, NULL, NULL);
		TestSculptOperandsIs(s.pPage, pCompound, -1.0f, -1.0f, 2.0f, 3.5f);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere02 Sphere01");
		AssertSize(4, s.pPage->GetBuilder()->NumPlaced());
		AssertTrue(s.pPage->Redo());
		AssertSize(5, TestSculptOperandsBase(pCompound)->NumOperands());
		AssertSize(6, s.pPage->GetBuilder()->NumPlaced());

		pClone = NULL;
		pSmall = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A compound in a compound: an operand of the inner one moved makes both
// again.  A compound can't go in one that's in it.  Saved and opened, all
// of it is as it was, and clones have clones of everything.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsDeep(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptOperands";
	char		szFile[] = "Output" _FS_ "SculptOperands" _FS_ "Deep.DRG";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pInner;
		Ptr<CSculptInstance>		pOuter;
		Ptr<CSculptInstance>		pSmall;
		SFloat32Vec3				sPosition;

		s.Init();
		pInner = TestSculptOperandsThree(s.pPage);
		pSmall = TestSculptOperandsBase(pInner)->GetOperand(2)->mpInstance;
		TestSculptOperandsSelect(s.pPage, pInner, TestSculptOperandsSphere(s.pPage, 1.0, -0.5f, 4.0f));
		AssertTrue(s.pPage->MakeCompound() == NULL);
		pOuter = s.pPage->GetCurrent();
		TestSculptOperandsNames(pOuter, "Sphere04 Compound01");
		TestSculptOperandsNames(pInner, "Sphere03 Sphere01 Sphere02");
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(6, s.pPage->GetBuilder()->NumPlaced());
		TestSculptOperandsIs(s.pPage, pOuter, -1.0f, -5.0f, 2.0f, 1.0f);

		sPosition.Init(0.5f, -2.0f, 0);
		s.pPage->PlaceObject(pSmall, &sPosition, NULL, NULL);
		TestSculptOperandsIs(s.pPage, pInner, -1.0f, -2.5f, 2.0f, 1.0f);
		TestSculptOperandsIs(s.pPage, pOuter, -1.0f, -6.5f, 2.0f, 1.0f);
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pInner)->mbInScene);

		AssertTrue(s.pPage->AddOperand(pInner, pOuter) != NULL);
		TestSculptOperandsNames(pInner, "Sphere03 Sphere01 Sphere02");

		TestSculptOperandsSelect(s.pPage, pOuter);
		TestSculptOperandsClones(s.pPage, false, 1);
		TestSculptOperandsNames(s.pPage->GetCurrent(), "Sphere05 Compound04");
		TestSculptOperandsIs(s.pPage, s.pPage->GetCurrent(), -1.0f, -6.5f, 2.0f, 1.0f);
		AssertTrue(s.pPage->Undo());

		AssertTrue(s.pPage->Save(szFile));
		pSmall = NULL;
		pInner = NULL;
		pOuter = NULL;
		s.pPage->NewScene();
		AssertSize(0, s.pPage->GetBuilder()->NumPlaced());
		AssertTrue(s.pPage->Open(szFile));
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		pOuter = s.pPage->GetScene()->GetObjectAt(0);
		TestSculptOperandsNames(pOuter, "Sphere04 Compound01");
		pInner = TestSculptOperandsBase(pOuter)->GetOperand(1)->mpInstance;
		TestSculptOperandsNames(pInner, "Sphere03 Sphere01 Sphere02");
		AssertSize(6, s.pPage->GetBuilder()->NumPlaced());
		TestSculptOperandsIs(s.pPage, pOuter, -1.0f, -6.5f, 2.0f, 1.0f);
		pSmall = TestSculptOperandsBase(pInner)->GetOperand(2)->mpInstance;
		sPosition.Init(0.5f, 0.0f, 0);
		s.pPage->PlaceObject(pSmall, &sPosition, NULL, NULL);
		TestSculptOperandsIs(s.pPage, pOuter, -1.0f, -5.0f, 2.0f, 1.0f);

		//The inner one extracted is a compound of the scene, with its operands.
		TestSculptOperandsSelect(s.pPage, pInner);
		s.pPage->ExtractCommand();
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		TestSculptOperandsNames(pInner, "Sphere03 Sphere01 Sphere02");
		AssertTrue(s.pPage->GetBuilder()->FindPlaced(pInner)->mbInScene);
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pSmall)->mbInScene);
		TestSculptOperandsAt(pInner, -0.5f, 0.0f);
		TestSculptOperandsIs(s.pPage, pOuter, -1.0f, -1.0f, 1.0f, 1.0f);

		pSmall = NULL;
		pInner = NULL;
		pOuter = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//The left button pressed at a point of the scene, moved across fAcross of it and let go.
static void TestSculptOperandsDrag(Ptr<CSculptPage> pPage, float32 x, float32 y, float32 z, float32 fAcross)
{
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;

	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
	sFrom.Init(x, y, z);
	sTo.Init(x + fAcross, y, z);
	SculptTestDrag(pPage, SculptTestWhere(pPage, &sFrom), SculptTestWhere(pPage, &sTo), false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// With AutoGrid, what's made on the selected compound, or on the one an
// operand selected is in, is its operand, a union, where it was made.  On
// it unselected, or with AutoGrid off, it's an object of the scene.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsAutoGrid(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pMade;
		size						uiSteps;

		s.Init();
		pCompound = TestSculptOperandsThree(s.pPage);
		s.pPage->GetCreatePanel()->GetAutoGrid()->Toggle();

		s.pPage->SelectNone();
		s.pPage->GetCreatePanel()->GetKindButton(SP_Sphere)->Click();
		TestSculptOperandsDrag(s.pPage, -0.5f, 0.0f, 1.0f, 0.5f);
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		AssertSize(3, TestSculptOperandsBase(pCompound)->NumOperands());
		AssertTrue(s.pPage->Undo());

		TestSculptOperandsSelect(s.pPage, pCompound);
		uiSteps = s.pPage->GetHistory()->NumDone();
		TestSculptOperandsDrag(s.pPage, -0.5f, 0.0f, 1.0f, 0.5f);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(4, TestSculptOperandsBase(pCompound)->NumOperands());
		pMade = s.pPage->GetCurrent();
		AssertPointer(&pMade, &TestSculptOperandsBase(pCompound)->GetOperand(3)->mpInstance);
		AssertInt(SOO_Union, TestSculptOperandsBase(pCompound)->GetOperand(3)->GetOperation());
		AssertPointer(&pCompound, &pMade->mpParent);
		AssertTrue(fabsf(pMade->msPosition.x) < 0.1f);  //In the compound's space, whose middle is at -0.5.
		AssertTrue(fabsf(pMade->msPosition.y) < 0.1f);
		AssertTrue(fabsf(pMade->msPosition.z - 1.0f) < 0.1f);
		AssertFalse(s.pPage->GetBuilder()->FindPlaced(pMade)->mbInScene);
		AssertTrue(s.pPage->GetBuilder()->FindBuilt(pCompound->mpObject)->msBounds.sMaximum.z > 1.3f);

		//Another, with that one selected.
		TestSculptOperandsDrag(s.pPage, 0.75f, 0.0f, 1.0f, 0.25f);
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(5, TestSculptOperandsBase(pCompound)->NumOperands());
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertSize(3, TestSculptOperandsBase(pCompound)->NumOperands());
		AssertSize(4, s.pPage->GetBuilder()->NumPlaced());

		//A disc can't be one.
		TestSculptOperandsSelect(s.pPage, pCompound);
		s.pPage->GetCreatePanel()->GetKindButton(SP_Disc)->Click();
		TestSculptOperandsDrag(s.pPage, -0.5f, 0.0f, 1.0f, 0.5f);
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		AssertSize(3, TestSculptOperandsBase(pCompound)->NumOperands());

		pMade = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An operand's outline is on its surface, for every kind that can be one,
// and a half space's in its plane but for the line towards what it cuts.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsOutlines(void)
{
	ObjectsInit();
	{
		Ptr<CMeshModifier>		pSettings;
		Ptr<CSculptBase>		pBase;
		Ptr<CShape>				pShape;
		CArrayFloat32Vec3		asEnds;
		size					uiOff;
		size					i;
		int32					iPrimitive;

		for (iPrimitive = 0; iPrimitive < SP_NumPrimitives; iPrimitive++)
		{
			pSettings = GetSculptPrimitive(iPrimitive)->fMakeSource(LT_Transient);
			pSettings->SetParameterValue(0, 0.75);
			pSettings->SetParameterValue(1, (iPrimitive == SP_Torus) ? 0.25 : 1.75);
			pBase = OPMalloc<CSculptPrimitiveBase>((ESculptPrimitive)iPrimitive, &pSettings);
			asEnds.Init();
			pBase->AddOutline(&asEnds);
			AssertTrue(pBase->CanBeOperand() == (asEnds.NumElements() > 0));
			AssertSize(0, asEnds.NumElements() % 2);
			pShape = pBase->MakeShape();
			uiOff = 0;
			for (i = 0; i < asEnds.NumElements(); i++)
			{
				uiOff += (fabsf(pShape->Distance(asEnds.Get(i))) > 0.0001f) ? 1 : 0;
			}
			AssertSize(0, uiOff);
			asEnds.Kill();
		}

		pBase = OPMalloc<CSculptHalfSpaceBase>();
		pShape = pBase->MakeShape();
		asEnds.Init();
		pBase->AddOutline(&asEnds);
		AssertSize(14, asEnds.NumElements());
		for (i = 0; i < 13; i++)
		{
			AssertFloat(0, pShape->Distance(asEnds.Get(i)), 4);
		}
		AssertFloat(0.5f, pShape->Distance(asEnds.Get(13)), 4);
		asEnds.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//How many lines are drawn for operands, and how many of those white, for the selected.
static void TestSculptOperandsLines(Ptr<CSculptPage> pPage, size uiExpected, size uiWhite)
{
	Ptr<CRenderLines>	pLines;
	size				uiFound;
	size				i;

	pLines = OTMalloc<CRenderLines>(true);
	pPage->GetBuilder()->AddOutlines(&pLines);
	AssertSize(uiExpected, pLines->NumLines());
	uiFound = 0;
	for (i = 0; i < pLines->NumLines(); i++)
	{
		uiFound += ((pLines->GetLine(i)->uiColour & 0xffffff) == 0xffffff) ? 1 : 0;
	}
	AssertSize(uiWhite, uiFound);
}


static void TestSculptOperandsClick(Ptr<CSculptPage> pPage, float32 x, float32 y, float32 z, Ptr<CSculptInstance> pExpected)
{
	SFloat32Vec3	sPoint;
	SInt32Vec2		sWhere;

	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
	sPoint.Init(x, y, z);
	sWhere = SculptTestWhere(pPage, &sPoint);
	SculptTestDrag(pPage, sWhere, sWhere, false, false);
	AssertSize(1, pPage->GetSelection()->NumObjects());
	AssertPointer(&pExpected, &pPage->GetCurrent());
}


//A right click on the point, which cancels a left press of it that's down if bPressed.
static void TestSculptOperandsRightClick(Ptr<CSculptPage> pPage, float32 x, float32 y, float32 z, bool bPressed)
{
	SFloat32Vec3			sPoint;
	SInt32Vec2				sWhere;
	SComponentInputEvent	sEvent;

	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
	sPoint.Init(x, y, z);
	sWhere = SculptTestWhere(pPage, &sPoint);
	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = sWhere.x;
	sEvent.y = sWhere.y;
	if (bPressed)
	{
		pPage->GetView()->PressAction(&sEvent);
	}
	pPage->GetView()->RightPressAction(&sEvent);
	if (bPressed)
	{
		pPage->GetView()->ReleaseAction(&sEvent);
	}
	pPage->GetView()->RightReleaseAction(&sEvent);
}


//////////////////////////////////////////////////////////////////////////
//
// A click on a compound selects it, and one more the operand that's there,
// one in for each compound in a compound.  A frozen one is passed over.
// While any is selected its compound's operands are outlined, those
// hidden aren't.  A drag moves the operand selected, not the compound.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsClicked(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pInner;
		Ptr<CSculptInstance>		pOuter;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptInstance>		pOther;
		size						uiSphere;

		//Spheres at -0.5 and 0.5 and the small one over them in the inner; another to the right.
		s.Init();
		pInner = TestSculptOperandsThree(s.pPage);
		pFirst = TestSculptOperandsBase(pInner)->GetOperand(0)->mpInstance;
		pSecond = TestSculptOperandsBase(pInner)->GetOperand(1)->mpInstance;
		pOther = TestSculptOperandsSphere(s.pPage, 0.75, 2.0f);
		s.pPage->SelectNone();
		uiSphere = 3 * 32;
		TestSculptOperandsLines(s.pPage, 0, 0);
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pInner);
		TestSculptOperandsLines(s.pPage, 3 * uiSphere, 0);
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pSecond);
		TestSculptOperandsLines(s.pPage, 3 * uiSphere, uiSphere);
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pSecond);
		TestSculptOperandsClick(s.pPage, -0.5f, 0.0f, 1.0f, pFirst);
		TestSculptOperandsClick(s.pPage, 2.0f, 0.0f, 0.75f, pOther);
		TestSculptOperandsLines(s.pPage, 0, 0);

		TestSculptOperandsSelect(s.pPage, pInner, pOther);
		AssertTrue(s.pPage->MakeCompound() == NULL);
		pOuter = s.pPage->GetCurrent();
		TestSculptOperandsLines(s.pPage, 4 * uiSphere, 0);
		s.pPage->SelectNone();
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pOuter);
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pInner);
		TestSculptOperandsLines(s.pPage, 4 * uiSphere, 3 * uiSphere);
		TestSculptOperandsClick(s.pPage, 2.0f, 0.0f, 0.75f, pOther);  //As far in.
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pInner);
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pSecond);
		TestSculptOperandsLines(s.pPage, 3 * uiSphere, uiSphere);

		//Frozen, the next nearest is; hidden, it has no outline.
		s.pPage->FreezeCommand();
		TestSculptOperandsSelect(s.pPage, pInner);
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		TestSculptOperandsClick(s.pPage, 0.5f, 0.0f, 1.0f, pFirst);
		s.pPage->UnfreezeAllCommand();
		TestSculptOperandsSelect(s.pPage, pSecond);
		s.pPage->HideCommand();
		TestSculptOperandsSelect(s.pPage, pFirst);
		TestSculptOperandsLines(s.pPage, 2 * uiSphere, uiSphere);
		s.pPage->UnhideAllCommand();
		TestSculptOperandsLines(s.pPage, 3 * uiSphere, uiSphere);

		//Dragged from its own surface with Move.
		TestSculptOperandsSelect(s.pPage, pSecond);
		s.pPage->MoveCommand();
		TestSculptOperandsAt(pSecond, 0.5f, 0.0f);
		TestSculptOperandsDrag(s.pPage, 0.9f, -0.5f, 0.7f, 0.5f);
		AssertPointer(&pSecond, &s.pPage->GetCurrent());
		AssertTrue(pSecond->msPosition.x > 1.3f);
		TestSculptOperandsAt(pFirst, -0.5f, 0.0f);
		TestSculptOperandsAt(pOther, 2.0f, 0.0f);
		s.pPage->SelectCommand();

		if (getenv("SCULPT_OPERANDS_PICTURE") != NULL)  //Saves the window there, to look at.
		{
			SculptTestShowScene(s.pPage, true);
			s.pPage->GetTabs()->Select((size)1);
			s.pWindow->RunPosted();
			s.pWindow->Show();
			SavePNG(s.pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_OPERANDS_PICTURE"));
		}

		pOther = NULL;
		pSecond = NULL;
		pFirst = NULL;
		pOuter = NULL;
		pInner = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The explorer has each row's name, a > before it for each it's deep and
// after it what it does in brackets, if it's an operand; * if it's
// selected.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptOperandsRows(STestSculptOperands* ps, const char* szExpected)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szRows;
	const char*			szOperation;
	int32				i;
	int32				j;

	ps->pWindow->RunPosted();
	pTree = ps->pPage->GetExplorer()->GetTree();
	szRows.Init();
	for (i = 0; i < pTree->NumNodes(); i++)
	{
		for (j = 0; j < pTree->GetNodeDepth(i); j++)
		{
			szRows.Append(">");
		}
		pTree->GetNodeText(i, &szRows);
		szOperation = pTree->GetCellText(i, SCULPT_EXPLORER_OPERATION_COLUMN);
		if (szOperation[0] != 0)
		{
			szRows.Append("(");
			szRows.Append(szOperation);
			szRows.Append(")");
		}
		szRows.Append(pTree->IsNodeSelected(i) ? "* " : " ");
	}
	AssertString(szExpected, szRows.Text());
	szRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Operands are under their compound, before its children, in their order.
// One dragged onto another takes its place; no drag makes one an object or
// an object one.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsExplorer(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pSmall;
		Ptr<CSculptInstance>		pChild;
		Ptr<CSculptExplorer>		pExplorer;
		size						uiSteps;

		s.Init();
		SculptTestShowScene(s.pPage, true);
		pExplorer = s.pPage->GetExplorer();
		pChild = TestSculptOperandsSphere(s.pPage, 0.25, 4.0f);
		pCompound = TestSculptOperandsThree(s.pPage);
		AssertTrue(s.pPage->Link(pChild, pCompound));
		pSmall = TestSculptOperandsBase(pCompound)->GetOperand(2)->mpInstance;
		TestSculptOperandsRows(&s, "Compound01* >Sphere04(First) >Sphere02(Union) >Sphere03(Union) >Sphere01 ");
		AssertTrue(s.pPage->SetOperation(pSmall, SOO_Subtraction, SCULPT_OPERAND_BLEND));
		TestSculptOperandsRows(&s, "Compound01* >Sphere04(First) >Sphere02(Union) >Sphere03(Subtraction) >Sphere01 ");

		//Selected by its row, and dragged.
		pExplorer->GetTree()->SelectNode(pExplorer->FindNode(pSmall));
		pExplorer->RowsSelected();
		AssertPointer(&pSmall, &s.pPage->GetCurrent());
		pExplorer->RowsDropped(&pExplorer->GetTree(), 1);
		TestSculptOperandsNames(pCompound, "Sphere03 Sphere04 Sphere02");
		TestSculptOperandsRows(&s, "Compound01 >Sphere03(First)* >Sphere04(Union) >Sphere02(Union) >Sphere01 ");
		AssertTrue(s.pPage->Undo());
		TestSculptOperandsRows(&s, "Compound01 >Sphere04(First) >Sphere02(Union) >Sphere03(Subtraction)* >Sphere01 ");

		uiSteps = s.pPage->GetHistory()->NumDone();
		pExplorer->RowsDropped(&pExplorer->GetTree(), TREE_NO_NODE);
		pExplorer->RowsDropped(&pExplorer->GetTree(), pExplorer->FindNode(pChild));
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		TestSculptOperandsSelect(s.pPage, pChild);
		s.pWindow->RunPosted();
		uiSteps = s.pPage->GetHistory()->NumDone();
		pExplorer->RowsDropped(&pExplorer->GetTree(), pExplorer->FindNode(pSmall));
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		TestSculptOperandsNames(pCompound, "Sphere04 Sphere02 Sphere03");
		pExplorer->RowsDropped(&pExplorer->GetTree(), TREE_NO_NODE);
		AssertTrue(pChild->mpParent.IsNull());

		pExplorer = NULL;
		pChild = NULL;
		pSmall = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Create's Compound makes one of what's selected.  The Modify tab has a
// compound's buttons and an operand's operation while one is current, and
// each does its step.  What can't be done is said.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperandsTabs(void)
{
	ObjectsInit();
	{
		STestSculptOperands			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptInstance>		pOther;
		Ptr<CSculptInstance>		pPlane;
		Ptr<CSculptOperandForm>		pForm;
		Ptr<CCommandSet>			pCommands;
		Ptr<CSculptCloneDialog>		pDialog;
		SSculptCloneOptions			sOptions;
		SFloat32Vec3				sPosition;
		size						uiSteps;

		s.Init();
		pForm = s.pPage->GetModifyPanel()->GetOperandForm();
		pCommands = OTMalloc<CCommandSet>();
		s.pPage->AddCommands(pCommands);
		AssertTrue(pForm->GetParent().IsNull());
		AssertFalse(pCommands->Find("Edit.MakeCompound")->IsEnabled());
		s.pPage->GetCreatePanel()->GetCompoundButton()->Click();
		AssertString("Select what it's to be made of first.", pForm->GetRefused());
		s.pWindow->CancelPosted(&pForm);

		pSecond = TestSculptOperandsSphere(s.pPage, 0.75, 1.0f);
		pFirst = TestSculptOperandsSphere(s.pPage, 1.0, 0.0f);
		pOther = TestSculptOperandsSphere(s.pPage, 0.5, -2.0f);
		TestSculptOperandsSelect(s.pPage, pSecond, pFirst);
		AssertTrue(pForm->GetParent().IsNull());
		AssertTrue(pCommands->Find("Edit.MakeCompound")->IsEnabled());
		s.pPage->GetCreatePanel()->GetCompoundButton()->Click();
		pCompound = s.pPage->GetCurrent();
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01");
		AssertTrue(pForm->GetParent().IsNotNull());
		AssertFalse(pForm->IsRowShown(0));
		AssertFalse(pForm->IsRowShown(1));
		AssertFalse(pForm->IsRowShown(2));
		AssertTrue(pForm->IsRowShown(3));
		AssertFalse(pCommands->Find("Edit.ExtractOperand")->IsEnabled());

		//Add Operand, until it's clicked again; what's clicked with it on is an operand, or why it isn't is said.  A right
		//click ends it too, but not one that cancels a press, which adds nothing.
		pPlane = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Plane), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), NULL);
		sPosition.Init(0.0f, 2.0f, 0.0f);
		s.pPage->PlaceObject(pPlane, &sPosition, NULL, NULL);
		TestSculptOperandsSelect(s.pPage, pCompound);
		pForm->GetAddButton()->Click();
		AssertTrue(s.pPage->IsPicking(SPK_Operand));
		TestSculptOperandsRightClick(s.pPage, -2.0f, 0.0f, 0.5f, true);
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01");
		AssertTrue(s.pPage->IsPicking(SPK_Operand));
		TestSculptOperandsRightClick(s.pPage, -2.0f, 0.0f, 0.5f, false);
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01");
		AssertFalse(s.pPage->IsPicking(SPK_Operand));
		pForm->GetAddButton()->Click();
		TestSculptOperandsClick(s.pPage, -2.0f, 0.0f, 0.5f, pCompound);
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere01 Sphere03");
		AssertTrue(s.pPage->IsPicking(SPK_Operand));
		uiSteps = s.pPage->GetHistory()->NumDone();
		s.pPage->PickAt(SPK_Operand, -10, -10);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.pPage->AddOperand(pCompound, pPlane) != NULL);
		TestSculptOperandsClick(s.pPage, 0.0f, 0.0f, 1.0f, pCompound);  //Itself.
		AssertString("The compound is in it.", pForm->GetRefused());
		s.pWindow->CancelPosted(&pForm);
		pForm->GetAddButton()->Click();
		AssertFalse(s.pPage->IsPicking(SPK_Operand));
		pForm->GetAddButton()->Click();
		s.pPage->SelectNone();
		AssertFalse(s.pPage->IsPicking(SPK_Operand));
		AssertTrue(pForm->GetParent().IsNull());

		//The first operand does nothing to what's before it.
		TestSculptOperandsSelect(s.pPage, pFirst);
		AssertTrue(pForm->IsRowShown(0));
		AssertFalse(pForm->IsRowShown(1));
		AssertTrue(pForm->IsRowShown(2));
		AssertFalse(pForm->IsRowShown(3));
		AssertFalse(pForm->GetOperationBox()->IsEnabled());
		TestSculptOperandsSelect(s.pPage, pSecond);
		AssertTrue(pForm->GetOperationBox()->IsEnabled());
		AssertInt(SOO_Union, pForm->GetOperationBox()->GetSelected());
		uiSteps = s.pPage->GetHistory()->NumDone();
		pForm->GetOperationBox()->Select(SOO_SmoothUnion);
		pForm->OperationChosen();
		AssertInt(SOO_SmoothUnion, TestSculptOperandsBase(pCompound)->GetOperand(1)->GetOperation());
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(pForm->IsRowShown(1));
		AssertDouble(SCULPT_OPERAND_BLEND, pForm->GetBlendField()->GetValue(), 4);
		pForm->GetBlendField()->BeginEdit();
		pForm->GetBlendField()->GetEdit()->SetText("0.5");
		pForm->GetBlendField()->EndEdit(true);
		AssertFloat(0.5f, TestSculptOperandsBase(pCompound)->GetOperand(1)->mfBlend, 4);
		AssertTrue(s.pPage->Undo());
		AssertDouble(SCULPT_OPERAND_BLEND, pForm->GetBlendField()->GetValue(), 4);
		AssertTrue(s.pPage->Undo());
		AssertFalse(pForm->IsRowShown(1));
		AssertInt(SOO_Union, pForm->GetOperationBox()->GetSelected());
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());

		AssertTrue(pCommands->Find("Edit.ExtractOperand")->IsEnabled());
		pForm->GetExtractButton()->Click();
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere03");
		AssertTrue(pForm->GetParent().IsNull());

		TestSculptOperandsSelect(s.pPage, pCompound);
		pForm->GetHalfSpaceButton()->Click();
		TestSculptOperandsNames(pCompound, "Sphere02 Sphere03 Half Space01");
		AssertTrue(pForm->IsRowShown(0));
		AssertInt(SOO_Intersection, pForm->GetOperationBox()->GetSelected());
		AssertFalse(pForm->IsRowShown(2));  //It can't be extracted.

		//Clone Options has no Instance for those that can only be copies.
		sOptions.Init();
		sOptions.bCanInstance = false;
		pDialog = OTMalloc<CSculptCloneDialog>(s.pWindow, &s.sLook, &sOptions, true, true);
		AssertTrue(pDialog->GetKindBox().IsNull());
		pDialog->Get(&sOptions);
		AssertFalse(sOptions.bInstance);
		AssertInt(1, sOptions.iCopies);
		pDialog = NULL;
		sOptions.Kill();

		pCommands = NULL;
		pForm = NULL;
		pPlane = NULL;
		pOther = NULL;
		pSecond = NULL;
		pFirst = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptOperands(void)
{
	BeginTests();

	TestSculptOperandsMake();
	TestSculptOperandsChange();
	TestSculptOperandsExtract();
	TestSculptOperandsClone();
	TestSculptOperandsDeep();
	TestSculptOperandsAutoGrid();
	TestSculptOperandsOutlines();
	TestSculptOperandsClicked();
	TestSculptOperandsExplorer();
	TestSculptOperandsTabs();

	TestStatistics();
}
