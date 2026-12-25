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
#ifndef __SCULPT_BUILDER_H__
#define __SCULPT_BUILDER_H__
#include "BaseLib/Float32Bounds.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/Scene.h"
#include "RenderLib/RenderLines.h"
#include "SceneViewLib/ViewedScene.h"
#include "SculptJob.h"
#include "SculptPlaced.h"
#include "SculptScene.h"
#include "SculptSelection.h"


typedef CHashMapPrimitiveTemplate<CSculptInstance*, CSculptPlaced*>	CHashMapSculptPlaced;
typedef CHashMapPrimitiveTemplate<CConnection*, CSculptPlaced*>		CHashMapSculptDrawn;


//Keeps SupportLib's scene, the drawn scene, in step with Sculpt's: for each object a CInstance
//(CSculptPlaced), placed where its position, rotation and scale put it from its parent's, hidden when the object is;
//and for each CSculptObject whose base makes a mesh, a mesh editor (CSculptBuilt), which two objects of one
//CSculptObject share, as Max's instances share their object.  An editor is made by CSculptStack::MakeEditor, transient,
//as nothing saves it, and given its CSculptObject's modifiers (Sync) before a job is described from it; the Modify tab
//works on the current object's.
//
//The page tells it of every change it makes to the scene (Added, Removed, Placed, FlagsChanged, Reset), describes a
//job for a CSculptBuilt and gives it here (Asked) before the queue: each job's revision is one more than the last
//asked for of any object.  ShowMade, at the window's ticks, shows what the queue has made: a job's mesh is its
//editor's output (CMeshEditor::SetOutput) and the view is given it cooked (CViewedScene::SetCooked) and
//ready to pick (SetMade, so that no click and no Zoom Extents asks a stack for it), if it was
//asked for after the mesh shown; one asked for earlier is let go.  It gives the view a few a tick, as many as
//its budget allows once one is given, as cooking is the makers' but giving the renderer a mesh is the window's thread's:
//the rest wait for the next tick.  The budget is SCULPT_SHOW_PAUSE, or a share of the time since it last looked if
//more, up to SCULPT_SHOW_MOST: a view of a thousand objects draws a frame in about 180 ms, and at 4 ms a tick it took
//seconds to show what had been made.  bAll shows every one, as when the queue has no threads and they were all
//made on the window's thread already.  So a coarse mesh shows while the whole one is made,
//and nothing older than what is shown ever shows.  An object's CInstance goes into the drawn scene with its
//CSculptBuilt's first mesh shown, so nothing asks a stack in the drawn scene for a mesh it hasn't been given: the
//renderer would make it on the window's thread (CRenderScene::Update).
//
//A connection's matrix is its object's from its parent (CSculptInstance::GetLocalMatrix).  The drawn scene makes the world matrices
//from the connections' each frame (CScene::UpdateConnections).
//
//A base may read other CSculptObjects (CSculptBase::NumReads).  FindReads finds who reads whom
//again for every base changed since, and for every base reading a CSculptObject whose CSculptBuilt is new, refusing a read that would close a ring (CSculptBuilt::mbRing; WouldRing says
//beforehand); MarkReaders marks the readers of those to be asked for, and theirs, as a change to what is read makes
//its readers again; and each CSculptBuilt's depth (GetDeepest) lets the page ask for what is read before what reads
//it.  HasReads and GiveReads find the jobs a reader's job reads: the newest asked for of each, or the one shown.
//
//Where an SR_Placed read stands from its reader is found then too, and MarkMoved marks those that have moved since, which the page asks at the end
//of each step: not while something is dragged, as growing a tree again takes longer than a frame.
//
//A compound's operands (CSculptCompoundBase), which aren't in the scene's list, have a CSculptPlaced and a CSculptBuilt each as an
//object does, put in and taken out with the compound and when its base changes (FindOperands).  They're for the Modify tab, which works on
//the editor, for the transform tools and for the reads: an operand is never drawn, and nothing is made of its CSculptBuilt, which
//only has its shape's bounds (KeepOperand).
//
//FindInView finds, for the order the queue makes jobs in, whether any object of each CSculptBuilt is in a view, its shape's bounds
//placed, and whether every object of it is hidden (mbInView, mbAllHidden).
//
//SetSelected is told of each new selection.  AddBrackets makes the lines at the corners of each selected object's box, its shape's
//bounds as it's placed, for those in the view; FindInside finds the objects whose box a rectangle of the picture meets, by the
//rectangle round the box as the eye sees it (GetPictureBounds).  GetSelectedBounds is the box in the world round all of theirs,
//and GetWorldBounds the one round an object with no gap.
//
//An object that shows copies of others (CSculptBase::MakesCopies) is drawn with an instance of their meshes at each place its job
//found, as the others are drawn.  FindCopies makes those that aren't as they should be, after each change to
//any object: made again if there's another job, or something copied has another mesh or colour, and only moved if it was turned or scaled.
//Something copied that's hidden is copied all the same, and is made as soon as what's seen is.
//
//Isolate hides every object that isn't selected without touching its own hidden flag, until EndIsolate or another scene; an object
//made meanwhile is shown.
//Design page: Docs/sculpt/design.md
class CSculptBuilder : public CObject
{
CONSTRUCTABLE(CSculptBuilder);
DESTRUCTABLE(CSculptBuilder);
protected:
	Ptr<CScene>				mpDrawn;
	Ptr<CViewedScene>		mpViewed;  //mpDrawn as the views look at it: given the meshes cooked, and told which to keep.
	CArray<CSculptBuilt>	mapBuilt;
	CArray<CSculptPlaced>	mapPlaced;  //In the scene's order,
	CHashMapSculptPlaced	mcPlaced;  //and each by its CSculptInstance, which it holds.
	CHashMapSculptDrawn		mcByConnection;  //And by its connection in mpDrawn.
	CArray<CSculptPlaced>	mapCopying;  //Those of them that show copies of others.
	CArray<CSculptJob>		mapJobs;  //Asked for and not yet shown, let go of or dropped, the oldest first.
	size					muiRevision;  //The newest job's revision.
	int64					miLastShown;  //When ShowMade last looked, in milliseconds (GetDebugTickCount); 0 before.
	bool					mbDepthsStale;  //A CSculptBuilt was let go of since FindReads: the depths are found again.
	int32					miDeepest;  //The greatest CSculptBuilt::miDepth.
	bool					mbIsolated;  //Isolate has been called, and not EndIsolate since.

public:
	void					Init(Ptr<CViewedScene> pViewed);
	void					Class(void) override;
	void					Free(void) override;

