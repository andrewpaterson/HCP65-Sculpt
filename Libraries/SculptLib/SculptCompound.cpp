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
#include <string.h>
#include "BaseLib/Float4x4.h"
#include "StandardLib/Objects.h"
#include "SupportLib/HalfSpace.h"
#include "SupportLib/ShapeIntersection.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "SupportLib/ShapeSubtraction.h"
#include "SupportLib/ShapeTransform.h"
#include "SupportLib/ShapeUnion.h"
#include "SculptBuilder.h"
#include "SculptCompound.h"


const char* gaszSculptOperations[SOO_NumOperations] = { "Union", "Subtraction", "Intersection", "Smooth Union" };


//////////////////////////////////////////////////////////////////////////
//
// A union of nothing, for reading one from a file.
//
//////////////////////////////////////////////////////////////////////////
void CSculptOperand::Init(void)
{
	Init(Ptr<CSculptInstance>(), SOO_Union, SCULPT_OPERAND_BLEND);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOperand::Init(Ptr<CSculptInstance> pInstance, ESculptOperation eOperation, float32 fBlend)
{
	PreInit();
	mpInstance = pInstance;
	miOperation = eOperation;
	mfBlend = fBlend;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOperand::Class(void)
{
	M_Pointer(mpInstance);
	U_Int32(miOperation);
	U_Float32(mfBlend);
}


void CSculptOperand::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// An operation a file says that Sculpt doesn't have is a union.
//
//////////////////////////////////////////////////////////////////////////
ESculptOperation CSculptOperand::GetOperation(void)
{
	if ((miOperation < 0) || (miOperation >= SOO_NumOperations))
	{
		return SOO_Union;
	}
	return (ESculptOperation)miOperation;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCompoundBase::Init(void)
{
	PreInit();
	CSculptBase::Init();
	mapOperands.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCompoundBase::Class(void)
{
	CSculptBase::Class();
	M_Embedded(mapOperands);
}


void CSculptCompoundBase::Free(void) {}
bool CSculptCompoundBase::MakesMesh(void) { return true; }
const char* CSculptCompoundBase::GetKindName(void) { return "Compound"; }
size CSculptCompoundBase::NumReads(void) { return mapOperands.NumElements(); }
Ptr<CSculptObject> CSculptCompoundBase::GetRead(size uiRead) { return mapOperands.Get(uiRead)->mpInstance->mpObject; }
size CSculptCompoundBase::NumOperands(void) { return mapOperands.NumElements(); }
Ptr<CSculptOperand> CSculptCompoundBase::GetOperand(size uiIndex) { return mapOperands.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// An operand's shape where it's placed in its compound; as it is, if it's
// unturned at the compound's middle.  NULL for none: a compound of
// nothing, or one scaled flat.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CShape> PlaceSculptOperand(CSculptInstance* pcInstance)
{
	Ptr<CShape>	pShape;
	SFloat4x4	sLocal;
	SFloat4x4	sIdentity;

	pShape = pcInstance->mpObject->mpBase->MakeShape();
	if (pShape.IsNull() || (pcInstance->msScale.x == 0.0f) || (pcInstance->msScale.y == 0.0f) || (pcInstance->msScale.z == 0.0f))
	{
		return NULL;
	}
	CSculptBuilder::LocalMatrix(pcInstance, &sLocal);
	Float4x4Identity(&sIdentity);
	if (Float4x4Equals(&sLocal, &sIdentity))
	{
		return pShape;
	}
	return OPMalloc<CShapeTransform>(pShape, &sLocal);
}


//////////////////////////////////////////////////////////////////////////
//
// pBefore and then pShape, as one group: pBefore itself if it's a group
// made for the operand before, *ppcGroup, rather than a group in a group,
// which would be as deep as there are operands.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static Ptr<CShape> GroupSculptShapes(Ptr<CShape> pBefore, CShapeGroup** ppcGroup, Ptr<CShape> pShape)
{
	Ptr<M>	pGroup;

	if (dynamic_cast<M*>(*ppcGroup) == NULL)
	{
		pGroup = OPMalloc<M>();
		pGroup->Add(pBefore);
		*ppcGroup = &pGroup;
		pBefore = pGroup;
	}
	(*ppcGroup)->Add(pShape);
	return pBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// Each operand's shape done in turn to what those before it made.  One of
// no shape does nothing.  NULL if none has one.  Hidden operands are done
// as the rest are.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptCompoundBase::MakeShape(void)
{
	Ptr<CSculptOperand>	pOperand;
	Ptr<CShape>			pMade;
	Ptr<CShape>			pShape;
	CShapeGroup*		pcGroup;  //pMade, if it's a union or an intersection made here.
	ESculptOperation	eOperation;
	size				i;

	pcGroup = NULL;
	for (i = 0; i < mapOperands.NumElements(); i++)
	{
		pOperand = mapOperands.Get(i);
		pShape = PlaceSculptOperand(&pOperand->mpInstance);
		if (pShape.IsNull())
		{
			continue;
		}
		if (pMade.IsNull())
		{
			pMade = pShape;
			continue;
		}
		eOperation = pOperand->GetOperation();
		if (eOperation == SOO_Subtraction)
		{
			pMade = OPMalloc<CShapeSubtraction>(pMade, pShape);
			pcGroup = NULL;
		}
		else if (eOperation == SOO_Intersection)
		{
			pMade = GroupSculptShapes<CShapeIntersection>(pMade, &pcGroup, pShape);
		}
		else if ((eOperation == SOO_SmoothUnion) && (pOperand->mfBlend > 0.0f))
		{
			pMade = OPMalloc<CShapeSmoothUnion>(pMade, pShape, pOperand->mfBlend);
			pcGroup = NULL;
		}
		else
		{
			pMade = GroupSculptShapes<CShapeUnion>(pMade, &pcGroup, pShape);
		}
	}
	return pMade;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSculptCompoundBase::FindOperand(CSculptInstance* pcInstance)
{
	size	i;

	for (i = 0; i < mapOperands.NumElements(); i++)
	{
		if (&mapOperands.Get(i)->mpInstance == pcInstance)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Another base of the same operands, for changing before an object is
// given it: what a step does to a compound.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptCompoundBase> CSculptCompoundBase::Copy(void)
{
	Ptr<CSculptCompoundBase>	pCopy;
	size						i;

	pCopy = OPMalloc<CSculptCompoundBase>();
	for (i = 0; i < mapOperands.NumElements(); i++)
	{
		pCopy->mapOperands.Add(mapOperands.Get(i));
	}
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// What a clone of a compound has: operands of its own, each like the one
// it's a copy of, and those of a compound among them copied too.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptCompoundBase> CSculptCompoundBase::CopyFor(Ptr<CSculptInstance> pCompound)
{
	Ptr<CSculptCompoundBase>	pCopy;
	Ptr<CSculptOperand>			pOperand;
	Ptr<CSculptObject>			pObject;
	Ptr<CSculptInstance>		pInstance;
	CSculptCompoundBase*		pcInner;
	size						i;

	pCopy = OPMalloc<CSculptCompoundBase>();
	for (i = 0; i < mapOperands.NumElements(); i++)
	{
		pOperand = mapOperands.Get(i);
		pObject = pOperand->mpInstance->mpObject->Copy();
		pInstance = CopySculptInstance(&pOperand->mpInstance, pObject, pCompound);
		pcInner = From(&pInstance);
		if (pcInner != NULL)
		{
			pObject->mpBase = pcInner->CopyFor(pInstance);
		}
		pCopy->Add(pInstance, pOperand->GetOperation(), pOperand->mfBlend);
	}
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCompoundBase::Add(Ptr<CSculptInstance> pInstance, ESculptOperation eOperation, float32 fBlend)
{
	mapOperands.Add(OPMalloc<CSculptOperand>(pInstance, eOperation, fBlend));
}


void CSculptCompoundBase::Remove(size uiIndex) { mapOperands.RemoveAt(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The operand at uiFrom is put at uiTo, a place in the list once it's out
// of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCompoundBase::Move(size uiFrom, size uiTo)
{
	Ptr<CSculptOperand>	pOperand;

	pOperand = mapOperands.Get(uiFrom);
	mapOperands.RemoveAt(uiFrom);
	if (uiTo >= mapOperands.NumElements())
	{
		mapOperands.Add(pOperand);
	}
	else
	{
		mapOperands.Insert(uiTo, pOperand);
	}
}


void CSculptCompoundBase::SetOperation(size uiIndex, ESculptOperation eOperation, float32 fBlend)
{
	mapOperands.Set(uiIndex, OPMalloc<CSculptOperand>(mapOperands.Get(uiIndex)->mpInstance, eOperation, fBlend));
}


//////////////////////////////////////////////////////////////////////////
//
// An ordinary child of a compound isn't its operand, though both have it
// as their parent.
//
//////////////////////////////////////////////////////////////////////////
CSculptCompoundBase* CSculptCompoundBase::From(CSculptInstance* pcInstance)
{
	return pcInstance->mpObject.IsNull() ? NULL : dynamic_cast<CSculptCompoundBase*>(&pcInstance->mpObject->mpBase);
}


Ptr<CSculptCompoundBase> CSculptCompoundBase::Of(CSculptInstance* pcInstance)
{
	CSculptCompoundBase*	pcCompound;

	pcCompound = pcInstance->mpParent.IsNull() ? NULL : From(&pcInstance->mpParent);
	if ((pcCompound == NULL) || (pcCompound->FindOperand(pcInstance) == ARRAY_ELEMENT_NOT_FOUND))
	{
		return NULL;
	}
	return Ptr<CSculptCompoundBase>(pcCompound);
}


bool CSculptCompoundBase::IsOperand(CSculptInstance* pcInstance) { return Of(pcInstance).IsNotNull(); }
Ptr<CSculptInstance> CSculptCompoundBase::HolderOf(Ptr<CSculptInstance> pInstance) { return IsOperand(&pInstance) ? pInstance->mpParent : Ptr<CSculptInstance>(); }


Ptr<CSculptInstance> CSculptCompoundBase::TopOf(Ptr<CSculptInstance> pInstance)
{
	while (IsOperand(&pInstance))
	{
		pInstance = pInstance->mpParent;
	}
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptHalfSpaceBase::Init(void)
{
	PreInit();
	CSculptBase::Init();
	PostInit();
}


void CSculptHalfSpaceBase::Class(void) { CSculptBase::Class(); }
void CSculptHalfSpaceBase::Free(void) {}
const char* CSculptHalfSpaceBase::GetKindName(void) { return "Half Space"; }
bool CSculptHalfSpaceBase::CanBeOperand(void) { return true; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptHalfSpaceBase::MakeShape(void)
{
	SFloat32Plane	sPlane;

	sPlane.sNormal.Init(0.0f, 1.0f, 0.0f);
	sPlane.fDistance = 0.0f;
	return OPMalloc<CHalfSpace>(&sPlane);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CopySculptInstance(CSculptInstance* pcOriginal, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pCopy;
	SSculptPlace			sPlace;

	pCopy = OPMalloc<CSculptInstance>(pcOriginal->mszName.Text(), pObject, pParent);
	sPlace.Get(pcOriginal);
	sPlace.Set(&pCopy);
	pCopy->mbHidden = pcOriginal->mbHidden;
	pCopy->mbFrozen = pcOriginal->mbFrozen;
	pCopy->mbCastShadows = pcOriginal->mbCastShadows;
	pCopy->mbReceiveShadows = pcOriginal->mbReceiveShadows;
	pCopy->muiColour = pcOriginal->muiColour;
	return pCopy;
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
// Its operands' outlines, where they are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCompoundBase::AddOutline(CArrayFloat32Vec3* pasEnds)
{
	CArrayFloat32Vec3	asEnds;
	CSculptInstance*	pcInstance;
	SFloat4x4			sLocal;
	SFloat32Vec3		sEnd;
	size				i;
	size				j;

	for (i = 0; i < mapOperands.NumElements(); i++)
	{
		pcInstance = &mapOperands.Get(i)->mpInstance;
		asEnds.Init();
		pcInstance->mpObject->mpBase->AddOutline(&asEnds);
		CSculptBuilder::LocalMatrix(pcInstance, &sLocal);
		for (j = 0; j < asEnds.NumElements(); j++)
		{
			Float32Vec3TransformCoord(&sEnd, asEnds.Get(j), &sLocal);
			pasEnds->Add(&sEnd);
		}
		asEnds.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The operand whose surface is nearest a point of the world, of those
// fMayBe allows; NULL for none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptCompoundBase::FindNearest(SFloat32Vec3* psPoint, bool (*fMayBe)(CSculptInstance* pcOperand, void* pvData), void* pvData)
{
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptInstance>	pNearest;
	Ptr<CShape>				pShape;
	SFloat4x4				sWorld;
	float32					fDistance;
	float32					fNearest;
	size					i;

	fNearest = 0.0f;
	for (i = 0; i < mapOperands.NumElements(); i++)
	{
		pInstance = mapOperands.Get(i)->mpInstance;
		pShape = fMayBe(&pInstance, pvData) ? pInstance->mpObject->mpBase->MakeShape() : Ptr<CShape>();
		if (pShape.IsNull())
		{
			continue;
		}
		CSculptBuilder::WorldMatrix(&pInstance, &sWorld);
		if (sWorld.Determinant() == 0.0f)
		{
			continue;
		}
		pShape = OPMalloc<CShapeTransform>(pShape, &sWorld);
		fDistance = fabsf(pShape->Distance(psPoint));
		if (pNearest.IsNull() || (fDistance < fNearest))
		{
			pNearest = pInstance;
			fNearest = fDistance;
		}
	}
	return pNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// A square of two units a side in its plane, crossed, and a line half a unit
// up from its middle, towards what it cuts away.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHalfSpaceBase::AddOutline(CArrayFloat32Vec3* pasEnds)
{
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	int32			i;

	for (i = -1; i <= 1; i++)
	{
		sFrom.Init((float32)i, 0.0f, -1.0f);
		sTo.Init((float32)i, 0.0f, 1.0f);
		pasEnds->Add(&sFrom);
		pasEnds->Add(&sTo);
		sFrom.Init(-1.0f, 0.0f, (float32)i);
		sTo.Init(1.0f, 0.0f, (float32)i);
		pasEnds->Add(&sFrom);
		pasEnds->Add(&sTo);
	}
	sFrom.Init(0.0f, 0.0f, 0.0f);
	sTo.Init(0.0f, 0.5f, 0.0f);
	pasEnds->Add(&sFrom);
	pasEnds->Add(&sTo);
}
