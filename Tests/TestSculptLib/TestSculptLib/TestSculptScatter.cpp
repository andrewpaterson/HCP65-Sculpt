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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/OBJReader.h"
#include "SupportLib/Scene.h"
#include "SupportLib/SolidChecker.h"
#include "ProceduralLib/MeshScatter.h"
#include "ProceduralLib/MeshTree.h"
#include "SculptLib/SculptMatrix.h"
#include "SculptLib/SculptScatter.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_SCATTER_GROUND	5.0f	//How big the ball the copies are scattered over is,
#define TEST_SCULPT_SCATTER_PEBBLE	0.1f	//and the one that's copied.
#define TEST_SCULPT_SCATTER_COPIES	100		//As many as a scatter has at first.


//A primitive at x, fScale times its size.  It's selected.
static Ptr<CSculptInstance> TestSculptScatterAdd(STestSculptStack* ps, ESculptPrimitive ePrimitive, float32 x, float32 fScale)
{
	Ptr<CSculptInstance>	pObject;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sScale;

	pObject = ps->Add(ePrimitive);
	sPosition.Init(x, 0.0f, 0.0f);
	sScale.Init(fScale, fScale, fScale);
	ps->pPage->PlaceObject(pObject, &sPosition, NULL, &sScale);
	return pObject;
}


//Pebbles scattered over the ground.  The scatter's selected.
static Ptr<CSculptInstance> TestSculptScatterMake(STestSculptStack* ps, Ptr<CSculptInstance> pPebble, Ptr<CSculptInstance> pGround)
{
	ps->Select(pPebble);
	AssertTrue(ps->pPage->MakeScatter(pGround) == NULL);
	return ps->pPage->GetCurrent();
}


static void TestSculptScatterSet(STestSculptStack* ps, Ptr<CSculptInstance> pObject, int32 iSetting, float64 fValue)
{
	ps->Select(pObject);
	ps->pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(iSetting, fValue);
	ps->pPage->GetMeshEditor()->mcModifiers.Touch();
	ps->pPage->ModifiersChanged();
}


static CSculptScatterBase* TestSculptScatterBase(Ptr<CSculptInstance> pScatter) { return dynamic_cast<CSculptScatterBase*>(&pScatter->mpObject->mpBase); }


//What there is of a scatter's copies as they're drawn, once they're made.
struct STestSculptScatter
{
	int32	iCopies;
	float32	fNearest;  //Of them, from a point,
	float32	fFurthest;
	float32	fSize;  //how much bigger than what it's a copy of the first is,
	float64	fSum;  //and one number of where they all are, which two scatters that differ don't share.
};


static STestSculptScatter TestSculptScatterMeasure(STestSculptStack* ps, Ptr<CSculptInstance> pScatter, float32 fCentre = 0.0f)
{
	STestSculptScatter	sMeasure;
	Ptr<CInstance>		pDrawn;
	SFloat4x4*			psWorld;
	SFloat32Vec3		sAt;
	float32				fFar;
	size				i;

	memset(&sMeasure, 0, sizeof(sMeasure));
	ps->pPage->GetBaker()->BakeFine();
	ps->pPage->GetBuilder()->GetDrawn()->UpdateConnections();  //As a frame would.
	pDrawn = ps->pPage->GetBuilder()->FindPlaced(pScatter)->mpDrawn;
	sMeasure.iCopies = (int32)pDrawn->mapMeshes.NumElements();
	AssertSize(pDrawn->mapMeshes.NumElements() + 1, pDrawn->mapConnections.NumElements());
	sMeasure.fNearest = 1.0e10f;
	for (i = 0; i < pDrawn->mapMeshes.NumElements(); i++)
	{
		psWorld = &pDrawn->mapMeshes.Get(i)->mapConnections.Get(0)->msWorldMatrix;
		sAt.Init(psWorld->pos.x - fCentre, psWorld->pos.y, psWorld->pos.z);
		fFar = (float32)sAt.Magnitude();
		sMeasure.fNearest = (fFar < sMeasure.fNearest) ? fFar : sMeasure.fNearest;
		sMeasure.fFurthest = (fFar > sMeasure.fFurthest) ? fFar : sMeasure.fFurthest;
		sMeasure.fSum += sAt.x + 3.0f * sAt.y + 7.0f * sAt.z;
	}
	if (sMeasure.iCopies > 0)
	{
		psWorld = &pDrawn->mapMeshes.Get(0)->mapConnections.Get(0)->msWorldMatrix;
		sAt.Init(psWorld->x.x, psWorld->x.y, psWorld->x.z);
		sMeasure.fSize = (float32)sAt.Magnitude();
	}
	return sMeasure;
}


