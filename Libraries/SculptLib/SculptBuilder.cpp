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
#include <math.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/Timer.h"
#include "BaseLib/Quaternion.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptBuilder.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilt::Init(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor)
{
	PreInit();
	mpObject = pObject;
	mpEditor = pEditor;
	muiAsked = 0;
	muiShown = 0;
	mbCoarseAsked = false;
	mbCoarseShown = false;
	mbMeshShown = false;
	msMinimum.Init(1.0f, 1.0f, 1.0f);
	msMaximum.Init(0.0f, 0.0f, 0.0f);
	mbInView = true;
	mbAllHidden = false;
	PostInit();
}


void CSculptBuilt::Class(void)
{
	Transient();  //Made again from the scene each run.
	M_Pointer(mpObject);
	M_Pointer(mpEditor);
	U_Size(muiAsked);
	U_Size(muiShown);
	U_Bool(mbCoarseAsked);
	U_Bool(mbCoarseShown);
	U_Bool(mbMeshShown);
	U_3Float32(msMinimum);
	U_3Float32(msMaximum);
	M_Pointer(mpAsked);
	U_Bool(mbInView);
	U_Bool(mbAllHidden);
}


void CSculptBuilt::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's CInstance, with its connection, which holds its matrices,
// and a mesh of pBuilt's editor, if it has one; out of the drawn scene,
// and hidden if pInstance is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::Init(Ptr<CSculptInstance> pInstance, Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CConnection>	pConnection;
	Ptr<CInstanceMesh>	pMesh;

	PreInit();
	mpInstance = pInstance;
	mpBuilt = pBuilt;
	mbInScene = false;

	pConnection = OTMalloc<CConnection>();
	pConnection->msLocalMatrix.Identity();
	pConnection->msWorldMatrix.Identity();
	mpDrawn = OTMalloc<CInstance>();
	mpDrawn->mapConnections.Add(pConnection);
	if (mpBuilt.IsNotNull())
	{
		pMesh = OTMalloc<CInstanceMesh>(mpBuilt->mpEditor);
		pMesh->mapConnections.Add(pConnection);
		mpDrawn->mapMeshes.Add(pMesh);
	}
	if (mpInstance->mbHidden)
	{
		mpDrawn->Hide();
	}
	PostInit();
}


void CSculptPlaced::Class(void)
{
	Transient();
	M_Pointer(mpInstance);
	M_Pointer(mpBuilt);
	M_Pointer(mpDrawn);
	U_Bool(mbInScene);
}


void CSculptPlaced::Free(void) {}
Ptr<CConnection> CSculptPlaced::GetConnection(void) { return mpDrawn->mapConnections.Get(0); }


//////////////////////////////////////////////////////////////////////////
//
// An empty drawn scene, which pDraw is to draw.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Init(Ptr<CSceneCanvasDraw> pDraw)
{
	PreInit();
	mpDrawn = OTMalloc<CScene>();
	mpDraw = pDraw;
	mapBuilt.Init();
	mapPlaced.Init();
	mapJobs.Init();
	muiRevision = 0;
	miLastShown = 0;
	PostInit();
}


void CSculptBuilder::Class(void)
{
	Transient();  //The page's: made again each run.
	M_Pointer(mpDrawn);
	M_Pointer(mpDraw);
	M_Embedded(mapBuilt);
	M_Embedded(mapPlaced);
	M_Embedded(mapJobs);
	M_Pointer(mpCurrent);
	M_Pointer(mpCurrentEditor);
	U_Size(muiRevision);
	U_Int64(miLastShown);
}


