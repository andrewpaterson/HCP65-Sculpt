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
#include "BaseLib/Jobs.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ThreadLib/AtomicInt.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptQueue.h"
#include "TestLib/Assert.h"
#include "SculptTestJobs.h"


#define TEST_SCULPT_QUEUE_JOBS			100
#define TEST_SCULPT_QUEUE_MAKER_JOBS	24	//For each number of makers.


//Counts the jobs given to another CJobs.
class CTestSculptCountedJobs : public CJobs
{
public:
	CJobs*		mpcJobs;
	CAtomicInt	miGiven;

	void	Init(CJobs* pcJobs) { mpcJobs = pcJobs; miGiven.Set(0); }

	void	Run(JobFunction fJob, void* pvData) override { miGiven.Increment(); mpcJobs->Run(fJob, pvData); }
	void	Wait(void) override { mpcJobs->Wait(); }
	int		NumThreads(void) override { return mpcJobs->NumThreads(); }
};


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
// (StandardLib's level 3) and the main one adopts it: the mesh, its
// material and its image are main objects, byte for byte what the job
// makes by hand on this thread.  So it is with the user's modifiers
// (the thread runs copies of its own), with bumps, meshed finer than
// MakeEditor's, and displaced.  A second Start is refused.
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
	pEditor = CSculptStack::MakeEditor();
	pCollapse = TestSculptJobListed("CMeshEdgeCollapse", 1.0f);
	pCollapse->SetParameterValue(0, 0.1);
	pEditor->mcModifiers.InsertModifier(CSculptStack::UserModifierIndex(0), pCollapse);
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
	pEditor = CSculptStack::MakeEditor();
	CSculptStack::GetShapeEditor(&pEditor)->SetParameterValue(0, 0.025);
	pJob = TestSculptJobUnion(pMaterial);
	pAlone2 = TestSculptJobUnion(pMaterial);
	pAlone2->Make(NULL);
	iFaces = pAlone2->mpMesh->NumFaces();
	pJob->CopyMeshing(&pEditor);
	AssertFloat(0.025f, pJob->msMeshing.fSmallest, 6);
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
	size				i;

	pA = OPMalloc<CSculptObject>();
	pB = OPMalloc<CSculptObject>();
	pC = OPMalloc<CSculptObject>();
	pD = OPMalloc<CSculptObject>();
	apJobs[0] = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, 0.1f), pA, 1, true);
	pQueue->Ask(apJobs[0]);
	AssertTrue(TestSculptJobBegun(apJobs[0]));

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

	//The order they're made in: the coarse job being made, the coarse one waiting, then C's and B's in the order asked.
	for (i = 0; i < 4; i++)
	{
		AssertTrue(TestSculptJobWait(apJobs[i]));
		AssertTrue(apJobs[i]->IsBaked());
	}
	for (i = 1; i < 4; i++)
	{
		AssertTrue(apJobs[i - 1]->muiBegun < apJobs[i]->muiBegun);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While a coarse job of seconds is made, stopped at the end: a whole job
// given the coarse one of the same change leaves that waiting, to be made
// before it.  Another change, coarse or whole, drops what waited, and what
// waits for another object is left.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueBefore(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptObject>	pA;
	Ptr<CSculptObject>	pB;
	Ptr<CSculptJob>		pBusy;
	Ptr<CSculptJob>		apCoarse[2];
	Ptr<CSculptJob>		apWhole[2];
	Ptr<CSculptJob>		pOther;
	Ptr<CSculptJob>		pLast;

	pA = OPMalloc<CSculptObject>();
	pB = OPMalloc<CSculptObject>();
	pBusy = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(pBusy);
	AssertTrue(TestSculptJobBegun(pBusy));

	pOther = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pB, 1);
	pQueue->Ask(pOther);
	apCoarse[0] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 4.0f), pA, 1, true);
	pQueue->Ask(apCoarse[0]);
	apWhole[0] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pA, 2);
	pQueue->Ask(apWhole[0], apCoarse[0]);
	AssertInt(SJS_Waiting, apCoarse[0]->GetState());
	AssertInt(SJS_Waiting, apWhole[0]->GetState());
	AssertSize(3, pQueue->NumWaiting());

	//Changed again.
	apCoarse[1] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 4.0f), pA, 3, true);
	pQueue->Ask(apCoarse[1]);
	AssertTrue(apCoarse[0]->IsDropped());
	AssertTrue(apWhole[0]->IsDropped());
	AssertInt(SJS_Waiting, pOther->GetState());
	AssertSize(2, pQueue->NumWaiting());
	apWhole[1] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pA, 4);
	pQueue->Ask(apWhole[1], apCoarse[1]);
	AssertSize(3, pQueue->NumWaiting());

	pBusy->Stop();
	AssertTrue(TestSculptJobWait(apWhole[1]));
	AssertTrue(apWhole[1]->IsBaked());
	AssertTrue(apCoarse[1]->IsBaked());
	AssertTrue(apCoarse[1]->muiBegun < apWhole[1]->muiBegun);
	AssertTrue(apCoarse[1]->muiBegun < pOther->muiBegun);
	AssertTrue(TestSculptJobWait(pOther));

	//A whole one that isn't told of the coarse one, as what it shows is another change.
	pBusy = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(pBusy);
	AssertTrue(TestSculptJobBegun(pBusy));
	apCoarse[0] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 4.0f), pA, 5, true);
	pQueue->Ask(apCoarse[0]);
	pLast = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pA, 6);
	pQueue->Ask(pLast);
	AssertTrue(apCoarse[0]->IsDropped());
	AssertSize(1, pQueue->NumWaiting());
	pBusy->Stop();
	AssertTrue(TestSculptJobWait(pLast));
	AssertTrue(pLast->IsBaked());
}


