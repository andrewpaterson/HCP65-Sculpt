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
#include "SculptMeshBase.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMeshSource::Init(Ptr<CMesh> pMesh)
{
	PreInit();
	CMeshModifier::Init();
	mpMesh = pMesh;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMeshSource::Class(void)
{
	CMeshModifier::Class();
	M_Pointer(mpMesh);
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh the same as pcMesh, for whatever is above a kept mesh's source to
// change.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> CopySculptMesh(ELifetime eLifetime, CMesh* pcMesh)
{
	Ptr<CMesh>	pCopy;

	pCopy = OLMalloc<CMesh>(eLifetime);
	pCopy->CopyFrom(pcMesh);
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// The base's mesh, whatever it's given: it's the first in its stack.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptMeshSource::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	return CopySculptMesh(eLifetime, &mpMesh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSheetsSource::Init(void)
{
	Init(OLMalloc<CMesh>(Lifetime()), OLMalloc<CArray<CMeshSheet>>(Lifetime()), 1);
}


void CSculptSheetsSource::Init(Ptr<CMesh> pMesh, Ptr<CArray<CMeshSheet>> pSheets, int32 iNumSlots)
{
	PreInit();
	CMeshGenerator::Init();
	mpMesh = pMesh;
	mpSheets = pSheets;
	miNumSlots = iNumSlots;
	PostInit();
}


void CSculptSheetsSource::Class(void)
{
	CMeshGenerator::Class();
	M_Pointer(mpMesh);
	M_Pointer(mpSheets);
	U_Int32(miNumSlots);
}


void CSculptSheetsSource::Free(void) { CMeshGenerator::Free(); }
void CSculptSheetsSource::Generate(CMeshEditor* pcMeshEditor) {}  //Modify copies the mesh whole.
int32 CSculptSheetsSource::NumSlots(void) { return miNumSlots; }
int32 CSculptSheetsSource::NumSheets(void) { return (int32)mpSheets->NumElements(); }
int32 CSculptSheetsSource::GetSheetSlot(int32 iSheet) { return mpSheets->GetPlain(iSheet)->miSlot; }
bool CSculptSheetsSource::IsSheetTwoSided(int32 iSheet) { return mpSheets->GetPlain(iSheet)->mbTwoSided; }
Ptr<CMeshSheet> CSculptSheetsSource::MakeSheet(ELifetime eLifetime, int32 iSheet) { return mpSheets->GetPlain(iSheet)->Copy(eLifetime); }


Ptr<CMesh> CSculptSheetsSource::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	return CopySculptMesh(eLifetime, &mpMesh);
}


//////////////////////////////////////////////////////////////////////////
//
// It makes what pcOther does.  False if it did already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSheetsSource::Take(CSculptSheetsSource* pcOther)
{
	if ((mpMesh == pcOther->mpMesh) && (mpSheets == pcOther->mpSheets) && (miNumSlots == pcOther->miNumSlots))
	{
		return false;
	}
	mpMesh = pcOther->mpMesh;
	mpSheets = pcOther->mpSheets;
	miNumSlots = pcOther->miNumSlots;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcOld, a base's own modifier in a stack, makes the mesh pcNew does, if
// they're of a kept mesh and of one class.  False if it does already or
// they aren't.
//
//////////////////////////////////////////////////////////////////////////
bool GiveSculptMeshSource(CMeshModifier* pcOld, CMeshModifier* pcNew)
{
	CSculptMeshSource*		pcOldMesh;
	CSculptMeshSource*		pcNewMesh;
	CSculptSheetsSource*	pcOldSheets;
	CSculptSheetsSource*	pcNewSheets;

	pcOldSheets = dynamic_cast<CSculptSheetsSource*>(pcOld);
	pcNewSheets = dynamic_cast<CSculptSheetsSource*>(pcNew);
	if ((pcOldSheets != NULL) && (pcNewSheets != NULL))
	{
		return pcOldSheets->Take(pcNewSheets);
	}
	pcOldMesh = dynamic_cast<CSculptMeshSource*>(pcOld);
	pcNewMesh = dynamic_cast<CSculptMeshSource*>(pcNew);
	if ((pcOldMesh == NULL) || (pcNewMesh == NULL) || (pcOldMesh->mpMesh == pcNewMesh->mpMesh))
	{
		return false;
	}
	pcOldMesh->mpMesh = pcNewMesh->mpMesh;
	return true;
}


const SMeshModifierParameter* CSculptSheetsSource::GetParameters(int32* piNumParameters)
{
	*piNumParameters = 0;
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMeshBase::Init(void)
{
	Init(OPMalloc<CMesh>(), Ptr<CShape>());
}


void CSculptMeshBase::Init(Ptr<CMesh> pMesh, Ptr<CShape> pShape)
{
	PreInit();
	CSculptBase::Init();
	mpMesh = pMesh;
	mpShape = pShape;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMeshBase::Class(void)
{
	CSculptBase::Class();
	M_Pointer(mpMesh);
	M_Pointer(mpShape);
}


void CSculptMeshBase::Free(void) {}
bool CSculptMeshBase::MakesMesh(void) { return true; }
Ptr<CShape> CSculptMeshBase::MakeShape(void) { return mpShape; }
bool CSculptMeshBase::HasInside(void) { return mpShape.IsNotNull(); }
Ptr<CMesh> CSculptMeshBase::GetMesh(void) { return mpMesh; }
bool CSculptMeshBase::CanBeOperand(void) { return false; }
Ptr<CMeshModifier> CSculptMeshBase::MakeSource(ELifetime eLifetime) { return OLMalloc<CSculptMeshSource>(eLifetime, mpMesh); }
const char* CSculptMeshBase::GetKindName(void) { return "Mesh"; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptMeshBase::NumSlots(void)
{
	size	uiNum;

	uiNum = mpMesh->mcMaterials.InUse() ? mpMesh->mcMaterials.mapMaterials.NumElements() : 0;
	return (uiNum > 1) ? (int32)uiNum : 1;
}


const char* CSculptMeshBase::GetSlotName(int32 iSlot)
{
	Ptr<CMaterial>	pMaterial;

	if ((NumSlots() > 1) && ((size)iSlot < mpMesh->mcMaterials.mapMaterials.NumElements()))
	{
		pMaterial = mpMesh->mcMaterials.mapMaterials.Get((size)iSlot);
	}
	return (pMaterial.IsNull() || pMaterial->mszName.Empty()) ? CSculptBase::GetSlotName(iSlot) : pMaterial->mszName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// White, as a bake tints a face by its own material's colour.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMeshBase::NameSlots(CMesh* pcMesh, CSculptBase* pcFrom)
{
	Ptr<CMaterial>	pMaterial;
	int32			i;

	if (pcFrom->NumSlots() == 1)
	{
		return;
	}
	pcMesh->mcMaterials.mapMaterials.RemoveAll();
	for (i = 0; i < pcFrom->NumSlots(); i++)
	{
		pMaterial = OLMalloc<CMaterial>(pcMesh->Lifetime());
		pMaterial->mszName.Set(pcFrom->GetSlotName(i));
		pMaterial->msProperties.mcDiffuseColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
		pcMesh->mcMaterials.mapMaterials.Add(pMaterial);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSheetsBase::Init(void)
{
	Init(OPMalloc<CMesh>(), Ptr<CShape>(), OPMalloc<CArray<CMeshSheet>>());
}


void CSculptSheetsBase::Init(Ptr<CMesh> pMesh, Ptr<CShape> pShape, Ptr<CArray<CMeshSheet>> pSheets)
{
	PreInit();
	CSculptMeshBase::Init(pMesh, pShape);
	mpSheets = pSheets;
	PostInit();
}


void CSculptSheetsBase::Class(void)
{
	CSculptMeshBase::Class();
	M_Pointer(mpSheets);
}


void CSculptSheetsBase::Free(void) { CSculptMeshBase::Free(); }
Ptr<CMeshModifier> CSculptSheetsBase::MakeSource(ELifetime eLifetime) { return OLMalloc<CSculptSheetsSource>(eLifetime, mpMesh, mpSheets, NumSlots()); }
int32 CSculptSheetsBase::NumSheets(void) { return (int32)mpSheets->NumElements(); }
int32 CSculptSheetsBase::GetSheetSlot(int32 iSheet) { return mpSheets->GetPlain(iSheet)->miSlot; }
bool CSculptSheetsBase::IsSheetTwoSided(int32 iSheet) { return mpSheets->GetPlain(iSheet)->mbTwoSided; }


//////////////////////////////////////////////////////////////////////////
//
// It has no polygons, which of its triangles were one face, as a mesh with
// some can't be written to a file.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBase> MakeSculptMeshBase(Ptr<CMesh> pMesh, Ptr<CShape> pShape, CSculptBase* pcFrom)
{
	Ptr<CArray<CMeshSheet>>	pSheets;
	Ptr<CMeshModifier>		pSource;
	Ptr<CMeshSheet>			pSheet;
	int32					iNumSheets;
	int32					i;
	int						iFace;
	bool					bSheets;

	CSculptMeshBase::NameSlots(&pMesh, pcFrom);
	pMesh->mcPolygons.Clear();
	pMesh->mcPolygons.mbInUse = false;
	iNumSheets = pcFrom->NumSheets();
	bSheets = false;
	for (i = 0; i < iNumSheets; i++)
	{
		bSheets = bSheets || pcFrom->IsSheetTwoSided(i);  //With no faces of its own now it still says its slot's are.
	}
	for (iFace = 0; (iNumSheets > 0) && !bSheets && (iFace < pMesh->NumFaces()); iFace++)
	{
		bSheets = pMesh->mcMaterials.mcFaces.GetValue(iFace) >= pcFrom->NumSlots();
	}
	if (!bSheets)
	{
		return OPMalloc<CSculptMeshBase>(pMesh, pShape);
	}
	pSource = pcFrom->MakeSource(LT_Transient);
	pSheets = OPMalloc<CArray<CMeshSheet>>();
	for (i = 0; i < iNumSheets; i++)
	{
		pSheet = static_cast<CMeshGenerator*>(&pSource)->MakeSheet(LT_Persistent, i);
		pSheet->miSlot = pcFrom->GetSheetSlot(i);
		pSheet->mbTwoSided = pcFrom->IsSheetTwoSided(i);
		pSheets->Add(pSheet);
	}
	return OPMalloc<CSculptSheetsBase>(pMesh, pShape, pSheets);
}
