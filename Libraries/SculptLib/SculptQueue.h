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


#define SCULPT_QUEUE_MAKERS		4	//How many threads a queue makes its jobs on unless told: what was measured best (design.md, Speed).
#define SCULPT_QUEUE_MOST_MAKERS	64


THREAD_NAME(SculptMaker);	//Each thread Sculpt makes its jobs on, a CSculptMaker's mcThread.


class CSculptQueue;


//One of a CSculptQueue's makers: a thread, with an object system of its own, and the job it's making.  Its fields but
//the thread are the queue's, under its mutex.
class CSculptMaker : public CObject
{
CONSTRUCTABLE(CSculptMaker);
DESTRUCTABLE(CSculptMaker);
public:
	CSculptQueue*		mpcQueue;  //Not held: the queue holds this.
	Ptr<CSculptJob>		mpMaking;  //While it's made.
	bool				mbMakeAgain;  //mpMaking was stopped for another object's coarse job: it waits again.
	size				muiBegun;  //When mpMaking was begun: the queue's count of jobs begun.
	THREAD_ROLE(SculptMaker);
	CNativeThread		mcThread;

	void	Init(CSculptQueue* pcQueue);
	void	Class(void) override;
	void	Free(void) override;
};


//Design page: Docs/sculpt/design.md
//What makes Sculpt's jobs (CSculptJob: what is shown of one CSculptObject), so that the thread which draws the window
//needn't wait for them: a change's job is 13 ms and one at the whole density 180, up to seconds for a displaced shape.
//
//Ask gives it a job.  For one CSculptObject one job waits, a newer taking its place (the older is dropped,
//SJS_Dropped, as what it would show is out of date), and a whole one being made is stopped for a newer, as it is the
//long one; a coarse one is finished, so that something is shown while changes keep coming.  A job for one
//CSculptObject never drops or stops another's.
//
//A whole job asked for once changes have stopped shows the same change as the coarse one asked for before it.  Given that
//one (Ask's pBefore), it leaves it waiting, so that a change which has had to wait for a maker is still shown coarsely first.
//
//Which waiting job is made next: every job of a CSculptObject some object of which is shown
//before any whose objects are all hidden (those are made too, as an object may read one); then every coarse job before
//any whole one; then the higher priority (SCULPT_JOB_IN_VIEW, SCULPT_JOB_CURRENT), which SetPriority changes while it
//waits, as the view moves; then in the order asked.  A job that reads what is made of others (CSculptJob::mapRead) is
//passed over until those are made, and dropped if one of them is.  A coarse job asked while every maker is making a whole
//one stops the one begun last, which then waits again, first of the whole ones of its priority: otherwise a setting dragged
//while a scene is still being made would show nothing until a whole job of up to seconds ended.  Whoever asked looks at its jobs' states
//to find them made (the page does at its window's ticks).  The jobs are held here while they wait and are made, so
//whoever asked may let go of one, or go itself, at any time.
//
//Started (Start), it makes them on several threads (CSculptMaker), each with an object system of its own (StandardLib's
//ObjectsWorkerInit): the stack a job's mesh is made with, and the meshes made on the way, are its objects and are freed
//on it, and the mesh is adopted by the main object system (ObjectsAdopt) before the job is said to be made.  So the
//objects' locking must be on before Start (ObjectsLocking(true)), and stays on until Stop.  The makers share the threads
//to bake rows on (CMeshBake::SetJobs), each through a CJobsGroup of its own, so that none waits for another's rows.  Not
//started, Ask makes the job at once, on the thread that asks, by the same code (CSculptJob::Make): Sculpt does with
//HCP65_SCULPT_NO_BAKER, and so do most tests.
//
//DropAll drops the jobs that wait and stops those being made, the makers going on (New and Open).  Stop does too and
//ends the threads, waiting for them.  It must be called before the queue is let go of, and not from a Free: a thread
//may be waiting for the objects' lock, which a thread in a Free holds.
class CSculptQueue : public CObject
{
CONSTRUCTABLE(CSculptQueue);
DESTRUCTABLE(CSculptQueue);
protected:
	CArray<CSculptJob>		mapWaiting;  //In the order asked.  For each CSculptObject at most one, and the coarse one to show before it.
	CArray<CSculptMaker>	mapMakers;  //While started.
	size					muiRestarted;  //How many jobs were stopped for another's and waited again.
	size					muiBegun;  //How many jobs were begun.
	CJobs*					mpcJobs;
	CMutex					mcMutex;  //Over everything above but mpcJobs, the makers' fields, and mbStop.  Taken before the objects' lock, never with it held.
	//noinspection LockConsistency: a condition variable is any thread's to call; Free ends it once Stop has joined the makers.
	CConditionVariable		mcWake;
	bool					mbStop;

public:
	void	Init(CJobs* pcJobs);  //pcJobs are threads to bake rows on (CMeshBake::SetJobs), or NULL.  They outlive it.
	void	Class(void) override;
	void	Free(void) override;

	bool	Start(size uiMakers = SCULPT_QUEUE_MAKERS);
	void	Stop(void);
	bool	IsStarted(void);
	size	NumMakers(void);
	void	SetJobs(CJobs* pcJobs);  //Not while it's started.
	CJobs*	GetJobs(void);

	void	Ask(Ptr<CSculptJob> pJob, Ptr<CSculptJob> pBefore = NULL);  //pBefore isn't dropped for pJob, if it waits.
	void	SetPriority(Ptr<CSculptJob> pJob, int32 iPriority, bool bHidden = false);
	void	DropAll(void);
	size	NumWaiting(void);
	size	NumMaking(void);
	size	NumRestarted(void);

	void	Run(CSculptMaker* pcMaker);  //A maker's thread's.

protected:
	Ptr<CSculptJob>	Take(CSculptMaker* pcMaker);
	void			Made(CSculptMaker* pcMaker, bool bMade);
	void			MakeJobs(CSculptMaker* pcMaker, CJobs* pcJobs);
	void			DropWaiting(Ptr<CSculptObject> pObject, Ptr<CSculptJob> pBut);
	void			DropAllWaiting(void);
	size			FindReady(void);
	static bool		IsBefore(CSculptJob* pcJob, CSculptJob* pcOther);
	void			StopMaking(bool bMakeAgain);
};


//How many threads to bake rows on for the makers to share: those the machine runs at once but the makers' own, so that the
//window's isn't left waiting for one, and at least half of them.
int	NumSculptBakeThreads(void);


#endif // __SCULPT_QUEUE_H__

