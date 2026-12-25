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
#include "StandardLib/Objects.h"
#include "SupportLib/HalfSpace.h"
#include "SupportLib/ShapeIntersection.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "SupportLib/ShapeSubtraction.h"
#include "SupportLib/ShapeTransform.h"
#include "SupportLib/ShapeUnion.h"
#include "SupportLib/Sphere.h"
#include "SculptLib/SculptBuilder.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptPrimitive.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// An object of a primitive at fX, its first two settings given, under
// pParent.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptCompoundObject(ESculptPrimitive ePrimitive, float64 fFirst, float64 fSecond, float32 fX, Ptr<CSculptInstance> pParent)
{
	Ptr<CMeshModifier>		pSettings;
	Ptr<CSculptInstance>	pInstance;

	pSettings = GetSculptPrimitive(ePrimitive)->sKind.fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fFirst);
	pSettings->SetParameterValue(1, fSecond);
	pInstance = OPMalloc<CSculptInstance>(GetSculptPrimitive(ePrimitive)->sKind.szName,
		OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(ePrimitive, &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pParent);
	pInstance->msPosition.x = fX;
	return pInstance;
}


//An object of a compound of nothing.
static Ptr<CSculptInstance> TestSculptCompoundEmpty(Ptr<CSculptInstance> pParent)
{
	return OPMalloc<CSculptInstance>("Compound", OPMalloc<CSculptObject>(OPMalloc<CSculptCompoundBase>(), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pParent);
}


static Ptr<CShape> TestSculptCompoundPlaced(CSculptInstance* pcInstance)
{
	SFloat4x4	sLocal;

	pcInstance->GetLocalMatrix(&sLocal);
	return OPMalloc<CShapeTransform>(pcInstance->mpObject->mpBase->MakeShape(), &sLocal);
}


//////////////////////////////////////////////////////////////////////////
//
// How many points of a grid two shapes are a different distance from, or
// 1,000 if their bounds differ.
//
//////////////////////////////////////////////////////////////////////////
static int TestSculptCompoundDifferences(CShape* pcFirst, CShape* pcSecond)
{
	SFloat32Bounds	sFirst;
	SFloat32Bounds	sSecond;
	SFloat32Vec3	sPoint;
	int				iDifferent;
	int				x;
	int				y;
	int				z;

	iDifferent = 0;
	pcFirst->GetBounds(&sFirst);
	pcSecond->GetBounds(&sSecond);
	if ((memcmp(&sFirst.sMinimum, &sSecond.sMinimum, sizeof(SFloat32Vec3)) != 0) || (memcmp(&sFirst.sMaximum, &sSecond.sMaximum, sizeof(SFloat32Vec3)) != 0))
	{
		iDifferent = 1000;
	}
	for (x = 0; x < 9; x++)
	{
		for (y = 0; y < 9; y++)
		{
			for (z = 0; z < 9; z++)
			{
				sPoint.Init(x * 0.4f - 1.5f, y * 0.4f - 1.5f, z * 0.4f - 1.5f);
				if (pcFirst->Distance(&sPoint) != pcSecond->Distance(&sPoint))
				{
					iDifferent++;
				}
			}
		}
	}
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// Each operation of two operands is the shape SupportLib's shapes make by
// hand, whatever the first's operation says; and the four differ.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCompoundOperations(void)
{
	ObjectsInit();
	{
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptInstance>		pBox;
		Ptr<CSculptCompoundBase>	pBase;
		Ptr<CSculptCompoundBase>	pOther;
		Ptr<CShapeUnion>			pUnion;
		Ptr<CShapeIntersection>		pIntersection;
		Ptr<CShape>					apExpected[SOO_NumOperations];
		Ptr<CShape>					pFirst;
		Ptr<CShape>					pSecond;
		int							i;
		int							j;

		pCompound = TestSculptCompoundEmpty(Ptr<CSculptInstance>());
		pSphere = TestSculptCompoundObject(SP_Sphere, 1.0, 16.0, -0.25f, pCompound);
		pBox = TestSculptCompoundObject(SP_Box, 1.0, 1.5, 0.5f, pCompound);
		pBox->msRotation.Init(0.25f, 0.5f, 0.125f);
		pBox->msScale.Init(1.5f, 1.5f, 1.5f);
		pFirst = TestSculptCompoundPlaced(&pSphere);
		pSecond = TestSculptCompoundPlaced(&pBox);
		pUnion = OPMalloc<CShapeUnion>();
		pUnion->Add(pFirst);
		pUnion->Add(pSecond);
		pIntersection = OPMalloc<CShapeIntersection>();
		pIntersection->Add(pFirst);
		pIntersection->Add(pSecond);
		apExpected[SOO_Union] = pUnion;
		apExpected[SOO_Subtraction] = OPMalloc<CShapeSubtraction>(pFirst, pSecond);
		apExpected[SOO_Intersection] = pIntersection;
		apExpected[SOO_SmoothUnion] = OPMalloc<CShapeSmoothUnion>(pFirst, pSecond, 0.375f);

		for (i = 0; i < SOO_NumOperations; i++)
		{
			for (j = 0; j < SOO_NumOperations; j++)
			{
				pBase = OPMalloc<CSculptCompoundBase>();
				pBase->Add(pSphere, (ESculptOperation)j, 0.5f);
				pBase->Add(pBox, (ESculptOperation)i, 0.375f);
				AssertInt(0, TestSculptCompoundDifferences(&pBase->MakeShape(), &apExpected[i]));
			}
			for (j = 0; j < i; j++)
			{
				AssertTrue(TestSculptCompoundDifferences(&apExpected[i], &apExpected[j]) > 0);
			}
		}

		//A smooth union of no radius is a union, and an operation there isn't is one too.  The last made above has the last operation, a
		//smooth union.
		pOther = pBase->Copy();
		pOther->SetOperation(1, SOO_SmoothUnion, 0.0f);
		AssertInt(0, TestSculptCompoundDifferences(&pOther->MakeShape(), &apExpected[SOO_Union]));
		pOther->SetOperation(1, (ESculptOperation)77, 0.0f);
		AssertInt(SOO_Union, pOther->GetOperand(1)->GetOperation());
		AssertInt(0, TestSculptCompoundDifferences(&pOther->MakeShape(), &apExpected[SOO_Union]));
		AssertInt(SOO_SmoothUnion, pBase->GetOperand(1)->GetOperation());  //What it was copied from is as it was.

		//Their order matters: the box less the sphere.
		pOther = OPMalloc<CSculptCompoundBase>();
		pOther->Add(pSphere, SOO_Subtraction);
		pOther->Add(pBox, SOO_Subtraction);
		pOther->Move(1, 0);
		AssertPointer(&pBox, &pOther->GetOperand(0)->mpInstance);
		AssertInt(0, TestSculptCompoundDifferences(&pOther->MakeShape(), &OPMalloc<CShapeSubtraction>(pSecond, pFirst)));
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Many operands are done in turn: unions together as one group, however
// many; a subtraction after them from them all.  An operand unturned at
// the middle is its own shape, and one of no shape, or flat, does
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCompoundInTurn(void)
{
	ObjectsInit();
	{
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		apSpheres[4];
		Ptr<CSculptInstance>		pInner;
		Ptr<CSculptInstance>		pHalf;
		Ptr<CSculptCompoundBase>	pBase;
		Ptr<CShape>					pShape;
		CShapeUnion*				pcUnion;
		CShapeSubtraction*			pcSubtraction;
		CShapeIntersection*			pcIntersection;
		SFloat32Vec3				sPoint;
		SFloat32Bounds				sBounds;
		int							i;

		pCompound = TestSculptCompoundEmpty(Ptr<CSculptInstance>());
		for (i = 0; i < 4; i++)
		{
			apSpheres[i] = TestSculptCompoundObject(SP_Sphere, 1.0, 16.0, (float32)i, pCompound);
		}

		pBase = OPMalloc<CSculptCompoundBase>();
		AssertTrue(pBase->MakeShape().IsNull());
		AssertTrue(pBase->MakesMesh());
		pBase->Add(apSpheres[0]);
		AssertTrue(dynamic_cast<CSphere*>(&pBase->MakeShape()) != NULL);

		pBase->Add(apSpheres[1]);
		pBase->Add(apSpheres[2], SOO_SmoothUnion, 0.0f);
		pShape = pBase->MakeShape();
		pcUnion = dynamic_cast<CShapeUnion*>(&pShape);
		AssertTrue(pcUnion != NULL);
		AssertSize(3, pcUnion->NumShapes());

		pBase->Add(apSpheres[3], SOO_Subtraction);
		pShape = pBase->MakeShape();
		pcSubtraction = dynamic_cast<CShapeSubtraction*>(&pShape);
		AssertTrue(pcSubtraction != NULL);
		pcUnion = dynamic_cast<CShapeUnion*>(&pcSubtraction->mpShape);
		AssertTrue(pcUnion != NULL);
		AssertSize(3, pcUnion->NumShapes());

		//Half of it, by a half space, which on its own has no ends.
		pHalf = OPMalloc<CSculptInstance>("Half Space", OPMalloc<CSculptObject>(OPMalloc<CSculptHalfSpaceBase>(), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pCompound);
		pHalf->msPosition.y = 0.25f;
		pBase->Add(pHalf, SOO_Intersection);
		pShape = pBase->MakeShape();
		pcIntersection = dynamic_cast<CShapeIntersection*>(&pShape);
		AssertTrue(pcIntersection != NULL);
		AssertSize(2, pcIntersection->NumShapes());
		pShape->GetBounds(&sBounds);
		AssertFloat(1.0f, sBounds.sMaximum.y, 5);
		sPoint.Init(0.0f, 0.5f, 0.0f);
		AssertFloat(0.25f, pShape->Distance(&sPoint), 5);
		sPoint.Init(0.0f, 0.125f, 0.0f);
		AssertFloat(-0.125f, pShape->Distance(&sPoint), 5);

		//A compound of nothing, and one squashed flat, do nothing, whatever their operations.
		pInner = TestSculptCompoundEmpty(pCompound);
		pBase = OPMalloc<CSculptCompoundBase>();
		pBase->Add(pInner);
		AssertTrue(pBase->MakeShape().IsNull());
		pBase->Add(apSpheres[0], SOO_Subtraction);
		pBase->Add(pInner, SOO_Intersection);
		apSpheres[1]->msScale.y = 0.0f;
		pBase->Add(apSpheres[1], SOO_Intersection);
		AssertTrue(dynamic_cast<CSphere*>(&pBase->MakeShape()) != NULL);

		//A compound in a compound is placed as it is.
		pBase = OPMalloc<CSculptCompoundBase>();
		pBase->Add(apSpheres[2]);
		pInner->mpObject->mpBase = pBase;
		pInner->msPosition.x = 10.0f;
		pBase = OPMalloc<CSculptCompoundBase>();
		pBase->Add(pInner);
		sPoint.Init(12.0f, 0.0f, 0.0f);
		AssertFloat(-1.0f, pBase->MakeShape()->Distance(&sPoint), 5);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whose operand an object is, what a compound reads, and what may be an
// operand.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCompoundWhose(void)
{
	ObjectsInit();
	{
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pInner;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptInstance>		pBox;
		Ptr<CSculptInstance>		pChild;
		Ptr<CSculptCompoundBase>	pBase;
		Ptr<CSculptCompoundBase>	pInnerBase;
		int							i;

		pCompound = TestSculptCompoundEmpty(Ptr<CSculptInstance>());
		pInner = TestSculptCompoundEmpty(pCompound);
		pSphere = TestSculptCompoundObject(SP_Sphere, 1.0, 16.0, 0.0f, pInner);
		pBox = TestSculptCompoundObject(SP_Box, 1.0, 1.0, 0.0f, pCompound);
		pChild = TestSculptCompoundObject(SP_Box, 1.0, 1.0, 0.0f, pCompound);
		pInnerBase = OPMalloc<CSculptCompoundBase>();
		pInnerBase->Add(pSphere);
		pInner->mpObject->mpBase = pInnerBase;
		pBase = OPMalloc<CSculptCompoundBase>();
		pBase->Add(pInner);
		pBase->Add(pBox, SOO_Subtraction);
		pCompound->mpObject->mpBase = pBase;

		AssertPointer(&pBase, &CSculptCompoundBase::Of(&pBox));
		AssertPointer(&pBase, &CSculptCompoundBase::Of(&pInner));
		AssertPointer(&pInnerBase, &CSculptCompoundBase::Of(&pSphere));
		AssertTrue(CSculptCompoundBase::Of(&pCompound).IsNull());
		AssertTrue(CSculptCompoundBase::Of(&pChild).IsNull());  //An ordinary child.
		AssertPointer(&pCompound, &CSculptCompoundBase::TopOf(pSphere));
		AssertPointer(&pCompound, &CSculptCompoundBase::TopOf(pBox));
		AssertPointer(&pCompound, &CSculptCompoundBase::TopOf(pCompound));
		AssertPointer(&pChild, &CSculptCompoundBase::TopOf(pChild));

		AssertSize(1, pBase->FindOperand(&pBox));
		AssertSize(ARRAY_ELEMENT_NOT_FOUND, pBase->FindOperand(&pSphere));
		AssertSize(2, pBase->NumReads());
		AssertPointer(&pBox->mpObject, &pBase->GetRead(1));
		AssertInt(SR_Settings, pBase->GetReadKind(1));
		AssertFalse(pBase->ReadsMade());

		AssertTrue(pBase->CanBeOperand());
		AssertTrue(OPMalloc<CSculptHalfSpaceBase>()->CanBeOperand());
		AssertFalse(OPMalloc<CSculptHalfSpaceBase>()->MakesMesh());
		AssertFalse(OPMalloc<CSculptBase>()->CanBeOperand());
		for (i = 0; i < SP_NumPrimitives; i++)
		{
			AssertBool((i != SP_Plane) && (i != SP_Disc) && (i != SP_Ring), OPMalloc<CSculptPrimitiveBase>((ESculptPrimitive)i)->CanBeOperand());
		}
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A compound copied for a clone has operands of its own, the clone's, all
// the way down, each like the one it's a copy of; what's changed in one
// doesn't change the other.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCompoundCopy(void)
{
	ObjectsInit();
	{
		Ptr<CSculptInstance>		pCompound;
		Ptr<CSculptInstance>		pInner;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptInstance>		pBox;
		Ptr<CSculptInstance>		pClone;
		Ptr<CSculptInstance>		pOther;
		Ptr<CSculptCompoundBase>	pBase;
		Ptr<CSculptCompoundBase>	pInnerBase;
		Ptr<CSculptCompoundBase>	pCopy;
		CSculptCompoundBase*		pcInnerCopy;

		pCompound = TestSculptCompoundEmpty(Ptr<CSculptInstance>());
		pInner = TestSculptCompoundEmpty(pCompound);
		pSphere = TestSculptCompoundObject(SP_Sphere, 1.0, 16.0, 0.75f, pInner);
		pBox = TestSculptCompoundObject(SP_Box, 1.0, 1.0, -0.5f, pCompound);
		pBox->mbHidden = true;
		pBox->muiColour = 0xFF123456;
		pBox->msPivotPosition.Init(1, 2, 3);
		pInnerBase = OPMalloc<CSculptCompoundBase>();
		pInnerBase->Add(pSphere);
		pInner->mpObject->mpBase = pInnerBase;
		pBase = OPMalloc<CSculptCompoundBase>();
		pBase->Add(pInner);
		pBase->Add(pBox, SOO_SmoothUnion, 0.125f);
		pCompound->mpObject->mpBase = pBase;

		pClone = TestSculptCompoundEmpty(Ptr<CSculptInstance>());
		pCopy = pBase->CopyFor(pClone);
		pClone->mpObject->mpBase = pCopy;
		AssertSize(2, pCopy->NumOperands());
		AssertInt(0, TestSculptCompoundDifferences(&pBase->MakeShape(), &pCopy->MakeShape()));
		pOther = pCopy->GetOperand(1)->mpInstance;
		AssertInt(SOO_SmoothUnion, pCopy->GetOperand(1)->GetOperation());
		AssertFloat(0.125f, pCopy->GetOperand(1)->mfBlend, 5);
		AssertTrue(pOther != pBox);
		AssertTrue(pOther->mpObject != pBox->mpObject);
		AssertPointer(&pClone, &pOther->mpParent);
		AssertString("Box", pOther->mszName.Text());
		AssertTrue(pOther->mbHidden);
		AssertInt((int)0xFF123456, (int)pOther->muiColour);
		AssertFloat(2.0f, pOther->msPivotPosition.y, 5);

		pOther = pCopy->GetOperand(0)->mpInstance;
		pcInnerCopy = dynamic_cast<CSculptCompoundBase*>(&pOther->mpObject->mpBase);
		AssertTrue((pcInnerCopy != NULL) && (pcInnerCopy != &pInnerBase));
		AssertTrue(pcInnerCopy->GetOperand(0)->mpInstance != pSphere);
		AssertPointer(&pOther, &pcInnerCopy->GetOperand(0)->mpInstance->mpParent);
		AssertPointer(&pClone, &CSculptCompoundBase::TopOf(pcInnerCopy->GetOperand(0)->mpInstance));

		pcInnerCopy->GetOperand(0)->mpInstance->msPosition.x = 5.0f;
		AssertTrue(TestSculptCompoundDifferences(&pBase->MakeShape(), &pCopy->MakeShape()) > 0);
		AssertFloat(0.75f, pSphere->msPosition.x, 5);

		pCopy = pBase->Copy();
		pCopy->Remove(0);
		AssertSize(1, pCopy->NumOperands());
		AssertSize(2, pBase->NumOperands());
		AssertPointer(&pBox, &pCopy->GetOperand(0)->mpInstance);  //The same operands, not copies.
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCompound(void)
{
	BeginTests();

	TestSculptCompoundOperations();
	TestSculptCompoundInTurn();
	TestSculptCompoundWhose();
	TestSculptCompoundCopy();

	TestStatistics();
}

