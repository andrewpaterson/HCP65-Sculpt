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
#include "BaseLib/StdRandom.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshModifier.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptBuilder.h"
#include "SculptLib/SculptMeshBase.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptQueue.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptTestJobs.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_BUILDER_TEXELS		4.0f	//A unit, at the whole density: a thousand objects at Sculpt's 128 would be gigabytes.
#define TEST_SCULPT_BUILDER_SHARED		10		//Objects of each CSculptObject.
#define TEST_SCULPT_BUILDER_IN_VIEW		40		//Objects, half in view, of TestSculptBuilderInViewFirst.
#define TEST_SCULPT_BUILDER_DISPLACEMENT	1.0f	//The Output node's Displacement of the makers' report's displaced cases.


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
	int32					iPickedKept;  //The objects clicked on while the changed ones were being made,
	int32					iPickedMade;  //and once they were (TestSculptBuilderLook).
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
			pObject = OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(((i / TEST_SCULPT_BUILDER_SHARED) % 2) ? STS_Box : STS_Sphere), OPMalloc<CSculptModifiers>(),
						((i / TEST_SCULPT_BUILDER_SHARED) % 3 == 0) ? pPage->GetCurrent()->mpObject->GetMaterial() : pWood);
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

	pGraph = (pBuilt->mpObject->GetMaterial() == pPage->GetCurrent()->mpObject->GetMaterial()) ? pPage->GetNodes()->GetGraph() : pBuilt->mpObject->GetMaterial()->mpGraph;
	AssertTrue(pPage->GetPanel()->GetUnitLight(&sLight));
	pJob = OTMalloc<CSculptJob>(pBuilt->mpObject->mpBase->MakeShape(), pGraph->GetSurface(), TEST_SCULPT_BUILDER_TEXELS, pPage->GetPanel()->GetSamples(), pPage->GetPanel()->GetRelief(), &sLight, false, SBN_None);
	AssertTrue(pJob->Make(NULL));
	AssertFalse(pBuilt->mbCoarseShown);
	pOutput = pBuilt->mpEditor->GetOutput();
	AssertTrue(pOutput == pBuilt->mpMade->mpMesh);  //Given, not made by the stack.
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
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		TestSculptBuilderFill(pPage, iObjects);

		pBuilder = pPage->GetBuilder();
		AssertSize(iObjects, pPage->GetScene()->NumObjects());
		AssertSize(iObjects, pBuilder->NumPlaced());
		AssertSize(1 + ((iObjects - 1) + TEST_SCULPT_BUILDER_SHARED - 1) / TEST_SCULPT_BUILDER_SHARED, pBuilder->NumBuilt());
		AssertFalse(pPage->GetBuilder()->IsMaking());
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

		pPage->GetBaker()->BakeFine();
		AssertFalse(pPage->GetBuilder()->IsCoarse());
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
// goes from the builder with its last object, the current object's too.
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
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pBuilder = pPage->GetBuilder();

		pObject = OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Box), OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->GetMaterial());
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
		AssertTrue(pPage->RemoveObject(pPage->GetCurrent()));
		AssertSize(0, pBuilder->NumPlaced());
		AssertSize(0, pBuilder->NumBuilt());
		AssertSize(0, pBuilder->GetDrawn()->mapInstances.NumElements());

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
// Linked, an object stays where it is in the world, and moves with its
// parent from then; linked to the world it stays too.  Each is a step,
// undone and redone, the object where it was throughout.  A ring is
// refused, as is a link there already or to what isn't in the scene.  A
// parent a hundredth its size links as any other; one of no size leaves
// the position as it's typed.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderLink(void)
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
		Ptr<CSculptInstance>		pOutside;
		SDialogLook					sLook;
		SFloat32Vec3				sPosition;
		SFloat32Vec3				sRotation;
		SFloat32Vec3				sScale;
		SFloat4x4					sBefore;
		SFloat4x4					sAfter;
		size						uiDone;
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pBuilder = pPage->GetBuilder();

		pObject = OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Box), OPMalloc<CSculptModifiers>(), pPage->GetCurrentMaterial());
		for (i = 0; i < 3; i++)
		{
			apObjects[i] = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
			sPosition.Init(1.0f + i, 2.0f, -3.0f * i);
			sRotation.Init(0.2f * i, 0.5f, -0.3f);
			sScale.Init(1.5f + i, 1.5f + i, 1.5f + i);  //Uniform, so that there's no shear to lose.
			pPage->PlaceObject(apObjects[i], &sPosition, &sRotation, &sScale);
		}

		//Linked: where it was, hung from its parent.
		CSculptBuilder::WorldMatrix(&apObjects[1], &sBefore);
		uiDone = pPage->GetHistory()->NumDone();
		AssertTrue(pPage->Link(apObjects[1], apObjects[0]));
		AssertSize(uiDone + 1, pPage->GetHistory()->NumDone());
		AssertString("Link", pPage->GetHistory()->GetUndoName());
		AssertTrue(apObjects[1]->mpParent == apObjects[0]);
		AssertTrue(pBuilder->FindPlaced(apObjects[1])->GetConnection()->mpParent == pBuilder->FindPlaced(apObjects[0])->GetConnection());
		CSculptBuilder::WorldMatrix(&apObjects[1], &sAfter);
		AssertTrue(TestSculptBuilderNear(&sBefore, &sAfter, 1e-4f));
		AssertTrue(fabsf(apObjects[1]->msPosition.x - 2.0f) > 0.1f);  //From its parent, not the world.

		//Undone and redone.
		AssertTrue(pPage->Undo());
		AssertTrue(apObjects[1]->mpParent.IsNull());
		AssertFloat(2.0f, apObjects[1]->msPosition.x, 6);
		CSculptBuilder::WorldMatrix(&apObjects[1], &sAfter);
		AssertTrue(TestSculptBuilderNear(&sBefore, &sAfter, 1e-6f));
		AssertTrue(pPage->Redo());
		AssertTrue(apObjects[1]->mpParent == apObjects[0]);
		CSculptBuilder::WorldMatrix(&apObjects[1], &sAfter);
		AssertTrue(TestSculptBuilderNear(&sBefore, &sAfter, 1e-4f));

		//A ring, of one, two or three, a link there already, and what isn't the scene's: refused, nothing changed.
		AssertTrue(pPage->Link(apObjects[2], apObjects[1]));
		uiDone = pPage->GetHistory()->NumDone();
		pOutside = OPMalloc<CSculptInstance>("Outside", pObject, Ptr<CSculptInstance>());
		AssertFalse(pPage->Link(apObjects[0], apObjects[0]));
		AssertFalse(pPage->Link(apObjects[0], apObjects[1]));
		AssertFalse(pPage->Link(apObjects[0], apObjects[2]));
		AssertFalse(pPage->Link(apObjects[1], apObjects[0]));
		AssertFalse(pPage->Link(apObjects[0], Ptr<CSculptInstance>()));
		AssertFalse(pPage->Link(pOutside, apObjects[0]));
		AssertFalse(pPage->Link(apObjects[0], pOutside));
		AssertFalse(pPage->Link(Ptr<CSculptInstance>(), apObjects[0]));
		AssertSize(uiDone, pPage->GetHistory()->NumDone());
		AssertTrue(apObjects[0]->mpParent.IsNull());

		//The parent moved, its children go with it.
		sPosition.Init(11.0f, 2.0f, 0.0f);
		pPage->PlaceObject(apObjects[0], &sPosition, NULL, NULL);
		CSculptBuilder::WorldMatrix(&apObjects[1], &sAfter);
		AssertFloat(sBefore.pos.x + 10.0f, sAfter.pos.x, 3);
		AssertFloat(sBefore.pos.y, sAfter.pos.y, 3);

		//Linked to the world: where it was then.
		sBefore = sAfter;
		AssertTrue(pPage->Link(apObjects[1], Ptr<CSculptInstance>()));
		AssertString("Unlink", pPage->GetHistory()->GetUndoName());
		AssertTrue(apObjects[1]->mpParent.IsNull());
		CSculptBuilder::WorldMatrix(&apObjects[1], &sAfter);
		AssertTrue(TestSculptBuilderNear(&sBefore, &sAfter, 1e-3f));

		//A parent a hundredth its size.
		sScale.Init(0.01f, 0.01f, 0.01f);
		pPage->PlaceObject(apObjects[0], NULL, NULL, &sScale);
		AssertTrue(pPage->Link(apObjects[1], apObjects[0]));
		CSculptBuilder::WorldMatrix(&apObjects[1], &sAfter);
		AssertTrue(TestSculptBuilderNear(&sBefore, &sAfter, 1e-3f));
		AssertTrue(pPage->Link(apObjects[1], Ptr<CSculptInstance>()));

		//One of no size: linked, its place as it was typed.
		sScale.Init(0.0f, 0.0f, 0.0f);
		pPage->PlaceObject(apObjects[0], NULL, NULL, &sScale);
		sPosition = apObjects[1]->msPosition;
		AssertTrue(pPage->Link(apObjects[1], apObjects[0]));
		AssertTrue(apObjects[1]->mpParent == apObjects[0]);
		AssertFloat3(sPosition, &apObjects[1]->msPosition, 6);

		for (i = 0; i < 3; i++)
		{
			apObjects[i] = NULL;
		}
		pOutside = NULL;
		pObject = NULL;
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
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		pNear = pPage->AddObject("Near", OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Box), OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->GetMaterial()), Ptr<CSculptInstance>());
		sPosition.Init(0.0f, 0.0f, 3.0f);
		pPage->PlaceObject(pNear, &sPosition, NULL, NULL);
		SculptTestViewFront(pPage);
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
// What looks for the drawn meshes on the window's thread: a click all
// over the view, Zoom Extents, and the size a walk's step is of; then the
// view is put back.  How many of the clicks were on an object.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptBuilderLook(CSculptPage* pcPage)
{
	Ptr<CSceneCanvasDraw>	pDraw;
	SInt32Vec2				sSize;
	int32					iPicked;
	int32					x;
	int32					y;

	sSize = pcPage->GetView()->GetActualSize();
	iPicked = 0;
	for (y = 0; y < 8; y++)
	{
		for (x = 0; x < 8; x++)
		{
			iPicked += pcPage->PickObject(sSize.x * (2 * x + 1) / 16, sSize.y * (2 * y + 1) / 16).IsNotNull() ? 1 : 0;
		}
	}
	pDraw = pcPage->GetView()->GetDraw();
	pDraw->ZoomExtents();
	pDraw->Walk(pDraw->GetRadius() * 0.01f, 0.0f, 0.0f);
	pDraw->ResetView();
	return iPicked;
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
	if (pcPage->GetBuilder()->IsMaking() || pcPage->GetBuilder()->IsCoarse())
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
			pcPage->GetView()->GetDraw()->GetViewed()->KeepMesh(pBuilt->mpEditor);
		}
		pcPage->SetMaterial(MakeSolidRust(LT_Persistent, 3));
		pcPage->GetPanel()->SetBake(2, 0.5f, &pcPage->GetBake()->msLight);
		pcPage->PanelChanged();
		pObject = pcPage->GetScene()->GetObjectAt(1);
		sPosition.Init(-2.0f, 0.0f, 0.0f);
		pcPage->PlaceObject(pObject, &sPosition, NULL, NULL);
		pcPage->SetObjectFlags(pObject, !pObject->mbHidden, false, true, true);
		psTest->iChanged = iTick;
		psTest->iPickedKept = TestSculptBuilderLook(pcPage);  //While the queue makes the next.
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
	psTest->iPickedMade = TestSculptBuilderLook(pcPage);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// With a queue's thread, as the app has it, nothing on the window's