static bool TestSculptScatterSame(STestSculptScatter* psFirst, STestSculptScatter* psSecond) { return (psFirst->iCopies == psSecond->iCopies) && (fabs(psFirst->fSum - psSecond->fSum) < 0.001); }


//The objects are cloned together, as copies.
static void TestSculptScatterClone(STestSculptStack* ps, Ptr<CSculptSelection> pObjects)
{
	SSculptCloneOptions	sOptions;

	ps->pPage->Select(pObjects);
	ps->pPage->BeginClones();
	sOptions.Init();
	sOptions.bInstance = true;
	sOptions.iCopies = 1;
	ps->pPage->KeepClones(&sOptions);
	sOptions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pebble scattered over a ball is on it a hundred times, in one step,
// and the same each time it's made.  It goes with the ball when that's
// moved, and is made again when the ball's shape changes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterMade(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pGround;
		Ptr<CSculptInstance>	pPebble;
		Ptr<CSculptInstance>	pScatter;
		Ptr<CSculptBuilt>		pBuilt;
		STestSculptScatter		sFirst;
		STestSculptScatter		sNow;
		SFloat32Vec3			sPosition;
		CChars					szStatus;
		size					uiAsked;
		size					uiSteps;

		s.Init();
		pGround = TestSculptScatterAdd(&s, SP_Sphere, 0.0f, TEST_SCULPT_SCATTER_GROUND);
		pPebble = TestSculptScatterAdd(&s, SP_Box, 20.0f, TEST_SCULPT_SCATTER_PEBBLE);
		uiSteps = s.pPage->GetHistory()->NumDone();
		pScatter = TestSculptScatterMake(&s, pPebble, pGround);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertSize(3, s.pPage->GetScene()->NumObjects());
		AssertString("Scatter01", pScatter->mszName.Text());
		AssertTrue(pScatter->mpParent == pGround);
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface() == pGround);
		AssertSize(1, TestSculptScatterBase(pScatter)->NumCopied());
		sFirst = TestSculptScatterMeasure(&s, pScatter);
		AssertInt(TEST_SCULPT_SCATTER_COPIES, sFirst.iCopies);
		AssertTrue(sFirst.fNearest > TEST_SCULPT_SCATTER_GROUND * 0.95f);
		AssertTrue(sFirst.fFurthest < TEST_SCULPT_SCATTER_GROUND * 1.001f);
		szStatus.Init();
		s.pPage->MakeStatus(&szStatus);
		AssertTrue(szStatus.Contains(", 100 copies"));
		szStatus.Kill();

		pBuilt = s.pPage->GetBuilder()->FindBuilt(pScatter->mpObject);
		AssertTrue((pBuilt->msBounds.sMinimum.x < -4.0f) && (pBuilt->msBounds.sMaximum.x > 4.0f) && (pBuilt->msBounds.sMaximum.x < 6.0f));
		s.pPage->PanelChanged();
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		uiAsked = pBuilt->muiAsked;
		sPosition.Init(3.0f, 0.0f, 0.0f);
		s.pPage->PlaceObject(pGround, &sPosition, NULL, NULL);
		AssertSize(uiAsked, pBuilt->muiAsked);
		sNow = TestSculptScatterMeasure(&s, pScatter, 3.0f);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		TestSculptScatterSet(&s, pGround, 0, 0.5);  //Its radius.
		sNow = TestSculptScatterMeasure(&s, pScatter, 3.0f);
		AssertInt(TEST_SCULPT_SCATTER_COPIES, sNow.iCopies);
		AssertTrue(sNow.fFurthest < TEST_SCULPT_SCATTER_GROUND * 0.501f);
		AssertTrue(s.pPage->Undo());

		TestSculptScatterSet(&s, pScatter, MSS_Number, 30);
		sNow = TestSculptScatterMeasure(&s, pScatter, 3.0f);
		AssertInt(30, sNow.iCopies);
		TestSculptScatterSet(&s, pScatter, MSS_Lowest, 1.0);  //Above the middle alone.
		TestSculptScatterSet(&s, pScatter, MSS_Seed, 9);
		sNow = TestSculptScatterMeasure(&s, pScatter, 3.0f);
		AssertInt(30, sNow.iCopies);
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface() == pGround);
		AssertTrue(s.pPage->GetBuilder()->FindBuilt(pScatter->mpObject)->msBounds.sMinimum.y > 0.5f);

		//Undone to before there was one.
		while ((s.pPage->GetScene()->NumObjects() == 3) && s.pPage->Undo()) {}
		AssertSize(2, s.pPage->GetScene()->NumObjects());
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.pPage->Redo());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		pBuilt = NULL;
		pGround = NULL;
		pPebble = NULL;
		pScatter = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The copies are of what's copied as it is: its size, its mesh, its colour,