//////////////////////////////////////////////////////////////////////////
//
// A job for pObject that reads what pRead makes.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptJob> TestSculptQueueReader(Ptr<CSolidTexture> pMaterial, Ptr<CSculptObject> pObject, Ptr<CSculptJob> pRead)
{
	Ptr<CSculptJob>	pJob;
	SFloat4x4		sPlace;

	sPlace.Identity();
	pJob = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pObject, 1);
	pJob->mapRead.Add(OTMalloc<CSculptRead>(pRead, 0, &sPlace));
	return pJob;
}


//////////////////////////////////////////////////////////////////////////
//
// Three jobs, each reading what the one before it makes, and the first of
// them what a job replaced while it waits would have: all three are
// dropped once the maker looks, with nothing more asked for to wake it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueReadDropped(Ptr<CSculptQueue> pQueue, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptJob>		pBusy;
	Ptr<CSculptJob>		pReplaced;
	Ptr<CSculptJob>		pNewer;
	Ptr<CSculptJob>		apReader[3];
	int					i;

	pBusy = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(pBusy);
	AssertTrue(TestSculptJobBegun(pBusy));

	pObject = OPMalloc<CSculptObject>();
	pReplaced = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pObject, 1);
	pQueue->Ask(pReplaced);
	for (i = 0; i < 3; i++)
	{
		apReader[i] = TestSculptQueueReader(pMaterial, OPMalloc<CSculptObject>(), (i == 0) ? pReplaced : apReader[i - 1]);
		pQueue->Ask(apReader[i]);
	}
	pNewer = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pObject, 2);
	pQueue->Ask(pNewer);
	AssertTrue(pReplaced->IsDropped());
	AssertSize(4, pQueue->NumWaiting());

	pBusy->Stop();
	AssertTrue(TestSculptJobWait(pNewer));
	AssertTrue(pNewer->IsBaked());
	for (i = 0; i < 3; i++)
	{
		AssertTrue(TestSculptJobWait(apReader[i]));
		AssertTrue(apReader[i]->IsDropped());
		apReader[i]->LetGoOfReads();
	}
	AssertSize(0, pQueue->NumWaiting());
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
	AssertTrue(TestSculptJobBegun(pSlow));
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
	AssertTrue(TestSculptJobBegun(pSlow));
	ThreadSleep(20);
	pCoarse = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), pB, 1, true);
	pQueue->Ask(pCoarse);
	AssertTrue(TestSculptJobWait(pCoarse));
	AssertTrue(pCoarse->IsBaked());
	AssertFalse(pSlow->IsBaked());
	AssertFalse(pSlow->IsDropped());
	AssertTrue(TestSculptJobWait(pSlow));
	AssertTrue(pSlow->IsBaked());
	if (!pSlow->IsBaked())
	{
		return;  //The wait ran out: it has no mesh to compare.
	}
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
		if (apJobs[0]->IsBaked() && apJobs[i]->IsBaked())
		{
			AssertInt(apJobs[0]->mpMesh->NumFaces(), apJobs[i]->mpMesh->NumFaces());
		}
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
	AssertTrue(TestSculptJobBegun(pSlow));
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
// With 1, 2, 4 and 8 makers, every job is made, byte for byte what it is
// made by hand on this thread: plain and displaced, coarse and whole.
// Two makers or more share the threads to bake rows on without waiting
// for each other's: every job's rows are given to them.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueMakers(CJobs* pcJobs, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptQueue>		pQueue;
	Ptr<CSculptJob>			apAlone[3];
	Ptr<CSculptJob>			pAgain;
	Ptr<CSculptJob>			apJobs[TEST_SCULPT_QUEUE_MAKER_JOBS];
	CTestSculptCountedJobs	cCounted;
	size					auiMakers[4] = { 1, 2, 4, 8 };
	int						iGiven;
	size					uiKind;
	size					i;
	size					j;

	for (i = 0; i < 3; i++)
	{
		apAlone[i] = (i == 2) ? TestSculptJobDisplaced(pBricks, 20.0f, 0.1f) : TestSculptJobDescribed(pMaterial, (i == 0) ? 4.0f : 16.0f);
		AssertTrue(apAlone[i]->Make(NULL));
	}
	cCounted.Init(pcJobs);
	for (i = 0; i < 3; i++)
	{
		pAgain = (i == 2) ? TestSculptJobDisplaced(pBricks, 20.0f, 0.1f) : TestSculptJobDescribed(pMaterial, (i == 0) ? 4.0f : 16.0f);
		AssertTrue(pAgain->Make(&cCounted));
	}
	iGiven = cCounted.miGiven.Get() * (TEST_SCULPT_QUEUE_MAKER_JOBS / 3);
	AssertTrue(iGiven >= TEST_SCULPT_QUEUE_MAKER_JOBS * 2);

	for (j = 0; j < 4; j++)
	{
		cCounted.Init(pcJobs);
		pQueue = OTMalloc<CSculptQueue>(&cCounted);
		AssertTrue(pQueue->Start(auiMakers[j]));
		AssertSize(auiMakers[j], pQueue->NumMakers());
		for (i = 0; i < TEST_SCULPT_QUEUE_MAKER_JOBS; i++)
		{
			uiKind = i % 3;
			apJobs[i] = (uiKind == 2) ? TestSculptJobDisplaced(pBricks, 20.0f, 0.1f) : TestSculptJobDescribed(pMaterial, (uiKind == 0) ? 4.0f : 16.0f);
			TestSculptQueueFor(apJobs[i], OPMalloc<CSculptObject>(), 1, uiKind == 0);
			pQueue->Ask(apJobs[i]);
		}
		for (i = 0; i < TEST_SCULPT_QUEUE_MAKER_JOBS; i++)
		{
			uiKind = i % 3;
			AssertTrue(TestSculptJobWait(apJobs[i]));
			AssertTrue(apJobs[i]->IsBaked());
			if (apJobs[i]->IsBaked())
			{
				AssertTrue(apJobs[i]->mpMesh->GetObjectsThisIn() == &gcObjects);
				AssertTrue(TestSculptBaselineMeshHash(&apAlone[uiKind]->mpMesh) == TestSculptBaselineMeshHash(&apJobs[i]->mpMesh));
				AssertTrue(TestSculptJobSameImage(TestSculptJobImage(apAlone[uiKind]), TestSculptJobImage(apJobs[i])));
			}
			apJobs[i] = NULL;
		}
		AssertSize(0, pQueue->NumWaiting());
		pQueue->Stop();
		AssertFalse(pQueue->IsStarted());
		AssertInt(iGiven, cCounted.miGiven.Get());
		pQueue = NULL;
	}
	pAgain = NULL;
	for (i = 0; i < 3; i++)
	{
		apAlone[i] = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With one maker, the order: every job of an object shown before any of
// a hidden one, then coarse before whole, then the higher priority,
// which SetPriority changes while it waits, then the order asked.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueuePriority(CJobs* pcJobs, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptQueue>	pQueue;
	Ptr<CSculptJob>		apJobs[6];
	size				auiExpected[6] = { 0, 2, 4, 3, 5, 1 };  //Once 2 is in view and current: hidden 5 and 1 last, coarse 5 first.
	size				i;

	pQueue = OTMalloc<CSculptQueue>(pcJobs);
	AssertTrue(pQueue->Start(1));

	//A coarse job nothing stops, being made while the rest are asked.
	apJobs[0] = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, 0.1f), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(apJobs[0]);
	AssertTrue(TestSculptJobBegun(apJobs[0]));

	//Hidden, though the highest priority; then priorities 0, current and in view; a hidden coarse one.
	for (i = 1; i < 6; i++)
	{
		apJobs[i] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), OPMalloc<CSculptObject>(), 1, i == 5);
	}
	apJobs[1]->mbHidden = true;
	apJobs[1]->miPriority = SCULPT_JOB_IN_VIEW + SCULPT_JOB_CURRENT;
	apJobs[2]->miPriority = 0;
	apJobs[3]->miPriority = SCULPT_JOB_CURRENT;
	apJobs[4]->miPriority = SCULPT_JOB_IN_VIEW;
	apJobs[5]->mbHidden = true;
	for (i = 1; i < 6; i++)
	{
		pQueue->Ask(apJobs[i]);
	}
	AssertSize(5, pQueue->NumWaiting());

	//The view moved: the one of priority 0 is in view now, and the current object's.
	pQueue->SetPriority(apJobs[2], SCULPT_JOB_IN_VIEW + SCULPT_JOB_CURRENT);

	//With one maker the order they're begun in is the order they're made in.
	for (i = 0; i < 6; i++)
	{
		AssertTrue(TestSculptJobWait(apJobs[i]));
		AssertTrue(apJobs[i]->IsBaked());
	}
	for (i = 1; i < 6; i++)
	{
		AssertTrue(apJobs[auiExpected[i - 1]]->muiBegun < apJobs[auiExpected[i]]->muiBegun);
	}
	for (i = 0; i < 6; i++)
	{
		apJobs[i] = NULL;
	}
	pQueue->Stop();
	pQueue = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// DropAll drops the jobs waiting and stops those being made, coarse
