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
// The ways the axes go in the world, for one of the objects.
//
//////////////////////////////////////////////////////////////////////////
SFloat4x4 CSculptTransform::GetWays(SSculptMoved* psMoved)
{
	SFloat4x4	sWays;

	sWays.Identity();
	return (msBy.eAxes == SA_Local) ? psMoved->sAxes : sWays;
}


//How far its pivot is from what's turned, scaled or mirrored about: nothing if that's the pivot.
void CSculptTransform::FromCentre(SSculptMoved* psMoved, SFloat32Vec3* psDest)
{
	psDest->Init(0.0f, 0.0f, 0.0f);
	if (msBy.eCentre == SC_Selection)
	{
		*psDest = psMoved->sPivot - msBy.sMiddle;
	}
}


//How far psFrom is once everything is psFactors times as large along each of the ways.
static SFloat32Vec3 Stretched(SFloat32Vec3* psFrom, SFloat4x4* psWays, SFloat32Vec3* psFactors)
{
	SFloat32Vec3	sTo;
	SFloat32Vec3	sWay;
	int32			iAxis;

	sTo = *psFrom;
	for (iAxis = 0; iAxis < 3; iAxis++)
	{
		sWay = MatrixRow(psWays, iAxis);
		sTo += sWay * ((*Component(psFactors, iAxis) - 1.0f) * Float32Vec3Dot(psFrom, &sWay));
	}
	return sTo;
}


//Its scale, with each of its own axes as long as psFactors make it.
void CSculptTransform::Lengthen(SSculptMoved* psMoved, SFloat4x4* psWays, SFloat32Vec3* psFactors)
{
	SFloat32Vec3	sOwn;
	int32			iOwn;

	for (iOwn = 0; iOwn < 3; iOwn++)
	{
		sOwn = MatrixRow(&psMoved->sDrawn, iOwn);
		if (sOwn.Magnitude() != 0.0)
		{
			Float32Vec3Normalise(&sOwn, &sOwn);
			*Component(&psMoved->sNow.sScale, iOwn) *= (float32)Stretched(&sOwn, psWays, psFactors).Magnitude();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// psFactors times as large along each of the axes.  A pivot has no size.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Scale(CSculptPage* pcPage, SFloat32Vec3* psFactors)
{
	SSculptMoved*	psMoved;
	SFloat4x4		sWays;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sFurther;
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (!psMoved->bCan || msBy.bPivot)
		{
			continue;
		}
		sWays = GetWays(psMoved);
		Lengthen(psMoved, &sWays, psFactors);
		FromCentre(psMoved, &sFrom);
		sFurther = Stretched(&sFrom, &sWays, psFactors) - sFrom;
		SetPivot(psMoved, &sFurther);
	}
	Show(pcPage);
}


void SSculptRepeat::Init(void)
{
	sMove.Init(0.0f, 0.0f, 0.0f);
	sTurn.Init(0.0f, 0.0f, 0.0f);
	sScale.Init(1.0f, 1.0f, 1.0f);
	bReorient = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Scaled and turned about the centre, and then moved, along the axes as
// they were.  Made larger, turned and moved at once, as each of the others
// starts from where the objects were.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Repeat(CSculptPage* pcPage, SSculptRepeat* psRepeat)
{
	SSculptMoved*	psMoved;
	SFloat4x4		sWays;
	SFloat4x4		sTurn;
	SFloat4x4		sOne;
	SFloat4x4		sSoFar;
	SFloat4x4		sAxes;
	SFloat32Vec3	sWay;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sStretched;
	SFloat32Vec3	sMove;
	SFloat32Vec3	sNone;
	size			i;
	int32			iAxis;

	sNone.Init(0.0f, 0.0f, 0.0f);
	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (!psMoved->bCan)
		{
			continue;
		}
		sWays = GetWays(psMoved);
		sTurn.Identity();
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			if (*Component(&psRepeat->sTurn, iAxis) != 0.0f)
			{
				sWay = MatrixRow(&sWays, iAxis);
				Float4x4RotationVector(&sOne, &sWay, *Component(&psRepeat->sTurn, iAxis));
				sSoFar = sTurn;
				Float4x4Multiply(&sTurn, &sSoFar, &sOne);
			}
		}
		Lengthen(psMoved, &sWays, &psRepeat->sScale);
		if (psRepeat->bReorient && !(psRepeat->sTurn == sNone))
		{
			Float4x4Multiply(&sAxes, &psMoved->sAxes, &sTurn);
			SetAxes(psMoved, &sAxes);
		}
		FromCentre(psMoved, &sFrom);
		sStretched = Stretched(&sFrom, &sWays, &psRepeat->sScale);
		Float32Vec3TransformNormal(&sTo, &sStretched, &sTurn);
		Float32Vec3TransformNormal(&sMove, &psRepeat->sMove, &sWays);
		sTo += sMove - sFrom;
		SetPivot(psMoved, &sTo);
	}
	Show(pcPage);
}


//psFrom seen in mirrors across the ways iAxes has the bits of.
static SFloat32Vec3 Mirrored(SFloat32Vec3* psFrom, SFloat4x4* psWays, int32 iAxes)
{
	SFloat32Vec3	sTo;
	SFloat32Vec3	sWay;
	int32			iAxis;

	sTo = *psFrom;
	for (iAxis = 0; iAxis < 3; iAxis++)
	{
		if (iAxes & (1 << iAxis))
		{
			sWay = MatrixRow(psWays, iAxis);
			sTo -= sWay * (2.0f * Float32Vec3Dot(psFrom, &sWay));
		}
	}
	return sTo;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Mirror: the other way round along the axes iAxes has the bits of,
// x's 1, y's 2 and z's 4, and then fOffset further along them.  Along two
// it's a half turn.  Along one it's a scale below nothing on whichever of
// the object's own axes is nearest it, and the least turn that goes with
// that: none for an object that's in line with the axes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Mirror(CSculptPage* pcPage, int32 iAxes, float32 fOffset)
{
	SSculptMoved*	psMoved;
	SFloat4x4		sWays;
	SFloat4x4		sTurn;
	SFloat4x4		sPivotTurn;
	SFloat4x4		sAxes;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sOwn;
	float32			fMost;
	float32			fTurned;
	size			i;
	int32			iOwn;
	int32			iNearest;
	int32			iAxis;
	int32			iNumAxes;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (!psMoved->bCan)
		{
			continue;
		}
		sWays = GetWays(psMoved);
		sTurn.Identity();
		iNearest = 0;
		fMost = -1.0f;
		for (iOwn = 0; iOwn < 3; iOwn++)
		{
			sOwn = MatrixRow(&psMoved->sTurn, iOwn);
			sTo = Mirrored(&sOwn, &sWays, iAxes);
			SetMatrixRow(&sTurn, iOwn, sTo);
			fTurned = (float32)(sTo - sOwn).Magnitude();
			if (fTurned > fMost)
			{
				fMost = fTurned;
				iNearest = iOwn;
			}
		}
		FromCentre(psMoved, &sFrom);
		sTo = Mirrored(&sFrom, &sWays, iAxes) - sFrom;
		iNumAxes = 0;
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			if (iAxes & (1 << iAxis))
			{
				iNumAxes++;
				sTo += MatrixRow(&sWays, iAxis) * fOffset;
			}
		}
		if (iNumAxes & 1)
		{
			*Component(&psMoved->sNow.sScale, iNearest) *= -1.0f;
			sOwn = MatrixRow(&sTurn, iNearest);
			sOwn *= -1.0f;
			SetMatrixRow(&sTurn, iNearest, sOwn);
		}
		CSculptBuilder::TurnMatrix(&psMoved->sWas.sPivotRotation, &sPivotTurn);
		Float4x4Multiply(&sAxes, &sPivotTurn, &sTurn);
		SetAxes(psMoved, &sAxes);
		SetPivot(psMoved, &sTo);
	}
	Show(pcPage);
}