// and drawn though it's hidden itself.  None of that asks for the scatter
// again.  With two objects copied there are some of each.  One deleted, the
// rest are copies of the other; and with the surface deleted there are none.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterCopied(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pGround;
		Ptr<CSculptInstance>	pPebble;
		Ptr<CSculptInstance>	pOther;
		Ptr<CSculptInstance>	pScatter;
		Ptr<CSculptPlaced>		pPlaced;
		Ptr<CSculptBuilt>		pBuilt;
		STestSculptScatter		sFirst;
		STestSculptScatter		sNow;
		SFloat32Vec3			sScale;
		SFloat32Vec3			sPosition;
		size					uiAsked;
		int32					aiOf[2];
		size					i;

		s.Init();
		pGround = TestSculptScatterAdd(&s, SP_Sphere, 0.0f, TEST_SCULPT_SCATTER_GROUND);
		pPebble = TestSculptScatterAdd(&s, SP_Box, 20.0f, TEST_SCULPT_SCATTER_PEBBLE);
		pOther = TestSculptScatterAdd(&s, SP_Sphere, 21.0f, TEST_SCULPT_SCATTER_PEBBLE);
		pScatter = TestSculptScatterMake(&s, pPebble, pGround);
		sFirst = TestSculptScatterMeasure(&s, pScatter);
		pPlaced = s.pPage->GetBuilder()->FindPlaced(pScatter);
		pBuilt = pPlaced->mpBuilt;
		AssertTrue(pPlaced->mpDrawn->mapMeshes.Get(0)->mpEditor == s.pPage->GetBuilder()->FindBuilt(pPebble->mpObject)->mpEditor);

		uiAsked = pBuilt->muiAsked;
		sScale.Init(0.3f, 0.3f, 0.3f);
		s.pPage->PlaceObject(pPebble, NULL, NULL, &sScale);
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));
		AssertFloat(3.0f, sNow.fSize / sFirst.fSize, 3);
		sPosition.Init(50.0f, 9.0f, 0.0f);
		s.pPage->PlaceObject(pPebble, &sPosition, NULL, NULL);
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));  //Where it stands is nothing to them.
		s.pPage->SetObjectFlags(pPebble, true, false, true, true);
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));
		TestSculptScatterSet(&s, pPebble, 0, 3.0);  //Its width.
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));
		AssertTrue(s.pPage->GetBuilder()->FindBuilt(pPebble->mpObject)->mbMeshShown);
		AssertSize(uiAsked, pBuilt->muiAsked);
		AssertTrue(pPlaced->mpDrawn->mapMeshes.Get(0)->mapMaterials.Get(0) == s.pPage->GetBuilder()->FindPlaced(pPebble)->mpDrawn->mapMeshes.Get(0)->mapMaterials.Get(0));

		//Neither the scatter, nor what's copied already, nor an operand.
		AssertTrue(s.pPage->AddCopied(pScatter, pScatter) != NULL);
		AssertTrue(s.pPage->AddCopied(pScatter, pPebble) != NULL);
		AssertTrue(s.pPage->SetSurface(pScatter, pScatter) != NULL);
		AssertTrue(s.pPage->AddCopied(pScatter, pOther) == NULL);
		AssertSize(2, TestSculptScatterBase(pScatter)->NumCopied());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));
		memset(aiOf, 0, sizeof(aiOf));
		for (i = 0; i < pPlaced->mpDrawn->mapMeshes.NumElements(); i++)
		{
			aiOf[(pPlaced->mpDrawn->mapMeshes.Get(i)->mpEditor == s.pPage->GetBuilder()->FindBuilt(pOther->mpObject)->mpEditor) ? 1 : 0]++;
		}
		AssertInt(TEST_SCULPT_SCATTER_COPIES, aiOf[0] + aiOf[1]);
		AssertTrue((aiOf[0] > 30) && (aiOf[1] > 30));

		s.pPage->SetObjectFlags(pPebble, false, false, true, true);
		s.Select(pPebble);
		s.pPage->DeleteCommand();
		AssertSize(1, TestSculptScatterBase(pScatter)->NumCopied());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));
		s.Select(pOther);
		s.pPage->DeleteCommand();
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertInt(0, sNow.iCopies);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertSize(2, TestSculptScatterBase(pScatter)->NumCopied());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		s.Select(pScatter);
		s.pPage->UnlinkCommand();
		s.Select(pGround);
		s.pPage->DeleteCommand();
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface().IsNull());
		AssertSize(2, TestSculptScatterBase(pScatter)->NumCopied());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertInt(0, sNow.iCopies);
		AssertTrue(s.pPage->Undo());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		//One hidden, none of its copies are drawn, and shown they all are again.
		s.pPage->SetObjectFlags(pScatter, true, false, true, true);
		AssertFalse(pPlaced->mpDrawn->IsShown());
		s.pPage->SetObjectFlags(pScatter, false, false, true, true);
		AssertTrue(pPlaced->mpDrawn->IsShown());
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		pBuilt = NULL;
		pPlaced = NULL;
		pGround = NULL;
		pPebble = NULL;
		pOther = NULL;
		pScatter = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// No copy is where the scatter's material is black, read on the surface as
