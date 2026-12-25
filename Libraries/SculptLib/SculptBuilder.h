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
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshEditor.h"
#include "BaseLib/Float32Bounds.h"
#include "SupportLib/Scene.h"
#include "RenderLib/RenderLines.h"
#include "SceneViewLib/Turntable.h"
#include "SceneViewLib/ViewedScene.h"
#include "SculptJob.h"
#include "SculptScene.h"
#include "SculptSelection.h"


#define SCULPT_SHOW_PAUSE	4	//The fewest milliseconds of a tick ShowMade may spend giving the view meshes, once it has given one;
#define SCULPT_SHOW_SHARE	4	//a quarter of the time since it last looked, if more, as a long frame draws many objects;
#define SCULPT_SHOW_MOST	50	//and at most this.


#define SCULPT_PLACING_SAME		1e-4f	//Placings nearer than this are the same (CSculptBuilder::FindMoved): two objects moved together differ by rounding.
#define SCULPT_BRACKET_SHARE	0.2f	//Of a box's side, each of the lines at its corners that says an object is selected.
#define SCULPT_BRACKET_GAP		0.01f	//Of a box's longest side, how far they're outside it, so that they aren't in a box's own faces.


typedef CArrayTemplate<SFloat4x4>	CArraySculptPlacings;


//What a view of so many pixels sees, for whether something's in it: its camera, and half its width and height at the eye and how
//much more they are a unit further on, which in a flat view is nothing, and it sees what's behind its eye too.
struct SSculptSeen
{
	SFloat4x4	sCamera;
	float32		fAcross;
	float32		fUpward;
	float32		fTanAcross;
	float32		fTanUpward;
	bool		bFlat;

	bool	Init(STurntable* psView, int32 iWidth, int32 iHeight);  //False if it has no size yet.
	bool	Sees(SFloat32Vec3* psCentre, float32 fRadius);  //Some of the sphere.
};


//One of the objects a scatter copies, as it was when the copies were last made (CSculptBuilder::FindCopies).
struct SSculptCopied
{
	CMeshEditor*	pcEditor;  //Whose mesh its copies are; NULL while it has none, and then there are no copies of it.
	CMaterial*		pcPlain;  //Its colour's, NULL if it has a material.
	CSculptJob*		pcMade;  //What the mesh is, for its bounds.
	SFloat4x4		sStands;  //Its turn and its scale in the world, about its pivot, which stands at each place.
};


typedef CArrayTemplate<SSculptCopied>	CArraySculptCopied;


//What a CSculptBuilder keeps for one CSculptObject whose base makes a mesh: its editor, whose stack is the object's
//(the Modify tab's, for the current object's), which of the jobs asked for it was asked last and which is shown, and
//its shape's bounds, in its own space, as the last job asked for had it.  And who reads whom:
//the CSculptBuilts its base reads, those whose bases read it, and how deep it is in that, so what is read is asked for
//first.
class CSculptBuilt : public CObject
{
CONSTRUCTABLE(CSculptBuilt);
DESTRUCTABLE(CSculptBuilt);
public:
	Ptr<CSculptObject>	mpObject;
	Ptr<CMeshEditor>	mpEditor;
	size				muiAsked;  //The revision of the last job asked for it; 0 for none.
	size				muiShown;  //The revision of the job whose mesh is its editor's output; 0 for none.
	bool				mbCoarseAsked;  //The last job asked for is coarse: the whole one is still to ask for.
	bool				mbCoarseShown;  //The mesh shown is coarse.
	bool				mbMeshShown;  //Its editor's output is a mesh a job made, which its objects are drawn with.
	SFloat32Bounds		msBounds;  //Its shape's; empty for none known, as a base that can't say.
	Ptr<CSculptJob>		mpAsked;  //The last job asked for, until it is shown, let go of or dropped.
	Ptr<CSculptJob>		mpBefore;  //The coarse job mpAsked is the whole of, to show before it, until it's shown, let go of or dropped; NULL for none.
	bool				mbInView;  //Some object of it was in the view at the last FindInView.
	bool				mbAllHidden;  //Every object of it was hidden at the last FindInView.
	Ptr<CSculptJob>		mpMade;  //The job whose mesh is shown, for what reads it; NULL for none.
	CArray<CSculptBuilt>	mapReads;  //Those its base reads (CSculptBase::GetRead) that have a CSculptBuilt, each once.
	CArray<CSculptBuilt>	mapReaders;  //Those whose bases read it.
	Ptr<CSculptBase>	mpReadsOf;  //The base mapReads was found from.
	CArraySculptPlacings	masPlacings;  //Where each SR_Placed read of its base's stood from it for the last job asked for.
	int32				miDepth;  //0 if it reads nothing, otherwise one more than the deepest it reads.
	bool				mbRing;  //A read of its base's would close a ring, and was refused: nothing is made of it.
	bool				mbToAsk;  //To be asked for at the page's Rebake, now going on.
	bool				mbModified;  //Its stack is one of those the Modify tab shows.
	bool				mbApplied;  //An undo or a redo now going on changed it: to be asked for at its end.
	bool				mbOperand;  //It's an operand's (CSculptPlaced::mbOperand): nothing is made of it but what its compound reads.

