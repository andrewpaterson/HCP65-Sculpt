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
#include "ProceduralLib/MeshTile.h"
#include "SculptJob.h"
#include "SculptMaps.h"
#include "SculptJobSlots.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJobSlot::Init(Ptr<CSolidTexture> pTexture, Ptr<CSolidTexture> pDisplacing, float32 fTexelsPerUnit, int32 iLargestImage, bool bTwoSided)
{
	PreInit();
	mpTexture = pTexture;
	mpDisplacing = pDisplacing;
	mfTexelsPerUnit = fTexelsPerUnit;
	miLargestImage = iLargestImage;
	mbTwoSided = bTwoSided;
	PostInit();
}


void CSculptJobSlot::Class(void)
{
	M_Pointer(mpTexture);
	M_Pointer(mpDisplacing);
	U_Float32(mfTexelsPerUnit);
	U_Int32(miLargestImage);
	U_Bool(mbTwoSided);
}


void CSculptJobSlot::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptRead::Init(Ptr<CSculptJob> pJob, size uiRead, SFloat4x4* psPlace)
{
	PreInit();
	mpJob = pJob;
	muiRead = uiRead;
	msPlace = *psPlace;
	PostInit();
}


void CSculptRead::Class(void)
{
	Transient();  //Made for one job: never saved.
	M_Pointer(mpJob);
	U_Size(muiRead);
	U_4x4Float32(msPlace);
}


void CSculptRead::Free(void) {}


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
void CSculptSlotPart::TakeUVs(CMesh* pcMesh)
{
	CMeshUVLayer*	pcFrom;
	CMeshUVLayer*	pcTo;
	lsize			u;
	size			uiFace;

	mpPart->mcUVs.mbInUse = true;
	mpPart->mcUVs.EnsureLayerExists(0, mpPart->GetConnectivity());
	pcFrom = pcMesh->mcUVs.mcLayers.Get(0);
	pcTo = mpPart->mcUVs.mcLayers.Get(0);
	pcTo->mcUVs.ReInit();
	for (u = 0; u < pcFrom->mcUVs.NumElements(); u++)
	{
		pcTo->mcUVs.Add(pcFrom->mcUVs.Get(u));
	}
	for (uiFace = 0; uiFace < maiFaces.NumElements(); uiFace++)
	{
		*pcTo->mcFaces.Get(uiFace) = *pcFrom->mcFaces.Get(maiFaces.GetValue(uiFace));
	}
}


void CSculptSlotPart::UseFirstSlot(CMesh* pcMesh)
{
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mcFaces.Resize((lsize)pcMesh->NumFaces());
	pcMesh->mcMaterials.mcFaces.SetArrayValues(0);
}


