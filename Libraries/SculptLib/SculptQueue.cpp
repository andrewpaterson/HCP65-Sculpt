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
#include "SculptQueue.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Init(CJobs* pcJobs)
{
	PreInit();
	mapWaiting.Init();
	mpMaking = NULL;
	mbMakeAgain = false;
	muiRestarted = 0;
	mpcJobs = pcJobs;
	mcThread.Init();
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
	Transient();  //A thread: never saved.
	M_Embedded(mapWaiting);
	M_Pointer(mpMaking);
	U_Bool(mbMakeAgain);
	U_Size(muiRestarted);
	U_Pointer(mpcJobs);
	U_Unknown(CNativeThread, mcThread);
	U_Unknown(CMutex, mcMutex);
	U_Unknown(CConditionVariable, mcWake);
	U_Bool(mbStop);
}


//////////////////////////////////////////////////////////////////////////
//
// A thread still running here was never stopped.  It can't be waited for
// (see the class), and would go on to use what this frees.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Free(void)
{
	if (mcThread.IsStarted())
	{
		gcLogger.Error2(__METHOD__, " The queue's thread wasn't stopped (Stop) before the queue was freed.", NULL);
	}
	mcWake.Kill();
	mcMutex.Kill();
	mcThread.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SculptQueueThread(void* pvQueue)
{
	((CSculptQueue*)pvQueue)->Run();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptQueue::Start(void)
{
	if (!IsObjectsLocking())
	{
		return gcLogger.Error2(__METHOD__, " The objects' locking is off: ObjectsLocking(true) comes first.", NULL);
	}
	if (mcThread.IsStarted())
	{
		return gcLogger.Error2(__METHOD__, " The queue's thread is started already.", NULL);
	}
	mbStop = false;
	return mcThread.Start(SculptQueueThread, this);
}


//////////////////////////////////////////////////////////////////////////
//
// The job being made is stopped, and the thread ends; the jobs still
// waiting are dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Stop(void)
{
	size	i;

	if (!mcThread.IsStarted())
	{
		return;
	}

	mcMutex.Lock();
	mbStop = true;
	if (mpMaking.IsNotNull())
	{
		mpMaking->Stop();
		mbMakeAgain = false;
	}
	mcWake.WakeAll();
	mcMutex.Unlock();
	mcThread.Join();
	mcThread.Kill();
	mcThread.Init();

	for (i = 0; i < mapWaiting.NumElements(); i++)
	{
		mapWaiting.Get(i)->SetState(SJS_Dropped);
	}
	mapWaiting.RemoveAll();
	mpMaking = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptQueue::IsStarted(void) const
{
	return mcThread.IsStarted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::SetJobs(CJobs* pcJobs)
{
	if (mcThread.IsStarted())
	{
		gcLogger.Error2(__METHOD__, " The queue's threads to bake rows on can't change while it's started.", NULL);
		return;
	}
	mpcJobs = pcJobs;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob waits to be made, in place of any that was waiting for its
// CSculptObject; that object's job being made is stopped for it if it is
// whole, and so is another object's whole one if pJob is coarse, which
// then waits again.  Without a thread it is made here and now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Ask(Ptr<CSculptJob> pJob)
{
	size	uiIndex;

	if (!mcThread.IsStarted())
	{
		pJob->SetState(SJS_Baking);
		if (!pJob->Make(mpcJobs))
		{
			pJob->SetState(SJS_Dropped);
		}
		return;
	}

	mcMutex.Lock();
	uiIndex = FindWaiting(pJob->mpObject);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		mapWaiting.Get(uiIndex)->SetState(SJS_Dropped);
		mapWaiting.RemoveAt(uiIndex);
	}
	if (mpMaking.IsNotNull() && !mpMaking->mbCoarse)
	{
		if (pJob->mpObject.IsNotNull() && (mpMaking->mpObject == pJob->mpObject))
		{
			mpMaking->Stop();
			mbMakeAgain = false;  //A newer job for its object waits: it's done with.
		}
		else if (pJob->mbCoarse && !mpMaking->IsStopped())
		{
			mpMaking->Stop();
			mbMakeAgain = true;
		}
	}
	pJob->SetState(SJS_Waiting);
	mapWaiting.Add(pJob);
	mcWake.WakeOne();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The waiting job for pObject, or ARRAY_ELEMENT_NOT_FOUND.  A job for no
// object is no other's.  The mutex is held.
//
//////////////////////////////////////////////////////////////////////////
size CSculptQueue::FindWaiting(Ptr<CSculptObject> pObject)
{
	size	i;

	if (pObject.IsNull())
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	for (i = 0; i < mapWaiting.NumElements(); i++)
	{
		if (mapWaiting.Get(i)->mpObject == pObject)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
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
// The first coarse job waiting, else the first waiting, once there is
// one: it is the one being made now.  NULL when the thread is to stop.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptQueue::Take(void)
{
	Ptr<CSculptJob>	pJob;
	size			uiIndex;
	size			i;

	mcMutex.Lock();
	while (!mbStop && (mapWaiting.NumElements() == 0))
	{
		mcWake.Wait(&mcMutex);
	}
	if (!mbStop)
	{
		uiIndex = 0;
		for (i = 0; i < mapWaiting.NumElements(); i++)
		{
			if (mapWaiting.Get(i)->mbCoarse)
			{
				uiIndex = i;
				break;
			}
		}
		pJob = mapWaiting.Get(uiIndex);
		mapWaiting.RemoveAt(uiIndex);
		mpMaking = pJob;
		mbMakeAgain = false;
		pJob->SetState(SJS_Baking);
	}
	mcMutex.Unlock();
	return pJob;
}


//////////////////////////////////////////////////////////////////////////
//
// The job being made is made, or was stopped.  Stopped for another
// object's coarse job, it waits again, before every whole job (each was
// asked for after it); otherwise stopped, it's dropped.  Either way it's
// its asker's alone once it's made or dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Made(bool bMade)
{
	mcMutex.Lock();
	if (!bMade)
	{
		if (mbMakeAgain && !mbStop)
		{
			mpMaking->Restart();
			mapWaiting.Insert(0, mpMaking);
			muiRestarted++;
		}
		else
		{
			mpMaking->SetState(SJS_Dropped);
		}
	}
	mpMaking = NULL;
	mbMakeAgain = false;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The thread: a worker with an object system of its own, which makes each
// job it is given until it's stopped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptQueue::Run(void)
{
	ObjectsWorkerInit();
	for (;;)
	{
		Ptr<CSculptJob>	pJob;

		pJob = Take();
		if (pJob.IsNull())
		{
			break;
		}
		Made(pJob->Make(mpcJobs));
	}
	ObjectsThreadKill();
}