// though they are; the makers go on, and make the next job asked.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueDropAll(CJobs* pcJobs, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptQueue>	pQueue;
	Ptr<CSculptJob>		apSlow[2];
	Ptr<CSculptJob>		apJobs[3];
	Ptr<CSculptJob>		pAfter;
	size				i;

	pQueue = OTMalloc<CSculptQueue>(pcJobs);
	AssertTrue(pQueue->Start(2));
	for (i = 0; i < 2; i++)
	{
		apSlow[i] = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1, true);
		pQueue->Ask(apSlow[i]);
	}
	for (i = 0; i < 2; i++)
	{
		AssertTrue(TestSculptJobBegun(apSlow[i]));
	}
	AssertSize(2, pQueue->NumMaking());
	for (i = 0; i < 3; i++)
	{
		apJobs[i] = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), OPMalloc<CSculptObject>(), 1);
		pQueue->Ask(apJobs[i]);
	}
	AssertSize(3, pQueue->NumWaiting());

	pQueue->DropAll();
	AssertSize(0, pQueue->NumWaiting());
	for (i = 0; i < 3; i++)
	{
		AssertTrue(apJobs[i]->IsDropped());
		apJobs[i] = NULL;
	}
	for (i = 0; i < 2; i++)
	{
		AssertTrue(TestSculptJobWait(apSlow[i]));
		AssertTrue(apSlow[i]->IsDropped());
		AssertTrue(apSlow[i]->mpMesh.IsNull());
		apSlow[i] = NULL;
	}
	AssertTrue(pQueue->IsStarted());

	pAfter = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), OPMalloc<CSculptObject>(), 1);
	pQueue->Ask(pAfter);
	AssertTrue(TestSculptJobWait(pAfter));
	AssertTrue(pAfter->IsBaked());
	pAfter = NULL;
	pQueue->Stop();
	pQueue = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// With two makers each making a whole job, a coarse job stops the one