// thread asks a drawn editor for its output, which it would make there
// and then: a CTestSculptCounted in each drawn stack never runs while
// objects are changed, made again and drawn, clicked on, zoomed to and
// walked among.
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
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start());
		pPage->GetBaker()->SetQueue(pQueue);
		TestSculptBuilderFill(pPage, 100);
		sTest.pcPage = &pPage;
		giTestSculptCounted = 0;
		pWindow->SetContainer(pPage);
		pWindow->Show();
		AssertTrue(sTest.iChanged > 0);
		AssertTrue(sTest.bMade);
		AssertTrue(sTest.iPickedKept > 0);
		AssertTrue(sTest.iPickedMade > 0);
		AssertInt(0, giTestSculptCounted);
		AssertFalse(pPage->GetBuilder()->IsMaking());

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
	if (psTest->pcPage->GetBuilder()->IsMaking() || psTest->pcPage->GetBuilder()->IsCoarse())
	{
		ThreadSleep(1);
		return iTick < 100000 * TEST_SCULPT_WAIT_SCALE;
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
				pObject = OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Sphere), OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->GetMaterial());
			}
			pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
		}
		sPosition.Init(((i % 32) - 16) * 0.3f, (((i / 32) % 32) - 16) * 0.3f, -(float32)(i / 1024));
		pPage->PlaceObject(pInstance, &sPosition, NULL, &sScale);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for a queue's maker to have begun pJob: false if it hasn't in ten
