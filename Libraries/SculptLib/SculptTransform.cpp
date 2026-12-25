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


const char* const gaszSculptAxes[3] = { "X", "Y", "Z" };


//By ETransformGizmo.
static const SSculptTransformKind	gasSculptTransformKinds[] =
{
	{ "Move", "Move Pivot", "Drag moves, with Shift clones; click selects.", "Drag moves the pivot, and the object stays; click selects." },
	{ "Rotate", "Rotate Pivot", "Drag turns, with Shift clones; click selects.", "Drag turns the pivot, and the object stays; click selects." },
	{ "Scale", "Scale", "Drag scales, with Shift clones; click selects.", "A pivot has no size to scale; click selects." },
};


const char* SculptTransformName(ETransformGizmo eKind, bool bPivot)
{
	return bPivot ? gasSculptTransformKinds[eKind].szPivotName : gasSculptTransformKinds[eKind].szName;
}


const char* SculptTransformPrompt(ETransformGizmo eKind, bool bPivot)
{
	return bPivot ? gasSculptTransformKinds[eKind].szPivotPrompt : gasSculptTransformKinds[eKind].szPrompt;
}


void SculptScaleTimes(SFloat32Vec3* psScale, int32 iTimes, SFloat32Vec3* psDest)
{
	int32	i;

	psDest->Init(1.0f, 1.0f, 1.0f);
	for (i = 0; i < iTimes; i++)
	{
		psDest->x *= psScale->x;
		psDest->y *= psScale->y;
		psDest->z *= psScale->z;
	}
}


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
	fLength = sX.Magnitude();
	if (fLength == 0.0f)
	{
		return false;
	}
	sX *= 1.0f / fLength;
	sY -= sX * Float32Vec3Dot(&sY, &sX);
	fLength = sY.Magnitude();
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
	sAmount.Zero();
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
		SculptScaleTimes(&sAmount, iTimes, &psDest->sAmount);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject's, as it is now: with bPivot, for moving its pivot in it.
//
//////////////////////////////////////////////////////////////////////////
void SSculptMoved::Describe(CSculptInstance* pcObject, bool bPivot)
{
	SFloat4x4	sParent;
	SFloat4x4	sIdentity;
	SFloat4x4	sOwn;

	sWas.Get(pcObject);
	sNow = sWas;
	bMirrored = false;
	bCan = true;
	sIdentity.Identity();
	sFromWorld = sIdentity;
	sParentTurn = sIdentity;
	CSculptBuilder::WorldMatrix(pcObject, &sDrawn);
	if (pcObject->mpParent.IsNotNull())
	{
		CSculptBuilder::WorldMatrix(&pcObject->mpParent, &sParent);
		bCan = CSculptBuilder::LocalFromWorld(&sIdentity, &sParent, &sFromWorld) &&
			TurnAlone(&sParentTurn, &sParent, &bMirrored);
	}
	if (bPivot)
	{
		bCan = CSculptBuilder::LocalFromWorld(&sIdentity, &sDrawn, &sFromWorld) && bCan;
	}

	CSculptBuilder::TurnMatrix(&sWas.sRotation, &sOwn);
	if (bMirrored)
	{
		MirrorTurn(&sOwn);
	}
	Float4x4Multiply(&sTurn, &sOwn, &sParentTurn);
	CSculptBuilder::TurnMatrix(&sWas.sPivotRotation, &sOwn);
	Float4x4Multiply(&sAxes, &sOwn, &sTurn);
	Float32Vec3TransformCoord(&sPivot, &sWas.sPivotPosition, &sDrawn);
}


void SSculptMoved::SetBy(SSculptTransformBy* psBy)
{
	sWays.Identity();
	if (psBy->eAxes == SA_Local)
	{
		sWays = sAxes;
	}
	sFromCentre.Zero();
	if (psBy->eCentre == SC_Selection)
	{
		sFromCentre = sPivot - psBy->sMiddle;
	}
}


//Whether the turn of its axes in the world is its own rotation, as it was typed: it's under nothing that's turned, and nor is its pivot.
bool SSculptMoved::IsPlain(void)
{
	SFloat32Vec3	sNone;
	SFloat4x4		sIdentity;

	sNone.Zero();
	sIdentity.Identity();
	return (sWas.sPivotRotation == sNone) && !bMirrored && Float4x4Equals(&sParentTurn, &sIdentity);
}