// begun last, which waits again and is made after; the other goes on.
// With a maker free, it stops nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptQueueStopLatest(CJobs* pcJobs, Ptr<CSolidTexture> pMaterial, Ptr<CSolidTexture> pBricks)
{
	Ptr<CSculptQueue>	pQueue;
	Ptr<CSculptJob>		pFirst;
	Ptr<CSculptJob>		pLatest;
	Ptr<CSculptJob>		pCoarse;
	Ptr<CSculptJob>		pFree;

	pQueue = OTMalloc<CSculptQueue>(pcJobs);
	AssertTrue(pQueue->Start(2));

	//One whole job and a maker free: a coarse job stops nothing.
	pFirst = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1);
	pQueue->Ask(pFirst);
	AssertTrue(TestSculptJobBegun(pFirst));
	pFree = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(pFree);
	AssertTrue(TestSculptJobWait(pFree));
	AssertTrue(pFree->IsBaked());
	AssertFalse(pFirst->IsStopped());
	AssertSize(0, pQueue->NumRestarted());

	//Both makers busy with whole jobs: the one begun last is stopped.
	pLatest = TestSculptQueueFor(TestSculptJobDisplaced(pBricks, 20.0f, SCULPT_SMALLEST_CELL), OPMalloc<CSculptObject>(), 1);
	pQueue->Ask(pLatest);
	AssertTrue(TestSculptJobBegun(pLatest));
	ThreadSleep(20);
	pCoarse = TestSculptQueueFor(TestSculptJobDescribed(pMaterial, 8.0f), OPMalloc<CSculptObject>(), 1, true);
	pQueue->Ask(pCoarse);
	AssertTrue(TestSculptJobWait(pCoarse));
	AssertTrue(pCoarse->IsBaked());
	AssertFalse(pFirst->IsDropped());
	AssertTrue(TestSculptJobWait(pFirst));
	AssertTrue(pFirst->IsBaked());
	AssertTrue(TestSculptJobWait(pLatest));
	AssertTrue(pLatest->IsBaked());
	AssertSize(1, pQueue->NumRestarted());

	pFirst = NULL;
	pLatest = NULL;
	pCoarse = NULL;
	pFree = NULL;
	pQueue->Stop();
	pQueue = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A queue started, with the objects' locking on: what it makes, in what