// seconds (TEST_SCULPT_WAIT_SCALE times that under ThreadSanitizer).
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderBegun(Ptr<CSculptJob> pJob)
{
	int32	i;

	for (i = 0; (i < 10000 * TEST_SCULPT_WAIT_SCALE) && (pJob->GetState() != SJS_Baking) && !pJob->IsBaked() && !pJob->IsDropped(); i++)
	{
		ThreadSleep(1);
	}
	return pJob->GetState() == SJS_Baking;
}


//////////////////////////////////////////////////////////////////////////
//
// A page with no queue thread, of iObjects spheres in a grid, one
// CSculptObject each, made on this thread.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptPage> TestSculptBuilderGridPage(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, int32 iObjects)
{
	Ptr<CSculptPage>	pPage;

	pPage = SculptTestPage(pWindow, psLook, pFontColours, false);
	pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
	pWindow->SetContainer(pPage);
	pWindow->Layout();
	TestSculptBuilderGrid(pPage, iObjects, 1);
	return pPage;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the builder finds pBuilt in a view (FindInView).
//
//////////////////////////////////////////////////////////////////////////
bool TestSculptBuilderSees(Ptr<CSculptBuilder> pBuilder, Ptr<CSculptBuilt> pBuilt, STurntable* psView, int32 iWidth, int32 iHeight)
{
	pBuilder->FindInView(psView, iWidth, iHeight);
	return pBuilt->mbInView;
}


//////////////////////////////////////////////////////////////////////////
//
// FindInView, for a view looking along -z at the origin from 10 away, 0.9
// radians across 800 by 600 pixels: an object at the origin is in it, one
// behind the eye isn't, one off either side isn't, and up and down the
// view sees less far than across.  A base with no bounds known, and any
// view with no size, is taken to be in view.  An object hidden isn't in
// view, and is said to be all hidden.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderInView(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptBuilder>			pBuilder;
		Ptr<CSculptBuilt>			pBuilt;
		Ptr<CSculptInstance>		pInstance;
		SDialogLook					sLook;
		STurntable					sView;
		SFloat32Vec3				sPosition;
		SFloat32Vec3				sMinimum;

		pWindow = SculptTestWindow(pFactory, 800, 600, TestSculptBuilderNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptBuilderGridPage(pWindow, &sLook, pFontColours, 2);
		pBuilder = pPage->GetBuilder();
		pInstance = pPage->GetScene()->GetObjectAt(1);
		pBuilt = pBuilder->FindBuilt(pInstance->mpObject);
		AssertTrue(pBuilt->msBounds.sMinimum.x < pBuilt->msBounds.sMaximum.x);  //Known, from the job asked for.

		sView.Init();
		sView.fDistance = 10.0f;
		sView.fFOV = 0.9f;

		sPosition.Init(0.0f, 0.0f, 0.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(0.0f, 0.0f, 20.0f);  //Behind the eye, at 10.
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(30.0f, 0.0f, 0.0f);  //tan(0.45) * 10 is 4.8 across, each way.
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(-30.0f, 0.0f, 0.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(4.4f, 0.0f, 0.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(0.0f, 4.4f, 0.0f);  //Up, it sees 3.6 each way.
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 600, 800));  //Taller than wide.
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 0, 0));

		sMinimum = pBuilt->msBounds.sMinimum;
		pBuilt->msBounds.sMinimum.x = pBuilt->msBounds.sMaximum.x + 1.0f;
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		pBuilt->msBounds.sMinimum = sMinimum;
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));

		//A flat view sees as wide everywhere, behind its eye too.
		sView.SetKind(TTK_Front);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(4.4f, 0.0f, 500.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sPosition.Init(8.0f, 0.0f, -500.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sView.SetKind(TTK_Left);
		sView.sTarget.z = -500.0f;
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		sView.SetKind(TTK_Perspective);
		sView.fYaw = 0.0f;
		sView.fPitch = 0.0f;
		sView.sTarget.z = 0.0f;

		sPosition.Init(0.0f, 0.0f, 0.0f);
		pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
		AssertTrue(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		AssertFalse(pBuilt->mbAllHidden);
		pPage->SetObjectFlags(pInstance, true, false, true, true);
		AssertFalse(TestSculptBuilderSees(pBuilder, pBuilt, &sView, 800, 600));
		AssertTrue(pBuilt->mbAllHidden);

		pInstance = NULL;
		pBuilt = NULL;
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


//////////////////////////////////////////////////////////////////////////
//
// With one maker, busy with a coarse job of its own while the page asks
// for every object at once (SetQueue): those in view are begun before any
// out of it,
// and the status says how many are still to make, of how many.  Coarse
// jobs still waiting when the pause ends are shown before the whole ones,
// in the order the view has by then.  New drops the jobs still waiting.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderInViewFirst(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptQueue>			pQueue;
		Ptr<CSculptBuilder>			pBuilder;
		Ptr<CSculptBuilt>			pBuilt;
		Ptr<CSculptJob>				apJobs[TEST_SCULPT_BUILDER_IN_VIEW];
		Ptr<CSculptJob>				apCoarse[TEST_SCULPT_BUILDER_IN_VIEW];
		Ptr<CSculptJob>				pBusy;
		Ptr<CSolidTexture>			pBricks;
		bool						abInView[TEST_SCULPT_BUILDER_IN_VIEW];
		SDialogLook					sLook;
		STurntable					sView;
		STurntable					sWalked;
		SFloat4x4					sCamera;
		SFloat32Vec3				sPosition;
		CChars						szStatus;
		size						uiLastCoarse;
		size						uiFirstWhole;
		size						uiLastInView;
		size						uiFirstOut;
		size						uiThreadErrors;
		size						i;

		uiThreadErrors = ObjectsNumThreadErrors();
		pWindow = SculptTestWindow(pFactory, 800, 600, TestSculptBuilderNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptBuilderGridPage(pWindow, &sLook, pFontColours, TEST_SCULPT_BUILDER_IN_VIEW);
		pBuilder = pPage->GetBuilder();

		//Every other object behind the eye; the rest, the page's own among them, at what the view looks at.
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.World(&sCamera);
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			if ((i % 2) == 0)
			{
				sPosition.Init(sView.sTarget.x + i * 0.001f, sView.sTarget.y, sView.sTarget.z);
			}
			else
			{
				sPosition.Init(sCamera.pos.x + sCamera.z.x * 5.0f, sCamera.pos.y + sCamera.z.y * 5.0f, sCamera.pos.z + sCamera.z.z * 5.0f);
			}
			pPage->PlaceObject(pPage->GetScene()->GetObjectAt(i), &sPosition, NULL, NULL);
		}
		pBricks = MakeSolidBricks(LT_Persistent, 1);
		ORoot()->Add(pBricks);

		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start(1));
		pBusy = TestSculptJobDisplaced(pBricks, 20.0f, 0.1f);
		pBusy->mbCoarse = true;  //Nothing the page asks for stops it.
		pQueue->Ask(pBusy);
		AssertTrue(TestSculptBuilderBegun(pBusy));
		pPage->GetBaker()->SetQueue(pQueue);  //Every object asked for again, whole.
		AssertSize(TEST_SCULPT_BUILDER_IN_VIEW, pQueue->NumWaiting());
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			pBuilt = pBuilder->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject);
			abInView[i] = TestSculptBuilderSees(pBuilder, pBuilt, &sView, pPage->GetView()->GetActualSize().x, pPage->GetView()->GetActualSize().y);
			AssertTrue(abInView[i] == ((i % 2) == 0));
			apJobs[i] = pBuilt->mpAsked;
			AssertTrue(apJobs[i].IsNotNull());
			AssertInt(abInView[i] ? SCULPT_JOB_IN_VIEW + ((i == 0) ? SCULPT_JOB_CURRENT : 0) : 0, apJobs[i]->miPriority);
		}
		szStatus.Init();
		pPage->MakeStatus(&szStatus);
		AssertTrue(szStatus.Contains(", making "));
		AssertTrue(szStatus.EndsWith(", making 40 of 40"));
		szStatus.Kill();

		uiLastInView = 0;
		uiFirstOut = (size)-1;
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			AssertTrue(TestSculptJobWait(apJobs[i]));
			AssertTrue(apJobs[i]->IsBaked());
			if (abInView[i])
			{
				uiLastInView = (apJobs[i]->muiBegun > uiLastInView) ? apJobs[i]->muiBegun : uiLastInView;
			}
			else
			{
				uiFirstOut = (apJobs[i]->muiBegun < uiFirstOut) ? apJobs[i]->muiBegun : uiFirstOut;
			}
		}
		AssertTrue(uiLastInView < uiFirstOut);
		AssertTrue(pBuilder->ShowMade(true));
		AssertFalse(pPage->GetBuilder()->IsMaking());
		szStatus.Init();
		pPage->MakeStatus(&szStatus);
		AssertFalse(szStatus.Contains(", making "));
		szStatus.Kill();

		//Changed, and the pause ends while every coarse job still waits: each is left waiting, before its whole one.
		AssertTrue(TestSculptJobWait(pBusy));
		pBusy = TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL);
		pBusy->mbCoarse = true;
		pQueue->Ask(pBusy);
		AssertTrue(TestSculptBuilderBegun(pBusy));
		pPage->PanelChanged();
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			apCoarse[i] = pBuilder->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject)->mpAsked;
		}
		pPage->GetBaker()->BakeFine();
		AssertSize(TEST_SCULPT_BUILDER_IN_VIEW * 2, pQueue->NumWaiting());
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			apJobs[i] = pBuilder->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject)->mpAsked;
			AssertTrue(apCoarse[i]->mbCoarse);
			AssertInt(SJS_Waiting, apCoarse[i]->GetState());
			AssertFalse(apJobs[i]->mbCoarse);
			AssertInt(SJS_Waiting, apJobs[i]->GetState());
		}

		//Changed again: both are out of date.
		pPage->PanelChanged();
		AssertSize(TEST_SCULPT_BUILDER_IN_VIEW, pQueue->NumWaiting());
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			AssertTrue(apCoarse[i]->IsDropped());
			AssertTrue(apJobs[i]->IsDropped());
			apCoarse[i] = pBuilder->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject)->mpAsked;
		}
		pPage->GetBaker()->BakeFine();

		//The view moves: the priorities of both follow it.
		sWalked = sView;
		sWalked.Walk(1000.0f, 0.0f, 0.0f);
		pPage->GetView()->GetDraw()->SetView(&sWalked);
		pPage->GetBaker()->ShowBaked();
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			apJobs[i] = pBuilder->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject)->mpAsked;
			AssertInt((i == 0) ? SCULPT_JOB_CURRENT : 0, apCoarse[i]->miPriority);
			AssertInt((i == 0) ? SCULPT_JOB_CURRENT : 0, apJobs[i]->miPriority);
		}
		pPage->GetView()->GetDraw()->SetView(&sView);
		pPage->GetBaker()->ShowBaked();

		//Every change is shown coarsely, then whole.
		pBusy->Stop();
		uiLastCoarse = 0;
		uiFirstWhole = (size)-1;
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			AssertInt((abInView[i] ? SCULPT_JOB_IN_VIEW : 0) + ((i == 0) ? SCULPT_JOB_CURRENT : 0), apCoarse[i]->miPriority);
			AssertTrue(TestSculptJobWait(apJobs[i]));
			AssertTrue(apCoarse[i]->IsBaked());
			AssertTrue(apJobs[i]->IsBaked());
			uiLastCoarse = (apCoarse[i]->muiBegun > uiLastCoarse) ? apCoarse[i]->muiBegun : uiLastCoarse;
			uiFirstWhole = (apJobs[i]->muiBegun < uiFirstWhole) ? apJobs[i]->muiBegun : uiFirstWhole;
			apCoarse[i] = NULL;
		}
		AssertTrue(uiLastCoarse < uiFirstWhole);
		AssertTrue(pBuilder->ShowMade(true));
		AssertFalse(pPage->GetBuilder()->IsMaking());
		for (i = 0; i < pBuilder->NumBuilt(); i++)
		{
			AssertFalse(pBuilder->GetBuilt(i)->mbCoarseShown);
			AssertTrue(pBuilder->GetBuilt(i)->mpBefore.IsNull());
		}

		//New drops what waits.
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			apJobs[i] = NULL;
		}
		AssertTrue(TestSculptJobWait(pBusy));
		pBusy = TestSculptJobDisplaced(pBricks, 20.0f, 0.1f);
		pBusy->mbCoarse = true;
		pQueue->Ask(pBusy);
		AssertTrue(TestSculptBuilderBegun(pBusy));
		pPage->PanelChanged();  //Every object asked for coarsely.
		AssertSize(TEST_SCULPT_BUILDER_IN_VIEW, pQueue->NumWaiting());
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			apJobs[i] = pBuilder->FindBuilt(pPage->GetScene()->GetObjectAt(i)->mpObject)->mpAsked;
			AssertTrue(apJobs[i].IsNotNull());
		}
		SculptTestNewScene(pPage, 0);
		AssertTrue(TestSculptJobWait(pBusy));
		for (i = 0; i < TEST_SCULPT_BUILDER_IN_VIEW; i++)
		{
			AssertTrue(apJobs[i]->IsDropped());
			apJobs[i] = NULL;
		}
		AssertTrue(pBusy->IsDropped());  //Stopped, being made, as a job of the scene that was.
		pBusy = NULL;
		pBricks = NULL;

		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
		pBuilt = NULL;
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


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_BUILDER_REPORT set, prints for 1, 100 and 1,000 objects,
// of one CSculptObject and of one each, drawn by the rasteriser and by
// Vulkan (where there's a device for it): the time to add and place them,
// two steps each, and then to make them on this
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
		printf("Drawn by    Objects  CSculptObjects  Added ms  Made ms  Frame ms  Longest ms  Image bytes  Corners\n");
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
					float						fAdded;
					float						fMade;
					lsize						uiImageBytes;
					lsize						uiCorners;
					size						i;

					memset(&sTest, 0, sizeof(sTest));
					pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderFramesTick, &sTest);
					AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
					pPage = SculptTestPage(pWindow, &sLook, pFontColours, uiRenderer == 1);
					SculptTestOneView(pPage);
					pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
					pWindow->SetContainer(pPage);
					pWindow->Layout();
					pBuilder = pPage->GetBuilder();

					cTimer.Init();
					TestSculptBuilderGrid(pPage, aiCounts[k], (uiShared == 0) ? aiCounts[k] : 1);
					cTimer.Update();
					fAdded = cTimer.GetUpdateTimeInSeconds();
					pPage->GetBaker()->BakeFine();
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
						printf("%-11s %-8d %-15d %-9.0f %-8.0f %-9.1f %-11.1f %-12lld %lld\n", (uiRenderer == 1) ? "Vulkan" : "rasteriser", aiCounts[k], (int32)pBuilder->NumBuilt(), fAdded * 1000.0f, fMade * 1000.0f,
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
// iLeaves leaf shaped pairs of faces, each fSize long, turned every way
// and spread through a ball of fRadius, as a tree's crown is: faces that
// share no corner with another leaf's and hide one another.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestSculptBuilderLeaves(int32 iLeaves, float32 fRadius, float32 fSize)
{
	Ptr<CMesh>		pMesh;
	CRandom			cRandom;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	asCorners[4];
	float32			afTurn[6];
	int32			i;
	int32			j;
	int32			iFirst;

	pMesh = OPMalloc<CMesh>();
	cRandom.Init(7);
	for (i = 0; i < iLeaves; i++)
	{
		do
		{
			for (j = 0; j < 6; j++)
			{
				afTurn[j] = cRandom.Next(-1000, 1000) / 1000.0f;
			}
			sCentre.Init(afTurn[0], afTurn[1], afTurn[2]);
		}
		while (sCentre.x * sCentre.x + sCentre.y * sCentre.y + sCentre.z * sCentre.z > 1.0f);
		sAlong.Init(afTurn[3], afTurn[4], afTurn[5] + 1.5f);
		sAlong.Normalize();
		sAcross.Init(sAlong.y + 0.01f, -sAlong.x, 0.3f);
		sAcross.Normalize();
		for (j = 0; j < 4; j++)
		{
			asCorners[j].x = sCentre.x * fRadius + ((j == 0) ? -0.5f : ((j == 2) ? 0.5f : 0.0f)) * fSize * sAlong.x + ((j == 1) ? 0.25f : ((j == 3) ? -0.25f : 0.0f)) * fSize * sAcross.x;
			asCorners[j].y = sCentre.y * fRadius + ((j == 0) ? -0.5f : ((j == 2) ? 0.5f : 0.0f)) * fSize * sAlong.y + ((j == 1) ? 0.25f : ((j == 3) ? -0.25f : 0.0f)) * fSize * sAcross.y;
			asCorners[j].z = sCentre.z * fRadius + ((j == 0) ? -0.5f : ((j == 2) ? 0.5f : 0.0f)) * fSize * sAlong.z + ((j == 1) ? 0.25f : ((j == 3) ? -0.25f : 0.0f)) * fSize * sAcross.z;
		}
		iFirst = pMesh->NumCorners();
		for (j = 0; j < 4; j++)
		{
			pMesh->AddCorner(&asCorners[j]);
		}
		pMesh->AddFace(iFirst, iFirst + 1, iFirst + 2);
		pMesh->AddFace(iFirst, iFirst + 2, iFirst + 3);
	}
	cRandom.Kill();
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_TRIANGLES_REPORT set, prints the view's frame, on average
// and at the longest, of twenty, with so many triangles of leaves in it:
// all in one object's mesh, and in a hundred objects of a mesh with a
// hundredth of them; drawn by the rasteriser and by Vulkan.  It's what a
// tree's leaves are judged against.  SCULPT_TRIANGLES_CASE is one of the
// four alone, 0 to 3.  Without the report, a few in one object.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderTrianglesReport(void)
{
	int32	aiTriangles[5] = { 10000, 100000, 300000, 1000000, 3000000 };
	bool	bReport;
	int32	iCase;
	size	uiRenderer;
	size	uiMany;
	size	k;

	iCase = (getenv("SCULPT_TRIANGLES_CASE") != NULL) ? atoi(getenv("SCULPT_TRIANGLES_CASE")) : -1;
	bReport = getenv("SCULPT_TRIANGLES_REPORT") != NULL;
	if (bReport)
	{
		printf("Drawn by    Triangles  Objects  Made ms  Frame ms  Longest ms\n");
	}
	for (uiRenderer = 0; uiRenderer < (bReport ? 2u : 1u); uiRenderer++)
	{
		for (uiMany = 0; uiMany < (bReport ? 2u : 1u); uiMany++)
		{
			for (k = 0; k < (bReport ? 5u : 1u); k++)
			{
				if ((iCase >= 0) && (iCase != (int32)(uiRenderer * 2 + uiMany)))
				{
					continue;
				}
				ObjectsInit();
				{
					Ptr<CWinRefWindowFactory>	pFactory;
					Ptr<CWindow>				pWindow;
					Ptr<CFontColours>			pFontColours;
					Ptr<CWindowTheme>			pTheme;
					Ptr<CSculptPage>			pPage;
					Ptr<CSculptObject>			pObject;
					Ptr<CSculptInstance>		pInstance;
					Ptr<CMesh>					pLeaves;
					SDialogLook					sLook;
					STestSculptBuilderFrames	sTest;
					SFloat32Vec3				sPosition;
					CTimer						cTimer;
					float						fMade;
					int32						iObjects;
					int32						i;

					memset(&sTest, 0, sizeof(sTest));
					pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderFramesTick, &sTest);
					AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
					pPage = SculptTestPage(pWindow, &sLook, pFontColours, uiRenderer == 1);
					SculptTestOneView(pPage);
					pPage->SetTexelsPerUnit(TEST_SCULPT_BUILDER_TEXELS);
					SculptTestNewScene(pPage, 0);
					AssertTrue(pPage->RemoveObject(pPage->GetCurrent()));  //Only the leaves are drawn.
					pWindow->SetContainer(pPage);
					pWindow->Layout();

					iObjects = (uiMany == 0) ? 1 : 100;
					pLeaves = TestSculptBuilderLeaves(aiTriangles[k] / (iObjects * 2), (uiMany == 0) ? 1.0f : 0.2f, (uiMany == 0) ? 0.05f : 0.02f);
					cTimer.Init();
					pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptMeshBase>(pLeaves, Ptr<CShape>()), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
					for (i = 0; i < iObjects; i++)
					{
						pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
						if (uiMany == 1)
						{
							sPosition.Init(((i % 10) - 4.5f) * 0.25f, ((i / 10) - 4.5f) * 0.2f, 0.0f);
							pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
						}
					}
					pPage->GetBaker()->BakeFine();
					cTimer.Update();
					fMade = cTimer.GetUpdateTimeInSeconds();
					cTimer.Kill();
					AssertSize(iObjects, pPage->GetBuilder()->NumPlaced());

					sTest.pcPage = &pPage;
					pWindow->Show();
					AssertInt(20, sTest.iFrames);
					if (bReport)
					{
						printf("%-11s %-10d %-8d %-8.0f %-9.1f %.1f\n", (uiRenderer == 1) ? "Vulkan" : "rasteriser", aiTriangles[k], iObjects, fMade * 1000.0f, sTest.iTotal / (sTest.iFrames * 1000.0f), sTest.iLongest / 1000.0f);
						fflush(stdout);
					}

					pLeaves = NULL;
					pInstance = NULL;
					pObject = NULL;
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


//What the makers' report's tick works on.
struct STestSculptBuilderMakers
{
	CSculptPage*	pcPage;  //Held by the test.
	CWindow*		pcWindow;
	int32			iPhase;  //0 the scene being filled; 1 coarse; 2 whole; 3 done.
	int64			iStarted;  //When the phase began, in microseconds.
	int64			iTicked;  //When the last tick was.
	int64			aiMade[2];  //Microseconds to make every object, coarse and whole.
	int64			aiLongest[2];  //The longest frame meanwhile.
};


//////////////////////////////////////////////////////////////////////////
//
// Once the scene is filled, every object is asked for coarsely alone
// (the whole bake posted is cancelled) and timed until it is all shown;
// then whole.  Each tick draws the view again and times the frame.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBuilderMakersTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptBuilderMakers*	psTest;
	CSculptPage*				pcPage;
	int64						iNow;
	int32						iMeasured;

	psTest = (STestSculptBuilderMakers*)pvData;
	pcPage = psTest->pcPage;
	iNow = GetDebugMicroseconds();
	iMeasured = psTest->iPhase - 1;
	if ((iMeasured >= 0) && (iMeasured < 2) && (psTest->iTicked != 0))
	{
		if (iNow - psTest->iTicked > psTest->aiLongest[iMeasured])
		{
			psTest->aiLongest[iMeasured] = iNow - psTest->iTicked;
		}
	}
	psTest->iTicked = iNow;
	pcPage->GetView()->GetDraw()->SceneChanged(NULL);
	if (iNow - psTest->iStarted > 1200000000LL)
	{
		return false;  //Twenty minutes: it never finished, and aiMade says so.
	}

	if (pcPage->GetBuilder()->IsMaking() || ((psTest->iPhase == 0) && pcPage->GetBuilder()->IsCoarse()))
	{
		return true;
	}
	if (psTest->iPhase == 0)
	{
		psTest->iPhase = 1;
		psTest->iStarted = GetDebugMicroseconds();
		pcPage->PanelChanged();
		psTest->pcWindow->CancelPosted(pcPage);
		pcPage->GetBaker()->ShowBaked();
	}
	else if (psTest->iPhase == 1)
	{
		psTest->aiMade[0] = iNow - psTest->iStarted;
		psTest->iPhase = 2;
		psTest->iStarted = GetDebugMicroseconds();
		pcPage->GetBaker()->BakeFine();
	}
	else
	{
		psTest->aiMade[1] = iNow - psTest->iStarted;
		psTest->iPhase = 3;
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// iObjects spheres, one CSculptObject each, of uiMaterial displaced by
// fDisplacement, made with uiMakers makers sharing pcJobs: every object
// made coarse, and the time it took; then whole; and the longest frame
// meanwhile.  fTexelsPerUnit is the density; 0 is the page's own.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBuilderMakersCase(CJobs* pcJobs, int32 iObjects, size uiMakers, size uiMaterial, float32 fDisplacement, float32 fTexelsPerUnit, STestSculptBuilderMakers* psTest)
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
		size						uiThreadErrors;

		memset(psTest, 0, sizeof(STestSculptBuilderMakers));
		uiThreadErrors = ObjectsNumThreadErrors();
		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptBuilderMakersTick, psTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		if (fTexelsPerUnit != 0.0f)
		{
			pPage->SetTexelsPerUnit(fTexelsPerUnit);
		}
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>(pcJobs);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start(uiMakers));
		pPage->GetBaker()->GetQueue()->SetJobs(pcJobs);
		pPage->GetBaker()->SetQueue(pQueue);
		pPage->SetMaterial(MakeStartingMaterial(LT_Persistent, uiMaterial, SCULPT_MATERIAL_SEED), fDisplacement);
		TestSculptBuilderGrid(pPage, iObjects, 1);

		psTest->pcPage = &pPage;
		psTest->pcWindow = &pWindow;
		psTest->iStarted = GetDebugMicroseconds();
		pWindow->Show();
		AssertInt(3, psTest->iPhase);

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


//////////////////////////////////////////////////////////////////////////
//
// With SCULPT_MAKERS_REPORT set, prints the time to make 1, 100 and
// 1,000 CSculptObjects, coarse and whole, with 1, 2, 4, 8 and 15
// makers, at TEST_SCULPT_BUILDER_TEXELS, and the window's longest frame
// meanwhile; then, with SCULPT_QUEUE_MAKERS makers at the page's own
// density, the time until 100 objects are all there, coarse and whole,
// with each of the six materials, plain and displaced.
// SCULPT_MAKERS_CASE=objects,makers prints one case, for a profiler.
// Without either, one case: 10 objects with 2 makers.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBuilderMakersReport(void)
{
	CWorkerThreadJobs			cJobs;
	STestSculptBuilderMakers	sTest;
	int32						aiCounts[3] = { 1, 100, 1000 };
	size						auiMakers[5] = { 1, 2, 4, 8, 15 };
	size						uiCount;
	size						uiMakers;
	size						uiMaterial;
	size						uiDisplaced;
	int							iObjects;
	int							iMakers;

	cJobs.Init(NumSculptBakeThreads());
	if (getenv("SCULPT_MAKERS_CASE") != NULL)
	{
		iObjects = 0;
		iMakers = 0;
		sscanf(getenv("SCULPT_MAKERS_CASE"), "%d,%d", &iObjects, &iMakers);
		TestSculptBuilderMakersCase(&cJobs, iObjects, (size)iMakers, 0, 0.0f, TEST_SCULPT_BUILDER_TEXELS, &sTest);
		printf("%d objects, %d makers: coarse %.0f ms, longest frame %.1f ms; whole %.0f ms, longest frame %.1f ms\n", iObjects, iMakers, sTest.aiMade[0] / 1000.0f,
				sTest.aiLongest[0] / 1000.0f, sTest.aiMade[1] / 1000.0f, sTest.aiLongest[1] / 1000.0f);
		cJobs.Kill();
		return;
	}
	if (getenv("SCULPT_MAKERS_REPORT") == NULL)
	{
		TestSculptBuilderMakersCase(&cJobs, 10, 2, 0, 0.0f, TEST_SCULPT_BUILDER_TEXELS, &sTest);
		AssertTrue(sTest.aiMade[1] > 0);
		cJobs.Kill();
		return;
	}

	printf("Objects  Makers  Coarse ms  Longest ms  Whole ms  Longest ms\n");
	for (uiCount = 0; uiCount < 3; uiCount++)
	{
		for (uiMakers = 0; uiMakers < 5; uiMakers++)
		{
			TestSculptBuilderMakersCase(&cJobs, aiCounts[uiCount], auiMakers[uiMakers], 0, 0.0f, TEST_SCULPT_BUILDER_TEXELS, &sTest);
			printf("%-8d %-7d %-10.0f %-11.1f %-9.0f %.1f\n", aiCounts[uiCount], (int32)auiMakers[uiMakers], sTest.aiMade[0] / 1000.0f, sTest.aiLongest[0] / 1000.0f,
					sTest.aiMade[1] / 1000.0f, sTest.aiLongest[1] / 1000.0f);
			fflush(stdout);
		}
	}

	printf("\n100 objects, %d makers, %.0f texels a unit\nMaterial       Displaced  Coarse ms  Longest ms  Whole ms  Longest ms\n", SCULPT_QUEUE_MAKERS, SCULPT_TEXELS_PER_UNIT);
	for (uiMaterial = 0; uiMaterial < NumStartingMaterials(); uiMaterial++)
	{
		for (uiDisplaced = 0; uiDisplaced < 2; uiDisplaced++)
		{
			TestSculptBuilderMakersCase(&cJobs, 100, SCULPT_QUEUE_MAKERS, uiMaterial, (uiDisplaced == 0) ? 0.0f : TEST_SCULPT_BUILDER_DISPLACEMENT, 0.0f, &sTest);
			printf("%-14s %-10s %-10.0f %-11.1f %-9.0f %.1f\n", GetStartingMaterialName(uiMaterial), (uiDisplaced == 0) ? "no" : "yes", sTest.aiMade[0] / 1000.0f, sTest.aiLongest[0] / 1000.0f,
					sTest.aiMade[1] / 1000.0f, sTest.aiLongest[1] / 1000.0f);
			fflush(stdout);
		}
	}
	cJobs.Kill();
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
	TestSculptBuilderLink();
	TestSculptBuilderPick();
	TestSculptBuilderThread();
	TestSculptBuilderInView();
	TestSculptBuilderInViewFirst();
	TestSculptBuilderReport();
	TestSculptBuilderTrianglesReport();
	TestSculptBuilderMakersReport();

	TestStatistics();
}
