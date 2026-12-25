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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptPlaced.h"


#define SCULPT_BRACKET_GAP	0.01f	//Of a box's longest side, how far they're outside it, so that they aren't in a box's own faces.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilt::Init(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor)
{
	PreInit();
	mpObject = pObject;
	mpEditor = pEditor;
	mapcPlaced.Init();
	muiAsked = 0;
	muiShown = 0;
	mbCoarseAsked = false;
	mbCoarseShown = false;
	mbMeshShown = false;
	msBounds.Init();
	mbInView = true;
	mbAllHidden = false;
	mpMade = NULL;
	mapReads.Init();
	mapReaders.Init();
	mpReadsOf = NULL;
	masPlacings.Init();
	miDepth = 0;
	mbRing = false;
	mbToAsk = false;
	mbModified = false;
	mbOperand = false;
	PostInit();
}


void CSculptBuilt::Class(void)
{
	Transient();  //Made again from the scene each run.
	M_Pointer(mpObject);
	M_Pointer(mpEditor);
	U_Unknown(CArraySculptPlaced, mapcPlaced);
	U_Size(muiAsked);
	U_Size(muiShown);
	U_Bool(mbCoarseAsked);
	U_Bool(mbCoarseShown);
	U_Bool(mbMeshShown);
	U_Unknown(SFloat32Bounds, msBounds);
	M_Pointer(mpAsked);
	M_Pointer(mpBefore);
	U_Bool(mbInView);
	U_Bool(mbAllHidden);
	M_Pointer(mpMade);
	M_Embedded(mapReads);
	M_Embedded(mapReaders);
	M_Pointer(mpReadsOf);
	U_Unknown(CArraySculptPlacings, masPlacings);
	U_Int32(miDepth);
	U_Bool(mbRing);
	U_Bool(mbToAsk);
	U_Bool(mbModified);
	U_Bool(mbOperand);
}


void CSculptBuilt::Free(void)
{
	masPlacings.Kill();
	mapcPlaced.Kill();
}


void CSculptBuilt::Forget(CSculptJob* pcJob)
{
	if (&mpAsked == pcJob)
	{
		mpAsked = NULL;
	}
	if (&mpBefore == pcJob)
	{
		mpBefore = NULL;
	}
}


size CSculptBuilt::NumPlaced(void) { return mapcPlaced.NumElements(); }
Ptr<CSculptPlaced> CSculptBuilt::GetPlaced(size uiIndex) { return Ptr<CSculptPlaced>(*mapcPlaced.Get(uiIndex)); }


void CSculptBuilt::RemovePlaced(CSculptPlaced* pcPlaced)
{
	size	uiIndex;

	uiIndex = mapcPlaced.Find(&pcPlaced);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		mapcPlaced.RemoveAt(uiIndex);
	}
}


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

	PreInit();
	mpInstance = pInstance;
	mbInScene = false;
	mbSelected = false;
	mbSetAside = false;
	mbOperand = false;
	mpCopiesOf = NULL;
	masCopied.Init();

	pConnection = OTMalloc<CConnection>();
	pConnection->msLocalMatrix.Identity();
	pConnection->msWorldMatrix.Identity();
	mpDrawn = OTMalloc<CInstance>();
	mpDrawn->mapConnections.Add(pConnection);
	SetBuilt(pBuilt);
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
	U_Bool(mbSelected);
	U_Bool(mbSetAside);
	U_Bool(mbOperand);
	M_Pointer(mpCopiesOf);
	U_Unknown(CArraySculptCopied, masCopied);
}


void CSculptPlaced::Free(void) { masCopied.Kill(); }
Ptr<CConnection> CSculptPlaced::GetConnection(void) { return mpDrawn->mapConnections.Get(0); }
Ptr<CInstanceMesh> CSculptPlaced::GetMesh(void) { return mpDrawn->mapMeshes.Get(0); }
bool CSculptPlaced::IsShown(void) { return !mpInstance->mbHidden && !mbSetAside; }
bool CSculptPlaced::MakesCopies(void) { return mpInstance->mpObject.IsNotNull() && mpInstance->mpObject->mpBase.IsNotNull() && mpInstance->mpObject->mpBase->MakesCopies(); }


