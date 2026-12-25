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
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshTree.h"
#include "SculptLib/SculptSurrounded.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_SURROUNDED_WALL		0.8f	//Where the wall's middle is,
#define TEST_SCULPT_SURROUNDED_THICK	0.2f	//half how thick it is there,
#define TEST_SCULPT_SURROUNDED_WIDE		6.0f	//and half how wide and high.


//A new bare tree, or a sphere of radius 1, at x, z.  It's current.
static Ptr<CSculptInstance> TestSculptSurroundedAdd(STestSculptStack* ps, bool bTree, float32 x, float32 z = 0.0f)
{
	Ptr<CSculptInstance>	pInstance;
	Ptr<CMeshModifier>		pSettings;
	Ptr<CSculptBase>		pBase;
	SFloat32Vec3			sPosition;

	if (bTree)
	{
		pSettings = OTMalloc<CMeshTree>();
		pSettings->SetParameterValue(MTS_Age, 14);
		pSettings->SetParameterValue(MTS_Leaves, 0);
		pBase = MakeSculptBase(SculptGeneratorKind(SG_Tree), &pSettings);
	}
	else
	{
		pBase = MakeSculptBase(SP_Sphere);
	}
	pInstance = ps->pPage->AddObject(NULL, OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
	sPosition.Init(x, 0, z);
	ps->pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
	ps->Select(pInstance);
	return pInstance;
}


//A sphere made a wall beside a tree at the middle.
static Ptr<CSculptInstance> TestSculptSurroundedWallAdd(STestSculptStack* ps)
{
	Ptr<CSculptInstance>	pWall;
	SFloat32Vec3			sScale;

	pWall = TestSculptSurroundedAdd(ps, false, TEST_SCULPT_SURROUNDED_WALL);
	sScale.Init(TEST_SCULPT_SURROUNDED_THICK, TEST_SCULPT_SURROUNDED_WIDE, TEST_SCULPT_SURROUNDED_WIDE);
	ps->pPage->PlaceObject(pWall, NULL, NULL, &sScale);
	return pWall;
}


static void TestSculptSurroundedMove(STestSculptStack* ps, Ptr<CSculptInstance> pObject, float32 x)
{
	SFloat32Vec3	sPosition;

	sPosition.Init(x, 0, 0);
	ps->pPage->PlaceObject(pObject, &sPosition, NULL, NULL);
}


//The object is cloned, as an instance if it can be.
static Ptr<CSculptInstance> TestSculptSurroundedCloned(STestSculptStack* ps, Ptr<CSculptInstance> pObject)
{
	SSculptCloneOptions	sOptions;

	ps->Select(pObject);
	ps->pPage->BeginClones();
	sOptions.Init();
	sOptions.bInstance = true;
	sOptions.iCopies = 1;
	ps->pPage->KeepClones(&sOptions);
	sOptions.Kill();
	return ps->pPage->GetCurrent();
}


//The generator's or the primitive's setting is changed in the Modify tab.
static void TestSculptSurroundedSet(STestSculptStack* ps, Ptr<CSculptInstance> pObject, int32 iSetting, float64 fValue)
{
	ps->Select(pObject);
	ps->pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(iSetting, fValue);
	ps->pPage->GetMeshEditor()->mcModifiers.Touch();
	ps->pPage->ModifiersChanged();
}


//What there is of an object's mesh, once it's made whole.
struct STestSculptSurrounded
{
	int32	iInWall;  //Corners inside the wall, where it is.
	int32	iTowards;  //Those past the trunk towards it,
	int32	iAway;  //and the other way.
	int32	iFaces;
	float64	fSum;  //Of all of them, which two trees that differ don't have the same.
};


static STestSculptSurrounded TestSculptSurroundedMeasure(STestSculptStack* ps, Ptr<CSculptInstance> pObject, float32 fWall = TEST_SCULPT_SURROUNDED_WALL)
{
	STestSculptSurrounded	sMeasure;
	CArrayFloat32Vec3		asWorld;
	SFloat32Vec3*			psAt;
	float32					fIn;
	int						i;

	memset(&sMeasure, 0, sizeof(sMeasure));
	ps->pPage->GetBaker()->BakeFine();
	asWorld.Init();
	ps->World(pObject, &asWorld);
	for (i = 0; i < asWorld.NumElements(); i++)
	{
		psAt = asWorld.Get(i);
		fIn = (psAt->x - fWall) * (psAt->x - fWall) / (TEST_SCULPT_SURROUNDED_THICK * TEST_SCULPT_SURROUNDED_THICK) +
			(psAt->y * psAt->y + psAt->z * psAt->z) / (TEST_SCULPT_SURROUNDED_WIDE * TEST_SCULPT_SURROUNDED_WIDE);
		sMeasure.iInWall += (fIn < 1.0f) ? 1 : 0;
		sMeasure.iTowards += (psAt->x > 0.3f) ? 1 : 0;
		sMeasure.iAway += (psAt->x < -0.3f) ? 1 : 0;
		sMeasure.fSum += psAt->x + 3.0f * psAt->y + 7.0f * psAt->z;
	}
	sMeasure.iFaces = (int32)asWorld.NumElements() / 3;
	asWorld.Kill();
	return sMeasure;
}


static bool TestSculptSurroundedSame(STestSculptSurrounded* psFirst, STestSculptSurrounded* psSecond) { return (psFirst->iFaces == psSecond->iFaces) && (psFirst->fSum == psSecond->fSum); }
static size TestSculptSurroundedReads(Ptr<CSculptInstance> pObject) { return pObject->mpObject->mpBase->NumReads(); }
static size TestSculptSurroundedAsked(STestSculptStack* ps, Ptr<CSculptInstance> pObject) { return ps->pPage->GetBuilder()->FindBuilt(pObject->mpObject)->muiAsked; }


//////////////////////////////////////////////////////////////////////////
//
// A wall beside a tree leaves fewer branches on that side, and none in the
// wall.  The wall moved, by a step or by a drag, it's another tree; undone,
// it's the one it was; both moved together, it isn't made again.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSurroundedMoved(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CSculptInstance>	pWall;
		STestSculptSurrounded	sOpen;
		STestSculptSurrounded	sWalled;
		STestSculptSurrounded	sNow;
		SFloat32Vec3			sFrom;
		SFloat32Vec3			sTo;
		size					uiAsked;

		s.Init();
		pTree = TestSculptSurroundedAdd(&s, true, 0.0f);
		pWall = TestSculptSurroundedWallAdd(&s);
		sOpen = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(sOpen.iInWall > 0);
		AssertTrue(sOpen.iTowards > 1000);

		AssertTrue(s.pPage->AddSurrounding(pTree, pWall) == NULL);
		AssertSize(1, TestSculptSurroundedReads(pTree));
		sWalled = TestSculptSurroundedMeasure(&s, pTree);
		AssertInt(0, sWalled.iInWall);
		AssertTrue(sWalled.iTowards * 3 < sOpen.iTowards);
		AssertTrue(sWalled.iAway > 1000);

		TestSculptSurroundedMove(&s, pWall, 50.0f);
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertFalse(TestSculptSurroundedSame(&sWalled, &sNow));
		AssertTrue(sNow.iTowards * 2 > sOpen.iTowards);
		AssertTrue(s.pPage->Undo());
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));

		uiAsked = TestSculptSurroundedAsked(&s, pTree);
		s.Select(pTree, pWall);
		s.pPage->MoveCommand();
		s.pPage->SetTransformNumber(2, 5.0f);
		AssertFloat(5.0f, pTree->msPosition.z, 3);
		AssertSize(uiAsked, TestSculptSurroundedAsked(&s, pTree));
		AssertTrue(s.pPage->Undo());
		AssertFloat(0.0f, pTree->msPosition.z, 3);

		s.Select(pWall);
		SculptTestOneView(s.pPage);
		s.pWindow->Layout();
		SculptTestViewFront(s.pPage);
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		sFrom.Init(TEST_SCULPT_SURROUNDED_WALL, 0.0f, TEST_SCULPT_SURROUNDED_WIDE * 0.95f);
		sTo.Init(TEST_SCULPT_SURROUNDED_WALL + 1.0f, 0.0f, TEST_SCULPT_SURROUNDED_WIDE * 0.95f);
		uiAsked = TestSculptSurroundedAsked(&s, pTree);
		SculptTestDrag(s.pPage, SculptTestWhere(s.pPage, &sFrom), SculptTestWhere(s.pPage, &sTo), false, false);
		AssertTrue(pWall->msPosition.x > TEST_SCULPT_SURROUNDED_WALL + 0.5f);
		AssertFalse(uiAsked == TestSculptSurroundedAsked(&s, pTree));
		sNow = TestSculptSurroundedMeasure(&s, pTree, pWall->msPosition.x);
		AssertInt(0, sNow.iInWall);
		AssertTrue(sNow.iTowards > sWalled.iTowards);

		pTree = NULL;
		pWall = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A setting of the tree's changed keeps the wall, and one of the wall's