	Ptr<CScene>				GetDrawn(void) const;
	void					Reset(Ptr<CSculptScene> pScene);
	Ptr<CSculptBuilt>		Added(Ptr<CSculptInstance> pInstance);  //Its CSculptBuilt if it's new, and so has nothing asked for yet.
	void					Removed(Ptr<CSculptInstance> pInstance);
	void					ObjectGiven(Ptr<CSculptInstance> pInstance);  //It's of another CSculptObject.
	bool					TakeMade(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptObject> pLike);
	bool					GiveBase(Ptr<CSculptObject> pObject);  //Its base changed: true if its editor did.
	bool					FindOperands(Ptr<CSculptObject> pObject);  //And if it's a compound's, its operands: true if they're others.
	void					KeepOperand(Ptr<CSculptBuilt> pBuilt, CShape* pcShape);
	void					Placed(Ptr<CSculptInstance> pInstance);
	void					FlagsChanged(Ptr<CSculptInstance> pInstance);
	void					GiveMeshes(void);
	void					ColourChanged(Ptr<CSculptInstance> pInstance);
	void					MaterialGiven(Ptr<CSculptObject> pObject);  //Or taken away.

	size					NumBuilt(void);
	Ptr<CSculptBuilt>		GetBuilt(size uiIndex);
	Ptr<CSculptBuilt>		FindBuilt(Ptr<CSculptObject> pObject);
	size					NumPlaced(void);
	Ptr<CSculptPlaced>		GetPlaced(size uiIndex);
	Ptr<CSculptPlaced>		FindPlaced(Ptr<CSculptInstance> pInstance);
	Ptr<CSculptInstance>	FindObject(Ptr<CInstanceMesh> pMesh);  //The object a picked mesh is of; NULL for none.
	bool					FindFacing(SScenePickHit* psHit, SFloat32Vec3* psWay, SFloat32Vec3* psNormal);

