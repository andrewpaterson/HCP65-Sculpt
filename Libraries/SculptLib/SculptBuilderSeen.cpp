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
#include "SculptBuilder.h"
#include "SculptCompound.h"


#define SCULPT_BRACKET_SHARE	0.2f	//Of a box's side, each of the lines at its corners that says an object is selected.
#define SCULPT_SELECTED_COLOUR	Set32BitColour((uint8)255, (uint8)255, (uint8)255)
#define SCULPT_OPERAND_COLOUR	Set32BitColour((uint8)230, (uint8)150, (uint8)50)  //The outline of an operand that isn't selected.


//////////////////////////////////////////////////////////////////////////
//
// Each CSculptBuilt's mbInView and mbAllHidden, found in one pass over the
// objects.  One whose bounds aren't known is taken to be in the view, a
// view iWidth by iHeight pixels, and so is every one before the view has a
// size; one whose objects are all hidden isn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindInView(STurntable* psView, int32 iWidth, int32 iHeight)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pBuilt;
	SSculptSeen			sSeen;
	bool				bAnyView;
	size				i;

	bAnyView = sSeen.Init(psView, iWidth, iHeight);
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		pBuilt->mbInView = !bAnyView || pBuilt->msBounds.IsEmpty();
		pBuilt->mbAllHidden = true;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		pBuilt = pPlaced->mpBuilt;
		if (pBuilt.IsNotNull() && pPlaced->IsShown())
		{
			pBuilt->mbAllHidden = false;
			if (!pBuilt->mbInView)
			{
				pBuilt->mbInView = pPlaced->IsInView(&sSeen);
			}
		}
	}
	ShowCopiedInView();
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (pBuilt->mbAllHidden)
		{
			pBuilt->mbInView = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pSelection is what's selected now: each of its objects is found by its
// address, as looking down the list for each of a thousand would take a
// million looks.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::SetSelected(Ptr<CSculptSelection> pSelection)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		mapPlaced.Get(i)->mbSelected = false;
	}
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		pPlaced = FindPlaced(pSelection->GetObjectAt(i));
		if (pPlaced.IsNotNull())
		{
			pPlaced->mbSelected = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rectangle, in pixels, round a box's corners (GetCorners) as the
// eye sees them.  What of the box is nearer than the near plane isn't
// seen: each of its sides that crosses the plane is cut there.  False if
// that is all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetPictureBounds(SFloat32Vec3* asCorners, SRenderLinesView* psView, SFloat32Vec3* psMinimum, SFloat32Vec3* psMaximum)
{
	SFloat32Vec3	asView[8];
	SFloat32Vec3	sCut;
	float32			fX;
	float32			fY;
	float32			fShare;
	int32			i;
	int32			j;
	int32			iOther;
	bool			bAny;

	for (i = 0; i < 8; i++)
	{
		psView->ToView(&asView[i], &asCorners[i]);
	}

	bAny = false;
	for (i = 0; i < 8; i++)
	{
		if (asView[i].z < psView->fNear)
		{
			continue;
		}
		for (j = -1; j < 3; j++)  //The corner itself, then where the three sides from it cross the near plane.
		{
			sCut = asView[i];
			if (j >= 0)
			{
				iOther = i ^ (1 << j);
				if (asView[iOther].z >= psView->fNear)
				{
					continue;
				}
				fShare = (asView[i].z - psView->fNear) / (asView[i].z - asView[iOther].z);
				sCut.Init(asView[i].x + (asView[iOther].x - asView[i].x) * fShare, asView[i].y + (asView[iOther].y - asView[i].y) * fShare, psView->fNear);
			}
			psView->Screen(&fX, &fY, &sCut);
			if (!bAny)
			{
				psMinimum->Init(fX, fY, 0.0f);
				psMaximum->Init(fX, fY, 0.0f);
				bAny = true;
			}
			psMinimum->x = (fX < psMinimum->x) ? fX : psMinimum->x;
			psMinimum->y = (fY < psMinimum->y) ? fY : psMinimum->y;
			psMaximum->x = (fX > psMaximum->x) ? fX : psMaximum->x;
			psMaximum->y = (fY > psMaximum->y) ? fY : psMaximum->y;
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// The box in the world round the selected objects' boxes, those that are
// shown and have one.  False if there are none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetSelectedBounds(SFloat32Bounds* psWorld)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		asCorners[8];
	size				i;
	size				j;

	psWorld->Init();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (pPlaced->mbSelected && pPlaced->IsShown() && pPlaced->GetCorners(asCorners))
		{
			for (j = 0; j < 8; j++)
			{
				psWorld->Add(&asCorners[j]);
			}
		}
	}
	return !psWorld->IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
// The box in the world round the box pInstance's shape is in, as it's
// placed.  False for one with no bounds.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetWorldBounds(Ptr<CSculptInstance> pInstance, SFloat32Bounds* psWorld)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pBuilt;
	SFloat4x4			sMatrix;

	psWorld->Init();
	pPlaced = FindPlaced(pInstance);
	pBuilt = pPlaced.IsNull() ? Ptr<CSculptBuilt>() : pPlaced->mpBuilt;
	if (pBuilt.IsNull() || pBuilt->msBounds.IsEmpty())
	{
		return false;
	}
	pInstance->GetWorldMatrix(&sMatrix);
	psWorld->AddTransformed(&pBuilt->msBounds, &sMatrix);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every object that isn't selected is hidden, until EndIsolate, its own
// flag as it was.  False, and nothing done, with nothing selected.  A
// compound is with its operands: any of them selected, all are shown.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::Isolate(void)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	for (i = 0; (i < mapPlaced.NumElements()) && !mapPlaced.Get(i)->mbSelected; i++) {}
	if (i == mapPlaced.NumElements())
	{
		return false;
	}
	mbIsolated = true;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		mapPlaced.Get(i)->mbSetAside = true;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mbSelected)
		{
			FindPlaced(CSculptCompoundBase::TopOf(mapPlaced.Get(i)->mpInstance))->mbSetAside = false;
		}
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (pPlaced->mbOperand)
		{
			pPlaced->mbSetAside = FindPlaced(CSculptCompoundBase::TopOf(pPlaced->mpInstance))->mbSetAside;
		}
		pPlaced->ShowOrHide();
	}
	return true;
}