// the surface's own material would be.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterMaterial(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pGround;
		Ptr<CSculptInstance>	pPebble;
		Ptr<CSculptInstance>	pScatter;
		Ptr<CSculptSelection>	pSelection;
		Ptr<CSculptMaterial>	pMaterial;
		Ptr<CSolidChecker>		pChecker;
		Ptr<CInstance>			pDrawn;
		STestSculptScatter		sNow;
		SSolidSample			sSample;
		SFloat4x4				sGround;
		SFloat4x4				sLocal;
		SFloat32Vec3			sAt;
		SFloat32Vec3			sNormal;
		int32					aiBlack[2];
		int32					iWith;
		size					i;

		s.Init();
		pGround = TestSculptScatterAdd(&s, SP_Sphere, 2.0f, TEST_SCULPT_SCATTER_GROUND);
		pPebble = TestSculptScatterAdd(&s, SP_Box, 20.0f, TEST_SCULPT_SCATTER_PEBBLE);
		pScatter = TestSculptScatterMake(&s, pPebble, pGround);
		pChecker = OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint32)0, (uint32)0, (uint32)0, (uint32)255), Set32BitColour((uint32)255, (uint32)255, (uint32)255, (uint32)255));
		pMaterial = OPMalloc<CSculptMaterial>("Where", OPMalloc<CSculptGraph>(pChecker));
		pGround->GetWorldMatrix(&sGround);
		for (iWith = 0; iWith < 2; iWith++)
		{
			if (iWith == 1)
			{
				pSelection = OTMalloc<CSculptSelection>();
				pSelection->AddNew(pScatter);
				AssertTrue(s.pPage->AssignMaterial(pMaterial, pSelection));
			}
			sNow = TestSculptScatterMeasure(&s, pScatter, 2.0f);
			AssertInt(TEST_SCULPT_SCATTER_COPIES, sNow.iCopies);
			pDrawn = s.pPage->GetBuilder()->FindPlaced(pScatter)->mpDrawn;
			aiBlack[iWith] = 0;
			for (i = 0; i < pDrawn->mapMeshes.NumElements(); i++)
			{
				AssertTrue(SculptLocalFromWorld(&pDrawn->mapMeshes.Get(i)->mapConnections.Get(0)->msWorldMatrix, &sGround, &sLocal));
				sAt.Init(sLocal.pos.x, sLocal.pos.y, sLocal.pos.z);
				sNormal = sAt;
				sNormal.Normalize();
				pChecker->Sample(&sAt, &sNormal, 0.01f, &sSample);  //As wide a place as the scatter reads.
				aiBlack[iWith] += (sSample.sColour.x < 0.001f) ? 1 : 0;
			}
		}
		AssertTrue(aiBlack[0] > 25);
		AssertInt(0, aiBlack[1]);

		pDrawn = NULL;
		pChecker = NULL;
		pMaterial = NULL;
		pSelection = NULL;
		pGround = NULL;
		pPebble = NULL;
		pScatter = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Create's Scatter waits for the surface to be clicked.  A click on a copy
