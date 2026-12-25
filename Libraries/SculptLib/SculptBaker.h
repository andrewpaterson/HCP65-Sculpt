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
#ifndef __SCULPT_BAKER_H__
#define __SCULPT_BAKER_H__
#include "StandardLib/Array.h"
#include "SupportLib/SolidTexture.h"
#include "SculptBuilder.h"
#include "SculptGraph.h"
#include "SculptQueue.h"


#define SCULPT_COARSE_SHARE		0.25f	//How much of a material's density a change is first shown at: a sixteenth of the texels, one sample each.
#define SCULPT_FINE_PAUSE		330		//Milliseconds after the last change before it's baked at the whole density.
#define SCULPT_BAKED_PAUSE		2		//Milliseconds between looks at whether the queue has made what it was given.


class CSculptPage;


//Has the page's CSculptObjects made as they are: it describes a job (CSculptJob) for each one a change makes again, gives it to a
//queue (CSculptQueue), and shows what the queue has made (CSculptBuilder::ShowMade).
//
//A bake at the whole density is a quarter of a second to a second for a sphere, too long to
//follow a number being dragged.  So a change, of the shape, the material or the panel, is baked at once at a quarter of
//the density, which is a sixteenth of the work, and at the whole density once nothing has changed for a third of a
//second (the window's PostAfter), for every CSculptObject that changed meanwhile.
//
//What a change makes again is marked first (CSculptBuilt::mbToAsk): one (Mark), those with a material (MarkMaterial), those the
//Modify tab shows (MarkModified), or those that stand elsewhere from what they read (CSculptBuilder::MarkMoved).  BakeMarked then asks
//for them all together, and for all that reads them.  A step of the history marks as it goes and is asked for at its end.
//
//Not started, the queue makes a job at once, on the window's thread.  Started (SetQueue), it makes it on its own
//threads, given a copy of the material too so that the page may go on changing its own, and the window is drawn as it was
//until the mesh is made (CRenderScene::KeepMesh): what was made is looked for every SCULPT_BAKED_PAUSE (ShowBaked).  A job asked for
//before the mesh shown is not shown.  The queue makes what the active view sees first, then the selected objects', and hidden objects last
//(GetPriority): when the view moves while jobs wait their priorities are found again (Prioritise).
//Design page: Docs/sculpt/design.md
class CSculptBaker : public CObject
{
CONSTRUCTABLE(CSculptBaker);
DESTRUCTABLE(CSculptBaker);
protected:
	CSculptPage*			mpcPage;  //Whose it is, which takes back what's posted before it goes (CancelPosted).
	Ptr<CSculptBuilder>		mpBuilder;  //The page's.
	Ptr<CSculptQueue>		mpQueue;  //One of its own, not started, until SetQueue.
	STurntable				msPrioritised;  //The view the waiting jobs' priorities were found for.
	CArray<CSculptGraph>	mapCopied;  //While jobs are being asked for: the graphs copied for them, each once,
	CArray<CSculptGraph>	mapCopies;  //and its copy, which the jobs that bake it share.

public:
	void					Init(CSculptPage* pcPage, Ptr<CSculptBuilder> pBuilder);
	void					Class(void) override;
	void					Free(void) override;

	Ptr<CSculptQueue>		GetQueue(void) const;
	void					SetQueue(Ptr<CSculptQueue> pQueue);  //What makes the bakes, a thread's, in place of its own.
	void					CancelPosted(void);  //Nothing more is asked for or shown of itself.

	void					Mark(Ptr<CSculptBuilt> pBuilt);
	void					MarkMaterial(Ptr<CSculptMaterial> pMaterial);
	void					MarkModified(void);
	void					BakeMarked(bool bCoarse);
	void					BakeAll(bool bCoarse);
	void					BakeFine(void);
	void					ShowBaked(void);
	void					Prioritise(bool bShown = false);

protected:
	void					AskForMarked(bool bCoarse, bool bUnchanged);
	void					AskFor(Ptr<CSculptBuilt> pBuilt, bool bCoarse, bool bUnchanged);
	void					Give(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CShape> pShape, bool bUnchanged);
	static bool				IsBaked(Ptr<CSculptObject> pObject);
	static Ptr<CShape>		MakeShape(Ptr<CSculptBase> pBase);
	void					ShowShape(Ptr<CSculptObject> pObject, Ptr<CShape> pShape);
	Ptr<CSculptJob>			DescribeJob(Ptr<CSculptBuilt> pBuilt, Ptr<CShape> pShape, bool bCoarse);
	Ptr<CSculptJob>			DescribeBake(Ptr<CShape> pShape, Ptr<CSculptMaterial> pMaterial, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor, bool bCoarse);
	void					DescribeSlots(Ptr<CSculptJob> pJob, Ptr<CSculptObject> pObject, Ptr<CShape> pInside);
	Ptr<CSolidTexture>		GetJobSurface(Ptr<CSculptGraph> pGraph, Ptr<CShape> pInside);
	Ptr<CSolidTexture>		MakeBaked(Ptr<CSolidTexture> pSurface);
	static Ptr<CSolidTexture>	MakeRepeat(Ptr<CSculptBase> pBase, Ptr<CSolidTexture> pSurface);
	static void				FindBounds(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CShape> pShape);
	static int32			GetPriority(Ptr<CSculptBuilt> pBuilt);
	void					FindInView(void);
	void					PrioritiseJob(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
};


#endif // __SCULPT_BAKER_H__