void CSculptBuilder::EndIsolate(void)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	mbIsolated = false;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		pPlaced->mbSetAside = false;
		pPlaced->ShowOrHide();
	}
}


bool CSculptBuilder::IsIsolated(void) const { return mbIsolated; }


//////////////////////////////////////////////////////////////////////////
//
// White lines at the corners of each selected object's box, along its
// three sides there, as Max's: 24 an object.  None for one that's hidden
// or out of the view, or an operand, which has an outline.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::AddBrackets(CRenderLines* pcLines, SRenderLinesView* psView)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		asCorners[8];
	SFloat32Vec3		sMinimum;
	SFloat32Vec3		sMaximum;
	SFloat32Vec3		sEnd;
	size				i;
	int32				j;
	int32				k;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (!pPlaced->mbSelected || pPlaced->mbOperand || !pPlaced->IsShown() || !pPlaced->GetCorners(asCorners) || !GetPictureBounds(asCorners, psView, &sMinimum, &sMaximum))
		{
			continue;
		}
		if ((sMaximum.x < 0.0f) || (sMaximum.y < 0.0f) || (sMinimum.x > (float32)psView->iWidth) || (sMinimum.y > (float32)psView->iHeight))
		{
			continue;
		}
		for (j = 0; j < 8; j++)
		{
			for (k = 0; k < 3; k++)
			{
				Float32Vec3Lerp(&sEnd, &asCorners[j], &asCorners[j ^ (1 << k)], SCULPT_BRACKET_SHARE);
				pcLines->AddLine(&asCorners[j], &sEnd, SCULPT_SELECTED_COLOUR, 1.0f);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The outlines of the operands of each compound that's selected or has one
// selected: those selected are white.  Not one that is hidden, though it
// cuts and joins as it did.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::AddOutlines(CRenderLines* pcLines)
{
	Ptr<CSculptSelection>	pDone;
	Ptr<CSculptInstance>	pCompound;
	Ptr<CSculptInstance>	pOperand;
	CSculptCompoundBase*	pcBase;
	CArrayFloat32Vec3		asEnds;
	SFloat4x4				sWorld;
	SFloat32Vec3			sFrom;
	SFloat32Vec3			sTo;
	ARGB32					uiColour;
	size					i;
	size					j;
	size					k;

	pDone = OTMalloc<CSculptSelection>();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (!mapPlaced.Get(i)->mbSelected)
		{
			continue;
		}
		pCompound = mapPlaced.Get(i)->mbOperand ? mapPlaced.Get(i)->mpInstance->mpParent : mapPlaced.Get(i)->mpInstance;
		pcBase = CSculptCompoundBase::From(&pCompound);
		if ((pcBase == NULL) || pDone->Has(pCompound) || !FindPlaced(CSculptCompoundBase::TopOf(pCompound))->IsShown())
		{
			continue;
		}
		pDone->AddNew(pCompound);
		for (j = 0; j < pcBase->NumOperands(); j++)
		{
			pOperand = pcBase->GetOperand(j)->mpInstance;
			if (pOperand->mbHidden)
			{
				continue;
			}
			uiColour = FindPlaced(pOperand)->mbSelected ? SCULPT_SELECTED_COLOUR : SCULPT_OPERAND_COLOUR;
			pOperand->GetWorldMatrix(&sWorld);
			asEnds.Init();
			pOperand->mpObject->mpBase->AddOutline(&asEnds);
			for (k = 0; k + 1 < asEnds.NumElements(); k += 2)
			{
				Float32Vec3TransformCoord(&sFrom, asEnds.Get(k), &sWorld);
				Float32Vec3TransformCoord(&sTo, asEnds.Get(k + 1), &sWorld);
				pcLines->AddLine(&sFrom, &sTo, uiColour, 1.0f);
			}
			asEnds.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shown objects, in the scene's order, whose boxes the rectangle
// psFrom, psTo of the picture meets, any two of its corners.  As in Max
// by default (Crossing), one that's partly in it is.  Operands aren't met.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindInside(CArray<CSculptInstance>* papInside, SRenderLinesView* psView, SInt32Vec2* psFrom, SInt32Vec2* psTo)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		asCorners[8];
	SFloat32Vec3		sMinimum;
	SFloat32Vec3		sMaximum;
	float32				fLeft;
	float32				fTop;
	float32				fRight;
	float32				fBottom;
	size				i;

	fLeft = (float32)((psFrom->x < psTo->x) ? psFrom->x : psTo->x);
	fRight = (float32)((psFrom->x < psTo->x) ? psTo->x : psFrom->x) + 1.0f;
	fTop = (float32)((psFrom->y < psTo->y) ? psFrom->y : psTo->y);
	fBottom = (float32)((psFrom->y < psTo->y) ? psTo->y : psFrom->y) + 1.0f;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (!pPlaced->mbOperand && pPlaced->IsShown() && pPlaced->GetCorners(asCorners) && GetPictureBounds(asCorners, psView, &sMinimum, &sMaximum) &&
			(sMinimum.x < fRight) && (sMaximum.x > fLeft) && (sMinimum.y < fBottom) && (sMaximum.y > fTop))
		{
			papInside->Add(pPlaced->mpInstance);
		}
	}
}