// changes the tree.  The wall deleted, or taken off the list, the tree is
// as it was without it; undone, as it was with it.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSurroundedDeleted(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CSculptInstance>	pWall;
		STestSculptSurrounded	sOpen;
		STestSculptSurrounded	sWalled;
		STestSculptSurrounded	sNow;

		s.Init();
		pTree = TestSculptSurroundedAdd(&s, true, 0.0f);
		pWall = TestSculptSurroundedWallAdd(&s);
		sOpen = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(s.pPage->AddSurrounding(pTree, pWall) == NULL);
		sWalled = TestSculptSurroundedMeasure(&s, pTree);

		TestSculptSurroundedSet(&s, pTree, MTS_Seed, 7);
		AssertSize(1, TestSculptSurroundedReads(pTree));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertInt(0, sNow.iInWall);
		AssertFalse(TestSculptSurroundedSame(&sWalled, &sNow));
		AssertTrue(s.pPage->Undo());
		TestSculptSurroundedSet(&s, pWall, 0, 0.5);  //Its radius.
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertFalse(TestSculptSurroundedSame(&sWalled, &sNow));
		AssertTrue(s.pPage->Undo());

		s.Select(pWall);
		s.pPage->DeleteCommand();
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(0, TestSculptSurroundedReads(pTree));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sOpen, &sNow));
		AssertTrue(s.pPage->Undo());
		AssertSize(1, TestSculptSurroundedReads(pTree));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));
		AssertTrue(s.pPage->Redo());
		AssertSize(0, TestSculptSurroundedReads(pTree));
		AssertTrue(s.pPage->Undo());

		AssertTrue(s.pPage->RemoveSurrounding(pTree, 0));
		AssertFalse(s.pPage->RemoveSurrounding(pTree, 0));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sOpen, &sNow));

		//Both deleted together, and undone.
		AssertTrue(s.pPage->Undo());
		s.Select(pTree, pWall);
		s.pPage->DeleteCommand();
		AssertSize(0, s.pPage->GetScene()->NumObjects());
		AssertTrue(s.pPage->Undo());
		AssertSize(1, TestSculptSurroundedReads(pTree));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));

		pTree = NULL;
		pWall = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// What can't be one is refused.  A tree beside a tree grows by it.  A read
