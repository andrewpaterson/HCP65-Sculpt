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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptBuilder.h"
#include "SculptLib/SculptCloneDialog.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptMatrix.h"
#include "SculptLib/SculptToolDialogs.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_ARRANGE_SAMPLES	7	//Of a picture, each way.


//Where an object's pivot is in the world.
static SFloat32Vec3 TestSculptArrangePivot(Ptr<CSculptInstance> pObject)
{
	SFloat4x4		sWorld;
	SFloat32Vec3	sPivot;

	pObject->GetWorldMatrix(&sWorld);
	Float32Vec3TransformCoord(&sPivot, &pObject->msPivotPosition, &sWorld);
	return sPivot;
}


//////////////////////////////////////////////////////////////////////////
//
// Each corner of pObject is where it was, psWas, seen in mirrors across the
// ways iAxes has the bits of, through sAbout, and fOffset further along
// each.  psWas is done with.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptArrangeMirrored(STestSculptStack* psStack, Ptr<CSculptInstance> pObject, CArrayFloat32Vec3* pasWas, SFloat32Vec3 sAbout, SFloat32Vec3* asWays, int32 iAxes, float32 fOffset)
{
	CArrayFloat32Vec3	asNow;
	SFloat32Vec3		sTo;
	SFloat32Vec3		sFrom;
	float32				fFurthest;
	size				i;
	int32				iAxis;

	psStack->World(pObject, &asNow);
	AssertSize(pasWas->NumElements(), asNow.NumElements());
	fFurthest = 0.0f;
	for (i = 0; (i < asNow.NumElements()) && (i < pasWas->NumElements()); i++)
	{
		sFrom = *pasWas->Get(i) - sAbout;
		sTo = *pasWas->Get(i);
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			if (iAxes & (1 << iAxis))
			{
				sTo += asWays[iAxis] * (fOffset - 2.0f * Float32Vec3Dot(&sFrom, &asWays[iAxis]));
			}
		}
		sTo -= *asNow.Get(i);
		fFurthest = fmaxf(fFurthest, (float32)sTo.Magnitude());
	}
	AssertTrue(fFurthest < 0.0001f);
	asNow.Kill();
	pasWas->Kill();
}


