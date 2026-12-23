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
#include "BaseLib/Timer.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_SCENE_DIRECTORY		"Output" _FS_ "TestSculptScene"
#define TEST_SCULPT_SCENE_TEXELS		8.0f	//A unit, at the whole density: every object is made, and a thousand at Sculpt's 128 would be gigabytes.


void TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest);


//////////////////////////////////////////////////////////////////////////
//
// The pages' windows here aren't shown, so they don't tick.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptSceneNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where pcObject is in papObjects, or -1, for a description that doesn't
// depend on where in memory or in the file an object is.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptSceneIndexOf(CArrayVoidPtr* papObjects, void* pvObject)
{
	size	i;

	if (pvObject == NULL)
	{
		return -1;
	}
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		if (papObjects->GetPtr(i) == pvObject)
		{
			return (int32)i;
		}
	}
	papObjects->Add(pvObject);
	return (int32)papObjects->NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// f to six significant digits.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptSceneAppend(CChars* psz, float32 f)
{
	char	sz[32];

	snprintf(sz, sizeof(sz), "%.6g", f);
	psz->Append(sz);
}


//////////////////////////////////////////////////////////////////////////
//
// Every field of the scene, written as text: two scenes are the same,
// field for field, if their texts are.  Objects, CSculptObjects, bases
// and materials are numbered in the order they are first met, so sharing
// shows.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSceneDescribe(Ptr<CSculptScene> pScene, CChars* psz)
{
	CArrayVoidPtr			apObjects;
	CArrayVoidPtr			apBases;
	CArrayVoidPtr			apMaterials;
	CArrayVoidPtr			apInstances;
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptMaterial>	pMaterial;
	CSculptShapeBase*		pcBase;
	size					i;
	size					j;

	apObjects.Init();
	apBases.Init();
	apMaterials.Init();
	apInstances.Init();
	psz->Init();
	psz->Append("Show "); psz->Append(pScene->miShow);
	psz->Append(" Samples "); psz->Append(pScene->miSamples);
	psz->Append(" Relief "); TestSculptSceneAppend(psz, pScene->mfRelief);
	psz->Append(" Light "); TestSculptSceneAppend(psz, pScene->msLight.x); psz->Append(','); TestSculptSceneAppend(psz, pScene->msLight.y); psz->Append(','); TestSculptSceneAppend(psz, pScene->msLight.z);
	psz->Append(" Yaw "); TestSculptSceneAppend(psz, pScene->msView.fYaw);
	psz->AppendNewLine();

	for (i = 0; i < pScene->NumMaterials(); i++)
	{
		TestSculptSceneIndexOf(&apMaterials, pScene->GetMaterialAt(i).Object());
	}
	for (i = 0; i < pScene->NumObjects(); i++)
	{
		TestSculptSceneIndexOf(&apInstances, pScene->GetObjectAt(i).Object());
	}
	for (i = 0; i < pScene->NumObjects(); i++)
	{
		pInstance = pScene->GetObjectAt(i);
		pObject = pInstance->mpObject;
		psz->Append(pInstance->mszName.Text());
		psz->Append(" parent "); psz->Append(TestSculptSceneIndexOf(&apInstances, pInstance->mpParent.Object()));
		psz->Append(" object "); psz->Append(TestSculptSceneIndexOf(&apObjects, pObject.Object()));
		psz->Append(" at "); TestSculptSceneAppend(psz, pInstance->msPosition.x); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msPosition.y); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msPosition.z);
		psz->Append(" turned "); TestSculptSceneAppend(psz, pInstance->msRotation.x); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msRotation.y); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msRotation.z);
		psz->Append(" scaled "); TestSculptSceneAppend(psz, pInstance->msScale.x); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msScale.y); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msScale.z);
		psz->Append(pInstance->mbHidden ? " hidden" : " shown");
		psz->Append(pInstance->mbFrozen ? " frozen" : " free");
		psz->Append(pInstance->mbCastShadows ? " casts" : " casts not");
		psz->Append(pInstance->mbReceiveShadows ? " receives" : " receives not");
		psz->Append(" coloured "); psz->AppendHex(pInstance->muiColour, 8);
		psz->Append(" pivot "); TestSculptSceneAppend(psz, pInstance->msPivotPosition.x); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msPivotPosition.y); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msPivotPosition.z);
		psz->Append(" turned "); TestSculptSceneAppend(psz, pInstance->msPivotRotation.x); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msPivotRotation.y); psz->Append(','); TestSculptSceneAppend(psz, pInstance->msPivotRotation.z);
		if (pObject.IsNotNull())
		{
			psz->Append(" base "); psz->Append(TestSculptSceneIndexOf(&apBases, pObject->mpBase.Object()));
			pcBase = dynamic_cast<CSculptShapeBase*>(&pObject->mpBase);
			if (pcBase != NULL)
			{
				psz->Append(" shape "); psz->Append(pcBase->miShape);
				psz->Append(" spheres "); psz->Append(pcBase->miSpheres);
				psz->Append(pcBase->mpSculpted.IsNull() ? " none" : " some");
			}
			psz->Append(" modifiers "); psz->Append(pObject->mpModifiers.IsNull() ? -1 : pObject->mpModifiers->NumModifiers());
			psz->Append(" material "); psz->Append(TestSculptSceneIndexOf(&apMaterials, pObject->mpMaterial.Object()));
		}
		psz->AppendNewLine();
	}
	for (i = 0; i < apMaterials.NumElements(); i++)
	{
		pMaterial = Ptr<CSculptMaterial>((CSculptMaterial*)apMaterials.GetPtr(i));
		psz->Append(pMaterial->mszName.Text());
		psz->Append(" texels "); TestSculptSceneAppend(psz, pMaterial->mfTexelsPerUnit);
		psz->Append(" at most "); psz->Append(pMaterial->miLargestImage);
		if (pMaterial->mpGraph.IsNotNull())
		{
			psz->Append(" nodes "); psz->Append((int32)pMaterial->mpGraph->NumNodes());
			psz->Append(" displacement "); TestSculptSceneAppend(psz, pMaterial->mpGraph->GetOutput()->mfDisplacement);
			for (j = 0; j < pMaterial->mpGraph->NumNodes(); j++)
			{
				psz->Append(' '); psz->Append(pMaterial->mpGraph->GetNode(j)->msPosition.x);
				psz->Append(','); psz->Append(pMaterial->mpGraph->GetNode(j)->msPosition.y);
			}
		}
		psz->AppendNewLine();
	}
	apObjects.Kill();
	apBases.Kill();
	apMaterials.Kill();
	apInstances.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The page's scene given iObjects more objects through its editing
