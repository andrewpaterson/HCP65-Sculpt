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
#ifndef __SCULPT_JOB_H__
#define __SCULPT_JOB_H__
#include "BaseLib/Jobs.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshDisplace.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Material.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/ScenePick.h"
#include "SupportLib/Shape.h"
#include "SupportLib/SolidTexture.h"
#include "ProceduralLib/MeshScatter.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "RenderLib/CookedMesh.h"
#include "SculptJobSlots.h"
#include "SculptScene.h"


class CSculptMapsPart;


#define SCULPT_SMALLEST_CELL	0.05f	//The isosurface octree's cells, smallest
#define SCULPT_LARGEST_CELL		0.8f	//and largest.
#define SCULPT_SHAPE_MODIFIERS	2		//At the bottom of the stack MakeEditor makes: CMeshShapeEditor and CSculptShapeNormals.
#define SCULPT_BAKE_MODIFIERS	2		//At its top: CMeshUnwrap and CMeshBake.  The user's modifiers are between them.


//How a shape is meshed: CMeshShapeEditor's settings.
struct SSculptMeshing
{
	float32	fSmallest;
	float32	fLargest;
	float32	fSplitAngle;  //Radians.
	float32	fCentreTolerance;

	void	Init(void);  //As MakeEditor meshes one.
	void	Read(CMeshShapeEditor* pcFrom);
	void	Give(CMeshShapeEditor* pcTo);
	bool	Same(SSculptMeshing* psOther);
};


//Where a job is, between the thread that described it and the queue's.
enum ESculptJobState
{
	SJS_Described,	//Nobody has been asked to make it.
	SJS_Waiting,	//A queue has it, and hasn't started it (or stopped it, to make it again later).
	SJS_Baking,
	SJS_Baked,		//Its mesh is made.
	SJS_Dropped,	//The queue was given a newer job for its object first, or was stopped: it has no mesh.
};


//What a bake makes of the material's height, beside its colour.
enum ESculptBakeNormals
{
	SBN_None,		//Nothing: the height shades the colour by the bake's relief, if it has any.
	SBN_Bumps,		//The tilted normals as the material's bump image, which the renderer lights each pixel by; no relief.
	SBN_Colours,	//The tilted normals as the colour, -1 to 1 as 0 to 255, drawn unlit; no bump image and no relief.
};


#define SCULPT_JOB_IN_VIEW	2	//A job's priority: some object of its CSculptObject is in view,
#define SCULPT_JOB_CURRENT	1	//or it's the current object's.


