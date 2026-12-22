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
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptQueue.h"
#include "TestLib/Assert.h"
#include "SculptTestJobs.h"


#define TEST_SCULPT_QUEUE_JOBS	100


//////////////////////////////////////////////////////////////////////////
//
// pJob, for pObject's uiRevision'th change.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptJob> TestSculptQueueFor(Ptr<CSculptJob> pJob, Ptr<CSculptObject> pObject, size uiRevision, bool bCoarse = false)
{
	pJob->SetFor(pObject, uiRevision);
	pJob->mbCoarse = bCoarse;
	return pJob;
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for the queue's thread to have begun pJob: false if it hasn't in
// ten seconds.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptQueueBegun(Ptr<CSculptJob> pJob)
{
	int32	i;

	for (i = 0; (i < 10000) && (pJob->GetState() != SJS_Baking) && !pJob->IsBaked() && !pJob->IsDropped(); i++)
	{
		ThreadSleep(1);
	}
	return pJob->GetState() == SJS_Baking;
}


//////////////////////////////////////////////////////////////////////////
//
// Not started, a queue makes each job where it is asked, at once, in the
// main object system: no job waits.  A job stopped before is dropped
// there and then.  Nor does it start without the objects' locking.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptQueueAlone(void)
{
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CSculptQueue>	pQueue;
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptJob>		pAlone;
	Ptr<CSculptJob>		pJob;
	Ptr<CSculptJob>		pNewer;
	SLogConfig			sLogConfig;
	int64				iObjects;

	ORoot();  //Made by its first call, the root isn't the test's to count.
	iObjects = gcObjects.NumMemoryIndexes();
	pMaterial = MakeSolidMarble(LT_Persistent, 1);
	ORoot()->Add(pMaterial);
	pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
	ORoot()->Add(pQueue);
	pObject = OPMalloc<CSculptObject>();
	AssertFalse(pQueue->IsStarted());

	pAlone = TestSculptJobDescribed(pMaterial, 16.0f);
	AssertTrue(pAlone->Make(NULL));
	AssertTrue(pAlone->IsBaked());

	pJob = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 16.0f), pObject, 1);
	AssertInt(SJS_Described, pJob->GetState());
	pQueue->Ask(pJob);
	AssertTrue(pJob->IsBaked());
	AssertTrue(pJob->mpMesh->GetObjectsThisIn() == &gcObjects);
	AssertInt(pAlone->mpMesh->NumFaces(), pJob->mpMesh->NumFaces());
	AssertTrue(TestSculptJobSameImage(TestSculptJobImage(pAlone), TestSculptJobImage(pJob)));
	AssertTrue(TestSculptBaselineMeshHash(&pAlone->mpMesh) == TestSculptBaselineMeshHash(&pJob->mpMesh));
	AssertSize(0, pQueue->NumWaiting());

	//A newer for the same object is made too: nothing waited to be replaced.
	pNewer = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pObject, 2);
	pQueue->Ask(pNewer);
	AssertTrue(pNewer->IsBaked());
	AssertTrue(pJob->IsBaked());

	//Stopped before it's asked for: dropped.
	pJob = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 16.0f), pObject, 3);
	pJob->Stop();
	pQueue->Ask(pJob);
	AssertTrue(pJob->IsDropped());
	AssertTrue(pJob->mpMesh.IsNull());

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pQueue->Start());
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pQueue->IsStarted());

	pAlone = NULL;
	pJob = NULL;
	pNewer = NULL;
	pObject = NULL;
	pQueue = NULL;
	pMaterial = NULL;
	ORoot()->RemoveAll();
	AssertLong(iObjects, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// The queue's thread makes a job's mesh in an object system of its own
// (level 3 of CommonLibraries' StandardLib/ThreadSafetyPlan.txt) and the
// main one adopts it: the mesh, its material and its image are main
// objects, byte for byte what the job makes by hand on this thread.  So
// it is with the user's modifiers (the thread runs copies of its own),
// with bumps, meshed finer than MakeEditor's, and displaced.  A second
// Start is refused.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueMade(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptJob>		pAlone;
	Ptr<CSculptJob>		pAlone2;
	Ptr<CSculptJob>		pJob;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshModifier>	pCollapse;
	Ptr<CMaterial>		pBaked;
	SLogConfig			sLogConfig;
	int					iFaces;

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pQueue->Start());
	gcLogger.SetConfig(&sLogConfig);

	pAlone = TestSculptJobDescribed(pMaterial, 16.0f);
	pAlone->Make(NULL);
	pJob = TestSculptJobDescribed(pMaterial, 16.0f);
	pQueue->Ask(pJob);
	AssertTrue(TestSculptJobWait(pJob));
	AssertTrue(pJob->IsBaked());
	AssertTrue(pJob->mpMesh->GetObjectsThisIn() == &gcObjects);
	pBaked = pJob->mpMesh->mcMaterials.mapMaterials.Get(0);
	AssertTrue(pBaked->GetObjectsThisIn() == &gcObjects);
	AssertTrue(TestSculptJobImage(pJob)->GetObjectsThisIn() == &gcObjects);
	AssertInt(pAlone->mpMesh->NumFaces(), pJob->mpMesh->NumFaces());
	AssertTrue(TestSculptJobSameImage(TestSculptJobImage(pAlone), TestSculptJobImage(pJob)));
	AssertTrue(TestSculptBaselineMeshHash(&pAlone->mpMesh) == TestSculptBaselineMeshHash(&pJob->mpMesh));
	pBaked = NULL;

	//With a modifier of the user's: the thread runs a copy of its own, and makes the same mesh as this thread does.
	pEditor = CSculptJob::MakeEditor();
	pCollapse = TestSculptJobListed("CMeshEdgeCollapse", SCULPT_SPHERE_RADIUS);
	pCollapse->SetParameterValue(0, 0.1);
	pEditor->mcModifiers.InsertModifier(CSculptJob::UserModifierIndex(0), pCollapse);
	pJob = TestSculptJobDescribed(pMaterial, 16.0f);
	pJob->CopyModifiers(&pEditor);
	pQueue->Ask(pJob);
	AssertTrue(TestSculptJobWait(pJob));
	AssertTrue(pJob->IsBaked());
	AssertTrue(pJob->mpMesh->GetObjectsThisIn() == &gcObjects);
	AssertTrue(pJob->mpMesh->NumFaces() < pAlone->mpMesh->NumFaces());
	pAlone2 = TestSculptJobDescribed(pMaterial, 16.0f);
	pAlone2->CopyModifiers(&pEditor);
	pAlone2->Make(NULL);
	AssertTrue(TestSculptBaselineMeshHash(&pAlone2->mpMesh) == TestSculptBaselineMeshHash(&pJob->mpMesh));
	AssertTrue(pJob->mapModifiers.Get(0)->GetObjectsThisIn() == &gcObjects);
	pAlone2 = NULL;
	pCollapse = NULL;
	pEditor = NULL;

	//With bumps, the bump image is a main object too.
	pJob = TestSculptJobDescribed(pMaterial, 16.0f, 0.0f, SBN_Bumps);
	pQueue->Ask(pJob);
	AssertTrue(TestSculptJobWait(pJob));
	AssertTrue(pJob->IsBaked());
	AssertTrue(TestSculptJobImage(pJob, MI_Bump).IsNotNull());
	AssertTrue(TestSculptJobImage(pJob, MI_Bump)->GetObjectsThisIn() == &gcObjects);

	//Meshed finer than MakeEditor's: the meshing copied from a stack is the thread's, which meshes two spheres as this
	//thread does, with more faces.
	pEditor = CSculptJob::MakeEditor();
	CSculptJob::GetShapeEditor(&pEditor)->SetParameterValue(0, 0.025);
	pJob = TestSculptJobUnion(pMaterial);
	pAlone2 = TestSculptJobUnion(pMaterial);
	pAlone2->Make(NULL);
	iFaces = pAlone2->mpMesh->NumFaces();
	pJob->CopyMeshing(&pEditor);
	AssertFloat(0.025f, pJob->mfSmallest, 6);
	pQueue->Ask(pJob);
	AssertTrue(TestSculptJobWait(pJob));
	AssertTrue(pJob->IsBaked());
	AssertTrue(pJob->mpMesh->NumFaces() > iFaces);
	pAlone2 = TestSculptJobUnion(pMaterial);
	pAlone2->CopyMeshing(&pEditor);
	pAlone2->Make(NULL);
	AssertTrue(TestSculptBaselineMeshHash(&pAlone2->mpMesh) == TestSculptBaselineMeshHash(&pJob->mpMesh));
	pAlone2 = NULL;
	pEditor = NULL;

	//Displaced: the thread meshes the sphere moved by the bricks' height, as this thread does, and it isn't the sphere.
	pJob = TestSculptJobDisplaced(pBricks, 20.0f, 0.1f);
	pQueue->Ask(pJob);
	AssertTrue(TestSculptJobWait(pJob));
	AssertTrue(pJob->IsBaked());
	AssertTrue(pJob->mpMesh->GetObjectsThisIn() == &gcObjects);
	pAlone2 = TestSculptJobDisplaced(pBricks, 20.0f, 0.1f);
	pAlone2->Make(NULL);
	AssertTrue(TestSculptBaselineMeshHash(&pAlone2->mpMesh) == TestSculptBaselineMeshHash(&pJob->mpMesh));
	AssertTrue(TestSculptJobSameImage(TestSculptJobImage(pAlone2), TestSculptJobImage(pJob)));
	AssertTrue(pJob->mpMesh->NumFaces() != pAlone->mpMesh->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
// While a coarse job is made (one that nothing stops): a newer job for
// an object takes the waiting one's place, which is dropped, and leaves
// another object's waiting; a coarse job, asked last, is made before
// every whole one waiting; the whole ones are made in the order asked.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueOrder(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptObject>	pA;
	Ptr<CSculptObject>	pB;
	Ptr<CSculptObject>	pC;
	Ptr<CSculptObject>	pD;
	Ptr<CSculptJob>		apJobs[4];
	Ptr<CSculptJob>		pB1;
	size				auiOrder[4];
	size				uiMade;
	size				i;
	int32				iWait;

	pA = OPMalloc<CSculptObject>();
	pB = OPMalloc<CSculptObject>();
	pC = OPMalloc<CSculptObject>();
	pD = OPMalloc<CSculptObject>();
	apJobs[0] = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, 0.1f), pA, 1, true);
	pQueue->Ask(apJobs[0]);
	AssertTrue(TestSculptQueueBegun(apJobs[0]));

	pB1 = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pB, 1);
	pQueue->Ask(pB1);
	apJobs[2] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pC, 1);
	pQueue->Ask(apJobs[2]);
	apJobs[3] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pB, 2);
	pQueue->Ask(apJobs[3]);
	AssertTrue(pB1->IsDropped());
	AssertTrue(pB1->mpMesh.IsNull());
	AssertInt(SJS_Waiting, apJobs[2]->GetState());
	AssertInt(SJS_Waiting, apJobs[3]->GetState());
	apJobs[1] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pD, 1, true);
	pQueue->Ask(apJobs[1]);
	AssertSize(3, pQueue->NumWaiting());
	AssertFalse(apJobs[0]->IsStopped());  //Coarse: finished.

	//The order they're made in.
	uiMade = 0;
	for (iWait = 0; (iWait < 20000) && (uiMade < 4); iWait++)
	{
		for (i = 0; i < 4; i++)
		{
			if (apJobs[i].IsNotNull() && (apJobs[i]->IsBaked() || apJobs[i]->IsDropped()))
			{
				auiOrder[uiMade] = i;
				uiMade++;
				AssertTrue(apJobs[i]->IsBaked());
				apJobs[i] = NULL;
			}
		}
		ThreadSleep(1);
	}
	AssertSize(4, uiMade);
	for (i = 0; i < uiMade; i++)
	{
		AssertSize(i, auiOrder[i]);  //The coarse job being made, the coarse one waiting, then C's and B's in the order asked.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A whole job being made is stopped for a newer job for its object, in
// its meshing too: it's dropped in less than a quarter of the time it
// takes whole.  A coarse job for another object stops it too, and is
// made first; then it is made again, byte for byte what it is by hand.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueStopped(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptObject>	pA;
	Ptr<CSculptObject>	pB;
	Ptr<CSculptJob>		pAlone;
	Ptr<CSculptJob>		pSlow;
	Ptr<CSculptJob>		pNewer;
	Ptr<CSculptJob>		pCoarse;
	int64				iStart;
	int64				iWhole;
	int64				iStopped;
	size				uiRestarted;

	pA = OPMalloc<CSculptObject>();
	pB = OPMalloc<CSculptObject>();

	//Whole, by hand: a displaced shape at the page's smallest cell, seconds of meshing.
	pAlone = TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL);
	iStart = GetDebugMicroseconds();
	AssertTrue(pAlone->Make(NULL));
	iWhole = GetDebugMicroseconds() - iStart;

	//Stopped for a newer job of its object's, as it meshes.
	pSlow = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), pA, 1);
	pQueue->Ask(pSlow);
	AssertTrue(TestSculptQueueBegun(pSlow));
	ThreadSleep(20);
	pNewer = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pA, 2);
	iStart = GetDebugMicroseconds();
	pQueue->Ask(pNewer);
	AssertTrue(TestSculptJobWait(pSlow));
	iStopped = GetDebugMicroseconds() - iStart;
	AssertTrue(pSlow->IsDropped());
	AssertTrue(pSlow->mpMesh.IsNull());
	AssertTrue(iStopped < iWhole / 4);
	AssertTrue(TestSculptJobWait(pNewer));
	AssertTrue(pNewer->IsBaked());
	if (getenv("SCULPT_BAKE_REPORT") != NULL)
	{
		printf("A displaced job: %d ms whole, stopped in %d ms\n", (int)(iWhole / 1000), (int)(iStopped / 1000));
		fflush(stdout);
	}

	//Stopped for another object's coarse job, made after it.
	uiRestarted = pQueue->NumRestarted();
	pSlow = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), pA, 3);
	pQueue->Ask(pSlow);
	AssertTrue(TestSculptQueueBegun(pSlow));
	ThreadSleep(20);
	pCoarse = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pB, 1, true);
	pQueue->Ask(pCoarse);
	AssertTrue(TestSculptJobWait(pCoarse));
	AssertTrue(pCoarse->IsBaked());
	AssertFalse(pSlow->IsBaked());
	AssertFalse(pSlow->IsDropped());
	AssertTrue(TestSculptJobWait(pSlow));
	AssertTrue(pSlow->IsBaked());
	AssertSize(uiRestarted + 1, pQueue->NumRestarted());
	AssertTrue(TestSculptBaselineMeshHash(&pAlone->mpMesh) == TestSculptBaselineMeshHash(&pSlow->mpMesh));
	AssertTrue(TestSculptJobSameImage(TestSculptJobImage(pAlone), TestSculptJobImage(pSlow)));
}