// selects the scatter.  The Modify tab picks another surface, and lists what's copied, adds to it and
// removes from it.  A file has it all.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterForm(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptScatter";
	char		szFile[] = "Output" _FS_ "SculptScatter" _FS_ "Pebbles.sculpt";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptInstance>		pGround;
		Ptr<CSculptInstance>		pPebble;
		Ptr<CSculptInstance>		pOther;
		Ptr<CSculptInstance>		pScatter;
		Ptr<CSculptScatterForm>		pForm;
		Ptr<CInstance>				pDrawn;
		STestSculptScatter			sFirst;
		STestSculptScatter			sNow;
		SFloat4x4*					psWorld;
		SFloat32Vec3				sPoint;
		SInt32Vec2					sWhere;
		int32						iScatter;
		int32						iPebble;
		size						i;

		s.Init();
		pForm = s.pPage->GetModifyPanel()->GetScatterForm();
		AssertFalse(s.CanRun("Edit.Scatter"));
		pGround = TestSculptScatterAdd(&s, SP_Sphere, 0.0f, 1.0f);
		pOther = TestSculptScatterAdd(&s, SP_Sphere, 1.8f, 0.5f);
		pPebble = TestSculptScatterAdd(&s, SP_Box, -1.6f, TEST_SCULPT_SCATTER_PEBBLE);
		s.pPage->GetBaker()->BakeFine();
		SculptTestViewFront(s.pPage);
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());

		s.Select(pPebble);
		AssertTrue(s.CanRun("Edit.Scatter"));
		s.pPage->ScatterCommand();
		AssertTrue(s.pPage->IsPicking(SPK_Scatter));
		s.pPage->ScatterCommand();  //Pressed again, it's no longer wanted.
		AssertFalse(s.pPage->IsPicking(SPK_Scatter));
		s.pPage->ScatterCommand();
		sPoint.Init(0.0f, 0.0f, 0.0f);
		sWhere = SculptTestWhere(s.pPage, &sPoint);
		SculptTestDrag(s.pPage, sWhere, sWhere, false, false);
		AssertFalse(s.pPage->IsPicking(SPK_Scatter));
		AssertSize(4, s.pPage->GetScene()->NumObjects());
		pScatter = s.pPage->GetCurrent();
		AssertTrue(TestSculptScatterBase(pScatter) != NULL);
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface() == pGround);
		sFirst = TestSculptScatterMeasure(&s, pScatter);
		AssertInt(TEST_SCULPT_SCATTER_COPIES, sFirst.iCopies);

		//The copies on this side of the ground.
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		pDrawn = s.pPage->GetBuilder()->FindPlaced(pScatter)->mpDrawn;
		iScatter = 0;
		iPebble = 0;
		for (i = 0; i < pDrawn->mapMeshes.NumElements(); i++)
		{
			psWorld = &pDrawn->mapMeshes.Get(i)->mapConnections.Get(0)->msWorldMatrix;
			sPoint.Init(psWorld->pos.x, psWorld->pos.y, psWorld->pos.z);
			sWhere = SculptTestWhere(s.pPage, &sPoint);
			iScatter += (s.pPage->PickObject(sWhere.x, sWhere.y) == pScatter) ? 1 : 0;
			iPebble += (s.pPage->PickObject(sWhere.x, sWhere.y) == pPebble) ? 1 : 0;
		}
		AssertTrue(iScatter > 20);
		AssertInt(0, iPebble);

		s.Select(pGround);
		AssertTrue(pForm->GetParent().IsNull());
		s.Select(pScatter);
		AssertTrue(pForm->GetParent().IsNotNull());
		AssertString("Surface: Sphere01", pForm->GetPickButton()->GetCaption());
		AssertInt(1, pForm->GetTree()->NumNodes());
		AssertString(pPebble->mszName.Text(), pForm->GetTable()->GetCellText(0, 0));

		pForm->PickClicked();
		AssertTrue(s.pPage->IsPicking(SPK_Surface));
		sPoint.Init(1.8f, 0.0f, 0.0f);
		sWhere = SculptTestWhere(s.pPage, &sPoint);
		SculptTestDrag(s.pPage, sWhere, sWhere, false, false);
		AssertFalse(s.pPage->IsPicking(SPK_Surface));
		AssertPointer(&pScatter, &s.pPage->GetCurrent());
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface() == pOther);
		AssertTrue(pScatter->mpParent == pOther);
		AssertString("Surface: Sphere02", pForm->GetPickButton()->GetCaption());
		sNow = TestSculptScatterMeasure(&s, pScatter, 1.8f);
		AssertTrue((sNow.fNearest > 0.47f) && (sNow.fFurthest < 0.501f));

		pForm->AddClicked();
		AssertTrue(s.pPage->IsPicking(SPK_Copied));
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		sPoint.Init(0.0f, 0.0f, 0.0f);
		sWhere = SculptTestWhere(s.pPage, &sPoint);
		SculptTestDrag(s.pPage, sWhere, sWhere, false, false);
		AssertTrue(s.pPage->IsPicking(SPK_Copied));
		pForm->AddClicked();
		AssertFalse(s.pPage->IsPicking(SPK_Copied));
		AssertInt(2, pForm->GetTree()->NumNodes());
		AssertTrue(TestSculptScatterBase(pScatter)->GetCopied(1) == pGround);
		sFirst = TestSculptScatterMeasure(&s, pScatter, 1.8f);

		AssertTrue(s.pPage->Save(szFile));
		pDrawn = NULL;
		pGround = NULL;
		pPebble = NULL;
		pOther = NULL;
		pScatter = NULL;
		AssertTrue(s.pPage->Open(szFile));
		AssertSize(4, s.pPage->GetScene()->NumObjects());
		pScatter = s.pPage->GetScene()->GetObjectAt(3);
		s.Select(pScatter);
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface() == s.pPage->GetScene()->GetObjectAt(1));
		AssertSize(2, TestSculptScatterBase(pScatter)->NumCopied());
		AssertTrue(TestSculptScatterBase(pScatter)->GetCopied(1) == s.pPage->GetScene()->GetObjectAt(0));
		sNow = TestSculptScatterMeasure(&s, pScatter, 1.8f);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		pForm->GetTree()->SelectNode(0);
		pForm->RemoveClicked();
		AssertInt(1, pForm->GetTree()->NumNodes());
		AssertTrue(TestSculptScatterBase(pScatter)->GetCopied(0) == s.pPage->GetScene()->GetObjectAt(0));
		AssertFalse(s.pPage->RemoveCopied(pScatter, 1));

		pForm = NULL;
		pScatter = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A scatter has no modifiers, isn't collapsed, and is no operand or