	void	Init(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor);
	void	Class(void) override;
	void	Free(void) override;
};


//What a CSculptBuilder keeps for one object of the scene: its CInstance in the drawn scene, with one connection, which
//hangs from its parent's, and the CSculptBuilt of its CSculptObject (NULL for a base of no mesh).
//
//One that shows copies of others (CSculptBase::MakesCopies) has an instance mesh for each, with a connection of its own that hangs from
//the object's.
class CSculptPlaced : public CObject
{
CONSTRUCTABLE(CSculptPlaced);
DESTRUCTABLE(CSculptPlaced);
public:
	Ptr<CSculptInstance>	mpInstance;
	Ptr<CSculptBuilt>		mpBuilt;
	Ptr<CInstance>			mpDrawn;
	bool					mbInScene;  //mpDrawn is in the drawn scene: from its CSculptBuilt's first mesh shown.
	bool					mbSelected;  //It's in the selection last given (CSculptBuilder::SetSelected).
	bool					mbSetAside;  //Not shown while others are isolated (CSculptBuilder::Isolate), whatever its own flag says.
	bool					mbOperand;  //It's a compound's operand (CSculptCompoundBase), and so never in the drawn scene.
	Ptr<CSculptJob>			mpCopiesOf;  //The job whose places its copies are at; NULL for none.
	CArraySculptCopied		masCopied;  //What its base copies, in its order, as they were then.

	void				Init(Ptr<CSculptInstance> pInstance, Ptr<CSculptBuilt> pBuilt);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CConnection>	GetConnection(void);
	void				SetBuilt(Ptr<CSculptBuilt> pBuilt);
	bool				IsShown(void);
	bool				MakesCopies(void);
	void				Dress(void);  //Its colour's plain material is its own, if its object has no material.
	static void			DressMesh(CInstanceMesh* pcMesh, CSculptInstance* pcInstance, const char* szName);
};


typedef CHashMapPrimitiveTemplate<CSculptInstance*, CSculptPlaced*>	CHashMapSculptPlaced;
typedef CHashMapPrimitiveTemplate<CConnection*, CSculptPlaced*>		CHashMapSculptDrawn;