//What Sculpt's page shows of one CSculptObject, described, for a CSculptQueue to make: a shape meshed as an isosurface
//(ProceduralLib's CMeshShapeEditor) with the shape's normals (CSculptShapeNormals), the user's modifiers, unwrapped
//(CMeshUnwrap) and a texture baked onto it (CMeshBake).  MakeEditor is an editor whose stack of those modifiers makes
//it, the user's none, and Apply gives such a stack this bake's settings.  Sculpt's own modifiers are found in a stack
//by where they are, SCULPT_SHAPE_MODIFIERS at the bottom and SCULPT_BAKE_MODIFIERS at the top, not by class: the user
//may add an Unwrap of their own.
//
//CopyMeshing copies the shape's meshing (CMeshShapeEditor's cells, split angle and centre tolerance, the Modify tab's
//base row) from the page's stack, and Apply gives it to the stack the mesh is made with.  It's
//MakeEditor's (DefaultMeshing) until then.  A stack with a base's own modifier in the mesher's place has a meshing too, for
//when the material displaces it (GetMeshing), which the base row shows only then (SetDisplaced).
//
//CopyModifiers copies the user's modifiers from the page's stack into mapModifiers, those that are on and shown, as
//modifiers of their classes from SupportLib's Modifier list given their parameters (CopyListedMeshModifier), so the
//page may go on changing its own while this is made; Make copies them again, into the thread's own object system, and
//puts them in the stack it makes the mesh with.  A Displace among them (SupportLib's CMeshDisplace) is given mpDisplacing, the
//object's own material's surface, whatever is shown of the material.  Above an XForm (CMeshXForm) the material goes with the mesh,
//for the bake and a Displace alike (CSculptPlacedTexture).
//
//mpObject is the CSculptObject it is for, and muiRevision which of the jobs asked for that object it is, counted by
//whoever asks: the queue keeps one job waiting for each object, or a coarse one and its whole one, and the asker shows the newest made.
//
//Make makes its mesh on the thread that calls it, in that thread's object system: a worker's (StandardLib's
//ObjectsWorker.h), whose mesh the main object system then adopts, is how a CSculptQueue makes one without the page's
//thread waiting.  For that the shape and the texture must be ones nothing changes while it's made: the page gives a
//copy of its material's graph.  mpMesh is the mesh once the state is SJS_Baked, and mpCooked the mesh cooked as a
//renderer wants it (RenderLib's CCookedMesh), which the queue's thread does too so that the thread which draws
//needn't (CRenderScene::SetCooked).  mpPick is the mesh ready to be picked, with its bounds, made there too for the same
//reason (CViewedScene::SetMade).
//
//Stop, from another thread while it's made, has Make give up as soon as the mesher or the bake notices
//(CMeshShapeEditor::SetStop and CMeshBake::SetStop, between them nearly all of a job's time): Make then returns
//false, with no mesh and its state left as it was, for the queue to say whether it is dropped or made again later
//(Restart).
//
//A job for a base that reads what is made of other CSculptObjects (CSculptBase::ReadsMade) has no shape when it's
//described: mpBase makes it on the maker's thread (CSculptBase::MakeShapeFrom), from the jobs in mapRead, one for each
//of the base's reads of what is made in its order, once each is made (IsReady), and Make displaces it then (Displace, by
//mpDisplacing's height).  The meshes of its SR_Placed reads are its generator's surroundings (GiveSurroundings).  The queue waits
//for those first, and drops this job if one of them is dropped (IsReadDropped).  It holds them, and so their meshes, until its
//asker lets go of them (LetGoOfReads) once it's made or dropped: one replaced meanwhile goes then.
//
//A base whose mesh is its own (mpSource: CSculptBase::MakeSource) has it made by its own modifier in place of the shape's mesher, and
//mpShape still gives it its normals.  A generator among those (CMeshGenerator) makes a coarse job's coarsely, and stops as the mesher
//does.  With no texture nothing is unwrapped or baked: the mesh has one plain material, which an
//object with no material puts its colour's in place of (MakePlainMaterial, CSculptBuilder).
//
//An object of several material slots has what each is baked with in mapSlots, in place of mpTexture and its size: the stack makes the
//mesh, and each slot's faces are then unwrapped and baked alone (BakeSlots).  So has one of a single slot whose generator has sheets
//(CMeshSheet): the faces of a sheet aren't unwrapped, as they have UVs in its image, which is baked from the sheet's own mesh with its
//slot's texture.  A generator's textures are read through where it puts them on its mesh (CMeshGenerator::PlaceTexture).
//
//A base that shows copies of others (CSculptBase::MakesCopies) has no mesh made: ScatterCopies finds where each copy goes, masPlaces, on the
//mesh of the surface it reads, as thick as mpDisplacing, its material's surface, is bright there.
//
//The state and the stop are read and written by both threads (atomically); everything else is set before a queue is
//given it, and what is made (mpMesh, mpCooked, mpPick, masPlaces) by the queue's thread before it says SJS_Baked.  mapRead
//is the queue's from when it's asked for until it's made or dropped.  Its priority changes while it waits only through the
//queue (CSculptQueue::SetPriority), which reads it under its mutex.
class CSculptJob : public CObject
{
CONSTRUCTABLE(CSculptJob);
DESTRUCTABLE(CSculptJob);
public:
	Ptr<CShape>				mpShape;
	Ptr<CSculptBase>		mpSource;  //Whose own mesh it is, not meshed from mpShape; NULL if it is.
	Ptr<CSolidTexture>		mpTexture;  //NULL for an object with no material.
	CArray<CSculptJobSlot>	mapSlots;  //One for each slot of an object of several; empty for one of one.
	float32					mfTexelsPerUnit;
	int32					miLargestImage;  //Texels a side: an object too large for it is baked at fewer a unit.  0 for any size.
	bool					mbTwoSided;  //Its material is, for one with no slots in mapSlots.
	float32					mfDensityShare;  //How much of the whole density mfTexelsPerUnit is: a coarse job's is less than 1.
	int						miSamples;  //CMeshBake's: the most each way in a texel.
	float32					mfRelief;
	SFloat32Vec3			msLight;  //A unit.
	bool					mbCoarse;  //At less than the whole density, to show a change as it's made.  Made before whole ones.
	Ptr<CSculptObject>		mpObject;  //What it is made for.  NULL is an object of its own, which no other job replaces.
	size					muiRevision;  //Which of its object's jobs: the asker's count.
	//noinspection LockConsistency: set before the job is given to the queue, then changed and read under the queue's mutex.
	int32					miPriority;  //Among jobs alike, a higher first: what is in view, the current object's (SCULPT_JOB_IN_VIEW).
	//noinspection LockConsistency: as miPriority.
	bool					mbHidden;  //Every object of its CSculptObject is hidden: made after every other job.
	size					muiBegun;  //The queue's count of jobs begun when a maker began it; 0 until then.
	ESculptBakeNormals		meNormals;
	CArray<CMeshModifier>	mapModifiers;  //The user's, copied, those on and shown, in the stack's order.
	SSculptMeshing			msMeshing;  //The shape's.
	Ptr<CSculptBase>		mpBase;  //Set for a base that reads what is made: the shape is made from mapRead's meshes.
	CArray<CSculptRead>		mapRead;  //The jobs whose meshes mpBase reads, in its reads' order.
	Ptr<CSolidTexture>		mpDisplacing;  //The material's surface, whose height a Displace modifier moves the mesh by,
	float32					mfDisplacement;  //and mpBase's shape is moved by this many times.
	Ptr<CMesh>				mpMesh;
	Ptr<CCookedMesh>		mpCooked;
	Ptr<CScenePickMade>		mpPick;
	CArrayScatterPlaces		masPlaces;  //In mpBase's own space, for one that makes copies.

protected:
	int32					miState;
	int32					miStop;  //Not zero once Stop is called.

public:
	void	Init(Ptr<CShape> pShape, Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, int iSamples, float32 fRelief, SFloat32Vec3* psLight, bool bCoarse, ESculptBakeNormals eNormals = SBN_None);
	void	Class(void) override;
	void	Free(void) override;

protected:
	void	Apply(CMeshEditor* pcEditor, Ptr<CShape> pShape);
	void	ApplyBake(CMeshBake* pcBake);
	Ptr<CMesh>			BakeTexture(Ptr<CMesh> pMesh, Ptr<CSolidTexture> pTexture, bool bBumps, CJobs* pcJobs);
	int32				NumMaterials(CMeshGenerator* pcGenerator);
	int32				GetMaterialSlot(int32 iMaterial, CMeshGenerator* pcGenerator);
	Ptr<CMesh>			BakeSlots(CMesh* pcMesh, CMeshGenerator* pcGenerator, CJobs* pcJobs);
	Ptr<CMaterial>		BakeSlot(CMesh* pcMesh, int32 iSlot, CMeshGenerator* pcGenerator, SFloat4x4* psXForms, CJobs* pcJobs);
	Ptr<CMaterial>		BakeSheet(CMeshGenerator* pcGenerator, int32 iSheet, CJobs* pcJobs);
	Ptr<CSolidTexture>	PlaceTexture(CMeshGenerator* pcGenerator, int32 iSlot, Ptr<CSolidTexture> pTexture, SFloat4x4* psXForm);
	void				GiveHeights(CMeshDisplace* pcDisplace, CMeshGenerator* pcGenerator, SFloat4x4* psXForm);
	void				GiveSurroundings(CMeshGenerator* pcGenerator);
	bool				ScatterCopies(void);
	void				GiveTwoSided(CMesh* pcMesh);
	Ptr<CMeshEditor>	MakeStack(CArray<CMeshModifier>* papModifiers, bool bBake);
	void				TakeMade(Ptr<CMesh> pMesh);
	static void			SetStops(CMeshEditor* pcEditor, int32* piStop);
	static void			CopyModifiers(ELifetime eLifetime, CMeshEditor* pcEditor, int32 iBelow, CArray<CMeshModifier>* papDest);

public:
	static Ptr<CMeshEditor>	MakeEditor(ELifetime eLifetime = LT_Persistent, CSculptBase* pcBase = NULL);
	static bool				GiveBase(CMeshEditor* pcEditor, CSculptBase* pcBase);
	static Ptr<CMaterial>	MakePlainMaterial(ELifetime eLifetime, ARGB32 uiColour);
	static Ptr<CMaterial>	MakeDefaultMaterial(void);  //A mesh's own where nothing is baked, which an object's colour takes the place of.
	static CMeshGenerator*	GetGenerator(CMeshEditor* pcEditor);  //What makes the stack's mesh, NULL if none does.
	static int32			NumUserModifiers(CMeshEditor* pcEditor);
	static int32			UserModifierIndex(int32 iModifier);  //The stack's index of the user's iModifier'th.
	static Ptr<CMeshBake>	GetBake(CMeshEditor* pcEditor);
	static Ptr<CMeshUnwrap>	GetUnwrap(CMeshEditor* pcEditor);
	static Ptr<CMeshShapeEditor>	GetShapeEditor(CMeshEditor* pcEditor);  //NULL if a base's own modifier is there.
	static Ptr<CMeshShapeEditor>	GetMeshing(CMeshEditor* pcEditor);  //How the shape is meshed: GetShapeEditor's, or what's kept beside a base's own.
	static bool				SetDisplaced(CMeshEditor* pcEditor, bool bDisplaced);
	static bool				IsDisplaced(CMeshEditor* pcEditor);
	static void				DefaultMeshing(CMeshEditor* pcEditor);
	static bool				IsDefaultMeshing(CMeshEditor* pcEditor);
	void					CopyMeshing(CMeshEditor* pcEditor);
	void					CopyModifiers(CMeshEditor* pcEditor);
	Ptr<CMesh>				MakeMesh(ELifetime eLifetime, CMeshEditor* pcEditor, int32 iModifiers, SFloat4x4* psXForms);
	static void				GetXForms(CArray<CMeshModifier>* papModifiers, SFloat4x4* psDest);
	static void				GetXForms(CMeshEditor* pcEditor, SFloat4x4* psDest);
	void					Apply(CMeshEditor* pcEditor);
	static Ptr<CShape>		Displace(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface, float32 fDisplacement, float32 fSmallest);
	void					SetReads(Ptr<CSculptBase> pBase, float32 fDisplacement);
	Ptr<CMesh>				GetMade(size uiRead);  //The mesh of the base's uiRead'th read, if it's SR_Made: on the maker's thread.
	bool					IsReady(void);
	bool					IsReadDropped(void);
	void					LetGoOfReads(void);
	void					DescribeMaps(CArray<CSculptMapsPart>* papParts);
	bool					Make(CJobs* pcJobs);  //On pcJobs' threads too, if it isn't NULL (CMeshBake::SetJobs).  False if stopped.
	void					Stop(void);
	bool					IsStopped(void);
	void					Restart(void);  //Stopped, to be made again: not stopped, and waiting.
	void					SetFor(Ptr<CSculptObject> pObject, size uiRevision);

	ESculptJobState	GetState(void);
	void				SetState(ESculptJobState eState);
	bool				IsBaked(void);
	bool				IsDropped(void);
};


#endif // __SCULPT_JOB_H__