// object made an operand is read no more.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSurroundedRefused(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CSculptInstance>	pOther;
		Ptr<CSculptInstance>	pSphere;
		Ptr<CSculptInstance>	pBall;
		STestSculptSurrounded	sOpen;
		STestSculptSurrounded	sNow;

		s.Init();
		pTree = TestSculptSurroundedAdd(&s, true, 0.0f);
		pOther = TestSculptSurroundedAdd(&s, true, 1.0f);
		pSphere = TestSculptSurroundedAdd(&s, false, 0.0f, 3.0f);
		pBall = TestSculptSurroundedAdd(&s, false, 1.0f, 3.0f);
		sOpen = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(s.pPage->AddSurrounding(pSphere, pTree) != NULL);
		AssertTrue(s.pPage->AddSurrounding(pTree, pTree) != NULL);
		AssertTrue(s.pPage->AddSurrounding(pTree, pOther) == NULL);
		AssertTrue(s.pPage->AddSurrounding(pTree, pOther) != NULL);
		AssertTrue(s.pPage->AddSurrounding(pOther, pTree) != NULL);  //A ring.
		AssertSize(0, TestSculptSurroundedReads(pOther));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(sNow.iTowards < sOpen.iTowards);

		AssertTrue(s.pPage->AddSurrounding(pTree, pBall) == NULL);
		AssertSize(2, TestSculptSurroundedReads(pTree));
		s.Select(pSphere, pBall);
		AssertTrue(s.pPage->MakeCompound() == NULL);
		AssertSize(1, TestSculptSurroundedReads(pTree));
		AssertTrue(s.pPage->Undo());
		AssertSize(2, TestSculptSurroundedReads(pTree));

		//An instance's are its original's too, so it's made unique first.
		AssertTrue(TestSculptSurroundedCloned(&s, pOther)->mpObject == pOther->mpObject);
		AssertTrue(s.pPage->AddSurrounding(pOther, pBall) != NULL);
		s.pPage->MakeUniqueCommand();
		AssertTrue(s.pPage->AddSurrounding(pOther, pBall) == NULL);

		pTree = NULL;
		pOther = NULL;
		pSphere = NULL;
		pBall = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A clone is a copy, with the same surroundings, and grows by them where
