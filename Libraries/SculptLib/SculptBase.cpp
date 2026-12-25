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
#include "SculptScene.h"
#include "SculptSelection.h"
#include "SculptCompound.h"
#include "SculptGenerator.h"
#include "SculptBase.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBase::Init(void)
{
	PreInit();
	PostInit();
}


void CSculptBase::Class(void) {}
void CSculptBase::Free(void) {}
bool CSculptBase::MakesMesh(void) { return false; }
bool CSculptBase::HasInside(void) { return true; }
bool CSculptBase::CanBeDisplaced(void) { return HasInside() && GetMesh().IsNull() && (NumSlots() == 1); }
Ptr<CMesh> CSculptBase::GetMesh(void) { return NULL; }
bool CSculptBase::CanBeOperand(void) { return MakesMesh() && HasInside() && !ReadsMade() && (NumSlots() == 1); }
int32 CSculptBase::NumSlots(void) { return 1; }
const char* CSculptBase::GetSlotName(int32 iSlot) { return "Material"; }
int32 CSculptBase::NumSheets(void) { return 0; }
int32 CSculptBase::GetSheetSlot(int32 iSheet) { return 0; }
bool CSculptBase::IsSheetTwoSided(int32 iSheet) { return false; }
int32 CSculptBase::NumMeshSlots(void) { return NumSlots() + NumSheets(); }
void CSculptBase::AddOutline(CArrayFloat32Vec3* pasEnds) {}
Ptr<CShape> CSculptBase::MakeShape(void) { return NULL; }
Ptr<CMeshModifier> CSculptBase::MakeSource(ELifetime eLifetime) { return NULL; }
const char* CSculptBase::GetKindName(void) { return "Object"; }
int32 CSculptBase::GetKind(void) { return SCULPT_NO_KIND; }
size CSculptBase::NumReads(void) { return 0; }
Ptr<CSculptObject> CSculptBase::GetRead(size uiRead) { return NULL; }
ESculptRead CSculptBase::GetReadKind(size uiRead) { return SR_Settings; }
Ptr<CSculptInstance> CSculptBase::GetReadInstance(size uiRead) { return NULL; }
bool CSculptBase::UsesSurroundings(void) { return false; }
bool CSculptBase::CanBeShared(void) { return !ReadsPlaced(); }
bool CSculptBase::GetTilePeriod(SSolidPeriod* psDest, bool* pbBlended) { return false; }
bool CSculptBase::MakesCopies(void) { return false; }
size CSculptBase::NumCopied(void) { return 0; }
Ptr<CSculptInstance> CSculptBase::GetCopied(size uiIndex) { return NULL; }
Ptr<CSculptBase> CSculptBase::MakeWithout(Ptr<CSculptSelection> pObjects) { return NULL; }
Ptr<CSculptBase> CSculptBase::MakeWith(Ptr<CSculptSelection> pObjects, Ptr<CSculptSelection> pOthers) { return NULL; }
Ptr<CSculptBase> CSculptBase::MakeLike(CMeshModifier* pcSettings) { return MakeSculptBase(GetKind(), pcSettings); }