//////////////////////////////////////////////////////////////////////////
//
// The three angles in the world of its axes: as they were typed if they can
// be, or else those a matrix has.  Nearest the object's own they'd change
// with it, as one of them is typed.
//
//////////////////////////////////////////////////////////////////////////
void SSculptMoved::GetTurn(SFloat32Vec3* psRotation)
{
	if (IsPlain())
	{
		*psRotation = sWas.sRotation;
		return;
	}
	CSculptBuilder::TurnFromMatrix(&sAxes, psRotation);
}


void SSculptMoved::GetAxes(SFloat32Vec3* asAxes)
{
	int32	i;

	for (i = 0; i < 3; i++)
	{
		asAxes[i] = MatrixRow(&sAxes, i);
	}
}


void SSculptMoved::GetNumbers(ETransformGizmo eKind, SFloat32Vec3* psDest)
{
	switch (eKind)
	{
	case TG_Rotate:
		GetTurn(psDest);
		break;

	case TG_Scale:
		*psDest = sWas.sScale;
		break;

	default:
		*psDest = sPivot;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Init(Ptr<CSculptSelection> pSelection, SSculptTransformBy* psBy)
{
	Ptr<CSculptInstance>	pObject;
	SSculptMoved*			psMoved;
	size					i;

	PreInit();
	mapObjects.Init();
	masMoved.Init();
	msBy = *psBy;
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		pObject = pSelection->GetObjectAt(i);
		if (msBy.bPivot || !pSelection->HasAbove(pObject))
		{
			mapObjects.Add(pObject);
			psMoved = masMoved.Add();
			psMoved->Describe(&pObject, msBy.bPivot);
			psMoved->SetBy(&msBy);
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


//////////////////////////////////////////////////////////////////////////
//
// The last selected of those that are moved: the last of all with bPivot,
// when only the pivots are, and else the last that isn't under another.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptTransform::FindLastMoved(Ptr<CSculptSelection> pSelection, bool bPivot)
{
	size	i;

	if (bPivot)
	{
		return pSelection->GetLast();
	}
	for (i = pSelection->NumObjects(); i > 0; i--)
	{
		if (!pSelection->HasAbove(pSelection->GetObjectAt(i - 1)))
		{
			return pSelection->GetObjectAt(i - 1);
		}
	}
	return NULL;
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


//How far a pivot is from its object, which is scaled and turned as psPlace has it.
static SFloat32Vec3 PivotOffset(SFloat32Vec3* psPivot, SSculptPlace* psPlace)
{
	SFloat4x4		sTurn;
	SFloat32Vec3	sScaled;
	SFloat32Vec3	sOffset;

	sScaled.Init(psPivot->x * psPlace->sScale.x, psPivot->y * psPlace->sScale.y, psPivot->z * psPlace->sScale.z);
	CSculptBuilder::TurnMatrix(&psPlace->sRotation, &sTurn);
	Float32Vec3TransformNormal(&sOffset, &sScaled, &sTurn);
	return sOffset;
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
	SFloat32Vec3*	psPivot;

	psMoved->sNow.sPosition = psMoved->sWas.sPosition;
	if ((psMoved->sNow.sRotation == psMoved->sWas.sRotation) && (psMoved->sNow.sScale == psMoved->sWas.sScale))
	{
		return;
	}
	psPivot = &psMoved->sWas.sPivotPosition;
	psMoved->sNow.sPosition += PivotOffset(psPivot, &psMoved->sWas) - PivotOffset(psPivot, &psMoved->sNow);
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
// The uiIndex'th object is back where it was: each function starts from
// there, so what one call did is no part of the next.  NULL for one that
// can't be moved.
//
//////////////////////////////////////////////////////////////////////////
SSculptMoved* CSculptTransform::Begin(size uiIndex)
{
	SSculptMoved*	psMoved;

	psMoved = masMoved.Get(uiIndex);
	psMoved->sNow = psMoved->sWas;
	return psMoved->bCan ? psMoved : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// About the centre, psFactors times as large along each of the ways and then
// turned by psTurn, itself too if bReorient, and then psMove further in the
// world.  NULL for none of any of them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Change(SSculptMoved* psMoved, SFloat32Vec3* psFactors, SFloat4x4* psTurn, bool bReorient, SFloat32Vec3* psMove)
{
	SFloat4x4		sAxes;
	SFloat32Vec3	sStretched;
	SFloat32Vec3	sTo;

	sTo = psMoved->sFromCentre;
	if (psFactors != NULL)
	{
		Lengthen(psMoved, psFactors);
		sTo = Stretched(&psMoved->sFromCentre, &psMoved->sWays, psFactors);
	}
	if (psTurn != NULL)
	{
		if (bReorient)
		{
			Float4x4Multiply(&sAxes, &psMoved->sAxes, psTurn);
			SetAxes(psMoved, &sAxes);
		}
		sStretched = sTo;
		Float32Vec3TransformNormal(&sTo, &sStretched, psTurn);
	}
	sTo -= psMoved->sFromCentre;
	if (psMove != NULL)
	{
		sTo += *psMove;
	}
	SetPivot(psMoved, &sTo);
}


//Goes psDistances along the axes.
void CSculptTransform::Move(CSculptPage* pcPage, SFloat32Vec3* psDistances)
{
	SSculptMoved*	psMoved;
	SFloat32Vec3	sOffset;
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = Begin(i);
		if (psMoved != NULL)
		{
			Float32Vec3TransformNormal(&sOffset, psDistances, &psMoved->sWays);
			Change(psMoved, NULL, NULL, false, &sOffset);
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
	SFloat32Vec3	sAxis;
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = Begin(i);
		if ((psMoved != NULL) && (fRadians != 0.0f))
		{
			sAxis = (iAxis < 0) ? *psAxis : MatrixRow(&psMoved->sWays, iAxis);
			Float4x4RotationVector(&sTurn, &sAxis, fRadians);
			Change(psMoved, NULL, &sTurn, true, NULL);
		}
	}
	Show(pcPage);
}


//Its scale, with each of its own axes as long as psFactors make it: exactly as it was if they're one.
void CSculptTransform::Lengthen(SSculptMoved* psMoved, SFloat32Vec3* psFactors)
{
	SFloat32Vec3	sOwn;
	int32			iOwn;

	if (*psFactors == SFloat32Vec3(1.0f, 1.0f, 1.0f))
	{
		return;  //An axis normalised is seldom exactly one long.
	}
	for (iOwn = 0; iOwn < 3; iOwn++)
	{
		sOwn = MatrixRow(&psMoved->sDrawn, iOwn);
		if (sOwn.Magnitude() != 0.0f)
		{
			Float32Vec3Normalise(&sOwn, &sOwn);
			*Component(&psMoved->sNow.sScale, iOwn) *= Stretched(&sOwn, &psMoved->sWays, psFactors).Magnitude();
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
	size			i;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = Begin(i);
		if ((psMoved != NULL) && !msBy.bPivot)
		{
			Change(psMoved, psFactors, NULL, false, NULL);
		}
	}
	Show(pcPage);
}


void SSculptRepeat::Init(void)
{
	sMove.Zero();
	sTurn.Zero();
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
	SFloat4x4		sTurn;
	SFloat4x4		sOne;
	SFloat4x4		sSoFar;
	SFloat32Vec3	sWay;
	SFloat32Vec3	sMove;
	float32			fRadians;
	size			i;
	int32			iAxis;
	bool			bTurned;

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = Begin(i);
		if (psMoved == NULL)
		{
			continue;
		}
		sTurn.Identity();
		bTurned = false;
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			fRadians = *Component(&psRepeat->sTurn, iAxis);
			if (fRadians != 0.0f)
			{
				bTurned = true;
				sWay = MatrixRow(&psMoved->sWays, iAxis);
				Float4x4RotationVector(&sOne, &sWay, fRadians);
				sSoFar = sTurn;
				Float4x4Multiply(&sTurn, &sSoFar, &sOne);
			}
		}
		Float32Vec3TransformNormal(&sMove, &psRepeat->sMove, &psMoved->sWays);
		Change(psMoved, &psRepeat->sScale, bTurned ? &sTurn : NULL, psRepeat->bReorient, &sMove);
	}
	Show(pcPage);
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Mirror: the other way round along the axes iAxes has the bits of,
// TRANSFORM_GIZMO_X, Y and Z, and then fOffset further along them.  Along two
// it's a half turn.  Along one it's a scale below nothing on whichever of
// the object's own axes is nearest it, and the least turn that goes with
// that: none for an object that's in line with the axes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::Mirror(CSculptPage* pcPage, int32 iAxes, float32 fOffset)
{
	SSculptMoved*	psMoved;
	SFloat4x4		sTurn;
	SFloat4x4		sPivotTurn;
	SFloat4x4		sAxes;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sOwn;
	SFloat32Vec3	sFactors;
	float32			fMost;
	float32			fTurned;
	size			i;
	int32			iOwn;
	int32			iNearest;
	int32			iAxis;
	int32			iNumAxes;

	sFactors.Init((iAxes & TRANSFORM_GIZMO_X) ? -1.0f : 1.0f, (iAxes & TRANSFORM_GIZMO_Y) ? -1.0f : 1.0f, (iAxes & TRANSFORM_GIZMO_Z) ? -1.0f : 1.0f);
	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = Begin(i);
		if (psMoved == NULL)
		{
			continue;
		}
		sTurn.Identity();
		iNearest = 0;
		fMost = -1.0f;
		for (iOwn = 0; iOwn < 3; iOwn++)
		{
			sOwn = MatrixRow(&psMoved->sTurn, iOwn);
			sTo = Stretched(&sOwn, &psMoved->sWays, &sFactors);
			SetMatrixRow(&sTurn, iOwn, sTo);
			fTurned = (sTo - sOwn).Magnitude();
			if (fTurned > fMost)
			{
				fMost = fTurned;
				iNearest = iOwn;
			}
		}
		sTo = Stretched(&psMoved->sFromCentre, &psMoved->sWays, &sFactors) - psMoved->sFromCentre;
		iNumAxes = 0;
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			if (*Component(&sFactors, iAxis) < 0.0f)
			{
				iNumAxes++;
				sTo += MatrixRow(&psMoved->sWays, iAxis) * fOffset;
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
// pivot is the last one's, which the gizmo is at: with bPivot, when only
// the pivots move, of them all, and else of those that aren't under another.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransform::FindAlignPoint(CSculptPage* pcPage, Ptr<CSculptSelection> pSelection, ESculptAlignPoint ePoint, bool bPivot, SFloat32Vec3* psDest)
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
		FindAlignPoint(pcPage, FindLastMoved(pSelection, bPivot), SAP_Pivot, psDest);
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
		psMoved = Begin(i);
		if (psMoved != NULL)
		{
			if (psFrom != NULL)
			{
				sPoint = *psFrom;
			}
			else if (msBy.bPivot || (ePoint == SAP_Pivot))
			{
				sPoint = psMoved->sPivot;
			}
			else
			{
				FindAlignPoint(pcPage, mapObjects.Get(i), ePoint, &sPoint);
			}
			sOffset.Zero();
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
		psMoved = Begin(i);
		if (psMoved != NULL)
		{
			sOffset.Zero();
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

	sNowhere.Zero();
	for (i = 0; i < masMoved.NumElements(); i++)
	{
		psMoved = Begin(i);
		if (psMoved != NULL)
		{
			psMoved->GetTurn(&sRotation);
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
		Begin(i);
		if (!msBy.bPivot)  //Under one that's flat too: its scale is its own.
		{
			psMoved = masMoved.Get(i);
			*Component(&psMoved->sNow.sScale, iAxis) = fScale;
			KeepPivot(psMoved);
		}
	}
	Show(pcPage);
}


void CSculptTransform::SetTurn(SSculptMoved* psMoved, SFloat32Vec3* psRotation)
{
	SFloat4x4	sAxes;

	if (!msBy.bPivot && psMoved->IsPlain())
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

	for (i = 0; i < masMoved.NumElements(); i++)
	{
		Begin(i);
	}
	Show(pcPage);
}


//The edit that takes those that have moved from where they were to where they are; NULL if none has.
Ptr<CSculptPlaceEdit> CSculptTransform::MakeEdit(void)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	SSculptMoved*			psMoved;
	size					i;

	pEdit = OLMalloc<CSculptPlaceEdit>(Lifetime());
	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		psMoved = masMoved.Get(i);
		if (!psMoved->sNow.IsSame(&psMoved->sWas))
		{
			pEdit->Add(mapObjects.Get(i), &psMoved->sWas, &psMoved->sNow);
		}
	}
	if (pEdit->mapObjects.NumElements() == 0)
	{
		return NULL;
	}
	return pEdit;
}

