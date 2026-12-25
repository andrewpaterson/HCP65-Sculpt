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
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "ProceduralLib/MeshRock.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptGenerator.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptQueue.h"
#include "SculptTestJobs.h"
#include "SculptTestStack.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_GENERATOR_JOBS	12


//A rock of a seed and a detail.
static Ptr<CSculptBase> TestSculptGeneratorRock(int32 iSeed, int32 iDetail)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = OTMalloc<CMeshRock>();
	pSettings->SetParameterValue(MRS_Seed, iSeed);
	pSettings->SetParameterValue(MRS_Detail, iDetail);
	return MakeSculptBase(SculptGeneratorKind(SG_Rock), &pSettings);
}


//A rock of the seed, or for every third a small tree.
static Ptr<CSculptBase> TestSculptGeneratorAny(int32 iSeed)
{
	Ptr<CMeshModifier>	pSettings;

	if (iSeed % 3 != 2)
	{
		return TestSculptGeneratorRock(iSeed, 32);
	}
	pSettings = OTMalloc<CMeshTree>();
	pSettings->SetParameterValue(MTS_Seed, iSeed);
	pSettings->SetParameterValue(MTS_Age, 6);
	return MakeSculptBase(SculptGeneratorKind(SG_Tree), &pSettings);
}


