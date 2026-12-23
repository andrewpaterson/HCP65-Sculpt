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
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "SculptBuilder.h"
#include "SculptHistory.h"
#include "SculptPage.h"
#include "SculptTransform.h"


//A row of a matrix as a vector.
static SFloat32Vec3 MatrixRow(SFloat4x4* psMatrix, int32 iRow)
{
	SFloat32Vec4*	psRow;

	psRow = &psMatrix->x + iRow;
	return SFloat32Vec3(psRow->x, psRow->y, psRow->z);
}


static void SetMatrixRow(SFloat4x4* psMatrix, int32 iRow, SFloat32Vec3 sRow)
{
	SFloat32Vec4*	psRow;

	psRow = &psMatrix->x + iRow;
	psRow->x = sRow.x;
	psRow->y = sRow.y;
	psRow->z = sRow.z;
}


static float32* Component(SFloat32Vec3* psVector, int32 iAxis) { return &psVector->x + iAxis; }


//A turn undone: its matrix with its rows for its columns.
static void UndoTurn(SFloat4x4* psDest, SFloat4x4* psTurn)
{
	psDest->Identity();
	SetMatrixRow(psDest, 0, SFloat32Vec3(psTurn->x.x, psTurn->y.x, psTurn->z.x));
	SetMatrixRow(psDest, 1, SFloat32Vec3(psTurn->x.y, psTurn->y.y, psTurn->z.y));
	SetMatrixRow(psDest, 2, SFloat32Vec3(psTurn->x.z, psTurn->y.z, psTurn->z.z));
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix's turn alone: its x axis's way, y's as near as is at a right
// angle to it, and the third by the right hand's rule.  pbMirrored is
// whether z is really the other way.  False for a flat one.
//
//////////////////////////////////////////////////////////////////////////
static bool TurnAlone(SFloat4x4* psDest, SFloat4x4* psMatrix, bool* pbMirrored)
{
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;
	SFloat32Vec3	sZ;
	SFloat32Vec3	sAcross;
	float32			fLength;

	psDest->Identity();
	sX = MatrixRow(psMatrix, 0);
	sY = MatrixRow(psMatrix, 1);
	sZ = MatrixRow(psMatrix, 2);
	fLength = (float32)sX.Magnitude();
	if (fLength == 0.0f)
	{
		return false;
	}
	sX *= 1.0f / fLength;
	sY -= sX * Float32Vec3Dot(&sY, &sX);
	fLength = (float32)sY.Magnitude();
	if (fLength == 0.0f)
	{
		return false;
	}
	sY *= 1.0f / fLength;
	Float32Vec3Cross(&sAcross, &sX, &sY);
	fLength = Float32Vec3Dot(&sAcross, &sZ);
	if (fLength == 0.0f)
	{
		return false;
	}
	*pbMirrored = (fLength < 0.0f);
	SetMatrixRow(psDest, 0, sX);
	SetMatrixRow(psDest, 1, sY);
	SetMatrixRow(psDest, 2, sAcross);
	return true;
}


//A turn as it is seen from a space mirrored in z, and back.
static void MirrorTurn(SFloat4x4* psTurn)
{
	psTurn->x.z = -psTurn->x.z;
	psTurn->y.z = -psTurn->y.z;
	psTurn->z.x = -psTurn->z.x;
	psTurn->z.y = -psTurn->z.y;
}


//An angle that's the same turn as fAngle, within half a turn of fNear.
static float32 NearAngle(float32 fAngle, float32 fNear)
{
	float32	fTurns;

	fTurns = floorf((fNear - fAngle) / (2.0f * N_PI) + 0.5f);
	return (fTurns == 0.0f) ? fAngle : fAngle + fTurns * (2.0f * N_PI);
}


//////////////////////////////////////////////////////////////////////////
//
// The three angles of a turn nearest to psNear: they aren't only the ones
// CSculptBuilder::TurnFromMatrix finds, so turning past a quarter about y
// isn't a jump of half a turn of the other two.
//
//////////////////////////////////////////////////////////////////////////
static void NearestTurn(SFloat32Vec3* psDest, SFloat4x4* psTurn, SFloat32Vec3* psNear)
{
	SFloat32Vec3	sFirst;
	SFloat32Vec3	sSecond;

	CSculptBuilder::TurnFromMatrix(psTurn, &sFirst);
	sSecond.x = NearAngle(sFirst.x + N_PI, psNear->x);
	sSecond.y = NearAngle(N_PI - sFirst.y, psNear->y);
	sSecond.z = NearAngle(sFirst.z + N_PI, psNear->z);
	sFirst.x = NearAngle(sFirst.x, psNear->x);
	sFirst.y = NearAngle(sFirst.y, psNear->y);
	sFirst.z = NearAngle(sFirst.z, psNear->z);
	*psDest = ((sSecond - *psNear).Magnitude() < (sFirst - *psNear).Magnitude()) ? sSecond : sFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// Not moved at all.
//
//////////////////////////////////////////////////////////////////////////
void SSculptTransformAmount::Init(void)
{
	eKind = TG_Move;
	sAmount.Init(0.0f, 0.0f, 0.0f);
	iAxis = 0;
	fRadians = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The same done iTimes over: twice as large twice is four times as large.
//
//////////////////////////////////////////////////////////////////////////
void SSculptTransformAmount::Times(int32 iTimes, SSculptTransformAmount* psDest)
{
	int32	i;

	*psDest = *this;
	if (eKind == TG_Move)
	{
		psDest->sAmount *= (float32)iTimes;
	}
	else if (eKind == TG_Rotate)
	{
		psDest->fRadians *= (float32)iTimes;
	}
	else
	{
		for (i = 1; i < iTimes; i++)
		{
			psDest->sAmount.x *= sAmount.x;
			psDest->sAmount.y *= sAmount.y;
			psDest->sAmount.z *= sAmount.z;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Init(Ptr<CSculptSelection> pSelection, SSculptTransformBy* psBy)
{
	Ptr<CSculptInstance>	pObject;
	size					i;

	PreInit();
	mapObjects.Init();
	masMoved.Init();
	msBy = *psBy;
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		pObject = pSelection->GetObjectAt(i);
		if (msBy.bPivot || IsMoved(pObject, pSelection))
		{
			mapObjects.Add(pObject);
			Describe(&pObject, masMoved.Add());
		}
	}
	PostInit();
}


void CSculptTransform::Class(void)
{
	Transient();
	M_Embedded(mapObjects);
	U_Unknown(CArraySculptMoved, masMoved);
	U_Unknown(SSculptTransformBy, msBy);
}


void CSculptTransform::Free(void) { masMoved.Kill(); }
size CSculptTransform::NumObjects(void) { return mapObjects.NumElements(); }


//False for one under another that's selected.
bool CSculptTransform::IsMoved(Ptr<CSculptInstance> pObject, Ptr<CSculptSelection> pSelection)
{
	Ptr<CSculptInstance>	pParent;

	for (pParent = pObject->mpParent; pParent.IsNotNull(); pParent = pParent->mpParent)
	{
		if (pSelection->Has(pParent))
		{
			return false;
		}
	}
	return true;
}


//The last selected of those that are moved, without looking at the rest.
Ptr<CSculptInstance> CSculptTransform::FindLastMoved(Ptr<CSculptSelection> pSelection)
{
	size	i;

	for (i = pSelection->NumObjects(); i > 0; i--)
	{
		if (IsMoved(pSelection->GetObjectAt(i - 1), pSelection))
		{
			return pSelection->GetObjectAt(i - 1);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Describe(CSculptInstance* pcObject, SSculptMoved* psMoved)
{
	SFloat4x4	sParent;
	SFloat4x4	sIdentity;
	SFloat4x4	sTurn;

	psMoved->sWas.Get(pcObject);
	psMoved->sNow = psMoved->sWas;
	psMoved->bMirrored = false;
	psMoved->bCan = true;
	sIdentity.Identity();
	psMoved->sFromWorld = sIdentity;
	psMoved->sParentTurn = sIdentity;
	CSculptBuilder::WorldMatrix(pcObject, &psMoved->sDrawn);
	if (pcObject->mpParent.IsNotNull())
	{
		CSculptBuilder::WorldMatrix(&pcObject->mpParent, &sParent);
		psMoved->bCan = CSculptBuilder::LocalFromWorld(&sIdentity, &sParent, &psMoved->sFromWorld) &&
			TurnAlone(&psMoved->sParentTurn, &sParent, &psMoved->bMirrored);
	}
	if (msBy.bPivot)
	{
		psMoved->bCan = CSculptBuilder::LocalFromWorld(&sIdentity, &psMoved->sDrawn, &psMoved->sFromWorld) && psMoved->bCan;
	}

	CSculptBuilder::TurnMatrix(&psMoved->sWas.sRotation, &sTurn);
	if (psMoved->bMirrored)
	{
		MirrorTurn(&sTurn);
	}
	Float4x4Multiply(&psMoved->sTurn, &sTurn, &psMoved->sParentTurn);
	CSculptBuilder::TurnMatrix(&psMoved->sWas.sPivotRotation, &sTurn);
	Float4x4Multiply(&psMoved->sAxes, &sTurn, &psMoved->sTurn);
	Float32Vec3TransformCoord(&psMoved->sPivot, &psMoved->sWas.sPivotPosition, &psMoved->sDrawn);
}


//The pivot psOffset from where it was, in the world, what turned or scaled the object having been set.
void CSculptTransform::SetPivot(SSculptMoved* psMoved, SFloat32Vec3* psOffset)
{
	SFloat32Vec3	sOffset;

	Float32Vec3TransformNormal(&sOffset, psOffset, &psMoved->sFromWorld);
	if (msBy.bPivot)
	{
		psMoved->sNow.sPivotPosition = psMoved->sWas.sPivotPosition + sOffset;
	}
	else
	{
		KeepPivot(psMoved);
		psMoved->sNow.sPosition += sOffset;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The object's position is what leaves its pivot where it was: how far the
// pivot is from it, turned and scaled as it was, less the same as it is.
// Nothing at all for a pivot at its middle.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::KeepPivot(SSculptMoved* psMoved)
{
	SFloat4x4		sTurn;
	SFloat32Vec3	sWas;
	SFloat32Vec3	sNow;
	SFloat32Vec3	sScaled;
	SFloat32Vec3*	psPivot;

	psMoved->sNow.sPosition = psMoved->sWas.sPosition;
	if ((psMoved->sNow.sRotation == psMoved->sWas.sRotation) && (psMoved->sNow.sScale == psMoved->sWas.sScale))
	{
		return;
	}
	psPivot = &psMoved->sWas.sPivotPosition;
	sScaled.Init(psPivot->x * psMoved->sWas.sScale.x, psPivot->y * psMoved->sWas.sScale.y, psPivot->z * psMoved->sWas.sScale.z);
	CSculptBuilder::TurnMatrix(&psMoved->sWas.sRotation, &sTurn);
	Float32Vec3TransformNormal(&sWas, &sScaled, &sTurn);
	sScaled.Init(psPivot->x * psMoved->sNow.sScale.x, psPivot->y * psMoved->sNow.sScale.y, psPivot->z * psMoved->sNow.sScale.z);
	CSculptBuilder::TurnMatrix(&psMoved->sNow.sRotation, &sTurn);
	Float32Vec3TransformNormal(&sNow, &sScaled, &sTurn);
	psMoved->sNow.sPosition += sWas - sNow;
}


//////////////////////////////////////////////////////////////////////////
//
// Turned so that its pivot's axes are psAxes; with bPivot, by turning the
// pivot in the object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::SetAxes(SSculptMoved* psMoved, SFloat4x4* psAxes)
{
	SFloat4x4	sPivotTurn;
	SFloat4x4	sUndo;
	SFloat4x4	sTurn;
	SFloat4x4	sLocal;

	if (msBy.bPivot)
	{
		UndoTurn(&sUndo, &psMoved->sTurn);
		Float4x4Multiply(&sLocal, psAxes, &sUndo);
		NearestTurn(&psMoved->sNow.sPivotRotation, &sLocal, &psMoved->sWas.sPivotRotation);
		return;
	}
	CSculptBuilder::TurnMatrix(&psMoved->sWas.sPivotRotation, &sPivotTurn);
	UndoTurn(&sUndo, &sPivotTurn);
	Float4x4Multiply(&sTurn, &sUndo, psAxes);
	UndoTurn(&sUndo, &psMoved->sParentTurn);
	Float4x4Multiply(&sLocal, &sTurn, &sUndo);
	if (psMoved->bMirrored)
	{
		MirrorTurn(&sLocal);
	}
	NearestTurn(&psMoved->sNow.sRotation, &sLocal, &psMoved->sWas.sRotation);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Apply(CSculptPage* pcPage, SSculptTransformAmount* psAmount)
{
	if (psAmount->eKind == TG_Move)
	{
		Move(pcPage, &psAmount->sAmount);
	}
	else if (psAmount->eKind == TG_Rotate)
	{
		Turn(pcPage, psAmount->iAxis, &psAmount->sAmount, psAmount->fRadians);
	}
	else
	{
		Scale(pcPage, &psAmount->sAmount);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each function starts from where the objects were, so what one call did
// is no part of the next.
//
// Move goes psDistances along the axes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Move(CSculptPage* pcPage, SFloat32Vec3* psDistances)
{
	SSculptMoved*	psMoved;
	SFloat32Vec3	sOffset;
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		sOffset = *psDistances;
		if (msBy.eAxes == SA_Local)
		{
			Float32Vec3TransformNormal(&sOffset, psDistances, &psMoved->sAxes);
		}
		if (psMoved->bCan)
		{
			SetPivot(psMoved, &sOffset);
		}
	}
	Show(pcPage);
}


//////////////////////////////////////////////////////////////////////////
//
// About one of the axes, iAxis; or with that -1 psAxis, in the world, for
// them all.  By the right hand's rule.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Turn(CSculptPage* pcPage, int32 iAxis, SFloat32Vec3* psAxis, float32 fRadians)
{
	SSculptMoved*	psMoved;
	SFloat4x4		sTurn;
	SFloat4x4		sAxes;
	SFloat4x4		sIdentity;
	SFloat32Vec3	sAxis;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	size			i;

	sIdentity.Identity();
	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (!psMoved->bCan || (fRadians == 0.0f))
		{
			continue;
		}
		sAxis = (iAxis < 0) ? *psAxis : MatrixRow((msBy.eAxes == SA_Local) ? &psMoved->sAxes : &sIdentity, iAxis);
		Float4x4RotationVector(&sTurn, &sAxis, fRadians);
		Float4x4Multiply(&sAxes, &psMoved->sAxes, &sTurn);
		SetAxes(psMoved, &sAxes);
		sTo.Init(0.0f, 0.0f, 0.0f);
		if (msBy.eCentre == SC_Selection)
		{
			sFrom = psMoved->sPivot - msBy.sMiddle;
			Float32Vec3TransformNormal(&sTo, &sFrom, &sTurn);
			sTo -= sFrom;
		}
		SetPivot(psMoved, &sTo);
	}
	Show(pcPage);
}


//////////////////////////////////////////////////////////////////////////
//
// psFactors times as large along each of the axes.  A pivot has no size.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Scale(CSculptPage* pcPage, SFloat32Vec3* psFactors)
{
	SSculptMoved*	psMoved;
	SFloat4x4		sIdentity;
	SFloat4x4*		psAxes;
	SFloat32Vec3	sOwn;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sLonger;
	SFloat32Vec3	sFurther;
	SFloat32Vec3	sAxis;
	float32			fMore;
	size			i;
	int32			iAxis;
	int32			iOwn;

	sIdentity.Identity();
	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (!psMoved->bCan || msBy.bPivot)
		{
			continue;
		}
		psAxes = (msBy.eAxes == SA_Local) ? &psMoved->sAxes : &sIdentity;
		for (iOwn = 0; iOwn < 3; iOwn++)
		{
			sOwn = MatrixRow(&psMoved->sDrawn, iOwn);
			if (sOwn.Magnitude() == 0.0)
			{
				continue;
			}
			Float32Vec3Normalise(&sOwn, &sOwn);
			sLonger = sOwn;
			for (iAxis = 0; iAxis < 3; iAxis++)
			{
				sAxis = MatrixRow(psAxes, iAxis);
				sLonger += sAxis * ((*Component(psFactors, iAxis) - 1.0f) * Float32Vec3Dot(&sOwn, &sAxis));
			}
			*Component(&psMoved->sNow.sScale, iOwn) *= (float32)sLonger.Magnitude();
		}
		sFurther.Init(0.0f, 0.0f, 0.0f);
		if (msBy.eCentre == SC_Selection)
		{
			sFrom = psMoved->sPivot - msBy.sMiddle;
			for (iAxis = 0; iAxis < 3; iAxis++)
			{
				sAxis = MatrixRow(psAxes, iAxis);
				fMore = (*Component(psFactors, iAxis) - 1.0f) * Float32Vec3Dot(&sFrom, &sAxis);
				sFurther += sAxis * fMore;
			}
		}
		SetPivot(psMoved, &sFurther);
	}
	Show(pcPage);
}


//////////////////////////////////////////////////////////////////////////
//
// The three that are typed set one number of each object, wherever the
// centre is and whichever the axes are: its pivot's position in the world,
// its axes' turn in the world and its own scale.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::SetPosition(CSculptPage* pcPage, int32 iAxis, float32 fPosition)
{
	SSculptMoved*	psMoved;
	SFloat32Vec3	sOffset;
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (psMoved->bCan)
		{
			sOffset.Init(0.0f, 0.0f, 0.0f);
			*Component(&sOffset, iAxis) = fPosition - *Component(&psMoved->sPivot, iAxis);
			SetPivot(psMoved, &sOffset);
		}
	}
	Show(pcPage);
}


void CSculptTransform::SetRotation(CSculptPage* pcPage, int32 iAxis, float32 fRadians)
{
	SSculptMoved*	psMoved;
	SFloat32Vec3	sRotation;
	SFloat32Vec3	sNowhere;
	size			i;

	sNowhere.Init(0.0f, 0.0f, 0.0f);
	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (psMoved->bCan)
		{
			GetAxesTurn(psMoved, &sRotation);
			*Component(&sRotation, iAxis) = fRadians;
			SetTurn(psMoved, &sRotation);
			SetPivot(psMoved, &sNowhere);
		}
	}
	Show(pcPage);
}


void CSculptTransform::SetScale(CSculptPage* pcPage, int32 iAxis, float32 fScale)
{
	SSculptMoved*	psMoved;
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (!msBy.bPivot)
		{
			*Component(&psMoved->sNow.sScale, iAxis) = fScale;
			KeepPivot(psMoved);
		}
	}
	Show(pcPage);
}


//Whether the turn of an object's axes in the world is its own rotation, as it was typed: it's under nothing that's turned, and nor is its pivot.
static bool IsPlain(SSculptMoved* psMoved)
{
	SFloat32Vec3	sNone;
	SFloat4x4		sIdentity;

	sNone.Init(0.0f, 0.0f, 0.0f);
	sIdentity.Identity();
	return (psMoved->sWas.sPivotRotation == sNone) && !psMoved->bMirrored && (memcmp(&psMoved->sParentTurn, &sIdentity, sizeof(SFloat4x4)) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The three angles in the world of an object's axes: as they were typed if
// they can be, or else those a matrix has.  Nearest the object's own they'd
// change with it, as one of them is typed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::GetAxesTurn(SSculptMoved* psMoved, SFloat32Vec3* psRotation)
{
	if (IsPlain(psMoved))
	{
		*psRotation = psMoved->sWas.sRotation;
		return;
	}
	CSculptBuilder::TurnFromMatrix(&psMoved->sAxes, psRotation);
}


void CSculptTransform::SetTurn(SSculptMoved* psMoved, SFloat32Vec3* psRotation)
{
	SFloat4x4	sAxes;

	if (!msBy.bPivot && IsPlain(psMoved))
	{
		psMoved->sNow.sRotation = *psRotation;
		return;
	}
	CSculptBuilder::TurnMatrix(psRotation, &sAxes);
	SetAxes(psMoved, &sAxes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Show(CSculptPage* pcPage)
{
	CArraySculptPlaces	asPlaces;
	size				i;

	asPlaces.Init();
	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		asPlaces.Add(&masMoved.Get(i)->sNow);
	}
	pcPage->ApplyPlaces(&mapObjects, &asPlaces);
	asPlaces.Kill();
}


void CSculptTransform::Restore(CSculptPage* pcPage)
{
	size	i;

	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		masMoved.Get(i)->sNow = masMoved.Get(i)->sWas;
	}
	Show(pcPage);
}


//The edit that's from where they were to where they are; NULL if none has moved.
Ptr<CSculptPlaceEdit> CSculptTransform::MakeEdit(void)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	SSculptMoved*			psMoved;
	size					i;
	bool					bMoved;

	pEdit = OLMalloc<CSculptPlaceEdit>(Lifetime());
	bMoved = false;
	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		pEdit->Add(mapObjects.Get(i), &psMoved->sWas, &psMoved->sNow);
		bMoved |= !psMoved->sNow.IsSame(&psMoved->sWas);
	}
	if (!bMoved)
	{
		return NULL;
	}
	return pEdit;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the last object, as it was when this was made; false for none.
//
//////////////////////////////////////////////////////////////////////////
SSculptMoved* CSculptTransform::GetLast(void) { return masMoved.IsEmpty() ? NULL : masMoved.Tail(); }


bool CSculptTransform::GetPivot(SFloat32Vec3* psPosition, SFloat32Vec3* asAxes)
{
	SSculptMoved*	psMoved;
	int32			i;

	psMoved = GetLast();
	if (psMoved == NULL)
	{
		return false;
	}
	*psPosition = psMoved->sPivot;
	for (i = 0; i < 3; i++)
	{
		asAxes[i] = MatrixRow(&psMoved->sAxes, i);
	}
	return true;
}


bool CSculptTransform::GetRotation(SFloat32Vec3* psRotation)
{
	SSculptMoved*	psMoved;

	psMoved = GetLast();
	if (psMoved == NULL)
	{
		return false;
	}
	GetAxesTurn(psMoved, psRotation);
	return true;
}


bool CSculptTransform::GetScale(SFloat32Vec3* psScale)
{
	SSculptMoved*	psMoved;

	psMoved = GetLast();
	if (psMoved == NULL)
	{
		return false;
	}
	*psScale = psMoved->sWas.sScale;
	return true;
}