// order, what it stops, and Stop, with one maker; then with several.  No thread is told it did wrong, and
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
	AssertTrue(pQueue->Start(1));
	AssertTrue(pQueue->IsStarted());

	TestSculptQueueMade(pQueue, pMaterial, pBricks);
	TestSculptQueueOrder(pQueue, pMaterial, pBricks);
	TestSculptQueueBefore(pQueue, pMaterial, pBricks);
	TestSculptQueueReadDropped(pQueue, pMaterial, pBricks);
	TestSculptQueueStopped(pQueue, pMaterial, pBricks);
	TestSculptQueueHundred(pQueue, pMaterial);
	pQueue->Stop();
	AssertTrue(pQueue->Start(1));  //Again, after a Stop.
	TestSculptQueueStop(pQueue, pMaterial, pBricks);
	TestSculptQueueMakers(&cJobs, pMaterial, pBricks);
	TestSculptQueuePriority(&cJobs, pMaterial, pBricks);
	TestSculptQueueDropAll(&cJobs, pMaterial, pBricks);
	TestSculptQueueStopLatest(&cJobs, pMaterial, pBricks);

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

	AssertTrue(NumSculptBakeThreads() >= 1);
	AssertTrue(NumSculptBakeThreads() <= NumHardwareThreads());
	TestSculptQueueAlone();
	TestSculptQueueThread();

	ObjectsDiscard();
	ObjectsKill(false);
	TestStatistics();
}
