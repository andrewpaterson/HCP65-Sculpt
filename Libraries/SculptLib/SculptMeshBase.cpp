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
// The base's mesh, whatever it's given: it's the first in its stack.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptMeshSource::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>	pOutput;

	pOutput = OLMalloc<CMesh>(eLifetime);
	pOutput->CopyFrom(&mpMesh);
	return pOutput;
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

