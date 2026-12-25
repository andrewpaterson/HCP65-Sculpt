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
#ifndef __SCULPT_PLACED_H__
#define __SCULPT_PLACED_H__
#include "BaseLib/Float32Bounds.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshEditor.h"
#include "SceneViewLib/Turntable.h"
#include "SculptJob.h"
#include "SculptScene.h"


class CSculptPlaced;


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
typedef CArrayTemplate<CSculptPlaced*>	CArraySculptPlaced;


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
	CArraySculptPlaced	mapcPlaced;  //The objects of it, which the builder holds.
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
	bool				mbToAsk;  //Something changed it: to be asked for when the baker next asks (CSculptBaker::BakeMarked).
	bool				mbModified;  //Its stack is one of those the Modify tab shows.
	bool				mbOperand;  //It's an operand's (CSculptPlaced::mbOperand): nothing is made of it but what its compound reads.

	void	Init(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor);
	void	Class(void) override;
	void	Free(void) override;

	size				NumPlaced(void);
	Ptr<CSculptPlaced>	GetPlaced(size uiIndex);
	void				RemovePlaced(CSculptPlaced* pcPlaced);
	void				Forget(CSculptJob* pcJob);  //It's shown, let go of or dropped.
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
	Ptr<CInstanceMesh>	GetMesh(void);  //Its own, which one that shows copies hasn't.
	void				SetBuilt(Ptr<CSculptBuilt> pBuilt);
	bool				IsShown(void);
	void				ShowOrHide(void);  //In the drawn scene, as IsShown says.
	bool				IsInView(SSculptSeen* psSeen);  //Its shape's bounds are, as it's placed.
	bool				GetCorners(SFloat32Vec3* asCorners);
	bool				MakesCopies(void);
	size				NumCopies(void);  //How many places it has copies at.
	bool				GetCopy(size uiPlace, size* puiCopied, SFloat4x4* psLocal);
	void				PlaceCopies(void);
	void				Dress(void);  //Its colour's plain material is its own, if its object has no material.
	static void			DressMesh(CInstanceMesh* pcMesh, CSculptInstance* pcInstance, const char* szName);
};


#endif // __SCULPT_PLACED_H__