// surrounding.  Its clone is a copy of the same objects over the same
// surface; cloned with them, of their clones.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterClones(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pGround;
		Ptr<CSculptInstance>	pPebble;
		Ptr<CSculptInstance>	pScatter;
		Ptr<CSculptInstance>	pClone;
		Ptr<CSculptInstance>	pTree;
		Ptr<CSculptSelection>	pSelection;
		STestSculptScatter		sFirst;
		STestSculptScatter		sNow;

		s.Init();
		pGround = TestSculptScatterAdd(&s, SP_Sphere, 0.0f, TEST_SCULPT_SCATTER_GROUND);
		pPebble = TestSculptScatterAdd(&s, SP_Box, 20.0f, TEST_SCULPT_SCATTER_PEBBLE);
		pScatter = TestSculptScatterMake(&s, pPebble, pGround);
		sFirst = TestSculptScatterMeasure(&s, pScatter);
		AssertFalse(s.pPanel->AddModifier(SculptTestListed("Displace")));
		AssertFalse(s.CanRun("Edit.CollapseAll"));
		s.Select(pScatter, pPebble);
		AssertTrue(s.pPage->MakeCompound() != NULL);
		pTree = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		AssertTrue(s.pPage->AddSurrounding(pTree, pScatter) != NULL);
		s.Select(pTree);
		s.pPage->DeleteCommand();
		pTree = NULL;
		s.Select(pPebble);
		AssertTrue(s.pPanel->AddModifier(SculptTestListed("Displace")));
		AssertTrue(s.pPage->Undo());

		pSelection = OTMalloc<CSculptSelection>();
		pSelection->AddNew(pScatter);
		TestSculptScatterClone(&s, pSelection);
		pClone = s.pPage->GetCurrent();
		AssertFalse(pClone == pScatter);
		AssertFalse(pClone->mpObject == pScatter->mpObject);
		AssertTrue(TestSculptScatterBase(pClone)->GetSurface() == pGround);
		AssertTrue(TestSculptScatterBase(pClone)->GetCopied(0) == pPebble);
		sNow = TestSculptScatterMeasure(&s, pClone);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));
		TestSculptScatterSet(&s, pClone, MSS_Number, 10);
		sNow = TestSculptScatterMeasure(&s, pScatter);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		pSelection = OTMalloc<CSculptSelection>();
		pSelection->AddNew(pGround);
		pSelection->AddNew(pPebble);
		pSelection->AddNew(pScatter);
		TestSculptScatterClone(&s, pSelection);
		AssertSize(3, s.pPage->GetSelection()->NumObjects());
		pClone = s.pPage->GetSelection()->GetObjectAt(2);
		AssertTrue(TestSculptScatterBase(pClone)->GetSurface() == s.pPage->GetSelection()->GetObjectAt(0));
		AssertTrue(TestSculptScatterBase(pClone)->GetCopied(0) == s.pPage->GetSelection()->GetObjectAt(1));
		AssertTrue(TestSculptScatterBase(pScatter)->GetSurface() == pGround);
		sNow = TestSculptScatterMeasure(&s, pClone);
		AssertTrue(TestSculptScatterSame(&sFirst, &sNow));

		pSelection = NULL;
		pGround = NULL;
		pPebble = NULL;
		pScatter = NULL;
		pClone = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Trees scattered over a turned rock are written with it: a mesh and a
