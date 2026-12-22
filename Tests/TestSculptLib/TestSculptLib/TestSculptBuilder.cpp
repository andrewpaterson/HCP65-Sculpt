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
#include "BaseLib/Atomic.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshModifier.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptBuilder.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestJobs.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_BUILDER_TEXELS		4.0f	//A unit, at the whole density: a thousand objects at Sculpt's 128 would be gigabytes.
#define TEST_SCULPT_BUILDER_SHARED		10		//Objects of each CSculptObject.


//How many times a CTestSculptCounted modified a mesh, on any thread.
static int32	giTestSculptCounted;


//A modifier that changes nothing and counts its turns: put in a drawn editor's stack, it says whether anything made that
//stack's output.  It isn't in SupportLib's Modifier list, so a job's copy of the stack leaves it out (CSculptJob::CopyModifiers).
class CTestSculptCounted : public CMeshModifier
{
CONSTRUCTABLE(CTestSculptCounted);
DESTRUCTABLE(CTestSculptCounted);
public:
	void		Init(void) { PreInit(); PostInit(); }
	void		Class(void) override { CMeshModifier::Class(); }
	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override { AtomicAdd(&giTestSculptCounted, 1); return pMesh; }
};


//What a builder test's tick works on.
struct STestSculptBuilder
{
	CSculptPage*			pcPage;  //Held by the test.
	CSculptInstance*		pcNear;  //An object nearer the camera than the current one, in front of it.
	CSculptInstance*		apcPicked[3];  //In the middle of the view, in the middle with pcNear hidden, and in a corner.
	int32					iChanged;  //The thread test's tick at which the changes were made, 0 before.
	bool					bMade;  //Nothing was left to make, and every object was in the drawn scene, at the end.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// psFirst and psSecond are within fTolerance of each other in each of
// their numbers.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderNear(SFloat4x4* psFirst, SFloat4x4* psSecond, float32 fTolerance)
{
	float32*	pfFirst;
	float32*	pfSecond;
	int			i;

	pfFirst = (float32*)psFirst;
	pfSecond = (float32*)psSecond;
	for (i = 0; i < 16; i++)
	{
		if (fabsf(pfFirst[i] - pfSecond[i]) > fTolerance)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix is made from the scale, then the rotation about x, then y,
// then z (Max's Euler XYZ), then the position, vectors on the left; and
// SetPlace gives back what a matrix is made of, so that the matrix made
// again is the same, but for a shear.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderMatrices(void)
{
	ObjectsInit();
	AddSculptConstructors();
	{
		Ptr<CSculptInstance>	pInstance;
		SFloat4x4				sMatrix;
		SFloat4x4				sAgain;
		SFloat4x4				sIdentity;
		SFloat4x4				sX;
		int						i;

		pInstance = OPMalloc<CSculptInstance>("Box01", Ptr<CSculptObject>(), Ptr<CSculptInstance>());
		CSculptBuilder::LocalMatrix(&pInstance, &sMatrix);
		sIdentity.Identity();
		AssertTrue(TestSculptBuilderNear(&sMatrix, &sIdentity, 0.0f));  //Exactly: an object unturned at scale 1 is where it was.

		pInstance->msRotation.Init(0.3f, 0.0f, 0.0f);
		CSculptBuilder::LocalMatrix(&pInstance, &sMatrix);
		Float4x4RotationX(&sX, 0.3f);
		AssertTrue(TestSculptBuilderNear(&sMatrix, &sX, 1e-6f));

		//A quarter turn about y takes x to -z, as Max's does; z then turns about z, after y.
		pInstance->msRotation.Init(0.0f, 3.14159265f * 0.5f, 0.0f);
		CSculptBuilder::LocalMatrix(&pInstance, &sMatrix);
		AssertFloat(0.0f, sMatrix.x.x, 5);
		AssertFloat(-1.0f, sMatrix.x.z, 5);
		pInstance->msRotation.Init(0.0f, 3.14159265f * 0.5f, 3.14159265f * 0.5f);
		CSculptBuilder::LocalMatrix(&pInstance, &sMatrix);
		AssertFloat(-1.0f, sMatrix.x.z, 5);
		AssertFloat(-1.0f, sMatrix.y.x, 5);  //And z's quarter turn takes y, which y's left, to -x.
		pInstance->msRotation.Init(0.0f, 0.0f, 3.14159265f * 0.5f);
		pInstance->msScale.Init(2.0f, 1.0f, 1.0f);
		pInstance->msPosition.Init(5.0f, 6.0f, 7.0f);
		CSculptBuilder::LocalMatrix(&pInstance, &sMatrix);
		AssertFloat(0.0f, sMatrix.x.x, 5);  //Scaled along x first, then turned to y.
		AssertFloat(2.0f, sMatrix.x.y, 5);
		AssertFloat(5.0f, sMatrix.pos.x, 5);
		AssertFloat(7.0f, sMatrix.pos.z, 5);

		for (i = 0; i < 50; i++)
		{
			pInstance->msPosition.Init(i * 0.7f - 10.0f, i * -0.3f, i * 0.1f);
			pInstance->msRotation.Init(i * 0.12f - 3.0f, i * 0.06f - 1.5f, i * -0.11f + 2.5f);
			pInstance->msScale.Init(0.5f + i * 0.05f, 1.0f, 2.0f - i * 0.02f);
			if (i == 49)
			{
				pInstance->msRotation.y = 3.14159265f * 0.5f;  //x and z one axis.
			}
			CSculptBuilder::LocalMatrix(&pInstance, &sMatrix);
			CSculptBuilder::SetPlace(&pInstance, &sMatrix);
			CSculptBuilder::LocalMatrix(&pInstance, &sAgain);
			AssertTrue(TestSculptBuilderNear(&sMatrix, &sAgain, 1e-4f));
		}
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// iObjects - 1 objects added to the page's one, TEST_SCULPT_BUILDER_SHARED
// of each CSculptObject, a sphere or a box of the page's material or
// wood's, each hung from the one before but every third (three deep),
// placed somewhere of its own, and every fifth hidden.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBuilderFill(Ptr<CSculptPage> pPage, int32 iObjects)
{
	Ptr<CSculptMaterial>	pWood;
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptInstance>	pParent;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sRotation;
	SFloat32Vec3			sScale;
	int32					i;

	pWood = pPage->AddMaterial(NULL, OPMalloc<CSculptGraph>(MakeSolidWood(LT_Persistent, 1)));
	for (i = 0; i < iObjects - 1; i++)
	{
		if ((i % TEST_SCULPT_BUILDER_SHARED) == 0)
		{
			pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(((i / TEST_SCULPT_BUILDER_SHARED) % 2) ? SS_Box : SS_Sphere, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(),
						((i / TEST_SCULPT_BUILDER_SHARED) % 3 == 0) ? pPage->GetCurrent()->mpObject->mpMaterial : pWood);
		}
		pParent = ((i % 3) == 0) ? Ptr<CSculptInstance>() : pInstance;
		pInstance = pPage->AddObject(NULL, pObject, pParent);
		sPosition.Init((float32)i, i * 0.5f, i * -0.25f);
		sRotation.Init(i * 0.01f, i * 0.02f, i * -0.03f);
		sScale.Init(1.0f + i * 0.001f, 1.0f, 2.0f);
		pPage->PlaceObject(pInstance, &sPosition, &sRotation, &sScale);
		pPage->SetObjectFlags(pInstance, (i % 5) == 4, false, true, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's editor's output is byte for byte what a job described by hand
// makes on this thread, as the page would describe it at the whole
// density: its mesh and its image.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBuilderByHand(Ptr<CSculptPage> pPage, Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptJob>		pJob;
	Ptr<CSculptGraph>	pGraph;
	Ptr<CMesh>			pOutput;
	SFloat32Vec3		sLight;

	pGraph = (pBuilt->mpObject->mpMaterial == pPage->GetCurrent()->mpObject->mpMaterial) ? pPage->GetNodes()->GetGraph() : pBuilt->mpObject->mpMaterial->mpGraph;
	AssertTrue(pPage->GetPanel()->GetUnitLight(&sLight));
	pJob = OTMalloc<CSculptJob>(pBuilt->mpObject->mpBase->MakeShape(), pGraph->GetSurface(), TEST_SCULPT_BUILDER_TEXELS, pPage->GetPanel()->GetSamples(), pPage->GetPanel()->GetRelief(), &sLight, false, SBN_None);
	AssertTrue(pJob->Make(NULL));
	AssertFalse(pBuilt->mbCoarseShown);
	pOutput = pBuilt->mpEditor->GetOutput();
	AssertTrue(pOutput == pBuilt->mpEditor->GetOutput());  //Given, not made by the stack.
	AssertInt(pJob->mpMesh->NumFaces(), pOutput->NumFaces());
	AssertTrue(TestSculptBaselineMeshHash(&pJob->mpMesh) == TestSculptBaselineMeshHash(&pOutput));
	AssertTrue(TestSculptJobSameImage(TestSculptJobImage(pJob), pOutput->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage));
}


//////////////////////////////////////////////////////////////////////////
//
// iObjects objects, the page's and those TestSculptBuilderFill adds,
// made at once (the page's queue has no thread): each has its CInstance
// in the drawn scene, placed where its place and its parents' put it, a
// hidden one hidden; the objects of one CSculptObject share one editor;
// another object of one adds no job; what's drawn is byte for byte what
// a job described by hand makes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderObjects(int32 iObjects)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptBuilder>			pBuilder;
		Ptr<CSculptPlaced>			pPlaced;
		Ptr<CSculptBuilt>			pBuilt;
		Ptr<CConnection>			pConnection;
		SDialogLook					sLook;
		SFloat4x4					sWorld;
		size						uiAsked;
		size						uiShared;
		size						uiBuilt;
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptBuilderFill(pPage, iObjects);

		pBuilder = pPage->GetBuilder();
		AssertSize(iObjects, pPage->GetScene()->NumObjects());
		AssertSize(iObjects, pBuilder->NumPlaced());
		AssertSize(1 + ((iObjects - 1) + TEST_SCULPT_BUILDER_SHARED - 1) / TEST_SCULPT_BUILDER_SHARED, pBuilder->NumBuilt());
		AssertFalse(pPage->IsBaking());
		AssertSize(iObjects, pBuilder->GetDrawn()->mapInstances.NumElements());

		pBuilder->GetDrawn()->UpdateConnections();
		for (i = 0; i < pBuilder->NumPlaced(); i++)
		{
			pPlaced = pBuilder->GetPlaced(i);
			AssertTrue(pPlaced->mpInstance == pPage->GetScene()->GetObjectAt(i));
			AssertTrue(pPlaced->mbInScene);
			AssertTrue(pPlaced->mpDrawn->IsShown() == !pPlaced->mpInstance->mbHidden);
			AssertTrue(pPlaced->mpBuilt->mpObject == pPlaced->mpInstance->mpObject);
			AssertTrue(pPlaced->mpDrawn->mapMeshes.Get(0)->mpEditor == pPlaced->mpBuilt->mpEditor);
			pConnection = pPlaced->GetConnection();
			AssertTrue((pPlaced->mpInstance->mpParent.IsNull()) == (pConnection->mpParent.IsNull()));
			CSculptBuilder::WorldMatrix(&pPlaced->mpInstance, &sWorld);
			AssertTrue(TestSculptBuilderNear(&sWorld, &pConnection->msWorldMatrix, 1e-5f));
		}
		if (iObjects > 3)
		{
			AssertTrue(pBuilder->GetPlaced(3)->GetConnection()->mpParent->mpParent == pBuilder->GetPlaced(1)->GetConnection());  //Three deep.
			AssertTrue(pBuilder->GetPlaced(0)->mpBuilt->mpEditor == pPage->GetMeshEditor());
			pBuilt = pBuilder->GetBuilt(1);
			AssertTrue(pBuilt->mpEditor != pPage->GetMeshEditor());
			AssertTrue(pBuilt->mpEditor->IsTransient());
			uiShared = 0;
			for (i = 0; i < pBuilder->NumPlaced(); i++)
			{
				uiShared += (pBuilder->GetPlaced(i)->mpBuilt == pBuilt) ? 1 : 0;
			}
			AssertSize((size)TEST_SCULPT_BUILDER_SHARED, uiShared);

			uiAsked = pBuilt->muiAsked;
			uiBuilt = pBuilder->NumBuilt();
			pPage->AddObject(NULL, pBuilt->mpObject, Ptr<CSculptInstance>());
			AssertSize(uiAsked, pBuilt->muiAsked);  //One job for its objects.
			AssertSize(uiBuilt, pBuilder->NumBuilt());
			AssertSize(iObjects + 1, pBuilder->NumPlaced());
			AssertTrue(pBuilder->GetPlaced(iObjects)->mbInScene);  //Drawn at once: its CSculptObject is made.
		}

		pPage->BakeFine();
		AssertFalse(pPage->IsCoarse());
		TestSculptBuilderByHand(pPage, pBuilder->GetBuilt(0));
		if (pBuilder->NumBuilt() > 1)
		{
			TestSculptBuilderByHand(pPage, pBuilder->GetBuilt(1));
		}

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
// An object removed leaves the scene and what's drawn; its children stay
// where they were in the world, hung from it no longer; its CSculptObject
// goes from the builder with its last object.  The current object isn't
// removed.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderRemove(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptBuilder>			pBuilder;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptInstance>		apObjects[3];
		Ptr<CInstance>				pDrawn;
		SDialogLook					sLook;
		SFloat32Vec3				sPosition;
		SFloat32Vec3				sRotation;
		SFloat32Vec3				sScale;
		SFloat4x4					sBefore;
		SFloat4x4					sAfter;
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pBuilder = pPage->GetBuilder();

		pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Box, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->mpMaterial);
		for (i = 0; i < 3; i++)
		{
			apObjects[i] = pPage->AddObject(NULL, pObject, (i == 0) ? Ptr<CSculptInstance>() : apObjects[i - 1]);
			sPosition.Init(1.0f + i, 2.0f, -3.0f * i);
			sRotation.Init(0.2f * i, 0.5f, -0.3f);
			sScale.Init(1.0f, 1.5f + i, 1.0f);  //Uniform in the parents of the last, so it has no shear to lose.
			pPage->PlaceObject(apObjects[i], &sPosition, &sRotation, (i == 2) ? &sScale : NULL);
		}
		AssertSize(4, pBuilder->NumPlaced());
		AssertSize(2, pBuilder->NumBuilt());
		AssertFalse(pPage->RemoveObject(pPage->GetCurrent()));
		AssertSize(4, pPage->GetScene()->NumObjects());

		CSculptBuilder::WorldMatrix(&apObjects[2], &sBefore);
		pDrawn = pBuilder->FindPlaced(apObjects[1])->mpDrawn;
		AssertTrue(pPage->RemoveObject(apObjects[1]));
		AssertFalse(pPage->RemoveObject(apObjects[1]));  //No longer in the scene.
		AssertSize(3, pPage->GetScene()->NumObjects());
		AssertSize(3, pBuilder->NumPlaced());
		AssertTrue(pBuilder->FindPlaced(apObjects[1]).IsNull());
		AssertFalse(pBuilder->GetDrawn()->mapInstances.Contains(pDrawn));
		AssertTrue(apObjects[2]->mpParent.IsNull());
		AssertTrue(pBuilder->FindPlaced(apObjects[2])->GetConnection()->mpParent.IsNull());
		CSculptBuilder::WorldMatrix(&apObjects[2], &sAfter);
		AssertTrue(TestSculptBuilderNear(&sBefore, &sAfter, 1e-4f));
		AssertSize(2, pBuilder->NumBuilt());

		AssertTrue(pPage->RemoveObject(apObjects[0]));
		AssertTrue(pPage->RemoveObject(apObjects[2]));
		AssertSize(1, pBuilder->NumPlaced());
		AssertSize(1, pBuilder->NumBuilt());  //The box's last object went.
		AssertSize(1, pBuilder->GetDrawn()->mapInstances.NumElements());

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
// The objects are drawn by the first ticks; at the third the middle of
// the view is picked, and at the fifth again, the nearer object having
// been hidden at the fourth, and a corner.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderPickTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptBuilder*	psTest;
	SInt32Vec2			sSize;

	psTest = (STestSculptBuilder*)pvData;
	sSize = psTest->pcPage->GetView()->GetActualSize();
	if (iTick == 3)
	{
		psTest->apcPicked[0] = &psTest->pcPage->PickObject(sSize.x / 2, sSize.y / 2);
	}
	else if (iTick == 4)
	{
		psTest->pcPage->SetObjectFlags(psTest->pcNear, true, false, true, true);
	}
	else if (iTick == 5)
	{
		psTest->apcPicked[1] = &psTest->pcPage->PickObject(sSize.x / 2, sSize.y / 2);
		psTest->apcPicked[2] = &psTest->pcPage->PickObject(2, 2);
	}
	return iTick < 5;
}


//////////////////////////////////////////////////////////////////////////
//
// A pick finds the object drawn there: one nearer the camera than the
// current one, in front of it; the current one once that's hidden; none
// where nothing is drawn.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderPick(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptInstance>		pNear;
		SDialogLook					sLook;
		SFloat32Vec3				sPosition;
		STestSculptBuilder			sTest;

		memset(&sTest, 0, sizeof(sTest));
		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptBuilderPickTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pNear = pPage->AddObject("Near", OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Box, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->mpMaterial), Ptr<CSculptInstance>());
		sPosition.Init(0.0f, 0.0f, 3.0f);
		pPage->PlaceObject(pNear, &sPosition, NULL, NULL);
		sTest.pcPage = &pPage;
		sTest.pcNear = &pNear;
		pWindow->SetContainer(pPage);
		pWindow->Show();
		AssertTrue(sTest.apcPicked[0] == &pNear);
		AssertTrue(sTest.apcPicked[1] == &pPage->GetCurrent());
		AssertNull(sTest.apcPicked[2]);

		pNear = NULL;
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
// Once everything is made and drawn (the second tick on with nothing to
// make), a CTestSculptCounted goes into each drawn editor's stack, its
// CSculptObject's values made the stack's so the page leaves it there,
// and the drawn meshes are said to stand for the stacks (KeepMesh); then
// the material, the panel, a place and a flag are changed, and the
// window runs until all is made and drawn again.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderThreadTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptBuilder*		psTest;
	CSculptPage*			pcPage;
	Ptr<CSculptBuilder>		pBuilder;
	Ptr<CSculptBuilt>		pBuilt;
	Ptr<CSculptInstance>	pObject;
	SFloat32Vec3			sPosition;
	size					i;

	psTest = (STestSculptBuilder*)pvData;
	pcPage = psTest->pcPage;
	pBuilder = pcPage->GetBuilder();
	if (iTick > 2000)
	{
		return false;  //It never finished: bMade says so.
	}
	if (pcPage->IsBaking() || pcPage->IsCoarse())
	{
		return true;
	}
	if (psTest->iChanged == 0)
	{
		psTest->iChanged = -iTick;  //Drawn at this tick; changed at the next.
		return true;
	}
	if (psTest->iChanged < 0)
	{
		for (i = 0; i < pBuilder->NumBuilt(); i++)
		{
			pBuilt = pBuilder->GetBuilt(i);
			pBuilt->mpEditor->mcModifiers.InsertModifier(CSculptJob::UserModifierIndex(0), OLMalloc<CTestSculptCounted>(pBuilt->mpEditor->Lifetime()));
			pBuilt->mpObject->mpModifiers = OPMalloc<CSculptModifiers>(&pBuilt->mpEditor);
			pcPage->GetView()->GetDraw()->KeepMesh(pBuilt->mpEditor);
		}
		pcPage->SetMaterial(MakeSolidRust(LT_Persistent, 3));
		pcPage->GetPanel()->SetBake(2, 0.5f, &pcPage->GetBake()->msLight);
		pcPage->PanelChanged();
		pObject = pcPage->GetScene()->GetObjectAt(1);
		sPosition.Init(-2.0f, 0.0f, 0.0f);
		pcPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		pcPage->SetObjectFlags(pObject, !pObject->mbHidden, false, true, true);
		psTest->iChanged = iTick;
		return true;
	}
	if (iTick < psTest->iChanged + 3)
	{
		return true;
	}
	psTest->bMade = true;
	for (i = 0; i < pBuilder->NumPlaced(); i++)
	{
		psTest->bMade &= pBuilder->GetPlaced(i)->mbInScene;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// With a queue's thread, as the app has it, nothing on the window's
// thread asks a drawn editor for its output, which it would make there
// and then: a CTestSculptCounted in each drawn stack never runs while
// objects are changed, made again and drawn.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderThread(void)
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
		STestSculptBuilder			sTest;
		size						uiThreadErrors;

		gcObjects.AddConstructor<CTestSculptCounted>();
		memset(&sTest, 0, sizeof(sTest));
		uiThreadErrors = ObjectsNumThreadErrors();
		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptBuilderThreadTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start());
		pPage->SetQueue(pQueue);
		TestSculptBuilderFill(pPage, 40);
		sTest.pcPage = &pPage;
		giTestSculptCounted = 0;
		pWindow->SetContainer(pPage);
		pWindow->Show();
		AssertTrue(sTest.iChanged > 0);
		AssertTrue(sTest.bMade);
		AssertInt(0, giTestSculptCounted);
		AssertFalse(pPage->IsBaking());

		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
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


//What the report's tick works on.
struct STestSculptBuilderFrames
{
	CSculptPage*	pcPage;  //Held by the test.
	int64			iTicked;  //When the last tick was, in microseconds; 0 before the first timed.
	int64			iLongest;
	int64			iTotal;
	int32			iFrames;
};


//////////////////////////////////////////////////////////////////////////
//
// Once nothing is left to make, each tick has the view drawn again and
// times the frame since the one before: twenty frames, from the third.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderFramesTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptBuilderFrames*	psTest;
	int64						iNow;

	psTest = (STestSculptBuilderFrames*)pvData;
	if (psTest->pcPage->IsBaking() || psTest->pcPage->IsCoarse())
	{
		ThreadSleep(1);
		return iTick < 100000;
	}
	iNow = GetDebugMicroseconds();
	if (iTick > 3)
	{
		if (psTest->iTicked != 0)
		{
			psTest->iTotal += iNow - psTest->iTicked;
			psTest->iLongest = (iNow - psTest->iTicked > psTest->iLongest) ? (iNow - psTest->iTicked) : psTest->iLongest;
			psTest->iFrames++;
		}
		psTest->iTicked = iNow;
	}
	psTest->pcPage->GetView()->GetDraw()->SceneChanged(NULL);
	return psTest->iFrames < 20;
}


//////////////////////////////////////////////////////////////////////////
//
// iObjects objects in a grid in front of the camera, small enough to be
// in view, the page's first, iShared of each CSculptObject: spheres of
// the page's material.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBuilderGrid(Ptr<CSculptPage> pPage, int32 iObjects, int32 iShared)
{
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sScale;
	int32					i;

	sScale.Init(0.12f, 0.12f, 0.12f);
	pObject = pPage->GetCurrent()->mpObject;
	for (i = 0; i < iObjects; i++)
	{
		if (i == 0)
		{
			pInstance = pPage->GetCurrent();
		}
		else
		{
			if ((i % iShared) == 0)
			{
				pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Sphere, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->mpMaterial);
			}
			pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
		}
		sPosition.Init(((i % 32) - 16) * 0.3f, (((i / 32) % 32) - 16) * 0.3f, -(float32)(i / 1024));
		pPage->PlaceObject(pInstance, &sPosition, NULL, &sScale);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_BUILDER_REPORT set, prints for 1, 100 and 1,000 objects,
// of one CSculptObject and of one each, drawn by the rasteriser and by
// Vulkan (where there's a device for it): the time to make them on this
// thread at TEST_SCULPT_BUILDER_TEXELS, coarse and then whole; the
// view's frame, on average and at the longest, of twenty; and the bytes
// of their images and their meshes' corners, what they take that grows
// with them.  Without it, only 100 of one each with the rasteriser.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderReport(void)
{
	int32	aiCounts[3] = { 1, 100, 1000 };
	bool	bReport;
	size	uiRenderer;
	size	uiShared;
	size	k;

	bReport = getenv("SCULPT_BUILDER_REPORT") != NULL;
	if (bReport)
	{
		printf("Drawn by    Objects  CSculptObjects  Made ms  Frame ms  Longest ms  Image bytes  Corners\n");
	}
	for (uiRenderer = 0; uiRenderer < (bReport ? 2u : 1u); uiRenderer++)
	{
		for (uiShared = bReport ? 0 : 1; uiShared < 2; uiShared++)
		{
			for (k = bReport ? 0 : 1; k < (bReport ? 3u : 2u); k++)
			{
				ObjectsInit();
				{
					Ptr<CWinRefWindowFactory>	pFactory;
					Ptr<CWindow>				pWindow;
					Ptr<CFontColours>			pFontColours;
					Ptr<CWindowTheme>			pTheme;
					Ptr<CSculptPage>			pPage;
					Ptr<CSculptBuilder>			pBuilder;
					Ptr<CMesh>					pOutput;
					Ptr<CImage>					pImage;
					SDialogLook					sLook;
					STestSculptBuilderFrames	sTest;
					CTimer						cTimer;
					float						fMade;
					lsize						uiImageBytes;
					lsize						uiCorners;
					size						i;

					memset(&sTest, 0, sizeof(sTest));
					pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderFramesTick, &sTest);
					AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
					pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, uiRenderer == 1);
					pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
					pWindow->SetContainer(pPage);
					pWindow->Layout();
					pBuilder = pPage->GetBuilder();

					cTimer.Init();
					TestSculptBuilderGrid(pPage, aiCounts[k], (uiShared == 0) ? aiCounts[k] : 1);
					pPage->BakeFine();
					cTimer.Update();
					fMade = cTimer.GetUpdateTimeInSeconds();
					cTimer.Kill();
					AssertSize(aiCounts[k], pBuilder->NumPlaced());
					AssertSize((uiShared == 0) ? 1 : aiCounts[k], pBuilder->NumBuilt());

					uiImageBytes = 0;
					uiCorners = 0;
					for (i = 0; i < pBuilder->NumBuilt(); i++)
					{
						pOutput = pBuilder->GetBuilt(i)->mpEditor->GetOutput();
						pImage = pOutput->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage;
						uiImageBytes += pImage.IsNotNull() ? pImage->GetByteSize() : 0;
						uiCorners += pOutput->NumCorners();
					}
					pOutput = NULL;
					pImage = NULL;

					sTest.pcPage = &pPage;
					pWindow->Show();
					AssertInt(20, sTest.iFrames);
					if (bReport)
					{
						printf("%-11s %-8d %-15d %-8.0f %-9.1f %-11.1f %-12lld %lld\n", (uiRenderer == 1) ? "Vulkan" : "rasteriser", aiCounts[k], (int32)pBuilder->NumBuilt(), fMade * 1000.0f,
								sTest.iTotal / (sTest.iFrames * 1000.0f), sTest.iLongest / 1000.0f, (long long)uiImageBytes, (long long)uiCorners);
						fflush(stdout);
					}

					pBuilder = NULL;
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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilder(void)
{
	BeginTests();

	TestSculptBuilderMatrices();
	TestSculptBuilderObjects(1);
	TestSculptBuilderObjects(100);
	TestSculptBuilderObjects(1000);
	TestSculptBuilderRemove();
	TestSculptBuilderPick();
	TestSculptBuilderThread();
	TestSculptBuilderReport();

	TestStatistics();
}