// it is.  Collapsed, a tree is the mesh it was.  The wall made unique is
// still the one the tree grows by.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSurroundedClone(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CSculptInstance>	pWall;
		Ptr<CSculptInstance>	pClone;
		SSculptCloneOptions		sOptions;
		STestSculptSurrounded	sWalled;
		STestSculptSurrounded	sNow;

		s.Init();
		pTree = TestSculptSurroundedAdd(&s, true, 0.0f);
		pWall = TestSculptSurroundedWallAdd(&s);
		AssertTrue(s.pPage->AddSurrounding(pTree, pWall) == NULL);
		sWalled = TestSculptSurroundedMeasure(&s, pTree);

		pClone = TestSculptSurroundedCloned(&s, pTree);
		AssertFalse(pClone == pTree);
		AssertFalse(pClone->mpObject == pTree->mpObject);
		AssertSize(1, TestSculptSurroundedReads(pClone));
		sNow = TestSculptSurroundedMeasure(&s, pClone);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));
		TestSculptSurroundedMove(&s, pClone, 2.0f * TEST_SCULPT_SURROUNDED_WALL);  //The other side of the wall.
		sNow = TestSculptSurroundedMeasure(&s, pClone);
		AssertInt(0, sNow.iInWall);
		AssertFalse(sWalled.iFaces == sNow.iFaces);

		//Cloned with its wall, it grows by the wall's clone.
		s.Select(pTree, pWall);
		s.pPage->BeginClones();
		sOptions.Init();
		sOptions.iCopies = 1;
		s.pPage->KeepClones(&sOptions);
		sOptions.Kill();
		AssertSize(2, s.pPage->GetSelection()->NumObjects());
		AssertPointer(&s.pPage->GetSelection()->GetObjectAt(1), &s.pPage->GetSelection()->GetObjectAt(0)->mpObject->mpBase->GetReadInstance(0));
		AssertPointer(&pWall, &pTree->mpObject->mpBase->GetReadInstance(0));
		AssertTrue(s.pPage->Undo());

		s.Select(pTree);
		s.Run("Edit.CollapseAll");
		AssertTrue(s.Mesh(pTree).IsNotNull());
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertInt(sWalled.iFaces, sNow.iFaces);
		AssertInt(0, sNow.iInWall);
		AssertTrue(s.pPage->Undo());

		AssertTrue(TestSculptSurroundedCloned(&s, pWall)->mpObject == pWall->mpObject);
		s.Select(pWall);
		s.pPage->MakeUniqueCommand();
		TestSculptSurroundedSet(&s, pWall, 0, 0.5);
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertFalse(TestSculptSurroundedSame(&sWalled, &sNow));
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());  //It's of the one it was of again.
		TestSculptSurroundedSet(&s, pWall, 0, 0.5);
		sWalled = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));

		pTree = NULL;
		pWall = NULL;
		pClone = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab lists a tree's surroundings, adds the objects clicked and