//Keeps SupportLib's scene, the drawn scene, in step with Sculpt's: for each object a CInstance
//(CSculptPlaced), placed where its position, rotation and scale put it from its parent's, hidden when the object is;
//and for each CSculptObject whose base makes a mesh, a mesh editor (CSculptBuilt), which two objects of one
//CSculptObject share, as Max's instances share their object.  An editor is made by CSculptJob::MakeEditor, transient,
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
//A matrix is made from the position, then the rotation as three angles in radians, about x, then y, then z (Max's
//Euler XYZ), then the scale (LocalMatrix); with vectors on the left, as SupportLib's matrices are, the scale is the
//first row of the product.  The drawn scene makes the world matrices from the connections' each frame
//(CScene::UpdateConnections).
//
//A base may read other CSculptObjects (CSculptBase::NumReads).  FindReads finds who reads whom
//again for every base changed since, and for every base reading a CSculptObject whose CSculptBuilt is new, refusing a read that would close a ring (CSculptBuilt::mbRing; WouldRing says
//beforehand); MarkReaders marks the readers of those to be asked for, and theirs, as a change to what is read makes
//its readers again; and each CSculptBuilt's depth (GetDeepest) lets the page ask for what is read before what reads
//it.  HasReads and GiveReads find the jobs a reader's job reads: the newest asked for of each, or the one shown.
//
//Where an SR_Placed read stands from its reader is found then too, and FindMoved finds those that have moved since, which the page asks at the end
//of each step: not while something is dragged, as growing a tree again takes longer than a frame.
//
//A compound's operands (CSculptCompoundBase), which aren't in the scene's list, have a CSculptPlaced and a CSculptBuilt each as an
//object does, put in and taken out with the compound and when its base changes (FindOperands).  They're for the Modify tab, which works on
//the editor, for the transform tools and for the reads: an operand is never drawn, and nothing is made of its CSculptBuilt, which
//only has its shape's bounds (KeepOperand).
//
//IsInView says whether any object of a CSculptBuilt is in a view, its shape's bounds placed, for the order the queue
//makes jobs in; IsHidden whether every object of it is hidden.  FindInView says both of every
//CSculptBuilt at once, in one pass over the objects (mbInView, mbAllHidden), as a change to a thousand would take a
//million looks one by one.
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
	static bool				IsPlacedInView(Ptr<CSculptPlaced> pPlaced, SFloat32Bounds* psLocal, SSculptSeen* psSeen);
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
	size					NumCopies(Ptr<CSculptPlaced> pPlaced);  //How many places it has copies at.
	bool					GetCopy(Ptr<CSculptPlaced> pPlaced, size uiPlace, size* puiCopied, SFloat4x4* psLocal);
	Ptr<CSculptInstance>	FindObject(Ptr<CInstanceMesh> pMesh);  //The object a picked mesh is of; NULL for none.
	bool					FindFacing(SScenePickHit* psHit, SFloat32Vec3* psWay, SFloat32Vec3* psNormal);

	void					Sync(Ptr<CSculptBuilt> pBuilt);
	void					Asked(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CSculptJob> pBefore);
	void					NothingToMake(Ptr<CSculptBuilt> pBuilt);
	bool					ShowMade(bool bAll);
	bool					IsMaking(void);
	size					NumMaking(void);
	bool					IsCoarse(void);  //Some mesh is, or was last asked for, at less than the whole density.
	void					FindInView(STurntable* psView, int32 iWidth, int32 iHeight);
	bool					IsInView(Ptr<CSculptBuilt> pBuilt, STurntable* psView, int32 iWidth, int32 iHeight);
	bool					IsHidden(Ptr<CSculptBuilt> pBuilt);
	void					SetSelected(Ptr<CSculptSelection> pSelection);
	bool					GetSelectedBounds(SFloat32Bounds* psWorld);
	bool					GetWorldBounds(Ptr<CSculptInstance> pInstance, SFloat32Bounds* psWorld);
	bool					Isolate(void);
	void					EndIsolate(void);
	bool					IsIsolated(void) const;
	void					AddBrackets(CRenderLines* pcLines, SRenderLinesView* psView);
	void					AddOutlines(CRenderLines* pcLines);
	void					FindInside(CArray<CSculptInstance>* papInside, SRenderLinesView* psView, SInt32Vec2* psFrom, SInt32Vec2* psTo);
	Ptr<CSculptJob>			FindAsked(Ptr<CSculptBuilt> pBuilt);
	void					TakeOutOfScene(void);

	void					FindReads(void);
	bool					Reads(Ptr<CSculptBuilt> pReader, Ptr<CSculptBuilt> pRead);
	bool					WouldRing(Ptr<CSculptObject> pReader, Ptr<CSculptBase> pBase);
	void					MarkReaders(void);
	int32					GetDeepest(void);
	bool					HasReads(Ptr<CSculptBuilt> pBuilt, bool* pbCoarse);
	void					GiveReads(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	bool					FindMoved(void);  //Marks them (CSculptBuilt::mbApplied); false for none.

	static void				LocalMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest);
	static void				WorldMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest);
	static bool				LocalFromWorld(SFloat4x4* psWorld, SFloat4x4* psParent, SFloat4x4* psDest);
	static bool				PlaceUnder(CSculptInstance* pcInstance, Ptr<CSculptInstance> pParent);  //Placed from pParent, or from the world for NULL, where it is in the world.  False, and as it was, for a parent that's flat.
	static void				SetPlace(CSculptInstance* pcInstance, SFloat4x4* psLocal);
	static void				TurnMatrix(SFloat32Vec3* psRotation, SFloat4x4* psDest);
	static void				TurnFromMatrix(SFloat4x4* psMatrix, SFloat32Vec3* psRotation);