void CSculptBuilder::Free(void) {}
Ptr<CScene> CSculptBuilder::GetDrawn(void) const { return mpDrawn; }
size CSculptBuilder::NumBuilt(void) { return mapBuilt.NumElements(); }
Ptr<CSculptBuilt> CSculptBuilder::GetBuilt(size uiIndex) { return mapBuilt.Get(uiIndex); }
size CSculptBuilder::NumPlaced(void) { return mapPlaced.NumElements(); }
Ptr<CSculptPlaced> CSculptBuilder::GetPlaced(size uiIndex) { return mapPlaced.Get(uiIndex); }
bool CSculptBuilder::IsMaking(void) { return mapJobs.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// pObject's editor is pEditor, the Modify tab's, whose stack the page
// keeps as pObject's itself, so Sync leaves it.  Before Reset, or Added
// of pObject's first object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::SetCurrent(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor)
{
	mpCurrent = pObject;
	mpCurrentEditor = pEditor;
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

	TakeOutOfScene();
	mapPlaced.RemoveAll();
	mapBuilt.RemoveAll();
	mapJobs.RemoveAll();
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
	size				uiBuilt;

	uiBuilt = mapBuilt.NumElements();
	pPlaced = AddPlaced(pInstance);
	Hang(pPlaced);
	if (mapBuilt.NumElements() > uiBuilt)
	{
		return pPlaced->mpBuilt;
	}
	if (pPlaced->mpBuilt.IsNotNull() && pPlaced->mpBuilt->mbMeshShown)
	{
		PutInScene(pPlaced);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's record, its CSculptObject's too if it's the first object
// of it: an editor of the builder's own unless it's the current object's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPlaced> CSculptBuilder::AddPlaced(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CMeshEditor>	pEditor;

	pObject = pInstance->mpObject;
	if (pObject.IsNotNull() && pObject->mpBase.IsNotNull() && pObject->mpBase->MakesMesh())
	{
		pBuilt = FindBuilt(pObject);
		if (pBuilt.IsNull())
		{
			if (pObject == mpCurrent)
			{
				pEditor = mpCurrentEditor;
			}
			else
			{
				pEditor = CSculptJob::MakeEditor(LT_Transient);
				if (pObject->mpModifiers.IsNotNull())
				{
					pObject->mpModifiers->Give(&pEditor);
				}
			}
			pBuilt = OTMalloc<CSculptBuilt>(pObject, pEditor);
			mapBuilt.Add(pBuilt);
		}
	}
	pPlaced = OTMalloc<CSculptPlaced>(pInstance, pBuilt);
	mapPlaced.Add(pPlaced);
	return pPlaced;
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
	LocalMatrix(&pPlaced->mpInstance, &pConnection->msLocalMatrix);
	WorldMatrix(&pPlaced->mpInstance, &pConnection->msWorldMatrix);
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance has gone from the scene, and its CInstance goes with it; so
// does its CSculptObject's editor if no other object has it, and the jobs
// asked for it, which the queue makes all the same and are let go of.
// Its children are hung again by whoever took it away (Placed).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Removed(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull())
	{
		return;
	}
	TakeOutOfScene(pPlaced);
	pBuilt = pPlaced->mpBuilt;
	mapPlaced.Remove(pPlaced);
	if (pBuilt.IsNotNull() && !IsUsed(pBuilt))
	{
		for (i = mapJobs.NumElements(); i > 0; i--)
		{
			if (mapJobs.Get(i - 1)->mpObject == pBuilt->mpObject)
			{
				mapJobs.RemoveAt(i - 1);
			}
		}
		mapBuilt.Remove(pBuilt);
	}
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
	}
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
	if (pPlaced.IsNull())
	{
		return;
	}
	if (pInstance->mbHidden)
	{
		pPlaced->mpDrawn->Hide();
	}
	else
	{
		pPlaced->mpDrawn->Show();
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
	size	i;

	if (pInstance.IsNull())
	{
		return NULL;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpInstance == pInstance)
		{
			return mapPlaced.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptBuilder::FindObject(Ptr<CInstanceMesh> pMesh)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	if (pMesh.IsNull())
	{
		return NULL;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if ((pPlaced->mpDrawn->mapMeshes.NumElements() > 0) && (pPlaced->mpDrawn->mapMeshes.Get(0) == pMesh))
		{
			return pPlaced->mpInstance;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's editor's stack has its CSculptObject's modifiers and meshing,
// before a job is described from it: the current object's is the page's
// to keep.  The mesh drawn is kept until the queue makes the next, as
// the renderer would otherwise make the stack's output now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Sync(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptModifiers>	pModifiers;

	pModifiers = pBuilt->mpObject->mpModifiers;
	if ((pBuilt->mpEditor == mpCurrentEditor) || pModifiers.IsNull() || pModifiers->Same(&pBuilt->mpEditor))
	{
		return;
	}
	pModifiers->Give(&pBuilt->mpEditor);
	mpDraw->KeepMesh(pBuilt->mpEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, described from pBuilt's editor, is about to be given to the
// queue: it is pBuilt's newest.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Asked(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	muiRevision++;
	pJob->SetFor(pBuilt->mpObject, muiRevision);
	pBuilt->muiAsked = muiRevision;
	pBuilt->mbCoarseAsked = pJob->mbCoarse;
	pBuilt->mpAsked = pJob;
	mapJobs.Add(pJob);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's base has no shape now (no spheres yet): its objects leave the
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
	pBuilt->mbCoarseAsked = false;
	pBuilt->mbCoarseShown = false;
	pBuilt->mbMeshShown = false;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			TakeOutOfScene(mapPlaced.Get(i));
		}
	}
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
			if (pBuilt.IsNotNull() && (pBuilt->mpAsked == pJob))
			{
				pBuilt->mpAsked = NULL;
			}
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


//////////////////////////////////////////////////////////////////////////
//
// The last job asked for pBuilt, if it isn't shown, let go of or dropped
// yet (ShowMade); NULL otherwise.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptBuilder::FindAsked(Ptr<CSculptBuilt> pBuilt)
{
	return pBuilt->mpAsked;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some object of pBuilt is in psView, a view iWidth by iHeight
// pixels: its shape's bounds, placed, as a sphere about them, in front of
// the eye and inside the four sides the view sees between.  A CSculptBuilt
// whose bounds aren't known is taken to be in view, and so is every one
// before the view has a size.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsInView(Ptr<CSculptBuilt> pBuilt, STurntable* psView, int32 iWidth, int32 iHeight)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Bounds		sLocal;
	SFloat4x4			sCamera;
	float32				fTanAcross;
	float32				fTanUpward;
	size				i;

	if ((pBuilt->msMinimum.x > pBuilt->msMaximum.x) || (iWidth <= 0) || (iHeight <= 0) || (psView->fFOV <= 0.0f))
	{
		return true;
	}
	psView->World(&sCamera);
	fTanAcross = tanf(psView->fFOV * 0.5f);
	fTanUpward = fTanAcross * (float32)iHeight / (float32)iWidth;
	sLocal.Init(&pBuilt->msMinimum, &pBuilt->msMaximum);
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if ((pPlaced->mpBuilt == pBuilt) && !pPlaced->mpInstance->mbHidden && IsPlacedInView(pPlaced, &sLocal, &sCamera, fTanAcross, fTanUpward))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each CSculptBuilt's mbInView and mbAllHidden, as IsInView and IsHidden
// would say, found in one pass over the objects.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindInView(STurntable* psView, int32 iWidth, int32 iHeight)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pBuilt;
	SFloat32Bounds		sLocal;
	SFloat4x4			sCamera;
	float32				fTanAcross;
	float32				fTanUpward;
	bool				bAnyView;
	size				i;

	bAnyView = (iWidth > 0) && (iHeight > 0) && (psView->fFOV > 0.0f);
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		pBuilt->mbInView = !bAnyView || (pBuilt->msMinimum.x > pBuilt->msMaximum.x);
		pBuilt->mbAllHidden = true;
	}
	if (bAnyView)
	{
		psView->World(&sCamera);
		fTanAcross = tanf(psView->fFOV * 0.5f);
		fTanUpward = fTanAcross * (float32)iHeight / (float32)iWidth;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		pBuilt = pPlaced->mpBuilt;
		if (pBuilt.IsNotNull() && !pPlaced->mpInstance->mbHidden)
		{
			pBuilt->mbAllHidden = false;
			if (!pBuilt->mbInView)
			{
				sLocal.Init(&pBuilt->msMinimum, &pBuilt->msMaximum);
				pBuilt->mbInView = IsPlacedInView(pPlaced, &sLocal, &sCamera, fTanAcross, fTanUpward);
			}
		}
	}
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (pBuilt->mbAllHidden)
		{
			pBuilt->mbInView = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pPlaced, psLocal the bounds of its shape in its own space, is
// in the view psCamera says where is, which sees fTanAcross each way
// across for each unit ahead, and fTanUpward up and down: its bounds
// placed, as a sphere about them, are in front of the eye and inside the
// four sides.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsPlacedInView(Ptr<CSculptPlaced> pPlaced, SFloat32Bounds* psLocal, SFloat4x4* psCamera, float32 fTanAcross, float32 fTanUpward)
{
	SFloat32Bounds	sWorld;
	SFloat4x4		sMatrix;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sSize;
	SFloat32Vec3	sOffset;
	float32			fRadius;
	float32			fAcross;
	float32			fUpward;
	float32			fAhead;

	WorldMatrix(&pPlaced->mpInstance, &sMatrix);
	sWorld.Init();
	sWorld.AddTransformed(psLocal, &sMatrix);
	sWorld.GetCenter(&sCentre);
	sWorld.GetSize(&sSize);
	fRadius = sqrtf(sSize.x * sSize.x + sSize.y * sSize.y + sSize.z * sSize.z) * 0.5f;

	sOffset.Init(sCentre.x - psCamera->pos.x, sCentre.y - psCamera->pos.y, sCentre.z - psCamera->pos.z);
	fAcross = sOffset.x * psCamera->x.x + sOffset.y * psCamera->x.y + sOffset.z * psCamera->x.z;
	fUpward = sOffset.x * psCamera->y.x + sOffset.y * psCamera->y.y + sOffset.z * psCamera->y.z;
	fAhead = -(sOffset.x * psCamera->z.x + sOffset.y * psCamera->z.y + sOffset.z * psCamera->z.z);
	return (fAhead > -fRadius) &&
		(fabsf(fAcross) - fAhead * fTanAcross <= fRadius * sqrtf(1.0f + fTanAcross * fTanAcross)) &&
		(fabsf(fUpward) - fAhead * fTanUpward <= fRadius * sqrtf(1.0f + fTanUpward * fTanUpward));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every object of pBuilt is hidden.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsHidden(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if ((pPlaced->mpBuilt == pBuilt) && !pPlaced->mpInstance->mbHidden)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob's mesh is pBuilt's editor's output, as if its stack had made it,
// and the view is given it cooked, as the queue cooked it; its objects go
// into the drawn scene, if they aren't yet.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Show(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	size	i;

	pBuilt->muiShown = pJob->muiRevision;
	pBuilt->mbCoarseShown = pJob->mbCoarse;
	if (pJob->mpMesh.IsNull())
	{
		return;
	}
	pBuilt->mpEditor->SetOutput(pJob->mpMesh);
	mpDraw->SetCooked(pBuilt->mpEditor, pJob->mpCooked);
	pBuilt->mbMeshShown = true;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			PutInScene(mapPlaced.Get(i));
		}
	}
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
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt is the CSculptObject of an object still in the scene.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsUsed(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pcInstance's matrix from its parent: its scale, then its rotation about
// x, then y, then z (Max's Euler XYZ), then its position, with vectors on
// the left.  Unturned and at scale 1 it is exactly the identity moved: a
// turn of 0 is left out, as cosf(0) is a little under 1 with floats
// compiled fast (/fp:fast, Common.props).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::LocalMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest)
{
	SFloat4x4	sTurn;
	SFloat4x4	sSoFar;

	psDest->Identity();
	if (pcInstance->msRotation.x != 0.0f)
	{
		Float4x4RotationX(psDest, pcInstance->msRotation.x);
	}
	if (pcInstance->msRotation.y != 0.0f)
	{
		Float4x4RotationY(&sTurn, pcInstance->msRotation.y);
		sSoFar = *psDest;
		Float4x4Multiply(psDest, &sSoFar, &sTurn);
	}
	if (pcInstance->msRotation.z != 0.0f)
	{
		Float4x4RotationZ(&sTurn, pcInstance->msRotation.z);
		sSoFar = *psDest;
		Float4x4Multiply(psDest, &sSoFar, &sTurn);
	}
	psDest->x.x *= pcInstance->msScale.x;
	psDest->x.y *= pcInstance->msScale.x;
	psDest->x.z *= pcInstance->msScale.x;
	psDest->y.x *= pcInstance->msScale.y;
	psDest->y.y *= pcInstance->msScale.y;
	psDest->y.z *= pcInstance->msScale.y;
	psDest->z.x *= pcInstance->msScale.z;
	psDest->z.y *= pcInstance->msScale.z;
	psDest->z.z *= pcInstance->msScale.z;
	psDest->pos.x = pcInstance->msPosition.x;
	psDest->pos.y = pcInstance->msPosition.y;
	psDest->pos.z = pcInstance->msPosition.z;
	psDest->pos.w = 1.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// pcInstance's matrix in the world: its own, then its parents', as a
// connection's (CConnection::UpdateWorldMatrix).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::WorldMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest)
{
	SFloat4x4	sLocal;
	SFloat4x4	sParent;

	LocalMatrix(pcInstance, &sLocal);
	if (pcInstance->mpParent.IsNull())
	{
		*psDest = sLocal;
		return;
	}
	WorldMatrix(&pcInstance->mpParent, &sParent);
	Float4x4Multiply(psDest, &sLocal, &sParent);
}


//////////////////////////////////////////////////////////////////////////
//
// pcInstance's position, rotation and scale are those psLocal is made of,
// as LocalMatrix makes one (Float4x4Decompose: a shear is lost, and a
// mirror is a negative z scale).  The turn about y is from x's row by
// atan2, not asin, which near a quarter turn is out by a thousandth.
// Turned a quarter about y, x and z are one axis, and the rotation about
// z is taken as none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::SetPlace(CSculptInstance* pcInstance, SFloat4x4* psLocal)
{
	SQuaternion	sRotation;
	SFloat4x4	sMatrix;
	float32		fCosY;

	Float4x4Decompose(&pcInstance->msScale, &sRotation, &pcInstance->msPosition, psLocal);
	Float4x4RotationQuaternion(&sMatrix, &sRotation);
	fCosY = sqrtf((sMatrix.x.x * sMatrix.x.x) + (sMatrix.x.y * sMatrix.x.y));
	pcInstance->msRotation.y = atan2f(-sMatrix.x.z, fCosY);
	if (fCosY > 1e-5f)
	{
		pcInstance->msRotation.x = atan2f(sMatrix.y.z, sMatrix.z.z);
		pcInstance->msRotation.z = atan2f(sMatrix.x.y, sMatrix.x.x);
	}
	else
	{
		pcInstance->msRotation.x = atan2f((sMatrix.x.z < 0.0f) ? sMatrix.y.x : -sMatrix.y.x, sMatrix.y.y);
		pcInstance->msRotation.z = 0.0f;
	}
}