//////////////////////////////////////////////////////////////////////////
//
// A point of pObject in the world.  One with no box, which is nothing that
// can be seen, has its pivot alone.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::FindAlignPoint(CSculptPage* pcPage, Ptr<CSculptInstance> pObject, ESculptAlignPoint ePoint, SFloat32Vec3* psDest)
{
	SFloat32Bounds	sBounds;
	SFloat4x4		sMatrix;

	if ((ePoint == SAP_Pivot) || !pcPage->GetBuilder()->GetWorldBounds(pObject, &sBounds))
	{
		CSculptBuilder::WorldMatrix(&pObject, &sMatrix);
		Float32Vec3TransformCoord(psDest, &pObject->msPivotPosition, &sMatrix);
	}
	else
	{
		BoundsPoint(&sBounds, ePoint, psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A point of the box round all of pSelection's objects in the world.  Their
// pivot is the last one's, which the gizmo is at.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::FindAlignPoint(CSculptPage* pcPage, Ptr<CSculptSelection> pSelection, ESculptAlignPoint ePoint, SFloat32Vec3* psDest)
{
	SFloat32Bounds	sBounds;
	SFloat32Bounds	sObject;
	size			i;

	sBounds.Init();
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		if (pcPage->GetBuilder()->GetWorldBounds(pSelection->GetObjectAt(i), &sObject))
		{
			sBounds.Add(&sObject);
		}
	}
	if ((ePoint == SAP_Pivot) || sBounds.IsEmpty())
	{
		FindAlignPoint(pcPage, FindLastMoved(pSelection), SAP_Pivot, psDest);
	}
	else
	{
		BoundsPoint(&sBounds, ePoint, psDest);
	}
}


void CSculptTransform::BoundsPoint(SFloat32Bounds* psBounds, ESculptAlignPoint ePoint, SFloat32Vec3* psDest)
{
	if (ePoint == SAP_Centre)
	{
		psBounds->GetCenter(psDest);
	}
	else
	{
		*psDest = (ePoint == SAP_Minimum) ? psBounds->sMinimum : psBounds->sMaximum;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Align: each object's ePoint is moved to psTo along the world's axes
// that are true in abAxes.  With bPivot it's the pivot that is, whichever
// point is asked for.  With psFrom, a point of them all, they're moved as
// one instead: each as far as that is from psTo.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Align(CSculptPage* pcPage, bool* abAxes, ESculptAlignPoint ePoint, SFloat32Vec3* psTo, SFloat32Vec3* psFrom)
{
	SSculptMoved*	psMoved;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sOffset;
	size			i;
	int32			iAxis;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		psMoved->sNow = psMoved->sWas;
		if (psMoved->bCan)
		{
			if (psFrom != NULL)
			{
				sPoint = *psFrom;
			}
			else
			{
				FindAlignPoint(pcPage, mapObjects.Get(i), msBy.bPivot ? SAP_Pivot : ePoint, &sPoint);
			}
			sOffset.Init(0.0f, 0.0f, 0.0f);
			for (iAxis = 0; iAxis < 3; iAxis++)
			{
				if (abAxes[iAxis])
				{
					*Component(&sOffset, iAxis) = *Component(psTo, iAxis) - *Component(&sPoint, iAxis);
				}
			}
			SetPivot(psMoved, &sOffset);
		}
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

