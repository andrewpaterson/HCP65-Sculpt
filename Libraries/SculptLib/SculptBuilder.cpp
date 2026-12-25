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
#include "BaseLib/Float4x4.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptBuilder.h"
#include "SculptCompound.h"


#define SCULPT_SHOW_PAUSE	4	//The fewest milliseconds of a tick ShowMade may spend giving the view meshes, once it has given one;
#define SCULPT_SHOW_SHARE	4	//a quarter of the time since it last looked, if more, as a long frame draws many objects;
#define SCULPT_SHOW_MOST	50	//and at most this.


//////////////////////////////////////////////////////////////////////////
//
// An empty drawn scene, which pViewed is to be given.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Init(Ptr<CViewedScene> pViewed)
{
	PreInit();
	mpDrawn = OTMalloc<CScene>();
	mpViewed = pViewed;
	mapBuilt.Init();
	mapPlaced.Init();
	mcPlaced.Init();
	mcByConnection.Init();
	mapCopying.Init();
	mapJobs.Init();
	muiRevision = 0;
	miLastShown = 0;
	mbDepthsStale = false;
	mbIsolated = false;
	miDeepest = 0;
	PostInit();
}


void CSculptBuilder::Class(void)
{
	Transient();  //The page's: made again each run.
	M_Pointer(mpDrawn);
	M_Pointer(mpViewed);
	M_Embedded(mapBuilt);
	M_Embedded(mapPlaced);
	U_Unknown(CHashMapSculptPlaced, mcPlaced);
	U_Unknown(CHashMapSculptDrawn, mcByConnection);
	M_Embedded(mapCopying);
	M_Embedded(mapJobs);
	U_Size(muiRevision);
	U_Int64(miLastShown);
	U_Bool(mbDepthsStale);
	U_Int32(miDeepest);
	U_Bool(mbIsolated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Free(void)
{
	mcByConnection.Kill();
	mcPlaced.Kill();
}


Ptr<CScene> CSculptBuilder::GetDrawn(void) const { return mpDrawn; }
size CSculptBuilder::NumBuilt(void) { return mapBuilt.NumElements(); }
Ptr<CSculptBuilt> CSculptBuilder::GetBuilt(size uiIndex) { return mapBuilt.Get(uiIndex); }
size CSculptBuilder::NumPlaced(void) { return mapPlaced.NumElements(); }
Ptr<CSculptPlaced> CSculptBuilder::GetPlaced(size uiIndex) { return mapPlaced.Get(uiIndex); }
bool CSculptBuilder::IsMaking(void) { return mapJobs.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// pcJob's asker is done with it, and so, if it's made or dropped, is it
// with the jobs it read.  One the queue still has goes on reading them.
//
//////////////////////////////////////////////////////////////////////////
static void LetGoOfJob(CSculptJob* pcJob)
{
	if (pcJob->IsBaked() || pcJob->IsDropped())
	{
		pcJob->LetGoOfReads();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The drawn scene is pScene's from now: what was kept for another's goes,
// with the jobs asked for it, which the queue makes all the same and are
// let go of; each object has its CInstance, out of the drawn scene until
// its CSculptObject's first job is made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Reset(Ptr<CSculptScene> pScene)
{
	size	i;

	mbIsolated = false;
	TakeOutOfScene();
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		mapBuilt.Get(i)->mapReads.RemoveAll();
		mapBuilt.Get(i)->mapReaders.RemoveAll();
		mapBuilt.Get(i)->mapcPlaced.ReInit();
		mpViewed->SetMade(mapBuilt.Get(i)->mpEditor, NULL);
	}
	for (i = 0; i < mapJobs.NumElements(); i++)
	{
		LetGoOfJob(&mapJobs.Get(i));
	}
	mcPlaced.ReInit();
	mcByConnection.ReInit();
	mapCopying.RemoveAll();
	mapPlaced.RemoveAll();
	mapBuilt.RemoveAll();
	mapJobs.RemoveAll();
	mbDepthsStale = true;
	miDeepest = 0;
	for (i = 0; i < pScene->NumObjects(); i++)
	{
		AddPlaced(pScene->GetObjectAt(i));
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		Hang(mapPlaced.Get(i));  //Once every object has its connection, as a parent may come after its child.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance, an object new to the scene, has its CInstance, placed and
// hung from its parent's, which must already have theirs, and drawn at
// once if its CSculptObject's mesh is made.  Its CSculptBuilt if that's
// new too, for the page to ask a job for.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::Added(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;
	bool				bNew;
	size				i;

	bNew = FindBuilt(pInstance->mpObject).IsNull();
	pPlaced = AddPlaced(pInstance);
	Hang(pPlaced);
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (&mapPlaced.GetPlain(i)->mpInstance->mpParent == &pInstance)
		{
			Hang(mapPlaced.Get(i));  //One put back before its parent was.
		}
	}
	if (bNew)
	{
		return pPlaced->mpBuilt;
	}
	PutInSceneIfMade(pPlaced);
	FindCopies();
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's record, its CSculptObject's too if it's the first object
// of it, and a compound's operands'.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPlaced> CSculptBuilder::AddPlaced(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = OTMalloc<CSculptPlaced>(pInstance, BuiltFor(pInstance->mpObject));
	mapPlaced.Add(pPlaced);
	*mcPlaced.Put(&pInstance) = &pPlaced;
	*mcByConnection.Put(&pPlaced->GetConnection()) = &pPlaced;
	if (pPlaced->mpBuilt.IsNotNull() && pPlaced->MakesCopies())
	{
		mapCopying.Add(pPlaced);
	}
	Dress(pPlaced);
	pPlaced->mbOperand = CSculptCompoundBase::IsOperand(&pInstance);
	if (pPlaced->mbOperand && pPlaced->mpBuilt.IsNotNull())
	{
		pPlaced->mpBuilt->mbOperand = true;
		FindOperandBounds(pPlaced->mpBuilt, &pInstance->mpObject->mpBase->MakeShape());
	}
	AddOperands(pInstance);
	return pPlaced;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of pInstance's operands that have no record have one, if it's a
// compound.  False if they all had.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::AddOperands(Ptr<CSculptInstance> pInstance)
{
	CSculptCompoundBase*	pcCompound;
	Ptr<CSculptInstance>	pOperand;
	bool					bAdded;
	size					i;

	bAdded = false;
	pcCompound = CSculptCompoundBase::From(&pInstance);
	for (i = 0; (pcCompound != NULL) && (i < pcCompound->NumOperands()); i++)
	{
		pOperand = pcCompound->GetOperand(i)->mpInstance;
		if (FindPlaced(pOperand).IsNull())
		{
			Hang(AddPlaced(pOperand));
			bAdded = true;
		}
	}
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// pObject was given another base: those that were its operands and aren't
// go, and those that are and weren't have theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::FindOperands(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptPlaced>		pPlaced;
	Ptr<CSculptInstance>	pCompound;
	CArray<CSculptInstance>	apGone;
	bool					bChanged;
	size					i;

	apGone.Init();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (pPlaced->mpInstance->mpObject == pObject)
		{
			pCompound = pPlaced->mpInstance;
		}
		if (pPlaced->mbOperand && (pPlaced->mpInstance->mpParent->mpObject == pObject) && !CSculptCompoundBase::IsOperand(&pPlaced->mpInstance))
		{
			apGone.Add(pPlaced->mpInstance);
		}
	}
	bChanged = apGone.NumElements() > 0;
	for (i = 0; i < apGone.NumElements(); i++)
	{
		Removed(apGone.Get(i));
	}
	apGone.Kill();
	if (pCompound.IsNotNull())
	{
		bChanged |= AddOperands(pCompound);
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindOperandBounds(Ptr<CSculptBuilt> pBuilt, CShape* pcShape)
{
	pBuilt->msBounds.Init();
	if ((pcShape != NULL) && HasSculptEnds(pcShape))
	{
		pcShape->GetBounds(&pBuilt->msBounds);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt, an operand's, is as it's to be, its shape pcShape (NULL for none):
// nothing is made of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::KeepOperand(Ptr<CSculptBuilt> pBuilt, CShape* pcShape)
{
	NothingToMake(pBuilt);
	FindOperandBounds(pBuilt, pcShape);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's CSculptBuilt, made if there's none.  NULL for a base of no
// mesh.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::BuiltFor(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CMeshEditor>	pEditor;

	if (pObject.IsNull() || pObject->mpBase.IsNull() || !pObject->mpBase->MakesMesh())
	{
		return NULL;
	}
	pBuilt = FindBuilt(pObject);
	if (pBuilt.IsNull())
	{
		pEditor = CSculptStack::MakeEditor(LT_Transient, &pObject->mpBase);
		if (pObject->mpModifiers.IsNotNull())
		{
			pObject->mpModifiers->Give(&pEditor);
		}
		FindReadsAgain(pObject);
		pBuilt = OTMalloc<CSculptBuilt>(pObject, pEditor);
		mapBuilt.Add(pBuilt);
	}
	return pBuilt;
}


//////////////////////////////////////////////////////////////////////////
//
// pPlaced's connection hangs from its object's parent's (from the world
// for none) where its object's place puts it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Hang(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CConnection>	pConnection;
	Ptr<CSculptPlaced>	pParent;

	pConnection = pPlaced->GetConnection();
	pParent = FindPlaced(pPlaced->mpInstance->mpParent);
	pConnection->mpParent = pParent.IsNotNull() ? pParent->GetConnection() : Ptr<CConnection>();
	pPlaced->mpInstance->GetLocalMatrix(&pConnection->msLocalMatrix);
	pPlaced->mpInstance->GetWorldMatrix(&pConnection->msWorldMatrix);
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance has gone from the scene, and its CInstance goes with it; so
// does its CSculptObject's editor if no other object has it, and the jobs
// asked for it, which the queue makes all the same and are let go of.
// Its children are hung again by whoever took it away (Placed); a
// compound's operands go with it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Removed(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>		pPlaced;
	Ptr<CSculptBuilt>		pBuilt;
	CSculptCompoundBase*	pcCompound;
	size					i;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull())
	{
		return;
	}
	pcCompound = CSculptCompoundBase::From(&pInstance);
	for (i = 0; (pcCompound != NULL) && (i < pcCompound->NumOperands()); i++)
	{
		Removed(pcCompound->GetOperand(i)->mpInstance);
	}
	TakeOutOfScene(pPlaced);
	pBuilt = pPlaced->mpBuilt;
	mcPlaced.Remove(&pInstance);
	mcByConnection.Remove(&pPlaced->GetConnection());
	if (pPlaced->MakesCopies())
	{
		mapCopying.Remove(pPlaced);
	}
	mapPlaced.Remove(pPlaced);
	if (pBuilt.IsNotNull())
	{
		pBuilt->RemovePlaced(&pPlaced);
	}
	DropUnused(pBuilt);
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt goes, with whatever is being made for it, if no object is of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::DropUnused(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	if (pBuilt.IsNull() || (pBuilt->NumPlaced() > 0))
	{
		return;
	}
	for (i = mapJobs.NumElements(); i > 0; i--)
	{
		if (mapJobs.Get(i - 1)->mpObject == pBuilt->mpObject)
		{
			LetGoOfJob(&mapJobs.Get(i - 1));
			mapJobs.RemoveAt(i - 1);
		}
	}
	for (i = 0; i < pBuilt->mapReaders.NumElements(); i++)
	{
		pBuilt->mapReaders.Get(i)->mapReads.Remove(pBuilt);
	}
	Unlink(pBuilt);
	pBuilt->mapReaders.RemoveAll();
	mpViewed->SetMade(pBuilt->mpEditor, NULL);
	mapBuilt.Remove(pBuilt);
	mbDepthsStale = true;
}


//////////////////////////////////////////////////////////////////////////
//
// It keeps its connection, so what hangs from it still does.  It's drawn
// once its new CSculptObject's mesh is, which may be already.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::ObjectGiven(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pWas;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull())
	{
		return;
	}
	TakeOutOfScene(pPlaced);
	pWas = pPlaced->mpBuilt;
	pPlaced->SetBuilt(BuiltFor(pInstance->mpObject));
	FindReadsAgain(pInstance->mpObject);  //What reads pInstance itself reads another from now.
	Dress(pPlaced);
	PutInSceneIfMade(pPlaced);
	DropUnused(pWas);
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// A CSculptObject just copied has the mesh of the one it's a copy of, so
// nothing is made again.  False if that one's isn't made yet, or isn't
// what it's to be: pBuilt's is then to be asked for, as any's.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::TakeMade(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptObject> pLike)
{
	Ptr<CSculptBuilt>	pMade;

	pMade = FindBuilt(pLike);
	if (pMade.IsNull() || (pMade == pBuilt) || (pBuilt->muiAsked != 0) || pMade->mpMade.IsNull() || !pMade->mbMeshShown ||
		(pMade->muiShown != pMade->muiAsked) || pMade->mbCoarseShown || pMade->mbToAsk || pMade->mbRing)
	{
		return false;
	}
	muiRevision++;
	pBuilt->muiAsked = muiRevision;
	pBuilt->msBounds = pMade->msBounds;
	pBuilt->masPlacings.Copy(&pMade->masPlacings);
	pMade->mpMade->Apply(&pBuilt->mpEditor);
	Show(pBuilt, pMade->mpMade);
	pBuilt->muiShown = muiRevision;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's place or parent changed: its connection is hung again.
// Its children's world matrices follow at the next frame.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Placed(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNotNull())
	{
		Hang(pPlaced);
		FindCopies();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pPlaced's plain material is its colour's.  The view has another look of
// the mesh to make then, and lets a mesh go once it's drawn: it's given
// the one the job made again, not left to make it of the editor's stack.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Dress(Ptr<CSculptPlaced> pPlaced)
{
	pPlaced->Dress();
	if (pPlaced->mpBuilt.IsNotNull())
	{
		GiveCooked(pPlaced->mpBuilt);
		FindCopies();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::GiveCooked(Ptr<CSculptBuilt> pBuilt)
{
	if (pBuilt->mbMeshShown && pBuilt->mpMade.IsNotNull() && pBuilt->mpMade->mpCooked.IsNotNull())
	{
		mpViewed->SetCooked(pBuilt->mpEditor, pBuilt->mpMade->mpCooked);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every mesh shown is given to the view again, for a renderer that hasn't
// drawn them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::GiveMeshes(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		GiveCooked(mapBuilt.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::ColourChanged(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNotNull())
	{
		Dress(pPlaced);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of pObject's is in its own colour with no material, and not with
// one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MaterialGiven(Ptr<CSculptObject> pObject)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpInstance->mpObject == pObject)
		{
			Dress(mapPlaced.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject was given another base.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GiveBase(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;

	pBuilt = FindBuilt(pObject);
	if (pBuilt.IsNull() || !CSculptStack::GiveBase(&pBuilt->mpEditor, &pObject->mpBase))
	{
		return false;
	}
	mpViewed->KeepMesh(pBuilt->mpEditor);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden object's CInstance stays in the drawn scene, hidden, so the
// renderers keep what they made of it (CInstance::Hide).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FlagsChanged(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNotNull())
	{
		pPlaced->ShowOrHide();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::FindBuilt(Ptr<CSculptObject> pObject)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mpObject == pObject)
		{
			return mapBuilt.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for NULL, the world.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPlaced> CSculptBuilder::FindPlaced(Ptr<CSculptInstance> pInstance)
{
	CSculptPlaced**	ppcPlaced;

	ppcPlaced = pInstance.IsNotNull() ? mcPlaced.Get(&pInstance) : NULL;
	return (ppcPlaced != NULL) ? Ptr<CSculptPlaced>(*ppcPlaced) : Ptr<CSculptPlaced>();
}


//////////////////////////////////////////////////////////////////////////
//
// An object's mesh is on its own connection, and a copy a scatter shows on
// one that hangs from the scatter's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptBuilder::FindObject(Ptr<CInstanceMesh> pMesh)
{
	CSculptPlaced**	ppcPlaced;
	CConnection*	pcConnection;

	if (pMesh.IsNull() || (pMesh->mapConnections.NumElements() == 0))
	{
		return NULL;
	}
	pcConnection = &pMesh->mapConnections.Get(0);
	ppcPlaced = mcByConnection.Get(pcConnection);
	if (ppcPlaced == NULL)
	{
		ppcPlaced = pcConnection->mpParent.IsNotNull() ? mcByConnection.Get(&pcConnection->mpParent) : NULL;
		if ((ppcPlaced == NULL) || !(*ppcPlaced)->MakesCopies())
		{
			return NULL;
		}
	}
	return (*ppcPlaced)->mpInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose mesh pcMesh is an instance of: an object's own, or what a copy a
// scatter shows is of.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::FindDrawn(CInstanceMesh* pcMesh)
{
	size	i;

	for (i = 0; (pcMesh != NULL) && (i < mapBuilt.NumElements()); i++)
	{
		if (mapBuilt.Get(i)->mpEditor == pcMesh->mpEditor)
		{
			return mapBuilt.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The way out of the face a pick met, in the world, a unit long, on the
// side the pick came from: its way was psWay, and it may have met the back
// of a two sided face.  False if it isn't an object's or the face has no
// area.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::FindFacing(SScenePickHit* psHit, SFloat32Vec3* psWay, SFloat32Vec3* psNormal)
{
	Ptr<CSculptBuilt>		pBuilt;
	CMesh*					pcMesh;
	int*					piCorners;
	SFloat4x4				sWorld;
	SFloat32Vec3			asCorners[3];
	SFloat32Vec3			sAlong;
	SFloat32Vec3			sAcross;
	float32					fSize;
	int						i;

	pBuilt = FindDrawn(psHit->pcInstanceMesh);
	if (pBuilt.IsNull() || pBuilt->mpMade.IsNull() || pBuilt->mpMade->mpMesh.IsNull() || (psHit->iFace >= pBuilt->mpMade->mpMesh->NumFaces()))
	{
		return false;
	}
	pcMesh = &pBuilt->mpMade->mpMesh;
	piCorners = pcMesh->GetFaceCorners(psHit->iFace);
	sWorld = psHit->pcInstanceMesh->mapConnections.Get(0)->msWorldMatrix;  //The pick's own, as it's of what was drawn.
	for (i = 0; i < 3; i++)
	{
		Float32Vec3TransformCoord(&asCorners[i], pcMesh->GetPosition(piCorners[i]), &sWorld);
	}
	sAlong = asCorners[1] - asCorners[0];
	sAcross = asCorners[2] - asCorners[0];
	Float32Vec3Cross(psNormal, &sAlong, &sAcross);
	fSize = (float32)psNormal->Magnitude();
	if (fSize == 0.0f)
	{
		return false;
	}
	*psNormal /= (Float32Vec3Dot(psNormal, psWay) > 0.0f) ? -fSize : fSize;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's editor's stack has its CSculptObject's modifiers and meshing,
// before a job is described from it, as the current object's has already
// after a change in the Modify tab.  The mesh drawn is kept until the queue makes the next, as
// the renderer would otherwise make the stack's output now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Sync(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptModifiers>	pModifiers;

	pModifiers = pBuilt->mpObject->mpModifiers;
	if (pModifiers.IsNull() || pModifiers->IsSame(&pBuilt->mpEditor))
	{
		return;
	}
	pModifiers->Give(&pBuilt->mpEditor);
	mpViewed->KeepMesh(pBuilt->mpEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, described from pBuilt's editor, is about to be given to the
// queue: it is pBuilt's newest.  pBefore is the coarse job it's the whole
// of, if that isn't shown yet, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Asked(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CSculptJob> pBefore)
{
	muiRevision++;
	pJob->SetFor(pBuilt->mpObject, muiRevision);
	pBuilt->muiAsked = muiRevision;
	pBuilt->mbCoarseAsked = pJob->mbCoarse;
	pBuilt->mpAsked = pJob;
	pBuilt->mpBefore = pBefore;
	FindPlacings(pBuilt, &pBuilt->masPlacings);
	mapJobs.Add(pJob);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's base has no shape now: its objects leave the
// drawn scene, and no job asked for it earlier is shown.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::NothingToMake(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	muiRevision++;
	pBuilt->muiAsked = muiRevision;
	pBuilt->muiShown = muiRevision;
	pBuilt->mpAsked = NULL;
	pBuilt->mpBefore = NULL;
	pBuilt->mpMade = NULL;
	mpViewed->SetMade(pBuilt->mpEditor, NULL);
	pBuilt->mbCoarseAsked = false;
	pBuilt->mbCoarseShown = false;
	pBuilt->mbMeshShown = false;
	for (i = 0; i < pBuilt->NumPlaced(); i++)
	{
		TakeOutOfScene(pBuilt->GetPlaced(i));
	}
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// What the queue has made is shown, the newest of each CSculptObject's
// first: a job asked for after the mesh shown is shown, and one asked for
// earlier let go of, as are jobs dropped.  Once one is shown, the rest
// wait for the next call when the budget has gone by (the header says
// what it is), unless bAll.
// True if anything was shown.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::ShowMade(bool bAll)
{
	Ptr<CSculptJob>		pJob;
	Ptr<CSculptBuilt>	pBuilt;
	bool				bShown;
	size				i;
	int64				iStart;
	int64				iBudget;

	bShown = false;
	iStart = GetDebugTickCount();
	iBudget = (miLastShown == 0) ? SCULPT_SHOW_PAUSE : (iStart - miLastShown) / SCULPT_SHOW_SHARE;
	iBudget = (iBudget < SCULPT_SHOW_PAUSE) ? SCULPT_SHOW_PAUSE : ((iBudget > SCULPT_SHOW_MOST) ? SCULPT_SHOW_MOST : iBudget);
	miLastShown = iStart;
	for (i = mapJobs.NumElements(); i > 0; i--)
	{
		pJob = mapJobs.Get(i - 1);
		if (pJob->IsBaked() || pJob->IsDropped())
		{
			pBuilt = FindBuilt(pJob->mpObject);
			if (pJob->IsBaked() && pBuilt.IsNotNull() && (pJob->muiRevision > pBuilt->muiShown))
			{
				if (!bAll && bShown && (GetDebugTickCount() - iStart >= iBudget))
				{
					break;  //The rest at the next tick.
				}
				Show(pBuilt, pJob);
				bShown = true;
			}
			if (pBuilt.IsNotNull())
			{
				pBuilt->Forget(&pJob);
			}
			LetGoOfJob(&pJob);
			mapJobs.RemoveAt(i - 1);
		}
	}
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// How many CSculptBuilts have a job asked for and not yet shown.
//
//////////////////////////////////////////////////////////////////////////
size CSculptBuilder::NumMaking(void)
{
	size	uiMaking;
	size	i;

	uiMaking = 0;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->muiAsked > mapBuilt.Get(i)->muiShown)
		{
			uiMaking++;
		}
	}
	return uiMaking;
}


bool CSculptBuilder::IsCoarse(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mbCoarseAsked)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob's mesh is pBuilt's editor's output, as if its stack had made it,
// and the view is given it cooked and ready to pick, as the queue made it; its objects go
// into the drawn scene, if they aren't yet.  pJob is kept for what reads
// pBuilt (mpMade).  One whose base couldn't say its bounds, a tree, has the
// mesh's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Show(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	size	i;

	pBuilt->muiShown = pJob->muiRevision;
	pBuilt->mbCoarseShown = pJob->mbCoarse;
	pBuilt->mpMade = pJob;
	if (pJob->mpMesh.IsNotNull())
	{
		pBuilt->mpEditor->SetOutput(pJob->mpMesh);
		mpViewed->SetCooked(pBuilt->mpEditor, pJob->mpCooked);
		mpViewed->SetMade(pBuilt->mpEditor, pJob->mpPick);
		if (pBuilt->msBounds.IsEmpty() && pJob->mpPick.IsNotNull() && !pJob->mpPick->msBounds.IsEmpty())
		{
			pBuilt->msBounds = pJob->mpPick->msBounds;
		}
	}
	else if (!pBuilt->mpObject->mpBase->MakesCopies())
	{
		return;
	}
	pBuilt->mbMeshShown = true;
	for (i = 0; i < pBuilt->NumPlaced(); i++)
	{
		PutInScene(pBuilt->GetPlaced(i));
	}
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::PutInScene(Ptr<CSculptPlaced> pPlaced)
{
	if (!pPlaced->mbInScene)
	{
		mpDrawn->mapInstances.Add(pPlaced->mpDrawn);
		pPlaced->mbInScene = true;
	}
}


void CSculptBuilder::PutInSceneIfMade(Ptr<CSculptPlaced> pPlaced)
{
	if (pPlaced->mpBuilt.IsNotNull() && pPlaced->mpBuilt->mbMeshShown)
	{
		PutInScene(pPlaced);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::TakeOutOfScene(Ptr<CSculptPlaced> pPlaced)
{
	if (pPlaced->mbInScene)
	{
		mpDrawn->mapInstances.Remove(pPlaced->mpDrawn);
		pPlaced->mbInScene = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every object leaves the drawn scene until its CSculptObject's next job
// is made: a queue with a thread was given in place of one without, and
// nothing is to ask the stacks for a mesh meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::TakeOutOfScene(void)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		TakeOutOfScene(mapPlaced.Get(i));
	}
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		mapBuilt.Get(i)->mbMeshShown = false;
	}
	FindCopies();
}