//Whether each of a face's corners has a UV.
static bool HasUVs(CMeshUVLayer* pcLayer, int iFace)
{
	int*	piUVs;

	piUVs = pcLayer->mcFaces.Get(iFace)->aiUVs;
	return (piUVs[0] >= 0) && (piUVs[1] >= 0) && (piUVs[2] >= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet's faces have the UVs the generator gave them so long as nothing
// has laid the layer out again, as an Unwrap of the user's does.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSlotPart::MakeSlots(CMesh* pcMesh, int32 iNumSlots, CMeshGenerator* pcGenerator)
{
	CMeshUVLayer*	pcLayer;
	int*			piSlot;
	int32			iNumSheets;
	int32			iSheet;
	int				iFace;
	bool			bSheets;

	if (!pcMesh->mcMaterials.InUse())
	{
		UseFirstSlot(pcMesh);
	}
	iNumSheets = (pcGenerator != NULL) ? pcGenerator->NumSheets() : 0;
	pcLayer = (pcMesh->mcUVs.InUse() && (pcMesh->mcUVs.mcLayers.NumElements() > 0)) ? pcMesh->mcUVs.mcLayers.Get(0) : NULL;
	bSheets = (pcLayer != NULL) && (pcLayer->miLayoutWidth == 0);
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piSlot = pcMesh->mcMaterials.mcFaces.Get(iFace);
		iSheet = *piSlot - iNumSlots;
		if ((*piSlot < 0) || (iSheet >= iNumSheets))
		{
			*piSlot = 0;
		}
		else if ((iSheet >= 0) && (!bSheets || !HasUVs(pcLayer, iFace)))
		{
			*piSlot = pcGenerator->GetSheetSlot(iSheet);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No face of the first iNumSlots slots has any, whatever a modifier gave
// it.  The rest are of sheets, and theirs stay.
//
//////////////////////////////////////////////////////////////////////////
static void ForgetUVs(CMesh* pcMesh, int32 iNumSlots)
{
	CMeshUVLayer*	pcLayer;
	int				iFace;
	int				i;
	bool			bKept;

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	bKept = false;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		if (pcMesh->mcMaterials.mcFaces.GetValue(iFace) >= iNumSlots)
		{
			bKept = true;
			continue;
		}
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			pcLayer->mcFaces.Get(iFace)->aiUVs[i] = -1;
		}
	}
	if (!bKept)
	{
		pcLayer->mcUVs.ReInit();
	}
	pcLayer->miLayoutWidth = 0;
	pcLayer->miLayoutHeight = 0;
}


static bool HasFaces(CMesh* pcMesh, int32 iSlot)
{
	int		iFace;

	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		if (pcMesh->mcMaterials.mcFaces.GetValue(iFace) == iSlot)
		{
			return true;
		}
	}
	return false;
}


//How many materials the mesh of a job of several slots has: one for each, then one for each of the generator's sheets.
int32 CSculptJob::NumMaterials(CMeshGenerator* pcGenerator) { return (int32)mapSlots.NumElements() + ((pcGenerator != NULL) ? pcGenerator->NumSheets() : 0); }


//////////////////////////////////////////////////////////////////////////
//
// The slot the mesh's iMaterial'th material is of.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptJob::GetMaterialSlot(int32 iMaterial, CMeshGenerator* pcGenerator)
{
	int32	iNumSlots;

	iNumSlots = (int32)mapSlots.NumElements();
	return (iMaterial < iNumSlots) ? iMaterial : pcGenerator->GetSheetSlot(iMaterial - iNumSlots);
}


//////////////////////////////////////////////////////////////////////////
//
// pMesh, laid out, with an image of pTexture baked as the job says, or
// pMesh itself if there was nothing to bake.  Without bBumps it has no
// bump image, whatever the job says.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptJob::BakeTexture(Ptr<CMesh> pMesh, Ptr<CSolidTexture> pTexture, bool bBumps, CJobs* pcJobs)
{
	Ptr<CMeshBake>	pBake;
	Ptr<CMesh>		pBaked;

	pBake = OLMalloc<CMeshBake>(Lifetime(), pTexture);
	ApplyBake(&pBake);
	pBake->mbNormals = pBake->mbNormals && bBumps;
	pBake->SetJobs(pcJobs);
	pBake->SetStop(&miStop);
	pBaked = pBake->Modify(Lifetime(), pMesh);
	pBake->SetStop(NULL);
	return pBaked;
}


//The material BakeTexture gave pMesh, NULL if it gave it none.
static Ptr<CMaterial> GetBakedMaterial(Ptr<CMesh> pBaked, Ptr<CMesh> pMesh) { return (pBaked == pMesh) ? Ptr<CMaterial>() : pBaked->mcMaterials.mapMaterials.Get(0); }


//////////////////////////////////////////////////////////////////////////
//
// The slot's faces unwrapped, giving pcMesh's their UVs, and baked: the
// material with their image, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMaterial> CSculptJob::BakeSlot(CMesh* pcMesh, int32 iSlot, CMeshGenerator* pcGenerator, SFloat4x4* psXForms, CJobs* pcJobs)
{
	Ptr<CMesh>				pUnwrapped;
	Ptr<CMesh>				pBaked;
	Ptr<CMeshUnwrap>		pUnwrap;
	Ptr<CSculptJobSlot>		pSlot;
	Ptr<CSculptSlotPart>	pPart;

	pSlot = mapSlots.Get(iSlot);
	if (pSlot->mpTexture.IsNull() || !HasFaces(pcMesh, iSlot))
	{
		return NULL;
	}
	pPart = OLMalloc<CSculptSlotPart>(Lifetime(), pcMesh, iSlot);
	pUnwrap = OLMalloc<CMeshUnwrap>(Lifetime(), pSlot->mfTexelsPerUnit);
	pUnwrap->SetLargestLayout(pSlot->miLargestImage, mfDensityShare);
	pUnwrapped = pUnwrap->Modify(Lifetime(), pPart->GetMesh());
	pBaked = BakeTexture(pUnwrapped, PlaceTexture(pcGenerator, iSlot, pSlot->mpTexture, psXForms), true, pcJobs);
	pPart->GiveUVs(pcMesh, &pBaked);
	return GetBakedMaterial(pBaked, pUnwrapped);
}


//////////////////////////////////////////////////////////////////////////
//
// The material with a sheet's image.  Its relief is in its colour, as its
// faces lie every way and a bump image is of one.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMaterial> CSculptJob::BakeSheet(CMeshGenerator* pcGenerator, int32 iSheet, CJobs* pcJobs)
{
	Ptr<CSculptJobSlot>	pSlot;
	Ptr<CMeshSheet>		pSheet;
	CMeshUVLayer*		pcLayer;

	pSlot = mapSlots.Get(pcGenerator->GetSheetSlot(iSheet));
	if (pSlot->mpTexture.IsNull())
	{
		return NULL;
	}
	pSheet = pcGenerator->MakeSheet(Lifetime(), iSheet);
	pcLayer = pSheet->mpMesh->mcUVs.mcLayers.Get(0);
	pSheet->GetImageSize(&pcLayer->miLayoutWidth, &pcLayer->miLayoutHeight, pSlot->mfTexelsPerUnit, (int32)(pSlot->miLargestImage * mfDensityShare));
	return GetBakedMaterial(BakeTexture(pSheet->mpMesh, pSlot->mpTexture, false, pcJobs), pSheet->mpMesh);
}


//////////////////////////////////////////////////////////////////////////
//
// pcMesh as the stack makes it, each slot's faces unwrapped and baked by
// themselves with its own texture and density, so each has an image of
// its own: the mesh has a material for each slot, in their order, a plain
// one for a slot with no texture or no faces, and then for each sheet.
// All their UVs are layer 0, which has no one layout's size.  Stopped, it
// isn't whole.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptJob::BakeSlots(CMesh* pcMesh, CMeshGenerator* pcGenerator, CJobs* pcJobs)
{
	Ptr<CMesh>		pOutput;
	Ptr<CMaterial>	pMaterial;
	SFloat4x4		sXForms;
	int32			iNumSlots;
	int32			i;

	CSculptStack::GetXForms(&mapModifiers, &sXForms);
	iNumSlots = (int32)mapSlots.NumElements();
	pOutput = OLMalloc<CMesh>(Lifetime());
	pOutput->CopyFrom(pcMesh);
	CSculptSlotPart::MakeSlots(&pOutput, iNumSlots, pcGenerator);
	pOutput->mcMaterials.mapMaterials.RemoveAll();
	pOutput->mcUVs.mbInUse = true;
	pOutput->mcUVs.EnsureLayerExists(0, pOutput->GetConnectivity());
	ForgetUVs(&pOutput, iNumSlots);
	for (i = 0; (i < NumMaterials(pcGenerator)) && !IsStopped(); i++)
	{
		if (i < iNumSlots)
		{
			pMaterial = BakeSlot(&pOutput, i, pcGenerator, &sXForms, pcJobs);
		}
		else
		{
			pMaterial = HasFaces(&pOutput, i) ? BakeSheet(pcGenerator, i - iNumSlots, pcJobs) : Ptr<CMaterial>();
		}
		pOutput->mcMaterials.mapMaterials.Add(pMaterial.IsNull() ? MakeDefaultMaterial() : pMaterial);
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
// What images of the materials' own numbers are baked from, once this is
// made and what it reads given back (CSculptBuilder::GiveReads): the mesh
// it made, or each slot's faces of it, with the material's surface as it
// is on it, whatever's shown.  None for what has no material or no faces.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::DescribeMaps(CArray<CSculptMapsPart>* papParts)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CSculptSlotPart>	pPart;
	Ptr<CSculptJobSlot>		pSlot;
	Ptr<CMeshSheet>			pSheet;
	Ptr<CImage>				pImage;
	CMeshGenerator*			pcGenerator;
	CMeshTile*				pcTile;
	CMeshUVLayer*			pcLayer;
	SFloat4x4				sXForms;
	int32					iNumSlots;
	int32					iAcross;
	int32					iDown;
	int32					i;

	pEditor = CSculptStack::MakeEditor(Lifetime(), &mpSource);
	pcGenerator = CSculptStack::GetGenerator(&pEditor);
	GiveSurroundings(pcGenerator);
	CSculptStack::GetXForms(&mapModifiers, &sXForms);
	iNumSlots = (int32)mapSlots.NumElements();
	if (iNumSlots == 0)
	{
		if (mpDisplacing.IsNull() || !mpMesh->mcUVs.InUse())
		{
			return;
		}
		pcTile = dynamic_cast<CMeshTile*>(pcGenerator);
		if (pcTile != NULL)
		{
			papParts->Add(OLMalloc<CSculptMapsPart>(Lifetime(), pcTile->MakeImageMesh(Lifetime()), pcTile->MakeImageTexture(Lifetime(), mpDisplacing), 0, 1, 1));
			return;
		}
		pcLayer = mpMesh->mcUVs.mcLayers.Get(0);
		papParts->Add(OLMalloc<CSculptMapsPart>(Lifetime(), mpMesh, PlaceTexture(pcGenerator, 0, mpDisplacing, &sXForms), 0, pcLayer->miLayoutWidth, pcLayer->miLayoutHeight));
		return;
	}

	for (i = 0; i < NumMaterials(pcGenerator); i++)
	{
		pSlot = mapSlots.Get(GetMaterialSlot(i, pcGenerator));
		if (pSlot->mpDisplacing.IsNull() || !HasFaces(&mpMesh, i))
		{
			continue;
		}
		if (i >= iNumSlots)
		{
			pSheet = pcGenerator->MakeSheet(Lifetime(), i - iNumSlots);
			pSheet->GetImageSize(&iAcross, &iDown, pSlot->mfTexelsPerUnit, pSlot->miLargestImage);
			papParts->Add(OLMalloc<CSculptMapsPart>(Lifetime(), pSheet->mpMesh, pSlot->mpDisplacing, i, iAcross, iDown));
			continue;
		}
		pPart = OLMalloc<CSculptSlotPart>(Lifetime(), &mpMesh, i);
		pPart->TakeUVs(&mpMesh);
		pImage = mpMesh->mcMaterials.mapMaterials.Get(i)->GetImage(MI_Diffuse)->mpImage;
		papParts->Add(OLMalloc<CSculptMapsPart>(Lifetime(), pPart->GetMesh(), PlaceTexture(pcGenerator, i, pSlot->mpDisplacing, &sXForms), i, (int32)pImage->GetWidth(), (int32)pImage->GetHeight()));
	}
}