// removes the row selected.  A file has them.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSurroundedForm(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptSurrounded";
	char		szFile[] = "Output" _FS_ "SculptSurrounded" _FS_ "Tree.sculpt";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack				s;
		Ptr<CSculptInstance>			pTree;
		Ptr<CSculptInstance>			pWall;
		Ptr<CSculptSurroundingsForm>	pForm;
		STestSculptSurrounded			sWalled;
		STestSculptSurrounded			sNow;
		SFloat32Vec3					sPoint;
		SInt32Vec2						sWhere;

		s.Init();
		pForm = s.pPage->GetModifyPanel()->GetSurroundingsForm();
		pTree = TestSculptSurroundedAdd(&s, true, 0.0f);
		pWall = TestSculptSurroundedWallAdd(&s);
		AssertTrue(pForm->GetParent().IsNull());
		s.Select(pTree);
		AssertTrue(pForm->GetParent().IsNotNull());
		AssertInt(0, pForm->GetTree()->NumNodes());

		pForm->AddClicked();
		AssertTrue(s.pPage->IsPicking(SPK_Surrounding));
		s.pPage->GetBaker()->BakeFine();
		SculptTestViewFront(s.pPage);
		s.pPage->GetView()->GetDraw()->Draw(s.pPage->GetView());
		sPoint.Init(TEST_SCULPT_SURROUNDED_WALL, 0.0f, TEST_SCULPT_SURROUNDED_WIDE * 0.95f);
		sWhere = SculptTestWhere(s.pPage, &sPoint);
		SculptTestDrag(s.pPage, sWhere, sWhere, false, false);
		AssertPointer(&pTree, &s.pPage->GetCurrent());
		AssertInt(1, pForm->GetTree()->NumNodes());
		AssertString(pWall->mszName.Text(), pForm->GetTable()->GetCellText(0, 0));
		AssertTrue(s.pPage->IsPicking(SPK_Surrounding));
		pForm->AddClicked();
		AssertFalse(s.pPage->IsPicking(SPK_Surrounding));
		sWalled = TestSculptSurroundedMeasure(&s, pTree);
		AssertInt(0, sWalled.iInWall);

		AssertTrue(s.pPage->Save(szFile));
		pTree = NULL;
		pWall = NULL;
		AssertTrue(s.pPage->Open(szFile));
		pTree = s.pPage->GetScene()->GetObjectAt(0);
		pWall = s.pPage->GetScene()->GetObjectAt(1);
		s.Select(pTree);
		AssertSize(1, TestSculptSurroundedReads(pTree));
		AssertPointer(&pWall, &pTree->mpObject->mpBase->GetReadInstance(0));
		sNow = TestSculptSurroundedMeasure(&s, pTree);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));

		pForm->GetTree()->SelectNode(TREE_NO_NODE);
		pForm->RemoveClicked();
		AssertInt(1, pForm->GetTree()->NumNodes());
		pForm->GetTree()->SelectNode(0);
		pForm->RemoveClicked();
		AssertInt(0, pForm->GetTree()->NumNodes());
		AssertSize(0, TestSculptSurroundedReads(pTree));
		s.Select(pWall);
		AssertTrue(pForm->GetParent().IsNull());

		pForm = NULL;
		pTree = NULL;
		pWall = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//How many of the object's corners are within fNear of the wall, and not in it by more than that.
