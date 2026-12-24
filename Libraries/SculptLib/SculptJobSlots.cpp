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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshUnwrap.h"
#include "SculptJob.h"
#include "SculptPlacedTexture.h"
#include "SculptJobSlots.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJobSlot::Init(void)
{
	Init(NULL, NULL, SCULPT_TEXELS_PER_UNIT, 0);
}


void CSculptJobSlot::Init(Ptr<CSolidTexture> pTexture, Ptr<CSolidTexture> pDisplacing, float32 fTexelsPerUnit, int32 iLargestImage)
{
	PreInit();
	mpTexture = pTexture;
	mpDisplacing = pDisplacing;
	mfTexelsPerUnit = fTexelsPerUnit;
	miLargestImage = iLargestImage;
	PostInit();
}


void CSculptJobSlot::Class(void)
{
	M_Pointer(mpTexture);
	M_Pointer(mpDisplacing);
	U_Float32(mfTexelsPerUnit);
	U_Int32(miLargestImage);
}


void CSculptJobSlot::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// A part of no faces.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotPart::Init(void)
{
	PreInit();
	mpPart = OLMalloc<CMesh>(Lifetime());
	maiFaces.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The faces of pcMesh that are of iSlot (MakeSlots has been called).
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotPart::Init(CMesh* pcMesh, int32 iSlot)
{
	CArrayLargeInt	aiCorners;  //Where each of pcMesh's corners is in the part, -1 for not yet.
	int*			piCorners;
	int*			piCorner;
	int				aiFace[NUM_FACE_CORNERS];
	int				iFace;
	int				i;

	Init();
	mpPart->mcNormals.mbInUse = pcMesh->mcNormals.InUse();
	aiCorners.Init();
	aiCorners.Resize((lsize)pcMesh->NumCorners());
	aiCorners.SetArrayValues(-1);
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		if (pcMesh->mcMaterials.mcFaces.GetValue(iFace) != iSlot)
		{
			continue;
		}
		piCorners = pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			piCorner = aiCorners.Get(piCorners[i]);
			if (*piCorner == -1)
			{
				*piCorner = mpPart->NumCorners();
				mpPart->AddCorner(pcMesh->GetPosition(piCorners[i]));
			}
			aiFace[i] = *piCorner;
		}
		mpPart->AddFace(aiFace[0], aiFace[1], aiFace[2]);
		maiFaces.Add(iFace);
	}
	aiCorners.Kill();
	if (pcMesh->mcNormals.InUse())
	{
		CopyNormals(pcMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each corner normal its faces use, once.  They come after the faces' own,
// which were made with them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotPart::CopyNormals(CMesh* pcMesh)
{
	CArrayLargeInt	aiNormals;  //As aiCorners, of pcMesh's normals.
	SFloat32Vec3*	psNormal;
	int*			piNormals;
	int*			piNormal;
	int				iNext;
	size			uiFace;
	int				i;

	aiNormals.Init();
	aiNormals.Resize(pcMesh->mcNormals.mcNormals.NumElements());
	aiNormals.SetArrayValues(-1);
	iNext = mpPart->NumFaces();
	for (uiFace = 0; uiFace < maiFaces.NumElements(); uiFace++)
	{
		piNormals = pcMesh->mcNormals.mcFaces.Get(maiFaces.GetValue(uiFace))->aiCornerNormals;
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			if (piNormals[i] < 0)
			{
				continue;
			}
			piNormal = aiNormals.Get(piNormals[i]);
			if (*piNormal == -1)
			{
				*piNormal = iNext;
				iNext++;
				psNormal = pcMesh->mcNormals.mcNormals.Get(piNormals[i]);
				mpPart->AddNormal(psNormal->x, psNormal->y, psNormal->z);
			}
			mpPart->mcNormals.mcFaces.Get(uiFace)->aiCornerNormals[i] = *piNormal;
		}
	}
	aiNormals.Kill();
}


void CSculptSlotPart::Class(void)
{
	M_Pointer(mpPart);
	U_Unknown(CArrayInt, maiFaces);
}


void CSculptSlotPart::Free(void) { maiFaces.Kill(); }
Ptr<CMesh> CSculptSlotPart::GetMesh(void) const { return mpPart; }


//////////////////////////////////////////////////////////////////////////
//
// They're put after those pcMesh's first layer has.  An unwrap keeps the
// faces and their order.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotPart::GiveUVs(CMesh* pcMesh, CMesh* pcUnwrapped)
{
	CMeshUVLayer*	pcTo;
	CMeshUVLayer*	pcFrom;
	SMeshUVFace*	psTo;
	SMeshUVFace*	psFrom;
	int				iFirst;
	lsize			u;
	size			uiFace;
	int				i;

	pcTo = pcMesh->mcUVs.mcLayers.Get(0);
	pcFrom = pcUnwrapped->mcUVs.mcLayers.Get(0);
	iFirst = (int)pcTo->mcUVs.NumElements();
	for (u = 0; u < pcFrom->mcUVs.NumElements(); u++)
	{
		pcTo->mcUVs.Add(pcFrom->mcUVs.Get(u));
	}
	for (uiFace = 0; uiFace < maiFaces.NumElements(); uiFace++)
	{
		psTo = pcTo->mcFaces.Get(maiFaces.GetValue(uiFace));
		psFrom = pcFrom->mcFaces.Get(uiFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psTo->aiUVs[i] = (psFrom->aiUVs[i] < 0) ? -1 : psFrom->aiUVs[i] + iFirst;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotPart::MakeSlots(CMesh* pcMesh, int32 iNumSlots)
{
	int*	piSlot;
	int		iFace;

	if (!pcMesh->mcMaterials.InUse())
	{
		pcMesh->mcMaterials.mbInUse = true;
		pcMesh->mcMaterials.mcFaces.Resize((lsize)pcMesh->NumFaces());
		pcMesh->mcMaterials.mcFaces.SetArrayValues(0);
	}
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piSlot = pcMesh->mcMaterials.mcFaces.Get(iFace);
		if ((*piSlot < 0) || (*piSlot >= iNumSlots))
		{
			*piSlot = 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No face of the layer has any, whatever a modifier gave it.
//
//////////////////////////////////////////////////////////////////////////
static void ForgetUVs(CMeshUVLayer* pcLayer)
{
	lsize	u;
	int		i;

	pcLayer->mcUVs.ReInit();
	for (u = 0; u < pcLayer->mcFaces.NumElements(); u++)
	{
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			pcLayer->mcFaces.Get(u)->aiUVs[i] = -1;
		}
	}
	pcLayer->miLayoutWidth = 0;
	pcLayer->miLayoutHeight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// pcMesh as the stack makes it, each slot's faces unwrapped and baked by
// themselves with its own texture and density, so each has an image of
// its own: the mesh has a material for each slot, in their order, a plain
// one for a slot with no texture or no faces.  All their UVs are layer 0,
// which has no one layout's size.  Stopped, it isn't whole.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptJob::BakeSlots(CMesh* pcMesh, CJobs* pcJobs)
{
	Ptr<CMesh>				pOutput;
	Ptr<CMesh>				pUnwrapped;
	Ptr<CMesh>				pBaked;
	Ptr<CMeshUnwrap>		pUnwrap;
	Ptr<CMeshBake>			pBake;
	Ptr<CSculptJobSlot>		pSlot;
	Ptr<CSculptSlotPart>	pPart;
	CMeshUVLayer*			pcLayer;
	SFloat4x4				sXForms;
	size					i;

	GetXForms(&mapModifiers, &sXForms);
	pOutput = OLMalloc<CMesh>(Lifetime());
	pOutput->CopyFrom(pcMesh);
	CSculptSlotPart::MakeSlots(&pOutput, (int32)mapSlots.NumElements());
	pOutput->mcMaterials.mapMaterials.RemoveAll();
	pOutput->mcUVs.mbInUse = true;
	pcLayer = pOutput->mcUVs.EnsureLayerExists(0, pOutput->GetConnectivity());
	ForgetUVs(pcLayer);
	for (i = 0; (i < mapSlots.NumElements()) && !IsStopped(); i++)
	{
		pSlot = mapSlots.Get(i);
		pPart = OLMalloc<CSculptSlotPart>(Lifetime(), &pOutput, (int32)i);
		if (pSlot->mpTexture.IsNull() || (pPart->GetMesh()->NumFaces() == 0))
		{
			pOutput->mcMaterials.mapMaterials.Add(MakePlainMaterial(LT_Transient, SculptObjectColour(0)));
			continue;
		}
		pUnwrap = OLMalloc<CMeshUnwrap>(Lifetime(), pSlot->mfTexelsPerUnit);
		pUnwrap->SetLargestLayout(pSlot->miLargestImage, mfDensityShare);
		pUnwrapped = pUnwrap->Modify(Lifetime(), pPart->GetMesh());
		pBake = OLMalloc<CMeshBake>(Lifetime(), CSculptPlacedTexture::Place(Lifetime(), pSlot->mpTexture, &sXForms));
		ApplyBake(&pBake);
		pBake->SetJobs(pcJobs);
		pBake->SetStop(&miStop);
		pBaked = pBake->Modify(Lifetime(), pUnwrapped);
		pBake->SetStop(NULL);
		pPart->GiveUVs(&pOutput, &pBaked);
		pOutput->mcMaterials.mapMaterials.Add((pBaked == pUnwrapped) ? MakePlainMaterial(LT_Transient, SculptObjectColour(0)) : pBaked->mcMaterials.mapMaterials.Get(0));
	}
	return pOutput;
}