//////////////////////////////////////////////////////////////////////////
//
// A hundred objects' jobs are all made, and no job for one object drops
// another's.  Let go of here, a job is the queue's to make: Stop waits
// for it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueHundred(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial)
{
	Ptr<CSculptJob>	apJobs[TEST_SCULPT_QUEUE_JOBS];
	Ptr<CSculptJob>	pJob;
	size			i;

	for (i = 0; i < TEST_SCULPT_QUEUE_JOBS; i++)
	{
		apJobs[i] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 4.0f), OPMalloc<CSculptObject>(), 1, (i % 3) == 0);
		pQueue->Ask(apJobs[i]);
	}
	for (i = 0; i < TEST_SCULPT_QUEUE_JOBS; i++)
	{
		AssertTrue(TestSculptJobWait(apJobs[i]));
		AssertTrue(apJobs[i]->IsBaked());
		AssertInt(apJobs[0]->mpMesh->NumFaces(), apJobs[i]->mpMesh->NumFaces());
	}
	for (i = 0; i < TEST_SCULPT_QUEUE_JOBS; i++)
	{
		apJobs[i] = NULL;
	}

	pJob = TestSculptJobDescribed(pMaterial, 16.0f);
	pQueue->Ask(pJob);
	pJob = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Stop drops the jobs waiting, and stops the one being made, coarse