static int32 TestSculptSurroundedOnWall(STestSculptStack* ps, Ptr<CSculptInstance> pObject, float32 fWall, float32 fNear)
{
	CArrayFloat32Vec3	asWorld;
	SFloat32Vec3*		psAt;
	float32				fHalf;
	float32				fOut;
	int32				iOn;
	int					i;

	asWorld.Init();
	ps->pPage->GetBaker()->BakeFine();
	ps->World(pObject, &asWorld);
	iOn = 0;
	for (i = 0; i < asWorld.NumElements(); i++)
	{
		psAt = asWorld.Get(i);
		fHalf = 1.0f - (psAt->y * psAt->y + psAt->z * psAt->z) / (TEST_SCULPT_SURROUNDED_WIDE * TEST_SCULPT_SURROUNDED_WIDE);
		fOut = fabsf(psAt->x - fWall) - TEST_SCULPT_SURROUNDED_THICK * sqrtf((fHalf > 0.0f) ? fHalf : 0.0f);
		iOn += ((psAt->y > 0.2f) && (fabsf(fOut) < fNear)) ? 1 : 0;
	}
	asWorld.Kill();
	return iOn;
}


//////////////////////////////////////////////////////////////////////////
//
// A climber goes along the ground until it's given a wall, and then up it.
// The wall moved, it's up that where it is.  The wall deleted it's along
// the ground, and undone it's up it.  A picture of it:
// SCULPT_CLIMBER_PICTURE=file.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSurroundedClimber(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pClimber;
		Ptr<CSculptInstance>	pWall;
		Ptr<CMeshModifier>		pSettings;
		STestSculptSurrounded	sGround;
		STestSculptSurrounded	sWalled;
		STestSculptSurrounded	sNow;

		s.Init();
		pSettings = OTMalloc<CMeshClimber>();
		pSettings->SetParameterValue(MCS_Leaves, 0);
		pSettings->SetParameterValue(MCS_Cling, 1.0);
		pClimber = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Climber), &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		pWall = TestSculptSurroundedWallAdd(&s);
		TestSculptSurroundedMove(&s, pWall, -0.5f);
		sGround = TestSculptSurroundedMeasure(&s, pClimber, -0.5f);
		AssertInt(0, TestSculptSurroundedOnWall(&s, pClimber, -0.5f, 0.05f));

		s.Select(pClimber);
		AssertTrue(s.pPage->AddSurrounding(pClimber, pWall) == NULL);
		sWalled = TestSculptSurroundedMeasure(&s, pClimber, -0.5f);
		AssertTrue(TestSculptSurroundedOnWall(&s, pClimber, -0.5f, 0.05f) > 500);
		if (getenv("SCULPT_CLIMBER_PICTURE") != NULL)
		{
			TestSculptSurroundedSet(&s, pClimber, MCS_Leaves, 1.0);
			s.pPage->GetBaker()->BakeFine();
			s.pPage->GetView()->GetDraw()->ZoomExtents();
			s.pWindow->Show();
			SavePNG(s.pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_CLIMBER_PICTURE"));
			AssertTrue(s.pPage->Undo());
		}

		TestSculptSurroundedMove(&s, pWall, -0.6f);
		AssertTrue(TestSculptSurroundedOnWall(&s, pClimber, -0.6f, 0.05f) > 500);
		AssertTrue(s.pPage->Undo());
		sNow = TestSculptSurroundedMeasure(&s, pClimber, -0.5f);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));

		s.Select(pWall);
		s.pPage->DeleteCommand();
		sNow = TestSculptSurroundedMeasure(&s, pClimber, -0.5f);
		AssertTrue(TestSculptSurroundedSame(&sGround, &sNow));
		AssertTrue(s.pPage->Undo());
		sNow = TestSculptSurroundedMeasure(&s, pClimber, -0.5f);
		AssertTrue(TestSculptSurroundedSame(&sWalled, &sNow));

		pSettings = NULL;
		pClimber = NULL;
		pWall = NULL;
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
void TestSculptSurrounded(void)
{
	BeginTests();

	TestSculptSurroundedMoved();
	TestSculptSurroundedDeleted();
	TestSculptSurroundedRefused();
	TestSculptSurroundedClone();
	TestSculptSurroundedForm();
	TestSculptSurroundedClimber();

	TestStatistics();
}