static void TestSculptArrangeWorldWays(SFloat32Vec3* asWays)
{
	asWays[0].Init(1.0f, 0.0f, 0.0f);
	asWays[1].Init(0.0f, 1.0f, 0.0f);
	asWays[2].Init(0.0f, 0.0f, 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// A torus turned and scaled, its pivot out of the middle, is its own image
// in each of the mirrors there are, along the world's axes and its own.
// One in line with the axes isn't turned.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeMirror(void)
{
	static const int32	aiAxes[] = { 1, 2, 4, 1 | 2, 2 | 4, 4 | 1 };

	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTorus;
		CArrayFloat32Vec3		asWas;
		SFloat32Vec3			asWays[3];
		SFloat4x4				sPivotTurn;
		SFloat4x4				sTurn;
		SFloat4x4				sAxes;
		SFloat32Vec3			sPosition;
		size					uiSteps;
		size					i;

		s.Init();
		AssertFalse(s.CanRun("Edit.Mirror"));
		pTorus = s.Add(SP_Torus);
		AssertTrue(s.CanRun("Edit.Mirror"));
		pTorus->msPosition.Init(1.0f, 2.0f, 3.0f);
		pTorus->msRotation.Init(0.4f, -0.9f, 1.7f);
		pTorus->msScale.Init(2.0f, 0.5f, 1.25f);
		pTorus->msPivotPosition.Init(0.5f, -0.25f, 1.0f);
		pTorus->msPivotRotation.Init(0.0f, 0.3f, 0.0f);

		uiSteps = s.pPage->GetHistory()->NumDone();
		TestSculptArrangeWorldWays(asWays);
		for (i = 0; i < 6; i++)
		{
			s.World(pTorus, &asWas);
			sPosition = TestSculptArrangePivot(pTorus);
			s.pPage->msMirror.iAxes = aiAxes[i];
			s.pPage->msMirror.fOffset = 0.25f * i;
			s.Run("Edit.Mirror");
			AssertInt((int32)i + 1, s.pPage->miAsked);
			AssertTrue(s.pPage->mbCanInstance);
			AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
			AssertString("Mirror", s.pPage->GetHistory()->GetUndoName());
			TestSculptArrangeMirrored(&s, pTorus, &asWas, sPosition, asWays, aiAxes[i], 0.25f * i);
			AssertTrue(s.pPage->Undo());
			AssertFloat3(SFloat32Vec3(1.0f, 2.0f, 3.0f), &pTorus->msPosition, 6);
			AssertFloat3(SFloat32Vec3(2.0f, 0.5f, 1.25f), &pTorus->msScale, 6);
		}

		//Along its own axes, which are its pivot's.
		s.pPage->SetTransformAxes(SA_Local);
		SculptTurnMatrix(&pTorus->msPivotRotation, &sPivotTurn);
		SculptTurnMatrix(&pTorus->msRotation, &sTurn);
		Float4x4Multiply(&sAxes, &sPivotTurn, &sTurn);
		asWays[0].Init(sAxes.x.x, sAxes.x.y, sAxes.x.z);
		asWays[1].Init(sAxes.y.x, sAxes.y.y, sAxes.y.z);
		asWays[2].Init(sAxes.z.x, sAxes.z.y, sAxes.z.z);
		s.World(pTorus, &asWas);
		sPosition = TestSculptArrangePivot(pTorus);
		s.pPage->msMirror.iAxes = 4;
		s.pPage->msMirror.fOffset = -1.5f;
		s.Run("Edit.Mirror");
		TestSculptArrangeMirrored(&s, pTorus, &asWas, sPosition, asWays, 4, -1.5f);
		AssertTrue(pTorus->msScale.x * pTorus->msScale.y * pTorus->msScale.z < 0.0f);

		//Again, it isn't mirrored.
		s.pPage->msMirror.fOffset = 0.0f;
		s.Run("Edit.Mirror");
		AssertTrue(pTorus->msScale.x * pTorus->msScale.y * pTorus->msScale.z > 0.0f);

		//In line with the axes, it's a scale alone; cancelled, nothing.
		s.pPage->SetTransformAxes(SA_World);
		pTorus = s.Add(SP_Torus);
		uiSteps = s.pPage->GetHistory()->NumDone();
		s.pPage->mbOK = false;
		s.Run("Edit.Mirror");
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		s.pPage->mbOK = true;
		s.pPage->msMirror.iAxes = 2;
		s.Run("Edit.Mirror");
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pTorus->msRotation, 5);
		AssertFloat3(SFloat32Vec3(1.0f, -1.0f, 1.0f), &pTorus->msScale, 5);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pTorus->msPosition, 5);
		pTorus = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two objects about the middle of the two change places; one under
// another goes with it, once.  Under a parent that mirrors it's right too.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeMirrorSeveral(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pTorus;
		CArrayFloat32Vec3		asBox;
		CArrayFloat32Vec3		asTorus;
		SFloat32Bounds			sBounds;
		SFloat32Vec3			sMiddle;
		SFloat32Vec3			asWays[3];

		s.Init();
		TestSculptArrangeWorldWays(asWays);
		pBox = s.Add(SP_Box);
		pTorus = s.Add(SP_Torus);
		pBox->msPosition.Init(-2.0f, 0.0f, 1.0f);
		pTorus->msPosition.Init(3.0f, 1.0f, 0.0f);
		pTorus->msRotation.Init(0.2f, 0.0f, 0.6f);
		s.World(pBox, &asBox);
		s.World(pTorus, &asTorus);
		s.Select(pBox, pTorus);
		AssertTrue(s.pPage->GetTransformCentre() == SC_Selection);
		AssertTrue(s.pPage->GetBuilder()->GetSelectedBounds(&sBounds));
		sBounds.GetCenter(&sMiddle);
		s.Run("Edit.Mirror");
		TestSculptArrangeMirrored(&s, pBox, &asBox, sMiddle, asWays, 1, 0.0f);
		TestSculptArrangeMirrored(&s, pTorus, &asTorus, sMiddle, asWays, 1, 0.0f);

		//The torus under the box, which is mirrored now itself.
		AssertTrue(s.pPage->Link(pTorus, pBox));
		s.World(pBox, &asBox);
		s.World(pTorus, &asTorus);
		s.Select(pBox, pTorus);
		s.pPage->SetTransformCentre(SC_Pivot);
		s.pPage->msMirror.iAxes = 4;
		sMiddle = TestSculptArrangePivot(pBox);
		s.Run("Edit.Mirror");
		TestSculptArrangeMirrored(&s, pBox, &asBox, sMiddle, asWays, 4, 0.0f);
		TestSculptArrangeMirrored(&s, pTorus, &asTorus, sMiddle, asWays, 4, 0.0f);

		//It alone.
		s.World(pTorus, &asTorus);
		s.Select(pTorus);
		sMiddle = TestSculptArrangePivot(pTorus);
		s.pPage->msMirror.iAxes = 2;
		s.pPage->msMirror.fOffset = 0.75f;
		s.Run("Edit.Mirror");
		TestSculptArrangeMirrored(&s, pTorus, &asTorus, sMiddle, asWays, 2, 0.75f);
		pBox = NULL;
		pTorus = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A copy or an instance is mirrored and its original left: one step, and
// it's selected.  A compound is copied whichever is asked for, its operands
// with it, and an operand's clone is another of its compound's.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeMirrorClones(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTorus;
		Ptr<CSculptInstance>	pCopy;
		Ptr<CSculptInstance>	pCompound;
		CArrayFloat32Vec3		asWas;
		CArrayFloat32Vec3		asLeft;
		SFloat32Vec3			asWays[3];
		SFloat32Vec3			sPivot;
		size					uiSteps;

		s.Init();
		TestSculptArrangeWorldWays(asWays);
		pTorus = s.Add(SP_Torus);
		pTorus->msPosition.Init(1.0f, 0.0f, 0.0f);
		pTorus->msRotation.Init(0.3f, 0.0f, 0.5f);
		uiSteps = s.pPage->GetHistory()->NumDone();
		s.World(pTorus, &asWas);
		s.World(pTorus, &asLeft);
		sPivot = TestSculptArrangePivot(pTorus);
		s.pPage->msMirror.eClone = SMC_Copy;
		s.pPage->msMirror.fOffset = 3.0f;
		s.Run("Edit.Mirror");
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertString("Mirror", s.pPage->GetHistory()->GetUndoName());
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		pCopy = s.pPage->GetCurrent();
		AssertTrue(pCopy == s.pPage->GetScene()->GetObjectAt(1));
		AssertString("Torus02", pCopy->mszName.Text());
		AssertFalse(pCopy->mpObject == pTorus->mpObject);
		TestSculptArrangeMirrored(&s, pCopy, &asWas, sPivot, asWays, 1, 3.0f);
		TestSculptArrangeMirrored(&s, pTorus, &asLeft, sPivot, asWays, 0, 0.0f);
		AssertTrue(s.pPage->Undo());
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(1, s.pPage->GetBuilder()->NumPlaced());
		AssertTrue(s.pPage->Redo());
		AssertSize(2, s.pPage->GetScene()->NumObjects());

		s.Select(pTorus);
		s.pPage->msMirror.eClone = SMC_Instance;
		s.Run("Edit.Mirror");
		AssertSize(3, s.pPage->GetScene()->NumObjects());
		AssertTrue(s.pPage->GetCurrent()->mpObject == pTorus->mpObject);

		//A compound of the torus.
		s.Select(pTorus);
		AssertTrue(s.pPage->MakeCompound() == NULL);
		pCompound = pTorus->mpParent;
		s.pPage->SetCurrent(pCompound);
		s.World(pCompound, &asWas);
		sPivot = TestSculptArrangePivot(pCompound);
		s.Run("Edit.Mirror");
		AssertFalse(s.pPage->mbCanInstance);
		pCopy = s.pPage->GetCurrent();
		AssertFalse(pCopy == pCompound);
		AssertFalse(pCopy->mpObject == pCompound->mpObject);
		AssertSize(1, Ptr<CSculptCompoundBase>(pCopy->mpObject->mpBase)->NumOperands());
		TestSculptArrangeMirrored(&s, pCopy, &asWas, sPivot, asWays, 1, 3.0f);

		s.pPage->SetCurrent(pTorus);
		s.Run("Edit.Mirror");
		AssertSize(2, Ptr<CSculptCompoundBase>(pCompound->mpObject->mpBase)->NumOperands());
		AssertTrue(s.pPage->GetCurrent()->mpParent == pCompound);
		AssertTrue(s.pPage->Undo());
		AssertSize(1, Ptr<CSculptCompoundBase>(pCompound->mpObject->mpBase)->NumOperands());
		pCompound = NULL;
		pCopy = NULL;
		pTorus = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Three in a row, two rows and two layers: eleven instances besides the
// object, each where its numbers put it.  One step.  Counts there can't be
// make nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeArray(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pClone;
		SSculptArrayOptions		sOptions;
		SFloat32Vec3			sAt;
		float32					fScale;
		size					uiSteps;
		int32					i;

		s.Init();
		AssertFalse(s.CanRun("Edit.Array"));
		pBox = s.Add(SP_Box);
		pBox->msPosition.Init(5.0f, 0.0f, 0.0f);
		uiSteps = s.pPage->GetHistory()->NumDone();
		s.pPage->msArray.iCount = 3;
		s.pPage->msArray.iRows = 2;
		s.pPage->msArray.iLayers = 2;
		s.pPage->msArray.sStep.sMove.Init(1.5f, 0.0f, 0.25f);
		s.pPage->msArray.sStep.sTurn.Init(0.0f, 0.3f, 0.0f);
		s.pPage->msArray.sStep.sScale.Init(0.5f, 0.5f, 0.5f);
		s.pPage->msArray.sRowOffset.Init(0.0f, 0.0f, 4.0f);
		s.pPage->msArray.sLayerOffset.Init(0.0f, 3.0f, 0.0f);
		s.Run("Edit.Array");
		AssertInt(1, s.pPage->miAsked);
		AssertTrue(s.pPage->mbCanInstance);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertString("Array", s.pPage->GetHistory()->GetUndoName());
		AssertSize(12, s.pPage->GetScene()->NumObjects());
		AssertSize(11, s.pPage->GetSelection()->NumObjects());
		AssertSize(1, s.pPage->GetBuilder()->NumBuilt());
		for (i = 1; i < 12; i++)
		{
			pClone = s.pPage->GetScene()->GetObjectAt(i);
			AssertTrue(pClone->mpObject == pBox->mpObject);
			sAt.Init(5.0f + 1.5f * (i % 3), 3.0f * (i / 6), 0.25f * (i % 3) + 4.0f * ((i / 3) % 2));
			AssertFloat3(sAt, &pClone->msPosition, 4);
			AssertFloat(0.3f * (i % 3), pClone->msRotation.y, 4);
			fScale = powf(0.5f, (float32)(i % 3));
			AssertFloat3(SFloat32Vec3(fScale, fScale, fScale), &pClone->msScale, 5);
		}
		AssertString("Box12", pClone->mszName.Text());
		AssertTrue(s.pPage->Undo());
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertTrue(s.pPage->GetCurrent() == pBox);
		AssertSize(1, s.pPage->GetBuilder()->NumPlaced());

		//As copies.
		sOptions.Init();
		sOptions.iCount = 3;
		sOptions.bInstance = false;
		AssertTrue(s.pPage->Array(&sOptions));
		AssertSize(3, s.pPage->GetScene()->NumObjects());
		AssertSize(3, s.pPage->GetBuilder()->NumBuilt());
		AssertTrue(s.pPage->Undo());

		uiSteps = s.pPage->GetHistory()->NumDone();
		sOptions.iCount = 1;
		AssertFalse(s.pPage->Array(&sOptions));
		sOptions.iRows = 0;
		AssertFalse(s.pPage->Array(&sOptions));
		sOptions.iCount = 100000;
		sOptions.iRows = 100000;
		sOptions.iLayers = 100000;
		AssertInt(SCULPT_CLONES_MOST + 1, sOptions.NumClones());
		AssertFalse(s.pPage->Array(&sOptions));
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		s.pPage->SelectNone();
		sOptions.Init();
		AssertFalse(s.pPage->Array(&sOptions));
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		pClone = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A ring of four, a quarter turn each about a pivot two units away, each
// facing the way it's been turned; a climb of it as well.  Two objects about
// their middle that aren't re-oriented are moved round it and not turned.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeRing(void)
{
	static const float32	afAt[][2] = { { 0.0f, 2.0f }, { -2.0f, 0.0f }, { 0.0f, -2.0f } };

	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBall;
		Ptr<CSculptInstance>	pOther;
		Ptr<CSculptInstance>	pClone;
		SSculptArrayOptions		sOptions;
		SFloat32Vec3			sAt;
		SFloat32Vec3			sPivot;
		int32					i;

		s.Init();
		pBall = s.Add(SP_Sphere);
		pBall->msPosition.Init(2.0f, 0.0f, 0.0f);
		pBall->msPivotPosition.Init(-2.0f, 0.0f, 0.0f);
		sOptions.Init();
		sOptions.iCount = 4;
		sOptions.sStep.sTurn.Init(0.0f, 0.0f, (float32)N_PI * 0.5f);
		sOptions.sStep.sMove.Init(0.0f, 0.0f, 0.5f);
		AssertTrue(s.pPage->Array(&sOptions));
		AssertSize(4, s.pPage->GetScene()->NumObjects());
		for (i = 1; i < 4; i++)
		{
			pClone = s.pPage->GetScene()->GetObjectAt(i);
			sAt.Init(afAt[i - 1][0], afAt[i - 1][1], 0.5f * i);
			AssertFloat3(sAt, &pClone->msPosition, 4);
			AssertFloat(sinf((float32)N_PI * 0.5f * i), sinf(pClone->msRotation.z), 4);
			AssertFloat(cosf((float32)N_PI * 0.5f * i), cosf(pClone->msRotation.z), 4);
			sAt.Init(0.0f, 0.0f, 0.5f * i);
			sPivot = TestSculptArrangePivot(pClone);
			AssertFloat3(sAt, &sPivot, 4);
		}
		AssertTrue(s.pPage->Undo());

		pBall->msPivotPosition.Init(0.0f, 0.0f, 0.0f);
		pOther = s.Add(SP_Sphere);
		pOther->msPosition.Init(-2.0f, 0.0f, 0.0f);
		s.Select(pBall, pOther);
		sOptions.iCount = 2;
		sOptions.sStep.bReorient = false;
		AssertTrue(s.pPage->Array(&sOptions));
		AssertSize(4, s.pPage->GetScene()->NumObjects());
		pClone = s.pPage->GetScene()->GetObjectAt(2);
		AssertFloat3(SFloat32Vec3(0.0f, 2.0f, 0.5f), &pClone->msPosition, 4);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &pClone->msRotation, 5);
		pClone = s.pPage->GetScene()->GetObjectAt(3);
		AssertFloat3(SFloat32Vec3(0.0f, -2.0f, 0.5f), &pClone->msPosition, 4);
		pClone = NULL;
		pOther = NULL;
		pBall = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//The middle of an object's bounds in the world: a box's isn't its position, as it stands on its base.
static SFloat32Vec3 TestSculptArrangeMiddle(STestSculptStack* psStack, Ptr<CSculptInstance> pObject)
{
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sMiddle;

	AssertTrue(psStack->pPage->GetBuilder()->GetWorldBounds(pObject, &sBounds));
	sMiddle = sBounds.sMinimum + sBounds.sMaximum;
	sMiddle *= 0.5f;
	return sMiddle;
}


//////////////////////////////////////////////////////////////////////////
//
// A box is put on top of another, its lowest at the other's highest and
// their middles in line: by its bounds, which a scale and a quarter turn
// change.  Two each go there on their own, or as one.  One step.  With
// Affect Pivot Only the pivot goes, and the box stays.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeAlign(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTable;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pOther;
		SSculptAlignOptions		sOptions;
		SFloat32Bounds			sTable;
		SFloat32Bounds			sBox;
		SFloat32Bounds			sBoth;
		SFloat32Vec3			sFrom;
		SFloat32Vec3			sTo;
		SFloat32Vec3			sAt;
		size					uiSteps;

		s.Init();
		pTable = s.Add(SP_Box);
		pTable->msPosition.Init(4.0f, 1.0f, -2.0f);
		pTable->msScale.Init(3.0f, 0.5f, 2.0f);
		pBox = s.Add(SP_Box);
		pBox->msPosition.Init(-1.0f, 7.0f, 0.5f);
		pBox->msRotation.z = (float32)N_PI * 0.5f;
		pBox->msScale.Init(1.5f, 1.0f, 1.0f);
		pBox->msPivotPosition.Init(0.25f, 0.0f, 0.0f);

		uiSteps = s.pPage->GetHistory()->NumDone();
		sOptions.Init();
		sOptions.abAxes[1] = false;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		AssertFloat(7.0f, pBox->msPosition.y, 5);
		sTo = TestSculptArrangeMiddle(&s, pBox);
		sAt = TestSculptArrangeMiddle(&s, pTable);
		AssertFloat(sAt.x, sTo.x, 4);
		AssertFloat(sAt.z, sTo.z, 4);
		sOptions.Init();
		sOptions.abAxes[0] = false;
		sOptions.abAxes[2] = false;
		sOptions.eCurrent = SAP_Minimum;
		sOptions.eTarget = SAP_Maximum;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pTable, &sTable));
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pBox, &sBox));
		AssertFloat(sTable.sMaximum.y, sBox.sMinimum.y, 4);
		AssertTrue(sBox.sMaximum.y - sBox.sMinimum.y > 1.4f * (sBox.sMaximum.x - sBox.sMinimum.x));  //It's on its end.
		AssertSize(uiSteps + 2, s.pPage->GetHistory()->NumDone());
		AssertString("Align", s.pPage->GetHistory()->GetUndoName());
		AssertFalse(s.pPage->Align(pTable, &sOptions));  //It's there.
		AssertSize(uiSteps + 2, s.pPage->GetHistory()->NumDone());

		//By its pivot, and its largest.
		sOptions.Init();
		sOptions.eCurrent = SAP_Pivot;
		sOptions.eTarget = SAP_Pivot;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		sTo = TestSculptArrangePivot(pBox);
		AssertFloat3(pTable->msPosition, &sTo, 4);
		sOptions.eCurrent = SAP_Maximum;
		sOptions.eTarget = SAP_Minimum;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pBox, &sBox));
		AssertFloat3(sTable.sMinimum, &sBox.sMaximum, 4);

		//The pivot alone: whatever's asked for, it's that which goes.
		sAt = pBox->msPosition;
		s.pPage->SetPivotOnly(true);
		sOptions.eCurrent = SAP_Minimum;
		sOptions.eTarget = SAP_Centre;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		s.pPage->SetPivotOnly(false);
		sTo = TestSculptArrangePivot(pBox);
		AssertFloat3(TestSculptArrangeMiddle(&s, pTable), &sTo, 4);
		AssertFloat3(sAt, &pBox->msPosition, 5);

		//Two, each on its own.
		pOther = s.Add(SP_Box);
		pOther->msPosition.Init(0.0f, 0.0f, 9.0f);
		s.Select(pBox, pOther);
		sOptions.Init();
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		sTo = TestSculptArrangeMiddle(&s, pBox);
		AssertFloat3(TestSculptArrangeMiddle(&s, pTable), &sTo, 4);
		sTo = TestSculptArrangeMiddle(&s, pOther);
		AssertFloat3(TestSculptArrangeMiddle(&s, pTable), &sTo, 4);

		//Both as one: the box round them goes there, and they're as far apart as they were.
		pOther->msPosition.Init(0.0f, 0.0f, 9.0f);
		sFrom = pOther->msPosition - pBox->msPosition;
		sOptions.bAsOne = true;
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		sTo = pOther->msPosition - pBox->msPosition;
		AssertFloat3(sFrom, &sTo, 4);
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pBox, &sBox));
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pOther, &sBoth));
		sBoth.Add(&sBox);
		sBoth.GetCenter(&sTo);
		AssertFloat3(TestSculptArrangeMiddle(&s, pTable), &sTo, 4);
		AssertFalse(s.pPage->Align(pTable, &sOptions));  //They're there.

		//On top of it, and then by the pivot of the last selected.
		sOptions.abAxes[0] = false;
		sOptions.abAxes[2] = false;
		sOptions.eCurrent = SAP_Minimum;
		sOptions.eTarget = SAP_Maximum;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pBox, &sBox));
		AssertTrue(s.pPage->GetBuilder()->GetWorldBounds(pOther, &sBoth));
		sBoth.Add(&sBox);
		AssertFloat(sTable.sMaximum.y, sBoth.sMinimum.y, 4);
		sOptions.Init();
		sOptions.bAsOne = true;
		sOptions.eCurrent = SAP_Pivot;
		sOptions.eTarget = SAP_Pivot;
		AssertTrue(s.pPage->Align(pTable, &sOptions));
		sTo = TestSculptArrangePivot(pOther);
		AssertFloat3(pTable->msPosition, &sTo, 4);
		sTo = pOther->msPosition - pBox->msPosition;
		AssertFloat3(sFrom, &sTo, 4);

		//Not with one that would move.
		AssertTrue(s.pPage->Link(pTable, pBox));
		s.Select(pBox);
		AssertFalse(s.pPage->CanAlignWith(pBox));
		AssertFalse(s.pPage->CanAlignWith(pTable));
		AssertTrue(s.pPage->CanAlignWith(pOther));
		AssertFalse(s.pPage->Align(pTable, &sOptions));
		pOther = NULL;
		pBox = NULL;
		pTable = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