// connection each, all of one mesh, where they're drawn.  The scatter
// written without the tree still has them, and an OBJ has every one's faces.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterExport(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptScatterExport";
	char		szFile[] = "Output" _FS_ "SculptScatterExport" _FS_ "Wood.DRG";
	char		szOBJ[] = "Output" _FS_ "SculptScatterExport" _FS_ "Wood.obj";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pRock;
		Ptr<CSculptInstance>	pTree;
		Ptr<CSculptInstance>	pScatter;
		Ptr<CMeshModifier>		pSettings;
		Ptr<CInstance>			pDrawn;
		Ptr<CInstance>			pRead;
		Ptr<CScene>				pScene;
		Ptr<CMesh>				pMesh;
		SFloat32Vec3			sPosition;
		SFloat32Vec3			sRotation;
		SFloat32Vec3			sScale;
		SFloat32Vec3			sApart;
		SFloat32Vec3			sDrawn;
		SFloat32Vec3			sRead;
		float32					fFurthest;
		int32					iSelected;
		size					i;
		size					j;

		s.Init();
		pRock = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Rock)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		sPosition.Init(1.0f, -2.0f, 3.0f);
		sRotation.Init(0.3f, 0.7f, -0.4f);
		sScale.Init(20.0f, 20.0f, 20.0f);
		s.pPage->PlaceObject(pRock, &sPosition, &sRotation, &sScale);
		pSettings = OTMalloc<CMeshTree>();
		pSettings->SetParameterValue(MTS_Age, 4);
		pTree = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree), &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		pScatter = TestSculptScatterMake(&s, pTree, pRock);
		TestSculptScatterSet(&s, pScatter, MSS_Number, 12);
		TestSculptScatterSet(&s, pScatter, MSS_Steepest, 80);
		s.pPage->GetBaker()->BakeFine();
		pDrawn = s.pPage->GetBuilder()->FindPlaced(pScatter)->mpDrawn;
		AssertSize(12, pDrawn->mapMeshes.NumElements());
		for (iSelected = 0; iSelected < 2; iSelected++)
		{
			s.Select(pScatter);
			AssertTrue(s.pPage->Export(szFile, iSelected == 1, SSH_Baked));
			AssertTrue(s.pPage->WasExportWritten());
			pScene = OTMalloc<CScene>();
			AssertTrue(pScene->ReadFile(szFile));
			pScene->UpdateConnections();
			AssertSize((iSelected == 1) ? 1 : 3, pScene->mapInstances.NumElements());
			pRead = pScene->mapInstances.Get(pScene->mapInstances.NumElements() - 1);
			AssertString(pScatter->mszName.Text(), pRead->mszName.Text());
			AssertSize(12, pRead->mapMeshes.NumElements());
			fFurthest = 0.0f;
			for (i = 0; i < pRead->mapMeshes.NumElements(); i++)
			{
				AssertTrue(pRead->mapMeshes.Get(i)->mpEditor == pRead->mapMeshes.Get(0)->mpEditor);
				AssertInt(pDrawn->mapMeshes.Get(i)->mpEditor->GetOutput()->NumFaces(), pRead->mapMeshes.Get(i)->mpEditor->mpMesh->NumFaces());
				for (j = 0; j < 2; j++)  //Its foot, and a point it's turned and sized by.
				{
					sApart.Init(j * 1.0f, j * 2.0f, j * -1.0f);
					Float32Vec3TransformCoord(&sDrawn, &sApart, &pDrawn->mapMeshes.Get(i)->mapConnections.Get(0)->msWorldMatrix);
					Float32Vec3TransformCoord(&sRead, &sApart, &pRead->mapMeshes.Get(i)->mapConnections.Get(0)->msWorldMatrix);
					sRead -= sDrawn;
					fFurthest = (sRead.Magnitude() > fFurthest) ? (float32)sRead.Magnitude() : fFurthest;
				}
			}
			AssertTrue(fFurthest < 0.001f);
			pRead = NULL;
			pScene = NULL;
		}

		AssertTrue(s.pPage->Export(szOBJ, true, SSH_Baked));
		AssertTrue(s.pPage->WasExportWritten());
		pMesh = OTMalloc<CMesh>();
		AssertTrue(LoadOBJ(pMesh, szOBJ));
		AssertInt(pDrawn->mapMeshes.Get(0)->mpEditor->GetOutput()->NumFaces() * 12, pMesh->NumFaces());
		pMesh = NULL;

		pDrawn = NULL;
		pSettings = NULL;
		pRock = NULL;
		pTree = NULL;
		pScatter = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


struct STestSculptScatterFrames
{
	CSculptPage*	pcPage;
	int64			iTicked;
	int64			iTotal;
	int64			iLongest;
	int32			iFrames;
};