	void					Sync(Ptr<CSculptBuilt> pBuilt);
	void					Asked(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CSculptJob> pBefore);
	void					NothingToMake(Ptr<CSculptBuilt> pBuilt);
	bool					ShowMade(bool bAll);
	bool					IsMaking(void);  //Some job asked for isn't shown, let go of or dropped yet, a newer one's elder too.
	size					NumMaking(void);
	bool					IsCoarse(void);  //Some mesh was last asked for at less than the whole density.
	void					FindInView(STurntable* psView, int32 iWidth, int32 iHeight);
	void					SetSelected(Ptr<CSculptSelection> pSelection);
	bool					GetSelectedBounds(SFloat32Bounds* psWorld);
	bool					GetWorldBounds(Ptr<CSculptInstance> pInstance, SFloat32Bounds* psWorld);
	bool					Isolate(void);
	void					EndIsolate(void);
	bool					IsIsolated(void) const;
	void					AddBrackets(CRenderLines* pcLines, SRenderLinesView* psView);
	void					AddOutlines(CRenderLines* pcLines);
	void					FindInside(CArray<CSculptInstance>* papInside, SRenderLinesView* psView, SInt32Vec2* psFrom, SInt32Vec2* psTo);
	void					TakeOutOfScene(void);

	void					FindReads(void);
	bool					Reads(Ptr<CSculptBuilt> pReader, Ptr<CSculptBuilt> pRead);
	bool					WouldRing(Ptr<CSculptObject> pReader, Ptr<CSculptBase> pBase);
	bool					IsMarked(void);
	void					MarkReaders(void);
	int32					GetDeepest(void);
	bool					HasReads(Ptr<CSculptBuilt> pBuilt, bool* pbCoarse);
	void					GiveReads(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	void					MarkMoved(void);  //CSculptBuilt::mbToAsk, as MarkReaders.

protected:
	static bool				GetPictureBounds(SFloat32Vec3* asCorners, SRenderLinesView* psView, SFloat32Vec3* psMinimum, SFloat32Vec3* psMaximum);
	Ptr<CSculptPlaced>		AddPlaced(Ptr<CSculptInstance> pInstance);
	bool					AddOperands(Ptr<CSculptInstance> pInstance);
	void					FindOperandBounds(Ptr<CSculptBuilt> pBuilt, CShape* pcShape);
	Ptr<CSculptBuilt>		BuiltFor(Ptr<CSculptObject> pObject);
	void					DropUnused(Ptr<CSculptBuilt> pBuilt);
	void					Hang(Ptr<CSculptPlaced> pPlaced);
	void					Show(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	void					PutInScene(Ptr<CSculptPlaced> pPlaced);
	void					PutInSceneIfMade(Ptr<CSculptPlaced> pPlaced);
	void					Dress(Ptr<CSculptPlaced> pPlaced);
	void					GiveCooked(Ptr<CSculptBuilt> pBuilt);
	void					TakeOutOfScene(Ptr<CSculptPlaced> pPlaced);
	bool					Unlink(Ptr<CSculptBuilt> pBuilt);
	bool					LinkReads(Ptr<CSculptBuilt> pBuilt);
	void					FindReadsAgain(Ptr<CSculptObject> pObject);
	int32					FindDepth(Ptr<CSculptBuilt> pBuilt);
	void					MarkReadersOf(Ptr<CSculptBuilt> pBuilt);
	Ptr<CSculptJob>			GetReadJob(Ptr<CSculptObject> pObject);
	void					FindPlacings(Ptr<CSculptBuilt> pBuilt, CArraySculptPlacings* pasPlacings);
	Ptr<CSculptBuilt>		FindDrawn(CInstanceMesh* pcMesh);
	void					FindCopied(Ptr<CSculptInstance> pInstance, SSculptCopied* psCopied);
	void					FindCopies(void);
	void					FindCopies(Ptr<CSculptPlaced> pPlaced);
	void					MakeCopies(Ptr<CSculptPlaced> pPlaced);
	void					ShowCopiedInView(void);
};


#endif // __SCULPT_BUILDER_H__