static void TestSculptArrangeClick(Ptr<CSculptPage> pPage, SFloat32Vec3 sPoint)
{
	SInt32Vec2	sWhere;

	pPage->GetView()->GetDraw()->Draw(pPage->GetView());
	sWhere = SculptTestWhere(pPage, &sPoint);
	SculptTestDrag(pPage, sWhere, sWhere, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Align waits for a click on another object, and asks only once that's
// over.  A click on nothing, or on what's selected, leaves it waiting.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeAlignClicked(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pTarget;
		SFloat32Vec3			sPosition;

		s.Init();
		SculptTestViewFront(s.pPage);
		AssertFalse(s.CanRun("Edit.Align"));
		pTarget = s.Add(SP_Box);
		pBox = s.Add(SP_Box);
		sPosition.Init(-2.0f, 0.0f, 0.0f);
		s.pPage->PlaceObject(pTarget, &sPosition, NULL, NULL);
		sPosition.Init(2.0f, 0.0f, 0.0f);
		s.pPage->PlaceObject(pBox, &sPosition, NULL, NULL);
		s.pPage->GetBaker()->BakeFine();
		s.Run("Edit.Align");
		AssertTrue(s.pPage->IsAligning());
		AssertTrue(s.pCommands->Find("Edit.Align")->IsChecked());
		TestSculptArrangeClick(s.pPage, SFloat32Vec3(0.0f, 1.5f, 0.0f));
		TestSculptArrangeClick(s.pPage, SFloat32Vec3(2.0f, 0.5f, 0.5f));
		s.pWindow->RunPosted();
		AssertTrue(s.pPage->IsAligning());
		AssertInt(0, s.pPage->miAsked);

		TestSculptArrangeClick(s.pPage, SFloat32Vec3(-2.0f, 0.5f, 0.5f));
		AssertInt(0, s.pPage->miAsked);
		s.pWindow->RunPosted();
		AssertInt(1, s.pPage->miAsked);
		AssertFalse(s.pPage->IsAligning());
		AssertTrue(s.pPage->GetCurrent() == pBox);
		AssertFloat3(SFloat32Vec3(-2.0f, 0.0f, 0.0f), &pBox->msPosition, 4);
		AssertTrue(s.pPage->Undo());

		//Ended before it's asked, it isn't.
		s.Run("Edit.Align");
		TestSculptArrangeClick(s.pPage, SFloat32Vec3(-2.0f, 0.5f, 0.5f));
		s.pPage->SetTool(NULL);
		s.pWindow->RunPosted();
		AssertInt(1, s.pPage->miAsked);

		//Again while it waits is back to selecting.
		s.Run("Edit.Align");
		s.Run("Edit.Align");
		AssertFalse(s.pPage->IsAligning());
		pTarget = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


static void TestSculptArrangeType(Ptr<CNumberField> pField, const char* szNumber)
{
	pField->BeginEdit();
	pField->GetEdit()->SetText(szNumber);
	pField->EndEdit(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Each dialog gives back what it's shown, and what's typed in its place.
// A turn is typed in degrees, and a scale in percent.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeDialogs(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptMirrorDialog>	pMirror;
		Ptr<CSculptArrayDialog>		pArray;
		Ptr<CSculptAlignDialog>		pAlign;
		Ptr<CSculptExportDialog>	pExport;
		Ptr<CSculptMapsDialog>	pMaps;
		SSculptMapsOptions		sMaps;
		SSculptMirrorOptions		sMirror;
		SSculptArrayOptions			sArray;
		SSculptAlignOptions			sAlign;
		SSculptExportOptions		sExport;

		s.Init();
		sMirror.Init();
		sMirror.iAxes = 4 | 1;
		sMirror.fOffset = 1.5f;
		sMirror.eClone = SMC_Instance;
		pMirror = OTMalloc<CSculptMirrorDialog>(s.pWindow, &s.sLook, &sMirror);
		sMirror.Init();
		pMirror->Get(&sMirror);
		AssertInt(4 | 1, sMirror.iAxes);
		AssertFloat(1.5f, sMirror.fOffset, 5);
		AssertInt(SMC_Instance, sMirror.eClone);
		pMirror->GetAxesBox()->Select(2);
		pMirror->GetCloneBox()->Select(SMC_Copy);
		TestSculptArrangeType(pMirror->GetOffsetField(), "-2");
		pMirror->Get(&sMirror);
		AssertInt(4, sMirror.iAxes);
		AssertFloat(-2.0f, sMirror.fOffset, 5);
		AssertInt(SMC_Copy, sMirror.eClone);
		pMirror = NULL;

		sArray.Init();
		sArray.sStep.sTurn.Init(0.0f, (float32)N_PI, 0.0f);
		pArray = OTMalloc<CSculptArrayDialog>(s.pWindow, &s.sLook, &sArray);
		AssertDouble(180.0, pArray->GetTurnFields()->Get(1)->GetValue(), 3);
		TestSculptArrangeType(pArray->GetMoveFields()->Get(0), "2.5");
		TestSculptArrangeType(pArray->GetTurnFields()->Get(2), "90");
		TestSculptArrangeType(pArray->GetScaleFields()->Get(1), "50");
		TestSculptArrangeType(pArray->GetCountField(), "5");
		TestSculptArrangeType(pArray->GetRowsField(), "4");
		TestSculptArrangeType(pArray->GetRowOffsetFields()->Get(2), "3");
		TestSculptArrangeType(pArray->GetLayersField(), "2");
		TestSculptArrangeType(pArray->GetLayerOffsetFields()->Get(1), "-1");
		pArray->GetReorientBox()->SetTicked(false);
		pArray->GetKindBox()->Select(0);
		AssertTrue(pArray->Approve());
		pArray->Get(&sArray);
		AssertFloat3(SFloat32Vec3(2.5f, 0.0f, 0.0f), &sArray.sStep.sMove, 5);
		AssertFloat3(SFloat32Vec3(0.0f, (float32)N_PI, (float32)N_PI * 0.5f), &sArray.sStep.sTurn, 5);
		AssertFloat3(SFloat32Vec3(1.0f, 0.5f, 1.0f), &sArray.sStep.sScale, 5);
		AssertFalse(sArray.sStep.bReorient);
		AssertInt(5, sArray.iCount);
		AssertInt(4, sArray.iRows);
		AssertInt(2, sArray.iLayers);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 3.0f), &sArray.sRowOffset, 5);
		AssertFloat3(SFloat32Vec3(0.0f, -1.0f, 0.0f), &sArray.sLayerOffset, 5);
		AssertFalse(sArray.bInstance);
		AssertInt(39, sArray.NumClones());
		TestSculptArrangeType(pArray->GetCountField(), "1000");
		AssertFalse(pArray->Approve());
		TestSculptArrangeType(pArray->GetCountField(), "0");
		pArray->Get(&sArray);
		AssertInt(1, sArray.iCount);
		pArray = NULL;
		sArray.bCanInstance = false;
		pArray = OTMalloc<CSculptArrayDialog>(s.pWindow, &s.sLook, &sArray);
		AssertTrue(pArray->GetKindBox().IsNull());
		pArray = NULL;

		sAlign.Init();
		pAlign = OTMalloc<CSculptAlignDialog>(s.pWindow, &s.sLook, &sAlign);
		pAlign->GetAxisBox(1)->SetTicked(false);
		pAlign->GetCurrentBox()->Select(SAP_Minimum);
		pAlign->GetTargetBox()->Select(SAP_Maximum);
		pAlign->Get(&sAlign);
		AssertTrue(sAlign.abAxes[0]);
		AssertFalse(sAlign.abAxes[1]);
		AssertTrue(sAlign.abAxes[2]);
		AssertInt(SAP_Minimum, sAlign.eCurrent);
		AssertInt(SAP_Maximum, sAlign.eTarget);
		AssertTrue(pAlign->GetAsOneBox().IsNull());  //There's one object.
		AssertFalse(sAlign.bAsOne);
		sAlign.bCanBeOne = true;
		pAlign = OTMalloc<CSculptAlignDialog>(s.pWindow, &s.sLook, &sAlign);
		AssertFalse(pAlign->GetAsOneBox()->IsTicked());
		pAlign->GetAsOneBox()->SetTicked(true);
		pAlign->Get(&sAlign);
		AssertTrue(sAlign.bAsOne);
		pAlign = NULL;

		//Export's: a grey isn't something to write, and an OBJ has no normals.
		sExport.Init(SSH_Gloss, true);
		AssertInt(SSH_Baked, sExport.eShow);
		pExport = OTMalloc<CSculptExportDialog>(s.pWindow, &s.sLook, "Export", &sExport);
		AssertInt(0, pExport->GetImagesBox()->GetSelected());
		pExport->GetImagesBox()->Select(2);
		pExport->Get(&sExport);
		AssertInt(SSH_LitBumps, sExport.eShow);
		sExport.Init(SSH_LitBumps, true);
		AssertInt(SSH_LitBumps, sExport.eShow);
		sExport.Init(SSH_LitBumps, false);
		AssertInt(SSH_Colour, sExport.eShow);
		pExport = OTMalloc<CSculptExportDialog>(s.pWindow, &s.sLook, "Export", &sExport);
		AssertInt(1, pExport->GetImagesBox()->GetSelected());
		pExport = NULL;

		//Export Maps': what it's given is what it has, and a size that isn't one of its own is the next up, or the largest.
		sMaps.Init();
		sMaps.abMaps[SMP_Shine] = false;
		pMaps = OTMalloc<CSculptMapsDialog>(s.pWindow, &s.sLook, &sMaps);
		AssertInt(2, pMaps->GetSizeBox()->GetSelected());
		AssertTrue(pMaps->GetMapBox(SMP_Colour)->IsTicked());
		AssertFalse(pMaps->GetMapBox(SMP_Shine)->IsTicked());
		pMaps->GetSizeBox()->Select(4);
		pMaps->GetMapBox(SMP_Shine)->SetTicked(true);
		pMaps->GetMapBox(SMP_Glow)->SetTicked(false);
		pMaps->Get(&sMaps);
		AssertInt(4096, sMaps.iSize);
		AssertTrue(sMaps.abMaps[SMP_Colour]);
		AssertTrue(sMaps.abMaps[SMP_Shine]);
		AssertFalse(sMaps.abMaps[SMP_Glow]);
		sMaps.iSize = 300;
		pMaps = OTMalloc<CSculptMapsDialog>(s.pWindow, &s.sLook, &sMaps);
		AssertInt(1, pMaps->GetSizeBox()->GetSelected());
		sMaps.iSize = 10000;
		pMaps = OTMalloc<CSculptMapsDialog>(s.pWindow, &s.sLook, &sMaps);
		AssertInt(4, pMaps->GetSizeBox()->GetSelected());
		pMaps = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Object Properties: each thing that's changed is one step, for the one
// object or for both, and the rest of each is left as it was.  One that's
// hidden isn't selected after.  Cancelled, or with nothing changed, there's
// no step.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeProperties(void)
{
	ObjectsInit();
	{
		STestSculptStack				s;
		Ptr<CSculptInstance>			pBox;
		Ptr<CSculptInstance>			pOther;
		Ptr<CSculptProperties>			pProperties;
		Ptr<CSculptPropertiesDialog>	pDialog;
		ARGB32							uiRed;
		ARGB32							uiOther;
		size							uiSteps;

		s.Init();
		AssertFalse(s.CanRun("Edit.ObjectProperties"));
		pBox = s.Add(SP_Box);
		uiSteps = s.pPage->GetHistory()->NumDone();
		s.Run("Edit.ObjectProperties");
		AssertInt(1, s.pPage->miAsked);
		AssertTrue(s.pPage->mbOneShown);
		pProperties = OTMalloc<CSculptProperties>(pBox);
		s.pPage->mpProperties = pProperties;
		s.Run("Edit.ObjectProperties");
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());

		uiRed = Set32BitColour((uint8)255, (uint8)0, (uint8)0);
		pProperties->mszName.Set("Crate");
		s.Run("Edit.ObjectProperties");
		AssertString("Crate", pBox->mszName.Text());
		pProperties->muiColour = uiRed;
		s.Run("Edit.ObjectProperties");
		AssertInt((int32)uiRed, (int32)pBox->muiColour);
		pProperties->mbCastShadows = false;
		s.Run("Edit.ObjectProperties");
		AssertFalse(pBox->mbCastShadows);
		AssertTrue(pBox->mbReceiveShadows);
		pProperties->mbReceiveShadows = false;
		s.Run("Edit.ObjectProperties");
		AssertFalse(pBox->mbReceiveShadows);
		AssertSize(uiSteps + 4, s.pPage->GetHistory()->NumDone());
		AssertString("Object Properties", s.pPage->GetHistory()->GetUndoName());
		pProperties->mbFrozen = true;
		s.Run("Edit.ObjectProperties");
		AssertTrue(pBox->mbFrozen);
		AssertSize(0, s.pPage->GetSelection()->NumObjects());
		AssertTrue(s.pPage->Undo());
		AssertFalse(pBox->mbFrozen);
		AssertTrue(s.pPage->GetCurrent() == pBox);
		AssertTrue(s.pPage->Undo());
		AssertTrue(pBox->mbReceiveShadows);
		AssertFalse(pBox->mbCastShadows);

		//Two: the last has all its shadows, and only what's changed from that is changed.
		pOther = s.Add(SP_Box);
		uiOther = pOther->muiColour;
		s.Select(pBox, pOther);
		pProperties = OTMalloc<CSculptProperties>(pOther);
		pProperties->mbReceiveShadows = false;
		s.pPage->mpProperties = pProperties;
		s.Run("Edit.ObjectProperties");
		AssertFalse(s.pPage->mbOneShown);
		AssertFalse(pBox->mbReceiveShadows);
		AssertFalse(pOther->mbReceiveShadows);
		AssertFalse(pBox->mbCastShadows);
		AssertTrue(pOther->mbCastShadows);
		AssertString("Crate", pBox->mszName.Text());
		AssertInt((int32)uiRed, (int32)pBox->muiColour);
		AssertInt((int32)uiOther, (int32)pOther->muiColour);
		pProperties->mbHidden = true;
		s.Run("Edit.ObjectProperties");
		AssertTrue(pBox->mbHidden && pOther->mbHidden);
		AssertSize(0, s.pPage->GetSelection()->NumObjects());
		AssertTrue(s.pPage->Undo());
		AssertFalse(pBox->mbHidden || pOther->mbHidden);
		AssertSize(2, s.pPage->GetSelection()->NumObjects());

		//The dialog gives back what it's shown, and what's put in it.
		pProperties = OTMalloc<CSculptProperties>(pBox);
		pDialog = OTMalloc<CSculptPropertiesDialog>(s.pWindow, &s.sLook, pProperties, true);
		pDialog->Get(pProperties);
		AssertTrue(pProperties->IsSame(OTMalloc<CSculptProperties>(pBox)));
		pDialog->GetNameField()->SetText("Barrel");
		pDialog->GetColourField()->SetColour(0.0f, 1.0f, 0.0f);
		pDialog->GetHiddenBox()->SetTicked(true);
		pDialog->GetFrozenBox()->SetTicked(true);
		pDialog->GetCastShadowsBox()->SetTicked(true);
		pDialog->GetReceiveShadowsBox()->SetTicked(true);
		pDialog->Get(pProperties);
		AssertString("Barrel", pProperties->mszName.Text());
		AssertInt((int32)Set32BitColour((uint8)0, (uint8)255, (uint8)0), (int32)pProperties->muiColour);
		AssertTrue(pProperties->mbHidden && pProperties->mbFrozen && pProperties->mbCastShadows && pProperties->mbReceiveShadows);
		pDialog->GetNameField()->SetText("");
		pDialog->Get(pProperties);
		AssertString("Barrel", pProperties->mszName.Text());
		pDialog = OTMalloc<CSculptPropertiesDialog>(s.pWindow, &s.sLook, pProperties, false);
		AssertTrue(pDialog->GetNameField().IsNull());
		pDialog = NULL;
		pProperties = NULL;
		s.pPage->mpProperties = NULL;
		s.pPage->mpShown = NULL;
		pOther = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//The page being drawn, and the pictures at four of its ticks, sampled across the middle.
struct STestSculptArrangeDrawn
{
	CSculptPage*	pcPage;
	int32			iTick;
	uint32			aauiSeen[4][TEST_SCULPT_ARRANGE_SAMPLES * TEST_SCULPT_ARRANGE_SAMPLES];
};


static bool TestSculptArrangeDrawnTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptArrangeDrawn*	psTest;
	Ptr<CSceneView>				pView;
	SSculptMirrorOptions		sOptions;
	SInt32Vec2					sSize;
	int32						i;

	psTest = (STestSculptArrangeDrawn*)pvData;
	psTest->iTick = iTick;
	pView = psTest->pcPage->GetView();
	sSize = pView->GetActualSize();
	if (iTick % 4 == 0)
	{
		for (i = 0; i < TEST_SCULPT_ARRANGE_SAMPLES * TEST_SCULPT_ARRANGE_SAMPLES; i++)
		{
			psTest->aauiSeen[iTick / 4 - 1][i] = SculptTestViewPixel(pView->GetDraw()->GetImage(), sSize.x / 2 + (i % TEST_SCULPT_ARRANGE_SAMPLES - 3) * sSize.y / 40, sSize.y / 2 + (i / TEST_SCULPT_ARRANGE_SAMPLES - 3) * sSize.y / 40);
		}
		if (iTick == 8)
		{
			pView->GetDraw()->SwitchRenderer();
		}
		else
		{
			sOptions.Init();
			AssertTrue(psTest->pcPage->Mirror(&sOptions));
		}
	}
	return iTick < 16;
}


//////////////////////////////////////////////////////////////////////////
//
// A box seen on a corner looks the same mirrored along one of its own axes,
// in both renderers: its faces are the right way out.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptArrangeDrawn(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptInstance>		pBox;
		SDialogLook					sLook;
		STestSculptArrangeDrawn		sTest;
		SFloat32Vec3				sRotation;
		SFloat32Vec3				sScale;
		int32						iDiffer;
		int32						iPair;
		int32						iChannel;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 700, 700, TestSculptArrangeDrawnTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		SculptTestViewFront(pPage);
		pBox = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		sRotation.Init(0.5f, 0.6f, 0.0f);
		sScale.Init(3.0f, 3.0f, 3.0f);
		pPage->PlaceObject(pBox, NULL, &sRotation, &sScale);
		pPage->SetCurrent(pBox);
		pPage->SetTransformAxes(SA_Local);
		pPage->GetBaker()->BakeFine();
		memset(&sTest, 0, sizeof(sTest));
		sTest.pcPage = &pPage;
		pWindow->Show();
		AssertInt(16, sTest.iTick);
		for (iPair = 0; iPair < 4; iPair += 2)
		{
			iDiffer = 0;
			for (i = 0; i < TEST_SCULPT_ARRANGE_SAMPLES * TEST_SCULPT_ARRANGE_SAMPLES; i++)
			{
				for (iChannel = 0; iChannel < 24; iChannel += 8)
				{
					if (abs((int32)((sTest.aauiSeen[iPair][i] >> iChannel) & 0xff) - (int32)((sTest.aauiSeen[iPair + 1][i] >> iChannel) & 0xff)) > 3)
					{
						iDiffer++;
					}
				}
			}
			AssertInt(0, iDiffer);
			AssertTrue(sTest.aauiSeen[iPair][0] != sTest.aauiSeen[iPair][TEST_SCULPT_ARRANGE_SAMPLES * TEST_SCULPT_ARRANGE_SAMPLES - 1]);  //More than one of its faces is seen.
		}
		pBox = NULL;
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
void TestSculptArrange(void)
{
	BeginTests();

	TestSculptArrangeMirror();
	TestSculptArrangeMirrorSeveral();
	TestSculptArrangeMirrorClones();
	TestSculptArrangeArray();
	TestSculptArrangeRing();
	TestSculptArrangeAlign();
	TestSculptArrangeAlignClicked();
	TestSculptArrangeDialogs();
	TestSculptArrangeProperties();
	TestSculptArrangeDrawn();

	TestStatistics();
}