//Twenty frames of the window, each drawn as if the scene had changed, after the first few.
static bool TestSculptScatterTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptScatterFrames*	psTest;
	int64						iNow;

	psTest = (STestSculptScatterFrames*)pvData;
	iNow = GetDebugMicroseconds();
	if (iTick > 4)
	{
		psTest->iTotal += iNow - psTest->iTicked;
		psTest->iLongest = (iNow - psTest->iTicked > psTest->iLongest) ? (iNow - psTest->iTicked) : psTest->iLongest;
		psTest->iFrames++;
	}
	psTest->iTicked = iNow;
	psTest->pcPage->GetView()->GetDraw()->SceneChanged(NULL);
	return psTest->iFrames < 20;
}


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_SCATTER_REPORT set, prints for 100, 1,000 and 10,000 boxes
// and then rocks scattered over a ball, drawn by the rasteriser and by Vulkan: the time to
// make them, to make them again when what's copied is turned, and the
// view's frame, on average and at the longest, of twenty.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatterReport(void)
{
	int32	iRenderer;
	int32	iNumber;
	int32	iKind;

	printf("Drawn by    Of    Faces  Copies  Made ms  Turned ms  Frame ms  Longest ms\n");
	for (iKind = 0; iKind < 4; iKind++)
	{
		iRenderer = iKind & 1;
		for (iNumber = 100; iNumber <= 10000; iNumber *= 10)
		{
			ObjectsInit();
			{
				Ptr<CWinRefWindowFactory>	pFactory;
				Ptr<CWindow>				pWindow;
				Ptr<CFontColours>			pFontColours;
				Ptr<CWindowTheme>			pTheme;
				Ptr<CSculptPage>			pPage;
				Ptr<CSculptInstance>		pGround;
				Ptr<CSculptInstance>		pRock;
				Ptr<CSculptSelection>		pSelection;
				SDialogLook					sLook;
				STestSculptScatterFrames	sTest;
				CTimer						cTimer;
				SFloat32Vec3				sScale;
				SFloat32Vec3				sRotation;
				float						fMade;
				float						fTurned;

				memset(&sTest, 0, sizeof(sTest));
				pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptScatterTick, &sTest);
				AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
				pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, iRenderer == 1);
				pWindow->SetContainer(pPage);
				pWindow->Layout();
				pGround = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
				pRock = pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase((iKind < 2) ? (int32)SP_Box : SculptGeneratorKind(SG_Rock)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
				sScale.Init(0.01f, 0.01f, 0.01f);
				pPage->PlaceObject(pRock, NULL, NULL, &sScale);
				pSelection = OTMalloc<CSculptSelection>();
				pSelection->AddNew(pRock);
				pPage->Select(pSelection);
				AssertTrue(pPage->MakeScatter(pGround) == NULL);
				pPage->GetBaker()->BakeFine();
				cTimer.Init();
				pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(MSS_Number, iNumber);
				pPage->GetMeshEditor()->mcModifiers.Touch();
				pPage->ModifiersChanged();
				pPage->GetBaker()->BakeFine();
				cTimer.Update();
				fMade = cTimer.GetUpdateTimeInSeconds();
				AssertSize(iNumber, pPage->GetBuilder()->FindPlaced(pPage->GetCurrent())->mpDrawn->mapMeshes.NumElements());
				sRotation.Init(0.1f, 0.2f, 0.3f);
				cTimer.Update();
				pPage->PlaceObject(pRock, NULL, &sRotation, NULL);
				cTimer.Update();
				fTurned = cTimer.GetUpdateTimeInSeconds();
				cTimer.Kill();

				sTest.pcPage = &pPage;
				pWindow->Show();
				printf("%-11s %-5s %-6d %-7d %-8.1f %-10.1f %-9.1f %.1f\n", (iRenderer == 1) ? "Vulkan" : "rasteriser", (iKind < 2) ? "box" : "rock", pPage->GetBuilder()->FindBuilt(pRock->mpObject)->mpEditor->GetOutput()->NumFaces(), iNumber, fMade * 1000.0f, fTurned * 1000.0f, sTest.iTotal / (sTest.iFrames * 1000.0f), sTest.iLongest / 1000.0f);
				fflush(stdout);

				pSelection = NULL;
				pGround = NULL;
				pRock = NULL;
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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScatter(void)
{
	BeginTests();

	if (getenv("SCULPT_SCATTER_REPORT") != NULL)
	{
		TestSculptScatterReport();
	}
	else
	{
		TestSculptScatterMade();
		TestSculptScatterCopied();
		TestSculptScatterMaterial();
		TestSculptScatterForm();
		TestSculptScatterClones();
		TestSculptScatterExport();
	}

	TestStatistics();
}