protected:
	static bool				GetCorners(Ptr<CSculptPlaced> pPlaced, SFloat32Vec3* asCorners);
	static bool				GetPictureBounds(SFloat32Vec3* asCorners, SRenderLinesView* psView, SFloat32Vec3* psMinimum, SFloat32Vec3* psMaximum);
	Ptr<CSculptPlaced>		AddPlaced(Ptr<CSculptInstance> pInstance);
	bool					AddOperands(Ptr<CSculptInstance> pInstance);
	void					FindOperandBounds(Ptr<CSculptBuilt> pBuilt, CShape* pcShape);
	Ptr<CSculptBuilt>		BuiltFor(Ptr<CSculptObject> pObject);
	void					DropUnused(Ptr<CSculptBuilt> pBuilt);
	void					Hang(Ptr<CSculptPlaced> pPlaced);
	static void				ShowOrHide(Ptr<CSculptPlaced> pPlaced);
	void					Show(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	void					PutInScene(Ptr<CSculptPlaced> pPlaced);
	void					Dress(Ptr<CSculptPlaced> pPlaced);
	void					GiveCooked(Ptr<CSculptBuilt> pBuilt);
	void					TakeOutOfScene(Ptr<CSculptPlaced> pPlaced);
	bool					IsUsed(Ptr<CSculptBuilt> pBuilt);
	bool					Unlink(Ptr<CSculptBuilt> pBuilt);
	bool					LinkReads(Ptr<CSculptBuilt> pBuilt);
	void					FindReadsAgain(Ptr<CSculptObject> pObject);
	int32					FindDepth(Ptr<CSculptBuilt> pBuilt);
	void					MarkReadersOf(Ptr<CSculptBuilt> pBuilt);
	Ptr<CSculptJob>			GetReadJob(Ptr<CSculptObject> pObject);
	Ptr<CSculptInstance>	FindInstanceOf(Ptr<CSculptBuilt> pBuilt);
	void					FindPlacings(Ptr<CSculptBuilt> pBuilt, CArraySculptPlacings* pasPlacings);
	void					LetGo(Ptr<CSculptJob> pJob);
	Ptr<CSculptBuilt>		FindDrawn(CInstanceMesh* pcMesh);
	void					FindCopied(Ptr<CSculptInstance> pInstance, SSculptCopied* psCopied);
	void					FindCopies(void);
	void					FindCopies(Ptr<CSculptPlaced> pPlaced);
	void					MakeCopies(Ptr<CSculptPlaced> pPlaced);
	void					PlaceCopies(Ptr<CSculptPlaced> pPlaced);
	void					ShowCopiedInView(void);
};


#endif // __SCULPT_BUILDER_H__