int32 CSculptBase::GetMeshSlot(int32 iMeshSlot)
{
	int32	iNumSlots;

	iNumSlots = NumSlots();
	return (iMeshSlot < iNumSlots) ? iMeshSlot : GetSheetSlot(iMeshSlot - iNumSlots);
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet's, as it says; a slot's own, if any of its sheets is, as an
// Unwrap that lays a sheet's faces out again makes them the slot's.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBase::IsMeshSlotTwoSided(int32 iMeshSlot)
{
	int32	iNumSlots;
	int32	iNumSheets;
	int32	i;

	iNumSlots = NumSlots();
	if (iMeshSlot >= iNumSlots)
	{
		return IsSheetTwoSided(iMeshSlot - iNumSlots);
	}
	iNumSheets = NumSheets();
	for (i = 0; i < iNumSheets; i++)
	{
		if ((GetSheetSlot(i) == iMeshSlot) && IsSheetTwoSided(i))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcSettings, a source of the same kind, has its settings.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBase::IsSame(CMeshModifier* pcSettings)
{
	Ptr<CMeshModifier>	pMine;
	int32				i;

	pMine = MakeSource(LT_Transient);  //Asked of it and not of the values, which it may have kept to what it allows.
	for (i = 0; pMine.IsNotNull() && (i < pMine->NumParameters()); i++)
	{
		if (pMine->GetParameterValue(i) != pcSettings->GetParameterValue(i))
		{
			return false;
		}
	}
	return pMine.IsNotNull();
}


//////////////////////////////////////////////////////////////////////////
//
// The shape, for a base that reads what is made of others: pcJob's maker
// calls it once those are made (CSculptJob::GetMade).  A base that reads
// nothing made has its shape made when its job is described, MakeShape.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptBase::MakeShapeFrom(CSculptJob* pcJob)
{
	return MakeShape();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some read is of what is made (SR_Made or SR_Placed), so what
// it makes waits for that to be made.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBase::ReadsMade(void)
{
	size	i;

	for (i = 0; i < NumReads(); i++)
	{
		if (GetReadKind(i) != SR_Settings)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBase::ReadsPlaced(void)
{
	size	i;

	for (i = 0; i < NumReads(); i++)
	{
		if (GetReadKind(i) == SR_Placed)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What its mesh reaches, in its own space, before its modifiers: the mesh
// it keeps, or pcShape, which is one of MakeShape's.  False for neither,
// or for a shape with no end some way.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBase::GetBounds(CShape* pcShape, SFloat32Bounds* psDest)
{
	Ptr<CMesh>	pMesh;
	int			i;

	pMesh = GetMesh();
	if (pMesh.IsNotNull())
	{
		psDest->Init();
		for (i = 0; i < pMesh->NumCorners(); i++)
		{
			psDest->Add(pMesh->GetPosition(i));
		}
		return pMesh->NumCorners() > 0;
	}
	if ((pcShape == NULL) || !HasSculptEnds(pcShape))
	{
		return false;
	}
	pcShape->GetBounds(psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool HasSculptEnds(CShape* pcShape)
{
	SFloat32Bounds	sBounds;

	pcShape->GetBounds(&sBounds);
	return (sBounds.sMinimum.x > -FLOAT32_BOUNDS_LARGEST) && (sBounds.sMinimum.y > -FLOAT32_BOUNDS_LARGEST) && (sBounds.sMinimum.z > -FLOAT32_BOUNDS_LARGEST) &&
		(sBounds.sMaximum.x < FLOAT32_BOUNDS_LARGEST) && (sBounds.sMaximum.y < FLOAT32_BOUNDS_LARGEST) && (sBounds.sMaximum.z < FLOAT32_BOUNDS_LARGEST);
}


//////////////////////////////////////////////////////////////////////////
//
// The corner i is at the most of x, y and z that its bits 1, 2 and 4 are set
// for, and the least of the others.
//
//////////////////////////////////////////////////////////////////////////
void GetSculptCorners(SFloat32Bounds* psBounds, float32 fGap, SFloat32Vec3* asCorners)
{
	int32	i;

	for (i = 0; i < 8; i++)
	{
		asCorners[i].x = (i & 1) ? psBounds->sMaximum.x + fGap : psBounds->sMinimum.x - fGap;
		asCorners[i].y = (i & 2) ? psBounds->sMaximum.y + fGap : psBounds->sMinimum.y - fGap;
		asCorners[i].z = (i & 4) ? psBounds->sMaximum.z + fGap : psBounds->sMinimum.z - fGap;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its twelve edges.
//
//////////////////////////////////////////////////////////////////////////
void AddSculptBoundsOutline(CArrayFloat32Vec3* pasEnds, SFloat32Bounds* psBounds)
{
	SFloat32Vec3	asCorners[8];
	int32			i;
	int32			j;

	GetSculptCorners(psBounds, 0.0f, asCorners);
	for (i = 0; i < 8; i++)
	{
		for (j = 1; j < 8; j <<= 1)
		{
			if ((i & j) == 0)
			{
				pasEnds->Add(&asCorners[i]);
				pasEnds->Add(&asCorners[i | j]);
			}
		}
	}
}