//////////////////////////////////////////////////////////////////////////
//
// Its mesh is pBuilt's editor's from now on, or it has none.  One that
// shows copies has theirs, once they're made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::SetBuilt(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CInstanceMesh>	pMesh;
	CSculptPlaced*		pcThis;

	if (mpBuilt.IsNotNull())
	{
		mpBuilt->RemovePlaced(this);
	}
	mpBuilt = pBuilt;
	if (mpBuilt.IsNotNull())
	{
		pcThis = this;
		mpBuilt->mapcPlaced.Add(&pcThis);
	}
	mpCopiesOf = NULL;
	mpDrawn->mapMeshes.RemoveAll();
	if (mpBuilt.IsNotNull() && !MakesCopies())
	{
		pMesh = OTMalloc<CInstanceMesh>(mpBuilt->mpEditor);
		pMesh->mapConnections.Add(GetConnection());
		mpDrawn->mapMeshes.Add(pMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another material and not another colour in the one there was, as a
// renderer tells one from another by its object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::Dress(void)
{
	if (mpBuilt.IsNotNull() && !MakesCopies())
	{
		GetMesh()->mapMaterials.RemoveAll();
		DressMesh(&GetMesh(), &mpInstance, "");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcMesh, which has no materials of its own, is given pcInstance's
// colour's, named szName, over each of the mesh's that is of a slot with
// no material.  One the object's kind has two sided stays so.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::DressMesh(CInstanceMesh* pcMesh, CSculptInstance* pcInstance, const char* szName)
{
	CSculptObject*	pcObject;
	Ptr<CMaterial>	apPlain[2];  //One sided, and two.
	int32			iNumSlots;
	int32			iTwoSided;
	int32			i;

	pcObject = &pcInstance->mpObject;
	iNumSlots = pcObject->mpBase->NumMeshSlots();
	for (i = 0; i < iNumSlots; i++)
	{
		if (pcObject->GetMaterial(pcObject->mpBase->GetMeshSlot(i)).IsNull())
		{
			iTwoSided = pcObject->mpBase->IsMeshSlotTwoSided(i) ? 1 : 0;
			if (apPlain[iTwoSided].IsNull())
			{
				apPlain[iTwoSided] = CSculptJob::MakePlainMaterial(LT_Transient, pcInstance->muiColour);
				apPlain[iTwoSided]->mszName.Set(szName);
				apPlain[iTwoSided]->msProperties.mbTwoSided = (iTwoSided != 0);
			}
			while (pcMesh->mapMaterials.NumElements() < (size)i)
			{
				pcMesh->mapMaterials.Add(Ptr<CMaterial>());  //The mesh's own.
			}
			pcMesh->mapMaterials.Add(apPlain[iTwoSided]);
		}
	}
}


void CSculptPlaced::ShowOrHide(void)
{
	if (IsShown())
	{
		mpDrawn->Show();
	}
	else
	{
		mpDrawn->Hide();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bounds of its shape as it's placed, as a sphere about them, are in
// front of the eye and inside the four sides the view sees between.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPlaced::IsInView(SSculptSeen* psSeen)
{
	SFloat32Bounds	sWorld;
	SFloat4x4		sMatrix;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sSize;

	mpInstance->GetWorldMatrix(&sMatrix);
	sWorld.Init();
	sWorld.AddTransformed(&mpBuilt->msBounds, &sMatrix);
	sWorld.GetCenter(&sCentre);
	sWorld.GetSize(&sSize);
	return psSeen->Sees(&sCentre, (float32)sSize.Magnitude() * 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
// The corners in the world of the box its shape is in as it's
// placed, a little outside it: a corner's x is the greater one if its
// number has a 1 in it, its y a 2 and its z a 4.  False for one with no
// bounds, which has nothing to show.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPlaced::GetCorners(SFloat32Vec3* asCorners)
{
	SFloat32Bounds*	psBounds;
	SFloat4x4		sMatrix;
	SFloat32Vec3	sCorner;
	SFloat32Vec3	sSize;
	float32			fGap;
	int32			i;

	if (mpBuilt.IsNull() || mpBuilt->msBounds.IsEmpty())
	{
		return false;
	}
	psBounds = &mpBuilt->msBounds;
	psBounds->GetSize(&sSize);
	fGap = (sSize.x > sSize.y) ? sSize.x : sSize.y;
	fGap = ((sSize.z > fGap) ? sSize.z : fGap) * SCULPT_BRACKET_GAP;
	mpInstance->GetWorldMatrix(&sMatrix);
	for (i = 0; i < 8; i++)
	{
		sCorner.x = (i & 1) ? psBounds->sMaximum.x + fGap : psBounds->sMinimum.x - fGap;
		sCorner.y = (i & 2) ? psBounds->sMaximum.y + fGap : psBounds->sMinimum.y - fGap;
		sCorner.z = (i & 4) ? psBounds->sMaximum.z + fGap : psBounds->sMinimum.z - fGap;
		Float32Vec3TransformCoord(&asCorners[i], &sCorner, &sMatrix);
	}
	return true;
}


size CSculptPlaced::NumCopies(void) { return mpCopiesOf.IsNull() ? 0 : (size)mpCopiesOf->masPlaces.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Which of the objects it copies is at its uiPlace'th place, and where
// that one's mesh is there in its own space.  False if nothing is drawn
// there, as that object has no mesh.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPlaced::GetCopy(size uiPlace, size* puiCopied, SFloat4x4* psLocal)
{
	SScatterPlace*	psPlace;
	SSculptCopied*	psCopied;
	size			uiNumCopied;

	uiNumCopied = (size)masCopied.NumElements();
	if (uiNumCopied == 0)
	{
		return false;
	}
	psPlace = mpCopiesOf->masPlaces.Get((int)uiPlace);
	*puiCopied = (size)(psPlace->fWhich * (float32)uiNumCopied);
	*puiCopied = (*puiCopied < uiNumCopied) ? *puiCopied : uiNumCopied - 1;
	psCopied = masCopied.Get((int)*puiCopied);
	if (psCopied->pcEditor == NULL)
	{
		return false;
	}
	Float4x4Multiply(psLocal, &psCopied->sStands, &psPlace->sPlace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The copies the builder made (MakeCopies) are where they stand, and the
// box round theirs is the object's bounds, for all that's found by them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::PlaceCopies(void)
{
	CConnection*	pcConnection;
	SFloat32Bounds	sBounds;
	SFloat4x4		sLocal;
	SFloat4x4*		psWorld;
	CSculptJob*		pcMade;
	size			uiCopied;
	size			uiConnection;
	size			i;

	sBounds.Init();
	psWorld = &GetConnection()->msWorldMatrix;
	uiConnection = 1;  //The first is the object's own.
	for (i = 0; i < NumCopies(); i++)
	{
		if (!GetCopy(i, &uiCopied, &sLocal))
		{
			continue;
		}
		pcConnection = mpDrawn->mapConnections.GetPlain(uiConnection);
		uiConnection++;
		pcConnection->msLocalMatrix = sLocal;
		Float4x4Multiply(&pcConnection->msWorldMatrix, &sLocal, psWorld);
		pcMade = masCopied.Get((int)uiCopied)->pcMade;
		if ((pcMade != NULL) && pcMade->mpPick.IsNotNull())
		{
			sBounds.AddTransformed(&pcMade->mpPick->msBounds, &sLocal);
		}
	}
	mpBuilt->msBounds = sBounds;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SSculptSeen::Init(STurntable* psView, int32 iWidth, int32 iHeight)
{
	float32	fShape;

	if ((iWidth <= 0) || (iHeight <= 0) || (psView->fFOV <= 0.0f))
	{
		return false;
	}
	psView->World(&sCamera);
	fShape = (float32)iHeight / (float32)iWidth;
	bFlat = psView->IsFlat();
	fAcross = bFlat ? psView->GetWidth() * 0.5f : 0.0f;
	fTanAcross = bFlat ? 0.0f : tanf(psView->fFOV * 0.5f);
	fUpward = fAcross * fShape;
	fTanUpward = fTanAcross * fShape;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SSculptSeen::Sees(SFloat32Vec3* psCentre, float32 fRadius)
{
	SFloat32Vec3	sOffset;
	float32			fRight;
	float32			fUp;
	float32			fAhead;

	sOffset.Init(psCentre->x - sCamera.pos.x, psCentre->y - sCamera.pos.y, psCentre->z - sCamera.pos.z);
	fRight = sOffset.x * sCamera.x.x + sOffset.y * sCamera.x.y + sOffset.z * sCamera.x.z;
	fUp = sOffset.x * sCamera.y.x + sOffset.y * sCamera.y.y + sOffset.z * sCamera.y.z;
	fAhead = -(sOffset.x * sCamera.z.x + sOffset.y * sCamera.z.y + sOffset.z * sCamera.z.z);
	return (bFlat || (fAhead > -fRadius)) &&
		(fabsf(fRight) - fAcross - fAhead * fTanAcross <= fRadius * sqrtf(1.0f + fTanAcross * fTanAcross)) &&
		(fabsf(fUp) - fUpward - fAhead * fTanUpward <= fRadius * sqrtf(1.0f + fTanUpward * fTanUpward));
}
