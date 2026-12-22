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
#ifndef __SCULPT_QUEUE_H__
#define __SCULPT_QUEUE_H__
#include "BaseLib/ConditionVariable.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/ThreadRole.h"
#include "SculptJob.h"


THREAD_NAME(SculptQueue);	//The thread Sculpt makes its jobs on, CSculptQueue::mcThread.


//Design page: Docs/sculpt/design.md
//What makes Sculpt's jobs (CSculptJob: what is shown of one CSculptObject), so that the thread which draws the window
//needn't wait for them: a change's job is 13 ms and one at the whole density 180, up to seconds for a displaced shape.
//
//Ask gives it a job.  For one CSculptObject one job waits, a newer taking its place (the older is dropped,
//SJS_Dropped, as what it would show is out of date), and a whole one being made is stopped for a newer, as it is the
//long one; a coarse one is finished, so that something is shown while changes keep coming.  A job for one
//CSculptObject never drops or stops another's.  Among them, every coarse job is made before any whole one, then they
//are made in the order asked.  A coarse job asked while another object's whole one is being made stops that one,
//which then waits again, first of the whole ones: otherwise a setting dragged while a scene is still being made would
//show nothing until a whole job of up to seconds ended.  Whoever asked looks at its jobs' states to find them made (the
//page does at its window's ticks).  The jobs are held here while they wait and are made, so whoever asked may let go
//of one, or go itself, at any time.
//
//Started (Start), it makes them on a thread of its own, with an object system of its own (StandardLib's
//ObjectsWorkerInit): the stack a job's mesh is made with, and the meshes made on the way, are its objects and are
//freed on it, and the mesh is adopted by the main object system (ObjectsAdopt) before the job is said to be made.  So
//the objects' locking must be on before Start (ObjectsLocking(true)), and stays on until Stop.  Not started, Ask makes
//the job at once, on the thread that asks, by the same code (CSculptJob::Make): Sculpt does with
//HCP65_SCULPT_NO_BAKER, and so do most tests.
//
//Stop drops the jobs that wait, stops the one being made and ends the thread, waiting for it.  It must be called
//before the queue is let go of, and not from a Free: the thread may be waiting for the objects' lock, which a thread in
//a Free holds.
class CSculptQueue : public CObject
{
CONSTRUCTABLE(CSculptQueue);
DESTRUCTABLE(CSculptQueue);
protected:
	CArray<CSculptJob>	mapWaiting;  //In the order asked; at most one for each CSculptObject.
	Ptr<CSculptJob>		mpMaking;  //While it's made.
	bool				mbMakeAgain;  //mpMaking was stopped for another object's coarse job: it waits again.
	size				muiRestarted;  //How many jobs were stopped for another's and waited again.
	CJobs*				mpcJobs;
	THREAD_ROLE(SculptQueue);
	CNativeThread		mcThread;
	CMutex				mcMutex;  //Over everything above but mpcJobs, and mbStop.  Taken before the objects' lock, never with it held.
	CConditionVariable	mcWake;
	bool				mbStop;

public:
	void	Init(CJobs* pcJobs);  //pcJobs are threads to bake rows on (CMeshBake::SetJobs), or NULL.  They outlive it.
	void	Class(void) override;
	void	Free(void) override;

	bool	Start(void);
	void	Stop(void);
	bool	IsStarted(void) const;
	void	SetJobs(CJobs* pcJobs);  //Not while it's started.

	void	Ask(Ptr<CSculptJob> pJob);
	size	NumWaiting(void);
	size	NumRestarted(void);

	void	Run(void);  //The thread's.

protected:
	Ptr<CSculptJob>	Take(void);
	void			Made(bool bMade);
	size			FindWaiting(Ptr<CSculptObject> pObject);
};


#endif // __SCULPT_QUEUE_H__
