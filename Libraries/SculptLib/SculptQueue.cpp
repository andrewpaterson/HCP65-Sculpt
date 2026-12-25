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
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "BaseLib/JobsGroup.h"
#include "SculptQueue.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaker::Init(CSculptQueue* pcQueue)
{
	PreInit();
	mpcQueue = pcQueue;
	mpMaking = NULL;
	mbMakeAgain = false;
	muiBegun = 0;
	mcThread.Init();
	PostInit();
}


void CSculptMaker::Class(void)
{
	Transient();  //A thread: never saved.
	U_Pointer(mpcQueue);
	M_Pointer(mpMaking);
	U_Bool(mbMakeAgain);
	U_Size(muiBegun);
	U_Unknown(CNativeThread, mcThread);
}


void CSculptMaker::Free(void)
{
	mcThread.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Init(CJobs* pcJobs)
{
	PreInit();
	mapWaiting.Init();
	mapMakers.Init();
	muiRestarted = 0;
	muiBegun = 0;
	mpcJobs = pcJobs;
	mcMutex.Init();
	mcWake.Init();
	mbStop = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Class(void)
{
	Transient();  //Threads: never saved.
	M_Embedded(mapWaiting);
	M_Embedded(mapMakers);
	U_Size(muiRestarted);
	U_Size(muiBegun);
	U_Pointer(mpcJobs);
	U_Unknown(CMutex, mcMutex);
	U_Unknown(CConditionVariable, mcWake);
	U_Bool(mbStop);
}


//////////////////////////////////////////////////////////////////////////
//
// Threads still running here were never stopped.  They can't be waited
// for (see the class), and would go on to use what this frees.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Free(void)
{
	if (IsStarted())
	{
		gcLogger.Error2(__METHOD__, " The queue's threads weren't stopped (Stop) before the queue was freed.", NULL);
	}
	mcWake.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SculptMakerThread(void* pvMaker)
{
	CSculptMaker*	pcMaker;

	pcMaker = (CSculptMaker*)pvMaker;
	pcMaker->mpcQueue->Run(pcMaker);
}


//////////////////////////////////////////////////////////////////////////
//
// uiMakers threads, from 1 to SCULPT_QUEUE_MOST_MAKERS, make the jobs
// from now.  False, with none started, if the objects' locking is off,
// it's started already, or a thread couldn't start.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptQueue::Start(size uiMakers)
{
	Ptr<CSculptMaker>	pMaker;
	size				i;

	if (!IsObjectsLocking())
	{
		return gcLogger.Error2(__METHOD__, " The objects' locking is off: ObjectsLocking(true) comes first.", NULL);
	}
	if (IsStarted())
	{
		return gcLogger.Error2(__METHOD__, " The queue's threads are started already.", NULL);
	}
	if ((uiMakers == 0) || (uiMakers > SCULPT_QUEUE_MOST_MAKERS))
	{
		return gcLogger.Error2(__METHOD__, " A queue has from 1 to SCULPT_QUEUE_MOST_MAKERS makers.", NULL);
	}
	mbStop = false;
	for (i = 0; i < uiMakers; i++)
	{
		pMaker = OTMalloc<CSculptMaker>(this);
		mapMakers.Add(pMaker);
	}
	for (i = 0; i < uiMakers; i++)
	{
		pMaker = mapMakers.Get(i);
		if (!pMaker->mcThread.Start(SculptMakerThread, &pMaker))
		{
			Stop();
			return gcLogger.Error2(__METHOD__, " A maker's thread couldn't start.", NULL);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs being made are stopped, and the threads end; the jobs still
// waiting are dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Stop(void)
{
	Ptr<CSculptMaker>	pMaker;
	size				i;

	if (!IsStarted())
	{
		return;
	}

	mcMutex.Lock();
	mbStop = true;
	StopMaking(false);
	mcWake.WakeAll();
	mcMutex.Unlock();
	for (i = 0; i < mapMakers.NumElements(); i++)
	{
		pMaker = mapMakers.Get(i);
		if (pMaker->mcThread.IsStarted())
		{
			pMaker->mcThread.Join();
		}
	}
	mapMakers.RemoveAll();

	mcMutex.Lock();
	DropAllWaiting();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Every job being made is stopped: to wait again if bMakeAgain, else
// dropped when its maker finds it stopped.  The mutex is held.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::StopMaking(bool bMakeAgain)
{
	Ptr<CSculptMaker>	pMaker;
	size				i;

	for (i = 0; i < mapMakers.NumElements(); i++)
	{
		pMaker = mapMakers.Get(i);
		if (pMaker->mpMaking.IsNotNull())
		{
			pMaker->mpMaking->Stop();
			pMaker->mbMakeAgain = bMakeAgain;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs waiting are dropped and those being made stopped, to be
// dropped; the makers go on, waiting for more.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::DropAll(void)
{
	mcMutex.Lock();
	DropAllWaiting();
	StopMaking(false);
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The mutex is held.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::DropAllWaiting(void)
{
	size	i;

	for (i = 0; i < mapWaiting.NumElements(); i++)
	{
		mapWaiting.Get(i)->SetState(SJS_Dropped);
	}
	mapWaiting.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptQueue::IsStarted(void)
{
	return mapMakers.NumElements() > 0;
}


CJobs* CSculptQueue::GetJobs(void) { return mpcJobs; }
size CSculptQueue::NumMakers(void)
{
	return mapMakers.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::SetJobs(CJobs* pcJobs)
{
	if (IsStarted())
	{
		gcLogger.Error2(__METHOD__, " The queue's threads to bake rows on can't change while it's started.", NULL);
		return;
	}
	mpcJobs = pcJobs;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob waits to be made, in place of any that was waiting for its
// CSculptObject but pBefore, the coarse one of the same change (NULL for
// none); that object's job being made is stopped for it if it is
// whole.  If pJob is coarse and every maker is making a whole job, the
// one begun last is stopped, to wait again.  Without threads it is made
// here and now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Ask(Ptr<CSculptJob> pJob, Ptr<CSculptJob> pBefore)
{
	Ptr<CSculptMaker>	pMaker;
	Ptr<CSculptMaker>	pLatest;
	size				i;
	bool				bFree;

	if (!IsStarted())
	{
		pJob->SetState(SJS_Baking);
		if (!pJob->Make(mpcJobs))
		{
			pJob->SetState(SJS_Dropped);
		}
		return;
	}

	mcMutex.Lock();
	DropWaiting(pJob->mpObject, pBefore);

	bFree = false;
	for (i = 0; i < mapMakers.NumElements(); i++)
	{
		pMaker = mapMakers.Get(i);
		if (pMaker->mpMaking.IsNull() || pMaker->mpMaking->mbCoarse)
		{
			bFree = true;
		}
		else if (pJob->mpObject.IsNotNull() && (pMaker->mpMaking->mpObject == pJob->mpObject))
		{
			pMaker->mpMaking->Stop();
			pMaker->mbMakeAgain = false;  //A newer job for its object waits: it's done with.
			bFree = true;
		}
		else if (pMaker->mpMaking->IsStopped())
		{
			bFree = true;
		}
		else if (pLatest.IsNull() || (pMaker->muiBegun > pLatest->muiBegun))
		{
			pLatest = pMaker;
		}
	}
	if (pJob->mbCoarse && !bFree && pLatest.IsNotNull())
	{
		pLatest->mpMaking->Stop();
		pLatest->mbMakeAgain = true;
	}

	pJob->SetState(SJS_Waiting);
	mapWaiting.Add(pJob);
	mcWake.WakeOne();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// pJob's priority, if it's still waiting (SCULPT_JOB_IN_VIEW).
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::SetPriority(Ptr<CSculptJob> pJob, int32 iPriority, bool bHidden)
{
	mcMutex.Lock();
	pJob->miPriority = iPriority;
	pJob->mbHidden = bHidden;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs waiting for pObject are dropped, all but pBut.  A job for no
// object is no other's.  The mutex is held.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::DropWaiting(Ptr<CSculptObject> pObject, Ptr<CSculptJob> pBut)
{
	Ptr<CSculptJob>	pWaiting;
	size			i;

	if (pObject.IsNull())
	{
		return;
	}
	for (i = mapWaiting.NumElements(); i > 0; i--)
	{
		pWaiting = mapWaiting.Get(i - 1);
		if ((pWaiting->mpObject == pObject) && (pWaiting != pBut))
		{
			pWaiting->SetState(SJS_Dropped);
			mapWaiting.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcJob is made before pcOther, which was asked for before it:
// shown before hidden, coarse before whole, then the higher priority.
// The mutex is held.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptQueue::IsBefore(CSculptJob* pcJob, CSculptJob* pcOther)
{
	if (pcJob->mbHidden != pcOther->mbHidden)
	{
		return !pcJob->mbHidden;
	}
	if (pcJob->mbCoarse != pcOther->mbCoarse)
	{
		return pcJob->mbCoarse;
	}
	return pcJob->miPriority > pcOther->miPriority;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSculptQueue::NumWaiting(void)
{
	size	uiNumWaiting;

	mcMutex.Lock();
	uiNumWaiting = mapWaiting.NumElements();
	mcMutex.Unlock();
	return uiNumWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
// How many makers are making a job now.
//
//////////////////////////////////////////////////////////////////////////
size CSculptQueue::NumMaking(void)
{
	size	uiMaking;
	size	i;

	uiMaking = 0;
	mcMutex.Lock();
	for (i = 0; i < mapMakers.NumElements(); i++)
	{
		if (mapMakers.Get(i)->mpMaking.IsNotNull())
		{
			uiMaking++;
		}
	}
	mcMutex.Unlock();
	return uiMaking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSculptQueue::NumRestarted(void)
{
	size	uiRestarted;

	mcMutex.Lock();
	uiRestarted = muiRestarted;
	mcMutex.Unlock();
	return uiRestarted;
}


//////////////////////////////////////////////////////////////////////////
//
// The waiting job to make next (IsBefore) of those whose reads are made
// (CSculptJob::IsReady), or ARRAY_ELEMENT_NOT_FOUND.  A job one of whose
// reads was dropped can never be made: it's dropped, and then so is one
// that reads it, which was asked for after it.  Of two alike the one asked
// for first is made.  The mutex is held.
//
//////////////////////////////////////////////////////////////////////////
size CSculptQueue::FindReady(void)
{
	size		uiIndex;
	size		i;
	CSculptJob*	pcJob;

	uiIndex = ARRAY_ELEMENT_NOT_FOUND;
	for (i = 0; i < mapWaiting.NumElements();)
	{
		pcJob = &mapWaiting.Get(i);
		if (pcJob->IsReadDropped())
		{
			pcJob->SetState(SJS_Dropped);
			mapWaiting.RemoveAt(i);
			continue;
		}
		if (pcJob->IsReady() && ((uiIndex == ARRAY_ELEMENT_NOT_FOUND) || IsBefore(pcJob, &mapWaiting.Get(uiIndex))))
		{
			uiIndex = i;
		}
		i++;
	}
	return uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// The job to make next (FindReady), once there is one: pcMaker's now.
// NULL when the thread is to stop.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptQueue::Take(CSculptMaker* pcMaker)
{
	Ptr<CSculptJob>	pJob;
	size			uiIndex;

	mcMutex.Lock();
	uiIndex = ARRAY_ELEMENT_NOT_FOUND;
	while (!mbStop)
	{
		uiIndex = FindReady();
		if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
		{
			break;
		}
		mcWake.Wait(&mcMutex);
	}
	if (!mbStop)
	{
		pJob = mapWaiting.Get(uiIndex);
		mapWaiting.RemoveAt(uiIndex);
		pcMaker->mpMaking = pJob;
		pcMaker->mbMakeAgain = false;
		muiBegun++;
		pcMaker->muiBegun = muiBegun;
		pJob->muiBegun = muiBegun;
		pJob->SetState(SJS_Baking);
	}
	mcMutex.Unlock();
	return pJob;
}


//////////////////////////////////////////////////////////////////////////
//
// pcMaker's job is made, or was stopped.  Stopped for another object's
// coarse job, it waits again, before every whole job of no higher
// priority (each was asked for after it); otherwise stopped, it's dropped.  Either way it's its
// asker's alone once it's made or dropped.  Every maker looks again, as
// a job waiting for this one may be ready now, or never.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Made(CSculptMaker* pcMaker, bool bMade)
{
	mcMutex.Lock();
	if (!bMade)
	{
		if (pcMaker->mbMakeAgain && !mbStop)
		{
			pcMaker->mpMaking->Restart();
			mapWaiting.Insert(0, pcMaker->mpMaking);
			muiRestarted++;
		}
		else
		{
			pcMaker->mpMaking->SetState(SJS_Dropped);
		}
	}
	pcMaker->mpMaking = NULL;
	pcMaker->mbMakeAgain = false;
	mcWake.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A maker's thread: a worker with an object system of its own, which
// makes each job it takes until it's stopped, its rows as a group of its
// own on mpcJobs' threads, if there are any.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Run(CSculptMaker* pcMaker)
{
	CJobsGroup	cGroup;

	ObjectsWorkerInit();
	if (mpcJobs != NULL)
	{
		cGroup.Init(mpcJobs);
		MakeJobs(pcMaker, &cGroup);
		cGroup.Kill();
	}
	else
	{
		MakeJobs(pcMaker, NULL);
	}
	ObjectsThreadKill();
}


void CSculptQueue::MakeJobs(CSculptMaker* pcMaker, CJobs* pcJobs)
{
	for (;;)
	{
		Ptr<CSculptJob>	pJob;

		pJob = Take(pcMaker);
		if (pJob.IsNull())
		{
			break;
		}
		Made(pcMaker, pJob->Make(pcJobs));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int NumSculptBakeThreads(void)
{
	int		iThreads;
	int		iHalf;

	iHalf = (NumHardwareThreads() + 1) / 2;
	iThreads = NumHardwareThreads() - SCULPT_QUEUE_MAKERS;
	return (iThreads > iHalf) ? iThreads : iHalf;
}

