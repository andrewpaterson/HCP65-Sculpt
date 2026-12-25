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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/OBJReader.h"
#include "SupportLib/Scene.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptExport.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "SculptTestJobs.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_EXPORT_FOLDER	"Output" _FS_ "TestSculptExport"


static void TestSculptExportFile(const char* szName, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(TEST_SCULPT_EXPORT_FOLDER);
	cFileUtil.AppendToPath(pszDest, szName);
}


static void TestSculptExportEmptyFolder(void)
{
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.MakeDirs(true, TEST_SCULPT_EXPORT_FOLDER, NULL));
}


static bool TestSculptExportExists(const char* szName)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	bool		bExists;

	TestSculptExportFile(szName, &szFile);
	bExists = cFileUtil.Exists(szFile.Text());
	szFile.Kill();
	return bExists;
}


//Exported to szName in the tests' folder, at once: the page's queue has no threads.
static void TestSculptExportTo(STestSculptStack* psStack, const char* szName, bool bSelected, ESculptShow eShow = SSH_Baked)
{
	CChars	szFile;

	TestSculptExportFile(szName, &szFile);
	AssertTrue(psStack->pPage->Export(szFile.Text(), bSelected, eShow));
	AssertFalse(psStack->pPage->IsExporting());
	AssertTrue(psStack->pPage->WasExportWritten());
	AssertTrue(TestSculptExportExists(szName));
	szFile.Kill();
}


static Ptr<CScene> TestSculptExportRead(const char* szName)
{
	Ptr<CScene>	pScene;
	CChars		szFile;

	TestSculptExportFile(szName, &szFile);
	pScene = OTMalloc<CScene>();
	AssertTrue(pScene->ReadFile(szFile.Text()));
	pScene->UpdateConnections();
	szFile.Kill();
	return pScene;
}