// though it is.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueStop(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptJob>	pSlow;
	Ptr<CSculptJob>	apJobs[3];
	size			i;

	pSlow = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(pSlow);
	AssertTrue(TestSculptQueueBegun(pSlow));
	for (i = 0; i < 3; i++)
	{
		apJobs[i] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), OPMalloc<CSculptObject>(), 1);
		pQueue->Ask(apJobs[i]);
	}
	AssertSize(3, pQueue->NumWaiting());
	pQueue->Stop();
	AssertFalse(pQueue->IsStarted());
	AssertSize(0, pQueue->NumWaiting());
	AssertTrue(pSlow->IsDropped());
	for (i = 0; i < 3; i++)
	{
		AssertTrue(apJobs[i]->IsDropped());
		AssertTrue(apJobs[i]->mpMesh.IsNull());
		apJobs[i] = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A queue started, with the objects' locking on: what it makes, in what
// order, what it stops, and Stop.  No thread is told it did wrong, and
// nothing is left of the jobs, here or the queue's.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptQueueThread(void)
{
	CWorkerThreadJobs	cJobs;
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CSolidTexture>	pBricks;
	Ptr<CSculptQueue>	pQueue;
	size				uiThreadErrors;
	int64				iObjects;

	uiThreadErrors = ObjectsNumThreadErrors();
	iObjects = gcObjects.NumMemoryIndexes();
	pMaterial = MakeSolidMarble(LT_Persistent, 1);
	ORoot()->Add(pMaterial);
	pBricks = MakeSolidBricks(LT_Persistent, 1);
	ORoot()->Add(pBricks);
	pQueue = OTMalloc<CSculptQueue>(&cJobs);
	ORoot()->Add(pQueue);

	AssertTrue(ObjectsLocking(true));
	cJobs.Init(4);
	AssertTrue(pQueue->Start());
	AssertTrue(pQueue->IsStarted());

	TestSculptQueueMade(pQueue, pMaterial, pBricks);
	TestSculptQueueOrder(pQueue, pMaterial, pBricks);
	TestSculptQueueStopped(pQueue, pMaterial, pBricks);
	TestSculptQueueHundred(pQueue, pMaterial);
	pQueue->Stop();
	AssertTrue(pQueue->Start());  //Again, after a Stop.
	TestSculptQueueStop(pQueue, pMaterial, pBricks);

	cJobs.Kill();
	AssertSize(0, ObjectsNumThreads());
	ObjectsCollect();
	AssertTrue(ObjectsLocking(false));
	AssertSize(uiThreadErrors, ObjectsNumThreadErrors());

	pQueue = NULL;
	pMaterial = NULL;
	pBricks = NULL;
	ORoot()->RemoveAll();
	AssertLong(iObjects, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptQueue(void)
{
	BeginTests();
	ObjectsInit();

	TestSculptQueueAlone();
	TestSculptQueueThread();

	ObjectsDiscard();
	ObjectsKill(false);
	TestStatistics();
}