//A new object of pBase and no material, current.
static Ptr<CSculptInstance> TestSculptGeneratorAdd(STestSculptStack* ps, Ptr<CSculptBase> pBase)
{
	Ptr<CSculptInstance>	pInstance;

	pInstance = ps->pPage->AddObject(NULL, OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
	ps->pPage->SetCurrent(pInstance);
	return pInstance;
}


//A job for pBase's own mesh, with no material.
static Ptr<CSculptJob> TestSculptGeneratorJob(Ptr<CSculptBase> pBase, bool bCoarse)
{
	Ptr<CSculptJob>	pJob;
	SFloat32Vec3	sLight;

	sLight.Init(0, 1, 0);
	pJob = OTMalloc<CSculptJob>(pBase->MakeShape(), Ptr<CSolidTexture>(), 16.0f, 1, 0.0f, &sLight, bCoarse);
	pJob->mpSource = pBase;
	return pJob;
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds are the primitives and then the generators, and a base made of
// each is of it, with its defaults.  A base with fewer numbers than its
// generator has settings, as an old file's, has the rest at their
// defaults.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptGeneratorKinds(void)
{
	ObjectsInit();
	{
		Ptr<CSculptBase>			pBase;
		Ptr<CSculptGeneratorBase>	pRock;
		Ptr<CMeshModifier>			pSettings;
		int32						i;

		for (i = 0; i < SCULPT_NUM_KINDS; i++)
		{
			pBase = MakeSculptBase(i);
			AssertInt(i, pBase->GetKind());
			AssertString(GetSculptKind(i)->szName, pBase->GetKindName());
			AssertTrue(GetSculptKind(i)->fMakeSource(LT_Transient)->NumParameters() <= ((i < SP_NumPrimitives) ? SCULPT_PRIMITIVE_VALUES : SCULPT_GENERATOR_VALUES));
			AssertTrue(pBase->IsSame(&GetSculptKind(i)->fMakeSource(LT_Transient)));
			AssertTrue((GetSculptKind(i)->iNumSteps > 0) || (i == SculptGeneratorKind(SG_Scatter)));
		}
		AssertInt(SP_NumPrimitives, SculptGeneratorKind(SG_Rock));
		AssertString("Rock", GetSculptKind(SculptGeneratorKind(SG_Rock))->szName);
		AssertInt(-1, OPMalloc<CSculptCompoundBase>()->GetKind());

		pSettings = OTMalloc<CMeshRock>();
		pSettings->SetParameterValue(MRS_Radius, 3);
		pSettings->SetParameterValue(MRS_Seed, 9);
		pRock = MakeSculptBase(SculptGeneratorKind(SG_Rock), &pSettings);
		AssertDouble(3, pRock->GetValue(MRS_Radius), 6);
		AssertDouble(9, pRock->GetValue(MRS_Seed), 6);
		AssertTrue(pRock->IsSame(&pSettings));
		AssertTrue(pRock->CanBeOperand());
		AssertTrue(pRock->CanBeDisplaced());
		pRock->ForgetValues(MRS_Seed);
		AssertDouble(3, pRock->GetValue(MRS_Radius), 6);
		AssertDouble(1, pRock->GetValue(MRS_Seed), 6);
		AssertFalse(pRock->IsSame(&pSettings));
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A job makes a rock's or a tree's mesh as its generator does alone: the same
// bytes on this thread and on makers' threads, several at once.  A coarse one has
// fewer faces.  One stopped part way isn't made.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptGeneratorThreads(void)
{
	ObjectsInit();
	{
		Ptr<CSculptQueue>	pQueue;
		Ptr<CSculptJob>		apAlone[TEST_SCULPT_GENERATOR_JOBS];
		Ptr<CSculptJob>		apJobs[TEST_SCULPT_GENERATOR_JOBS];
		Ptr<CSculptJob>		pJob;
		size				uiThreadErrors;
		int32				i;

		for (i = 0; i < TEST_SCULPT_GENERATOR_JOBS; i++)
		{
			apAlone[i] = TestSculptGeneratorJob(TestSculptGeneratorAny(i), false);
			AssertTrue(apAlone[i]->Make(NULL));
		}
		AssertFalse(TestSculptBaselineMeshHash(&apAlone[0]->mpMesh) == TestSculptBaselineMeshHash(&apAlone[1]->mpMesh));
		pJob = TestSculptGeneratorJob(TestSculptGeneratorRock(0, 32), true);
		AssertTrue(pJob->Make(NULL));
		AssertTrue(pJob->mpMesh->NumFaces() < apAlone[0]->mpMesh->NumFaces() / 2);

		uiThreadErrors = ObjectsNumThreadErrors();
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start());
		for (i = 0; i < TEST_SCULPT_GENERATOR_JOBS; i++)
		{
			apJobs[i] = TestSculptGeneratorJob(TestSculptGeneratorAny(i), false);
			pQueue->Ask(apJobs[i]);
		}
		for (i = 0; i < TEST_SCULPT_GENERATOR_JOBS; i++)
		{
			AssertTrue(TestSculptJobWait(apJobs[i]));
			AssertTrue(TestSculptBaselineMeshHash(&apAlone[i]->mpMesh) == TestSculptBaselineMeshHash(&apJobs[i]->mpMesh));
		}

		//The most detail there is, stopped once it's begun.
		pJob = TestSculptGeneratorJob(TestSculptGeneratorRock(1, 96), false);
		pQueue->Ask(pJob);
		for (i = 0; (i < 10000 * TEST_SCULPT_WAIT_SCALE) && (pJob->GetState() == SJS_Described); i++)
		{
			ThreadSleep(1);
		}
		pJob->Stop();
		for (i = 0; (i < 10000 * TEST_SCULPT_WAIT_SCALE) && !pJob->IsDropped() && !pJob->IsBaked(); i++)
		{
			ThreadSleep(1);
		}
		AssertTrue(pJob->IsDropped());
		AssertTrue(pJob->mpMesh.IsNull());

		pJob = NULL;
		for (i = 0; i < TEST_SCULPT_GENERATOR_JOBS; i++)
		{
			apAlone[i] = NULL;
			apJobs[i] = NULL;
		}
		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A rock's settings in the Modify tab are its base's: one dragged is one
// step, coarse while it's dragged with or without a material, and a new
// seed is another.  Undone, and through a file.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptGeneratorChanged(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptGenerator";
	char		szFile[] = "Output" _FS_ "SculptGenerator" _FS_ "Rock.DRG";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptInstance>		pInstance;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptGeneratorBase>	pBase;
		Ptr<CSculptBuilt>			pBuilt;
		Ptr<CNumberField>			pField;
		float64						fRoughness;
		uint64						uiHash;
		size						uiSteps;
		int							iFaces;
		int32						i;
		int32						j;

		s.Init();
		pInstance = TestSculptGeneratorAdd(&s, TestSculptGeneratorRock(4, 32));
		pObject = pInstance->mpObject;
		AssertString("Rock01", pInstance->mszName.Text());
		AssertString("Rock", s.pPanel->GetBaseName());
		AssertTrue(s.pPanel->GetParameterField(MRS_Seed).IsNotNull());
		AssertTrue(s.pPanel->GetParameterField(MRS_NumSettings).IsNull());
		s.pPage->GetBaker()->BakeFine();
		for (j = 0; j < 2; j++)
		{
			pBuilt = s.pPage->GetBuilder()->FindBuilt(pObject);
			AssertFalse(pBuilt->mbCoarseShown);
			iFaces = pBuilt->mpEditor->GetOutput()->NumFaces();
			uiSteps = s.pPage->GetHistory()->NumDone();
			pField = s.pPanel->GetParameterField(MRS_Roughness);
			pField->ActivateComponent(0, 5);
			for (i = 10; i <= 30; i += 10)
			{
				pField->ContDragSelect(i, 5);
			}
			pBuilt = s.pPage->GetBuilder()->FindBuilt(pObject);
			AssertTrue(pBuilt->mbCoarseShown);
			AssertTrue(pBuilt->mpEditor->GetOutput()->NumFaces() < iFaces);
			pField->StopDragSelect(30, 5);
			AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
			pBase = pObject->mpBase;
			fRoughness = pBase->GetValue(MRS_Roughness);
			AssertDouble(pField->GetValue(), fRoughness, 6);
			AssertFalse(fRoughness == 0.5);
			s.pPage->GetBaker()->BakeFine();
			AssertFalse(s.pPage->GetBuilder()->FindBuilt(pObject)->mbCoarseShown);
			AssertTrue(s.pPage->Undo());
			pBase = pObject->mpBase;
			AssertDouble(0.5, pBase->GetValue(MRS_Roughness), 6);
			s.pPage->GetBaker()->BakeFine();
			AssertInt(iFaces, s.pPage->GetBuilder()->FindBuilt(pObject)->mpEditor->GetOutput()->NumFaces());
			if (j == 0)
			{
				s.pPage->SetTexelsPerUnit(8.0f);
				s.pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 4));
				s.pPage->GetBaker()->BakeFine();
			}
		}

		//Another seed, set as the New button sets it.
		uiHash = TestSculptBaselineMeshHash(&s.pPage->GetBuilder()->FindBuilt(pObject)->mpEditor->GetOutput());
		s.pPanel->SetParameter(MRS_Seed, 5);
		s.pPage->GetBaker()->BakeFine();
		AssertFalse(uiHash == TestSculptBaselineMeshHash(&s.pPage->GetBuilder()->FindBuilt(pObject)->mpEditor->GetOutput()));
		AssertTrue(s.pPage->Undo());
		s.pPage->GetBaker()->BakeFine();
		AssertTrue(uiHash == TestSculptBaselineMeshHash(&s.pPage->GetBuilder()->FindBuilt(pObject)->mpEditor->GetOutput()));

		//Written and read, it's made again as it was.
		AssertTrue(s.pPage->Save(szFile));
		pField = NULL;
		pBuilt = NULL;
		pBase = NULL;
		pObject = NULL;
		pInstance = NULL;
		AssertTrue(s.pPage->Open(szFile));
		s.pPage->SetCurrent(s.pPage->GetScene()->GetObjectAt(0));
		s.pPage->SetTexelsPerUnit(8.0f);
		s.pPage->GetBaker()->BakeFine();
		pObject = s.pPage->GetCurrentObject();
		pBase = pObject->mpBase;
		AssertInt(SG_Rock, pBase->GetGenerator());
		AssertDouble(4, pBase->GetValue(MRS_Seed), 6);
		AssertDouble(32, pBase->GetValue(MRS_Detail), 6);
		AssertTrue(uiHash == TestSculptBaselineMeshHash(&s.pPage->GetBuilder()->FindBuilt(pObject)->mpEditor->GetOutput()));

		//A material that displaces it meshes its shape, and weathering has its inside.
		s.pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4), 1.0f);
		s.pPage->GetBaker()->BakeFine();
		AssertTrue(CSculptStack::IsDisplaced(&s.pPage->GetMeshEditor()));

		pBase = NULL;
		pObject = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A rock as a compound's operand: a sphere cut out of it leaves less of
// it.  Its outline is its bounds' twelve edges.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptGeneratorCompound(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pRock;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptCompoundBase>	pBase;
		Ptr<CShape>					pShape;
		CArrayFloat32Vec3			asEnds;
		SFloat32Vec3				sPoint;

		s.Init();
		pCompound = OPMalloc<CSculptInstance>("Compound", OPMalloc<CSculptObject>(OPMalloc<CSculptCompoundBase>(), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		pRock = OPMalloc<CSculptInstance>("Rock", OPMalloc<CSculptObject>(TestSculptGeneratorRock(2, 24), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pCompound);
		pSphere = OPMalloc<CSculptInstance>("Sphere", OPMalloc<CSculptObject>(MakeSculptBase(SP_Sphere), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pCompound);
		pSphere->msPosition.Init(1.0f, 0.5f, 0.0f);
		pBase = OPMalloc<CSculptCompoundBase>();
		pBase->Add(pRock, SOO_Union, 0.0f);
		pBase->Add(pSphere, SOO_Subtraction, 0.0f);
		pShape = pBase->MakeShape();
		sPoint.Init(-0.4f, 0.3f, 0.0f);
		AssertTrue(pShape->Contains(&sPoint));
		sPoint.Init(0.4f, 0.3f, 0.0f);
		AssertTrue(pRock->mpObject->mpBase->MakeShape()->Contains(&sPoint));
		AssertFalse(pShape->Contains(&sPoint));

		asEnds.Init();
		pRock->mpObject->mpBase->AddOutline(&asEnds);
		AssertSize(24, asEnds.NumElements());
		asEnds.Kill();

		pShape = NULL;
		pBase = NULL;
		pSphere = NULL;
		pRock = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of rocks of several seeds and settings, in stone:
// SCULPT_ROCKS_PICTURE=file.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptGeneratorPicture(void)
{
	if (getenv("SCULPT_ROCKS_PICTURE") == NULL)
	{
		return;
	}
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pInstance;
		Ptr<CMeshModifier>		pSettings;
		SFloat32Vec3			sPosition;
		int32					i;

		s.Init();
		s.pPage->SetTexelsPerUnit(64.0f);
		for (i = 0; i < 15; i++)
		{
			pSettings = OTMalloc<CMeshRock>();
			pSettings->SetParameterValue(MRS_Seed, i);
			pSettings->SetParameterValue(MRS_Sharpness, (i / 5) * 0.5);
			pSettings->SetParameterValue(MRS_Roughness, (i % 5) * 0.25);
			pInstance = TestSculptGeneratorAdd(&s, MakeSculptBase(SculptGeneratorKind(SG_Rock), &pSettings));
			if (i % 2 == 1)
			{
				s.pPage->SetMaterial(MakeSolidMarble(LT_Persistent, i));
			}
			sPosition.Init((i % 5) * 2.4f - 4.8f, 0, (i / 5) * 2.4f - 2.4f);
			s.pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		}
		s.pPage->GetBaker()->BakeFine();
		s.pWindow->Show();
		SavePNG(s.pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_ROCKS_PICTURE"));
		pInstance = NULL;
		s.Kill();
	}
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptGenerator(void)
{
	BeginTests();

	TestSculptGeneratorKinds();
	TestSculptGeneratorThreads();
	TestSculptGeneratorChanged();
	TestSculptGeneratorCompound();
	TestSculptGeneratorPicture();

	TestStatistics();
}