static Ptr<CInstance> TestSculptExportFind(Ptr<CScene> pScene, const char* szName)
{
	size	i;

	for (i = 0; i < pScene->mapInstances.NumElements(); i++)
	{
		if (pScene->mapInstances.Get(i)->mszName.Equals(szName))
		{
			return pScene->mapInstances.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The object read back is as it's shown: each corner of each face is where
// it is in the world, and its first connection is at its pivot.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CInstance> TestSculptExportIs(STestSculptStack* psStack, Ptr<CScene> pScene, Ptr<CSculptInstance> pObject)
{
	Ptr<CInstance>		pRead;
	Ptr<CInstanceMesh>	pMesh;
	CMesh*				pcMesh;
	CArrayFloat32Vec3	asShown;
	CArrayFloat32Vec3	asRead;
	SFloat4x4			sWorld;
	SFloat32Vec3		sPivot;
	SFloat32Vec3		sApart;
	float32				fFurthest;
	size				uiCorner;
	int					i;
	int					k;

	pRead = TestSculptExportFind(pScene, pObject->mszName.Text());
	AssertTrue(pRead.IsNotNull());
	if (pRead.IsNull())
	{
		return pRead;
	}
	CSculptBuilder::WorldMatrix(&pObject, &sWorld);
	Float32Vec3TransformCoord(&sPivot, &pObject->msPivotPosition, &sWorld);
	sApart.Init(pRead->mapConnections.Get(0)->msWorldMatrix.pos.x, pRead->mapConnections.Get(0)->msWorldMatrix.pos.y, pRead->mapConnections.Get(0)->msWorldMatrix.pos.z);
	sApart -= sPivot;
	AssertTrue(sApart.Magnitude() < 0.0001);

	psStack->World(pObject, &asShown);
	AssertSize(1, pRead->mapMeshes.NumElements());
	pMesh = pRead->mapMeshes.Get(0);
	asRead.Init();
	AssertTrue(pMesh->Pose(&asRead));
	pcMesh = &pMesh->mpEditor->mpMesh;
	AssertInt((int32)(asShown.NumElements() / NUM_FACE_CORNERS), pcMesh->NumFaces());
	AssertTrue(asShown.NumElements() > 0);
	fFurthest = 0.0f;
	uiCorner = 0;
	for (i = 0; (i < pcMesh->NumFaces()) && (uiCorner < asShown.NumElements()); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			sApart = *asRead.Get(pcMesh->GetFaceCorners(i)[k]) - *asShown.Get(uiCorner);
			fFurthest = (sApart.Magnitude() > fFurthest) ? (float32)sApart.Magnitude() : fFurthest;
			uiCorner++;
		}
	}
	AssertTrue(fFurthest < 0.0001f);
	asRead.Kill();
	asShown.Kill();
	return pRead;
}


//The colour of the object's own material: with none in the scene, it has a plain one.
static void TestSculptExportColour(Ptr<CInstance> pRead, ARGB32 uiColour)
{
	Ptr<CMaterial>	pMaterial;

	AssertSize(1, pRead->mapMeshes.Get(0)->mapMaterials.NumElements());
	pMaterial = pRead->mapMeshes.Get(0)->mapMaterials.Get(0);
	AssertTrue(pMaterial->GetImage(MI_Diffuse)->mpImage.IsNull());
	AssertInt((int32)(uiColour & 0xff), (int32)(pMaterial->msProperties.mcDiffuseColour.mfRed * 255.0f + 0.5f));
	AssertInt((int32)((uiColour >> 8) & 0xff), (int32)(pMaterial->msProperties.mcDiffuseColour.mfGreen * 255.0f + 0.5f));
	AssertInt((int32)((uiColour >> 16) & 0xff), (int32)(pMaterial->msProperties.mcDiffuseColour.mfBlue * 255.0f + 0.5f));
}


//////////////////////////////////////////////////////////////////////////
//
// A marble sphere hung from a turned box, two tori that are instances with
// a pivot each, the second hidden and hung from the sphere, and a compound,
// all read back as they're shown: where they are, what they hang from,
// the marble's image, the colours, and one mesh for the two tori.  The
// compound's operands aren't there.  The same scene is the same file, and
// is the same again once its bakes were coarse.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExportScene(void)
{
	CFileUtil	cFileUtil;
	CChars		szFirst;
	CChars		szAgain;

	TestSculptExportEmptyFolder();
	TestSculptExportFile("Scene.DRG", &szFirst);
	TestSculptExportFile("Again.DRG", &szAgain);
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pSphere;
		Ptr<CSculptInstance>	pTorus;
		Ptr<CSculptInstance>	pOther;
		Ptr<CSculptInstance>	pCompound;
		Ptr<CSculptMaterial>	pMarble;
		Ptr<CScene>				pScene;
		Ptr<CInstance>			pReadBox;
		Ptr<CInstance>			pReadSphere;
		Ptr<CInstance>			pReadTorus;
		Ptr<CInstance>			pReadOther;
		Ptr<CMesh>				pMesh;
		SFloat32Vec3			sPosition;
		SFloat32Vec3			sRotation;
		SFloat32Vec3			sScale;
		size					uiSteps;

		s.Init();
		AssertFalse(s.pPage->CanExport(false));
		AssertFalse(s.pPage->Export(szFirst.Text(), false, SSH_Baked));
		pMarble = s.pPage->NewMaterial(0);
		pBox = s.Add(SP_Box);
		sPosition.Init(1.0f, -2.0f, 0.5f);
		sRotation.Init(0.3f, 0.7f, -0.4f);
		sScale.Init(2.0f, 1.0f, 0.5f);
		s.pPage->PlaceObject(pBox, &sPosition, &sRotation, &sScale);
		pBox->msPivotPosition.Init(0.5f, 0.0f, -0.5f);
		pBox->msPivotRotation.Init(0.0f, 0.6f, 0.0f);
		pSphere = s.Add(SP_Sphere, pMarble);
		sPosition.Init(0.0f, 3.0f, 0.0f);
		s.pPage->PlaceObject(pSphere, &sPosition, NULL, NULL);
		AssertTrue(s.pPage->Link(pSphere, pBox));
		pTorus = s.Add(SP_Torus);
		pTorus->msPivotPosition.Init(0.0f, 1.0f, 0.0f);
		pOther = s.pPage->AddObject(NULL, pTorus->mpObject, pSphere);
		sPosition.Init(-1.0f, 0.0f, 2.0f);
		s.pPage->PlaceObject(pOther, &sPosition, &sRotation, NULL);
		pOther->msPivotPosition.Init(0.25f, 0.0f, 0.0f);
		s.pPage->SetObjectFlags(pOther, true, false, true, true);
		pBox->muiColour = Set32BitColour((uint8)255, (uint8)0, (uint8)51);
		pTorus->muiColour = Set32BitColour((uint8)0, (uint8)255, (uint8)0);
		pOther->muiColour = Set32BitColour((uint8)0, (uint8)102, (uint8)255);
		s.Select(s.Add(SP_Box), s.Add(SP_Sphere));
		AssertTrue(s.pPage->MakeCompound() == NULL);
		pCompound = s.pPage->GetCurrent();
		s.pPage->GetBaker()->BakeFine();

		uiSteps = s.pPage->GetHistory()->NumDone();
		TestSculptExportTo(&s, "Scene.DRG", false);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		pScene = TestSculptExportRead("Scene.DRG");
		AssertSize(5, pScene->mapInstances.NumElements());
		pReadBox = TestSculptExportIs(&s, pScene, pBox);
		pReadSphere = TestSculptExportIs(&s, pScene, pSphere);
		pReadTorus = TestSculptExportIs(&s, pScene, pTorus);
		pReadOther = TestSculptExportIs(&s, pScene, pOther);
		TestSculptExportIs(&s, pScene, pCompound);

		AssertTrue(pReadBox->mapConnections.Get(0)->mpParent.IsNull());
		AssertTrue(pReadSphere->mapConnections.Get(0)->mpParent == pReadBox->mapConnections.Get(0));
		AssertTrue(pReadOther->mapConnections.Get(0)->mpParent == pReadSphere->mapConnections.Get(0));
		AssertTrue(pReadTorus->mapConnections.Get(0)->mpParent.IsNull());
		AssertSize(2, pReadBox->mapConnections.NumElements());
		AssertSize(1, pReadSphere->mapConnections.NumElements());  //Its pivot is its own origin.
		AssertTrue(pReadTorus->mapMeshes.Get(0)->mpEditor == pReadOther->mapMeshes.Get(0)->mpEditor);
		TestSculptExportColour(pReadBox, pBox->muiColour);
		TestSculptExportColour(pReadTorus, pTorus->muiColour);
		TestSculptExportColour(pReadOther, pOther->muiColour);

		s.pPage->SetCurrent(pSphere);
		pMesh = s.pPage->GetMeshEditor()->GetOutput();
		AssertSize(1, pReadSphere->mapMeshes.Get(0)->mpEditor->mpMesh->mcMaterials.mapMaterials.NumElements());
		AssertString(pMarble->mszName.Text(), pReadSphere->mapMeshes.Get(0)->mpEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->mszName.Text());
		AssertTrue(TestSculptJobSameImage(pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage,
			pReadSphere->mapMeshes.Get(0)->mpEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage));

		TestSculptExportTo(&s, "Again.DRG", false);
		AssertTrue(cFileUtil.Compare(szFirst.Text(), szAgain.Text()));

		//What's coarse is made whole first.
		s.pPage->PanelChanged();
		AssertTrue(s.pPage->GetBuilder()->IsCoarse());
		TestSculptExportTo(&s, "Again.DRG", false);
		AssertFalse(s.pPage->GetBuilder()->IsCoarse());
		AssertTrue(cFileUtil.Compare(szFirst.Text(), szAgain.Text()));

		pMesh = NULL;
		pReadBox = NULL;
		pReadSphere = NULL;
		pReadTorus = NULL;
		pReadOther = NULL;
		pScene = NULL;
		pMarble = NULL;
		pBox = NULL;
		pSphere = NULL;
		pTorus = NULL;
		pOther = NULL;
		pCompound = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szAgain.Kill();
	szFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection alone is written: a child without its parent stands where
// it is in the world, and one with it hangs from it.  With an operand
// alone selected there's nothing to write.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExportSelected(void)
{
	TestSculptExportEmptyFolder();
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pTorus;
		Ptr<CSculptInstance>	pOther;
		Ptr<CScene>				pScene;
		Ptr<CInstance>			pRead;
		CSculptCompoundBase*	pcBase;
		SFloat32Vec3			sPosition;
		SFloat32Vec3			sRotation;

		s.Init();
		pBox = s.Add(SP_Box);
		sPosition.Init(1.0f, -2.0f, 0.5f);
		sRotation.Init(0.3f, 0.7f, -0.4f);
		s.pPage->PlaceObject(pBox, &sPosition, &sRotation, NULL);
		pTorus = s.Add(SP_Torus);
		s.pPage->PlaceObject(pTorus, NULL, &sRotation, NULL);
		AssertTrue(s.pPage->Link(pTorus, pBox));
		pOther = s.Add(SP_Sphere);

		s.Select(pTorus);
		TestSculptExportTo(&s, "One.DRG", true);
		pScene = TestSculptExportRead("One.DRG");
		AssertSize(1, pScene->mapInstances.NumElements());
		pRead = TestSculptExportIs(&s, pScene, pTorus);
		AssertTrue(pRead->mapConnections.Get(0)->mpParent.IsNull());

		s.Select(pTorus, pBox);
		TestSculptExportTo(&s, "Two.DRG", true);
		pScene = TestSculptExportRead("Two.DRG");
		AssertSize(2, pScene->mapInstances.NumElements());
		pRead = TestSculptExportIs(&s, pScene, pTorus);
		AssertTrue(pRead->mapConnections.Get(0)->mpParent == TestSculptExportIs(&s, pScene, pBox)->mapConnections.Get(0));

		s.pPage->SetCurrent(Ptr<CSculptInstance>());
		AssertFalse(s.pPage->CanExport(true));
		AssertTrue(s.pPage->CanExport(false));
		s.Select(pBox, pOther);
		AssertTrue(s.pPage->MakeCompound() == NULL);
		AssertTrue(s.pPage->CanExport(true));
		pcBase = dynamic_cast<CSculptCompoundBase*>(&s.pPage->GetCurrentObject()->mpBase);
		AssertTrue(pcBase != NULL);
		s.pPage->SetCurrent(pBox);
		AssertFalse(s.pPage->CanExport(true));

		pRead = NULL;
		pScene = NULL;
		pBox = NULL;
		pTorus = NULL;
		pOther = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


static Ptr<CMaterial> TestSculptExportReadMaterial(const char* szName)
{
	Ptr<CScene>	pScene;

	pScene = TestSculptExportRead(szName);
	return pScene->mapInstances.Get(0)->mapMeshes.Get(0)->mpEditor->mpMesh->mcMaterials.mapMaterials.Get(0);
}


static Ptr<CImage> TestSculptExportDrawn(STestSculptStack* psStack, EMaterialImage eImage = MI_Diffuse)
{
	return psStack->pPage->GetMeshEditor()->GetOutput()->mcMaterials.mapMaterials.Get(0)->GetImage(eImage)->mpImage;
}


//////////////////////////////////////////////////////////////////////////
//
// The images written are those asked for, whatever Show is: bricks shown
// as greys are written as they're baked, as their colour alone, and as
// Lit Bumps has them, a colour with normals beside it.  Show is as it was
// after, and so is what's drawn, and nothing is a step.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExportImages(void)
{
	TestSculptExportEmptyFolder();
	ObjectsInit();
	{
		STestSculptStack	s;
		Ptr<CImage>			pBaked;
		Ptr<CImage>			pColour;
		Ptr<CImage>			pLit;
		Ptr<CImage>			pNormals;
		Ptr<CImage>			pGrey;
		Ptr<CMaterial>		pRead;
		size				uiSteps;

		s.Init();
		s.Add(SP_Box, s.pPage->NewMaterial(4));
		s.pPage->GetBaker()->BakeFine();
		pBaked = TestSculptExportDrawn(&s);
		s.pPage->SetShow(SSH_Colour);
		s.pPage->PanelChanged();
		s.pPage->GetBaker()->BakeFine();
		pColour = TestSculptExportDrawn(&s);
		s.pPage->SetShow(SSH_LitBumps);
		s.pPage->PanelChanged();
		s.pPage->GetBaker()->BakeFine();
		pLit = TestSculptExportDrawn(&s);
		pNormals = TestSculptExportDrawn(&s, MI_Bump);
		s.pPage->SetShow(SSH_Height);
		s.pPage->PanelChanged();
		s.pPage->GetBaker()->BakeFine();
		pGrey = TestSculptExportDrawn(&s);
		AssertFalse(TestSculptJobSameImage(pBaked, pColour));
		AssertFalse(TestSculptJobSameImage(pColour, pGrey));
		uiSteps = s.pPage->GetHistory()->NumDone();

		TestSculptExportTo(&s, "Baked.DRG", false, SSH_Baked);
		pRead = TestSculptExportReadMaterial("Baked.DRG");
		AssertTrue(TestSculptJobSameImage(pBaked, pRead->GetImage(MI_Diffuse)->mpImage));
		AssertTrue(pRead->GetImage(MI_Bump)->mpImage.IsNull());
		AssertInt(SSH_Height, s.pPage->GetShow());
		AssertFalse(s.pPage->GetBuilder()->IsCoarse());
		AssertTrue(TestSculptJobSameImage(pGrey, TestSculptExportDrawn(&s)));

		TestSculptExportTo(&s, "Colour.DRG", false, SSH_Colour);
		pRead = TestSculptExportReadMaterial("Colour.DRG");
		AssertTrue(TestSculptJobSameImage(pColour, pRead->GetImage(MI_Diffuse)->mpImage));
		AssertTrue(pRead->GetImage(MI_Bump)->mpImage.IsNull());

		TestSculptExportTo(&s, "Normals.DRG", false, SSH_LitBumps);
		pRead = TestSculptExportReadMaterial("Normals.DRG");
		AssertTrue(TestSculptJobSameImage(pLit, pRead->GetImage(MI_Diffuse)->mpImage));
		AssertTrue(TestSculptJobSameImage(pNormals, pRead->GetImage(MI_Bump)->mpImage));
		AssertInt(BS_Mesh, pRead->msProperties.meBumpSpace);
		AssertTrue(TestSculptJobSameImage(pGrey, TestSculptExportDrawn(&s)));
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());

		pRead = NULL;
		pGrey = NULL;
		pNormals = NULL;
		pLit = NULL;
		pColour = NULL;
		pBaked = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//How many times the page's export event was called.
class CTestSculptExported : public CObject
{
CONSTRUCTABLE(CTestSculptExported);
DESTRUCTABLE(CTestSculptExported);
public:
	int32	miCalled;

	void Init(void) { PreInit(); miCalled = 0; PostInit(); }
	void Class(void) override { Transient(); U_Int32(miCalled); }
	void Free(void) override {}
	void Exported(CSculptPage* pcPage) { miCalled++; }
};


//////////////////////////////////////////////////////////////////////////
//
// While the queue's threads are busy an export waits, says so and has a
// Cancel, which leaves no file whatever is made after.  One not cancelled
// is written once everything is made.  A new scene cancels one.  One that
// can't be written says so, leaving no file.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExportWaits(void)
{
	CChars	szFile;
	CChars	szNowhere;
	CChars	szStatus;

	TestSculptExportEmptyFolder();
	TestSculptExportFile("Waits.DRG", &szFile);
	TestSculptExportFile("Nowhere" _FS_ "Waits.DRG", &szNowhere);
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CTestSculptExported>	pExported;
		Ptr<CSculptQueue>			pQueue;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptJob>				pJob;
		Ptr<CSculptStatusBar>		pBar;
		int32						iTry;

		s.Init();
		pExported = OTMalloc<CTestSculptExported>();
		s.pPage->GetExportEvent()->Add(&pExported, &CTestSculptExported::Exported);
		pBar = s.pPage->GetStatusBar();
		pSphere = s.Add(SP_Sphere, s.pPage->NewMaterial(0));
		s.pPage->GetBaker()->BakeFine();

		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start(1));
		s.pPage->GetBaker()->SetQueue(pQueue);  //Asked for again, and not shown until the test does.
		for (iTry = 0; iTry < 2; iTry++)
		{
			AssertTrue(s.pPage->GetBuilder()->IsMaking());
			AssertFalse(pBar->IsCancelShown());
			AssertTrue(s.pPage->Export(szFile.Text(), false, (iTry == 0) ? SSH_LitBumps : SSH_Baked));
			AssertTrue(s.pPage->IsExporting());
			AssertFalse(s.pPage->CanExport(false));
			AssertFalse(s.pPage->Export(szFile.Text(), false, SSH_Baked));
			AssertTrue(pBar->IsCancelShown());
			szStatus.Init();
			s.pPage->MakeStatus(&szStatus);
			AssertTrue(szStatus.Contains(", exporting, making 1 of 1"));
			szStatus.Kill();
			if (iTry == 0)
			{
				pJob = s.pPage->GetBuilder()->FindAsked(s.pPage->GetBuilder()->FindBuilt(pSphere->mpObject));
				pBar->CancelClicked();
				AssertFalse(s.pPage->GetBuilder()->FindAsked(s.pPage->GetBuilder()->FindBuilt(pSphere->mpObject)) == pJob);  //With the panel's images again.
				AssertFalse(s.pPage->IsExporting());
				AssertFalse(pBar->IsCancelShown());
			}
			pJob = s.pPage->GetBuilder()->FindAsked(s.pPage->GetBuilder()->FindBuilt(pSphere->mpObject));
			AssertTrue(TestSculptJobWait(pJob));
			AssertTrue(s.pPage->GetBuilder()->ShowMade(true));
			s.pPage->FinishExport();
			AssertTrue(TestSculptExportExists("Waits.DRG") == (iTry == 1));
			AssertInt(iTry, pExported->miCalled);
			AssertFalse(s.pPage->IsExporting());
			AssertFalse(pBar->IsCancelShown());
			if (iTry == 0)
			{
				s.pPage->GetBaker()->SetQueue(pQueue);
			}
		}
		AssertTrue(s.pPage->WasExportWritten());

		s.pPage->GetBaker()->SetQueue(pQueue);
		AssertTrue(s.pPage->Export(szFile.Text(), false, SSH_Baked));
		AssertTrue(s.pPage->IsExporting());
		s.pPage->NewScene();
		AssertFalse(s.pPage->IsExporting());
		AssertInt(1, pExported->miCalled);

		pJob = NULL;
		pSphere = NULL;
		s.Add(SP_Box);
		pJob = s.pPage->GetBuilder()->FindAsked(s.pPage->GetBuilder()->FindBuilt(s.pPage->GetCurrentObject()));
		AssertTrue(TestSculptJobWait(pJob));
		AssertTrue(s.pPage->GetBuilder()->ShowMade(true));
		AssertTrue(s.pPage->Export(szNowhere.Text(), false, SSH_Baked));
		AssertFalse(s.pPage->IsExporting());
		AssertFalse(s.pPage->WasExportWritten());
		AssertInt(2, pExported->miCalled);
		AssertFalse(TestSculptExportExists("Nowhere" _FS_ "Waits.DRG"));

		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		pJob = NULL;
		AssertTrue(ObjectsLocking(false));
		s.pPage->GetExportEvent()->Remove(&pExported);
		pExported = NULL;
		pBar = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szNowhere.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As an OBJ each object is a mesh of its own where it is in the world, two
// instances twice, with its material and the marble's image beside it.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExportOBJ(void)
{
	CChars		szFile;
	CTextFile	cOBJ;
	CTextFile	cMTL;

	TestSculptExportEmptyFolder();
	TestSculptExportFile("Scene.obj", &szFile);
	AssertTrue(CSculptExport::IsOBJ(szFile.Text()));
	AssertFalse(CSculptExport::IsOBJ("Scene.DRG"));
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	apObjects[3];
		Ptr<CSculptMaterial>	pMarble;
		Ptr<CMesh>				pRead;
		Ptr<CMeshEditor>		pEditor;
		CArrayFloat32Vec3		asWorld;
		SFloat32Vec3			sPosition;
		SFloat32Vec3			sScale;
		SFloat32Vec3			sApart;
		float32					fFurthest;
		size					uiCorner;
		int						iFace;
		int						i;

		s.Init();
		pMarble = s.pPage->NewMaterial(0);
		apObjects[0] = s.Add(SP_Sphere, pMarble);
		apObjects[1] = s.Add(SP_Box);
		apObjects[2] = s.pPage->AddObject(NULL, apObjects[1]->mpObject, apObjects[0]);
		sPosition.Init(1.0f, 2.0f, 3.0f);
		sScale.Init(1.0f, 2.0f, 0.5f);
		s.pPage->PlaceObject(apObjects[0], &sPosition, NULL, NULL);
		s.pPage->PlaceObject(apObjects[2], &sPosition, NULL, &sScale);
		TestSculptExportTo(&s, "Scene.obj", false);

		pRead = OTMalloc<CMesh>();
		pEditor = OTMalloc<CMeshEditor>(pRead);
		AssertTrue(LoadOBJ(pEditor, szFile.Text()));
		iFace = 0;
		fFurthest = 0.0f;
		for (i = 0; i < 3; i++)
		{
			s.World(apObjects[i], &asWorld);
			for (uiCorner = 0; (uiCorner < asWorld.NumElements()) && (iFace < pRead->NumFaces()); uiCorner++)
			{
				sApart = *pRead->GetPosition(pRead->GetFaceCorners(iFace)[uiCorner % NUM_FACE_CORNERS]) - *asWorld.Get(uiCorner);
				fFurthest = (sApart.Magnitude() > fFurthest) ? (float32)sApart.Magnitude() : fFurthest;
				iFace += ((uiCorner % NUM_FACE_CORNERS) == NUM_FACE_CORNERS - 1) ? 1 : 0;
			}
			AssertSize(asWorld.NumElements(), uiCorner);
			asWorld.Kill();
		}
		AssertInt(pRead->NumFaces(), iFace);
		AssertTrue(fFurthest < 0.0001f);  //An OBJ's positions are to 1/65536.

		cOBJ.Init();
		AssertTrue(cOBJ.Read(szFile.Text()));
		AssertTrue(cOBJ.mcText.Contains("mtllib Scene.mtl"));
		AssertTrue(cOBJ.mcText.Contains("o Sphere01"));
		AssertTrue(cOBJ.mcText.Contains("o Box01"));
		AssertTrue(cOBJ.mcText.Contains("o Box02"));
		AssertTrue(cOBJ.mcText.Contains("usemtl Marble01"));
		AssertTrue(cOBJ.mcText.Contains("usemtl Box02"));
		cOBJ.Kill();
		szFile.Kill();
		TestSculptExportFile("Scene.mtl", &szFile);
		cMTL.Init();
		AssertTrue(cMTL.Read(szFile.Text()));
		AssertTrue(cMTL.mcText.Contains("map_Kd Scene_Marble01.png"));
		AssertTrue(cMTL.mcText.Contains("newmtl Box01"));
		cMTL.Kill();
		AssertTrue(TestSculptExportExists("Scene_Marble01.png"));
		AssertFalse(TestSculptExportExists("Scene_Box01.png"));

		for (i = 0; i < 3; i++)
		{
			apObjects[i] = NULL;
		}
		pMarble = NULL;
		pEditor = NULL;
		pRead = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_EXPORT_REPORT set, prints what a unit sphere's images take
// at a new material's density and largest size, how long its maps take to
// write with the program's threads, and how long 100 marble
// spheres, one CSculptObject each, take to write as a scene file and as an
// OBJ, and the files' sizes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExportReport(void)
{
	static const char*	aszFiles[] = { "Report.DRG", "Report.OBJ" };
	CFileUtil			cFileUtil;
	CArrayChars			aszWritten;
	CChars				szFile;
	int64				iStart;
	int64				iSize;
	CWorkerThreadJobs	cJobs;
	SSculptMapsOptions	sMaps;
	size				uiFile;
	size				j;
	int32				i;

	if (getenv("SCULPT_EXPORT_REPORT") == NULL)
	{
		return;
	}
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pSphere;
		Ptr<CSculptMaterial>	pMarble;
		Ptr<CMaterial>			pMade;
		Ptr<CImage>				pImage;

		s.Init();
		pMarble = s.pPage->NewMaterial(0);
		pSphere = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere), OPMalloc<CSculptModifiers>(), pMarble), NULL);
		s.pPage->SetCurrent(pSphere);
		s.pPage->GetBaker()->BakeFine();
		pMade = s.pPage->GetMeshEditor()->GetOutput()->mcMaterials.mapMaterials.Get(0);
		pImage = pMade->GetImage(MI_Diffuse)->mpImage;
		iSize = (int64)pImage->GetByteSize();
		for (j = 0; j < pMade->GetImage(MI_Diffuse)->mapLevels.NumElements(); j++)
		{
			pImage = pMade->GetImage(MI_Diffuse)->mapLevels.Get(j);
			iSize += (int64)pImage->GetByteSize();
		}
		pImage = pMade->GetImage(MI_Diffuse)->mpImage;
		printf("A sphere's image: %d by %d, %lld bytes with its levels\n", (int32)pImage->GetWidth(), (int32)pImage->GetHeight(), iSize);
		pImage = NULL;
		pMade = NULL;

		cJobs.Init();
		s.pPage->GetBaker()->GetQueue()->SetJobs(&cJobs);
		sMaps.Init();
		TestSculptExportEmptyFolder();
		TestSculptExportFile("Maps", &szFile);
		for (sMaps.iSize = 1024; sMaps.iSize <= 4096; sMaps.iSize *= 2)
		{
			iStart = GetDebugMicroseconds();
			AssertTrue(s.pPage->ExportMaps(szFile.Text(), &sMaps));
			printf("The sphere's six maps at %d: %.0f ms\n", sMaps.iSize, (GetDebugMicroseconds() - iStart) / 1000.0f);
		}
		szFile.Kill();
		s.pPage->GetBaker()->GetQueue()->SetJobs(NULL);
		cJobs.Kill();

		s.pPage->NewScene();
		s.pPage->SetTexelsPerUnit(TEST_SCULPT_STACK_TEXELS);
		pMarble = s.pPage->NewMaterial(0);
		for (i = 0; i < 100; i++)
		{
			s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere), OPMalloc<CSculptModifiers>(), pMarble), NULL);
		}
		s.pPage->GetBaker()->BakeFine();
		for (uiFile = 0; uiFile < 2; uiFile++)
		{
			TestSculptExportEmptyFolder();
			iStart = GetDebugMicroseconds();
			TestSculptExportTo(&s, aszFiles[uiFile], false);
			iStart = GetDebugMicroseconds() - iStart;
			aszWritten.Init();
			cFileUtil.FindAllFiles(TEST_SCULPT_EXPORT_FOLDER, &aszWritten);
			iSize = 0;
			for (j = 0; j < aszWritten.NumElements(); j++)
			{
				iSize += (int64)cFileUtil.Size(aszWritten.Get(j)->Text());
			}
			TestSculptExportFile(aszFiles[uiFile], &szFile);
			printf("100 spheres, %.0f texels a unit, %s: %.0f ms, %lld bytes, %lld with the files beside it (%d files)\n", TEST_SCULPT_STACK_TEXELS, aszFiles[uiFile], iStart / 1000.0f,
				(int64)cFileUtil.Size(szFile.Text()), iSize, (int32)aszWritten.NumElements());
			szFile.Kill();
			aszWritten.Kill();
		}
		fflush(stdout);
		pMarble = NULL;
		pSphere = NULL;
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
void TestSculptExport(void)
{
	BeginTests();

	TestSculptExportScene();
	TestSculptExportSelected();
	TestSculptExportImages();
	TestSculptExportWaits();
	TestSculptExportOBJ();
	TestSculptExportReport();

	TestStatistics();
}