// functions, 1,000 at most: a CSculptObject shared by each seventh, of
// the four shapes in turn, three materials shared among them, each
// fourth hung from the world and the three after it each from the one
// before (three deep), each placed somewhere of its own, and the flags
// in every combination.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSceneFill(Ptr<CSculptPage> pPage, int32 iObjects)
{
	Ptr<CSculptMaterial>	apMaterials[3];
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptInstance>	pParent;
	Ptr<CShape>				pSculpted;
	SFloat32Vec3			sCentre;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sRotation;
	SFloat32Vec3			sScale;
	int32					i;

	apMaterials[0] = pPage->AddMaterial(NULL, OPMalloc<CSculptGraph>(MakeSolidWood(LT_Persistent, 1)));
	apMaterials[1] = pPage->AddMaterial("Bricks", OPMalloc<CSculptGraph>(MakeSolidBricks(LT_Persistent, 2)));
	apMaterials[2] = pPage->GetCurrent()->mpObject->mpMaterial;
	sCentre.Init(0.5f, 0, 0);
	pSculpted = OPMalloc<CShapeSmoothUnion>(OPMalloc<CSphere>(&sCentre, 1.0f), OPMalloc<CSphere>(&sCentre, 0.5f), 0.5f);

	for (i = 0; i < iObjects; i++)
	{
		if ((i % 7) == 0)
		{
			pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>((ESculptShape)((i / 7) % SS_NumShapes), pSculpted, 2), OPMalloc<CSculptModifiers>(), apMaterials[(i / 7) % 3]);
		}
		pParent = ((i % 4) == 0) ? Ptr<CSculptInstance>() : pInstance;
		pInstance = pPage->AddObject(((i % 5) == 0) ? "Same Name" : NULL, pObject, pParent);
		sPosition.Init((float32)i, (float32)-i, i * 0.5f);
		sRotation.Init(i * 0.01f, i * 0.02f, i * -0.03f);
		sScale.Init(1.0f + i * 0.001f, 1.0f, 2.0f);
		pPage->PlaceObject(pInstance, &sPosition, &sRotation, ((i % 3) == 0) ? NULL : &sScale);
		pPage->SetObjectFlags(pInstance, (i & 1) != 0, (i & 2) != 0, (i & 4) == 0, (i & 8) == 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A scene saved and opened is field for field the same, and makes the
// same bytes, the mesh's and the bake's: of one object, as a page starts,
// and of 101, made through the page's editing functions.  Saved again,
// its file is as long; not the same bytes, as the objects read have
// other indexes, which a file holds.  Every object is made, at a low
// density.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSceneSaveOpen(void)
{
	char		szFirst[] = TEST_SCULPT_SCENE_DIRECTORY _FS_ "First.DRG";
	char		szAgain[] = TEST_SCULPT_SCENE_DIRECTORY _FS_ "Again.DRG";
	CFileUtil	cFileUtil;
	size		k;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_SCENE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_SCENE_DIRECTORY));

	for (k = 0; k < 2; k++)
	{
		ObjectsInit();
		{
			Ptr<CWinRefWindowFactory>	pFactory;
			Ptr<CWindow>				pWindow;
			Ptr<CFontColours>			pFontColours;
			Ptr<CWindowTheme>			pTheme;
			Ptr<CSculptPage>			pPage;
			SDialogLook					sLook;
			CChars						szBefore;
			CChars						szAfter;
			CChars						szMade;
			CChars						szMadeAgain;
			size						i;

			pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptSceneNoTick, NULL);
			AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
			pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
			pPage->SetTexelsPerUnit(TEST_SCULPT_SCENE_TEXELS);
			pWindow->SetContainer(pPage);
			pWindow->Layout();
			if (k == 1)
			{
				TestSculptSceneFill(pPage, 100);
				AssertSize(101, pPage->GetScene()->NumObjects());
				for (i = 0; i < 101; i++)
				{
					AssertInt((int32)SculptObjectColour(i % SCULPT_OBJECT_COLOURS), (int32)pPage->GetScene()->GetObjectAt(i)->muiColour);  //The palette's in turn.
				}
				AssertTrue(SculptObjectColour(0) != SculptObjectColour(1));
				pPage->GetScene()->GetObjectAt(5)->muiColour = 0xFF123456;
				pPage->GetScene()->GetObjectAt(5)->msPivotPosition.Init(1, -2, 3);
				pPage->GetScene()->GetObjectAt(5)->msPivotRotation.Init(0.1f, -0.2f, 0.3f);
				pPage->GetScene()->GetMaterialAt(1)->mfTexelsPerUnit = 32.0f;
				pPage->GetScene()->GetMaterialAt(1)->miLargestImage = 512;
				AssertSize(3, pPage->GetScene()->NumMaterials());
				AssertString("Material01", pPage->GetScene()->GetMaterialAt(1)->mszName.Text());  //The first is Marble01, as New names it.
				AssertString("Sphere02", pPage->GetScene()->GetObjectAt(2)->mszName.Text());
				AssertString("Same Name", pPage->GetScene()->GetObjectAt(1)->mszName.Text());
				AssertString("Same Name", pPage->GetScene()->GetObjectAt(6)->mszName.Text());
				AssertString("Box01", pPage->GetScene()->GetObjectAt(8)->mszName.Text());
			}

			AssertTrue(pPage->Save(szFirst));
			TestSculptSceneDescribe(pPage->GetScene(), &szBefore);
			pPage->BakeFine();
			szMade.Init();
			TestSculptBaselineLine(pPage, "Made", &szMade);
			pPage->SetMaterial(MakeSolidRust(LT_Persistent, 3));
			pPage->Clear();
			AssertTrue(pPage->Open(szFirst));
			SculptTestSelectFirst(pPage);
			TestSculptSceneDescribe(pPage->GetScene(), &szAfter);
			AssertString(szBefore.Text(), szAfter.Text());
			AssertTrue(pPage->GetCurrent() == pPage->GetScene()->GetObjectAt(0));
			pPage->BakeFine();
			szMadeAgain.Init();
			TestSculptBaselineLine(pPage, "Made", &szMadeAgain);
			AssertString(szMade.Text(), szMadeAgain.Text());
			AssertTrue(pPage->Save(szAgain));
			AssertTrue(cFileUtil.CompareSize(szFirst, szAgain));
			szBefore.Kill();
			szAfter.Kill();
			szMade.Kill();
			szMadeAgain.Kill();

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
	cFileUtil.RemoveDir(TEST_SCULPT_SCENE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A new object is named for its kind with two digits, one more than the
// most of that kind, as Max names them; a material Material and two.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSceneNames(void)
{
	ObjectsInit();
	AddSculptConstructors();
	{
		Ptr<CSculptScene>	pScene;
		CChars				szName;

		pScene = OPNMalloc<CSculptScene>(SCULPT_SCENE_NAME);
		ORoot()->Add(pScene);
		pScene->NewName("Box", false, &szName);
		AssertString("Box01", szName.Text());
		szName.Kill();
		pScene->mpObjects->Add(OPMalloc<CSculptInstance>("Box07", Ptr<CSculptObject>(), Ptr<CSculptInstance>()));
		pScene->mpObjects->Add(OPMalloc<CSculptInstance>("Box12x", Ptr<CSculptObject>(), Ptr<CSculptInstance>()));
		pScene->mpObjects->Add(OPMalloc<CSculptInstance>("Box", Ptr<CSculptObject>(), Ptr<CSculptInstance>()));
		pScene->mpObjects->Add(OPMalloc<CSculptInstance>("Sphere and Box03", Ptr<CSculptObject>(), Ptr<CSculptInstance>()));
		pScene->NewName("Box", false, &szName);
		AssertString("Box08", szName.Text());
		szName.Kill();
		pScene->NewName("Sphere", false, &szName);
		AssertString("Sphere01", szName.Text());
		szName.Kill();
		pScene->mpObjects->Add(OPMalloc<CSculptInstance>("Box99", Ptr<CSculptObject>(), Ptr<CSculptInstance>()));
		pScene->NewName("Box", false, &szName);
		AssertString("Box100", szName.Text());
		szName.Kill();
		pScene->NewName("Material", true, &szName);
		AssertString("Material01", szName.Text());
		szName.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file's size, and the time to save and open it, for scenes of 1, 100
// and 1,000 objects (EditorPlan.txt F2a).  Reported with
// SCULPT_SCENE_REPORT set; without it, only 1,000 is made and checked.
// The page has a started queue, as the app's has, so the open is the
// file read and the objects asked for, not made.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSceneMeasures(void)
{
	char		szFile[] = TEST_SCULPT_SCENE_DIRECTORY _FS_ "Measured.DRG";
	int32		aiCounts[3] = { 1, 100, 1000 };
	CFileUtil	cFileUtil;
	bool		bReport;
	size		k;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_SCENE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_SCENE_DIRECTORY));
	bReport = getenv("SCULPT_SCENE_REPORT") != NULL;
	if (bReport)
	{
		printf("Objects  Bytes      Save ms  Open ms\n");
	}

	for (k = bReport ? 0 : 2; k < 3; k++)
	{
		ObjectsInit();
		{
			Ptr<CWinRefWindowFactory>	pFactory;
			Ptr<CWindow>				pWindow;
			Ptr<CFontColours>			pFontColours;
			Ptr<CWindowTheme>			pTheme;
			Ptr<CSculptPage>			pPage;
			Ptr<CSculptQueue>			pQueue;
			SDialogLook					sLook;
			CTimer						cTimer;
			float						fSave;
			float						fOpen;

			pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptSceneNoTick, NULL);
			AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
			pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
			pPage->SetTexelsPerUnit(TEST_SCULPT_SCENE_TEXELS);
			AssertTrue(ObjectsLocking(true));
			pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
			ORoot()->Add(pQueue);
			AssertTrue(pQueue->Start());
			pPage->SetQueue(pQueue);
			pWindow->SetContainer(pPage);
			pWindow->Layout();
			TestSculptSceneFill(pPage, aiCounts[k] - 1);

			cTimer.Init();
			AssertTrue(pPage->Save(szFile));
			cTimer.Update();
			fSave = cTimer.GetUpdateTimeInSeconds();
			AssertTrue(pPage->Open(szFile));
			SculptTestSelectFirst(pPage);
			cTimer.Update();
			fOpen = cTimer.GetUpdateTimeInSeconds();
			cTimer.Kill();
			AssertSize(aiCounts[k], pPage->GetScene()->NumObjects());
			if (bReport)
			{
				printf("%-8d %-10d %-8.1f %-8.1f\n", aiCounts[k], (int32)cFileUtil.Size(szFile), fSave * 1000.0f, fOpen * 1000.0f);
			}
			pQueue->Stop();
			ORoot()->Remove(pQueue);
			pQueue = NULL;
			AssertTrue(ObjectsLocking(false));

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
	cFileUtil.RemoveDir(TEST_SCULPT_SCENE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptScene(void)
{
	BeginTests();

	TestSculptSceneNames();
	TestSculptSceneSaveOpen();
	TestSculptSceneMeasures();

	TestStatistics();
}

