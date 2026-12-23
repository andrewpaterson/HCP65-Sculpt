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
#include "BaseLib/Float32Ray.h"
#include "SculptPage.h"
#include "SculptCreatePanel.h"
#include "SculptCreateTool.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Init(ESculptPrimitive eKind)
{
	PreInit();
	CSculptTool::Init();
	meKind = eKind;
	miStep = 0;
	mbPressed = false;
	msStart.Init(0, 0, 0);
	msFoot.Init(0, 0, 0);
	msFrom.Init(0, 0);
	mbDown = false;
	mfBottom = 0.0f;
	PostInit();
}


void CSculptCreateTool::Class(void)
{
	CSculptTool::Class();
	U_Enum(meKind);
	U_Int32(miStep);
	U_Bool(mbPressed);
	U_3Float32(msStart);
	M_Pointer(mpMaking);
	U_3Float32(msFoot);
	U_2Int32(msFrom);
	U_Bool(mbDown);
	U_Float32(mfBottom);
}


void CSculptCreateTool::Free(void) { CSculptTool::Free(); }
ESculptPrimitive CSculptCreateTool::GetKind(void) const { return meKind; }
Ptr<CSculptInstance> CSculptCreateTool::GetMaking(void) const { return mpMaking; }
const char* CSculptCreateTool::GetHelp(void) { return GetSculptPrimitive(meKind)->szHelp; }


//////////////////////////////////////////////////////////////////////////
//
// The click that ends the last step is a press, and mbPressed is false
// until the next, so letting it go starts nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	if (psLeft->ePhase == SVL_Cancelled)
	{
		Cancel(pcPage);
	}
	else if (miStep > 0)
	{
		if ((psLeft->ePhase == SVL_Hovered) || (psLeft->ePhase == SVL_Pressed))
		{
			Set(pcPage, &psLeft->sPointer, false);
		}
		if (psLeft->ePhase == SVL_Pressed)
		{
			Next(pcPage, &psLeft->sPointer);
		}
	}
	else if (psLeft->ePhase == SVL_Pressed)
	{
		mbPressed = FindGround(pcPage, psLeft->sPressed.x, psLeft->sPressed.y, &msStart);
	}
	else if (mbPressed)
	{
		if (psLeft->bDragged)
		{
			Set(pcPage, &psLeft->sPointer, psLeft->bControl);
		}
		if (psLeft->ePhase == SVL_Released)
		{
			if (mpMaking.IsNull() || !HasSize(pcPage))
			{
				Cancel(pcPage);
			}
			else
			{
				Next(pcPage, &psLeft->sPointer);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's part way made is dropped, and the tool is ready to start again:
// false if nothing was.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCreateTool::Cancel(CSculptPage* pcPage)
{
	Ptr<CSculptInstance>	pMaking;

	pMaking = mpMaking;
	mpMaking = NULL;
	miStep = 0;
	mbPressed = false;
	pcPage->GetView()->SetHoverTold(false);
	if (pMaking.IsNull())
	{
		return false;
	}
	pcPage->DropMaking(pMaking);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The step's settings are set from where the pointer is, or left as they
// were if that's nowhere on the ground.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Set(CSculptPage* pcPage, SInt32Vec2* psPointer, bool bControl)
{
	const SSculptCreateStep*	psStep;
	Ptr<CSculptCreatePanel>		pPanel;
	SFloat32Vec3				sPoint;
	float32						fLength;
	float32						fWidth;
	float32						fHeight;

	psStep = &GetSculptPrimitive(meKind)->pasSteps[miStep];
	pPanel = pcPage->GetCreatePanel();
	if (psStep->eAlong == SCA_Height)
	{
		if (FindHeight(pcPage, psPointer, &fHeight))
		{
			pPanel->SetSetting(psStep->iSetting, fabsf(fHeight));
			sPoint = mpMaking->msPosition;
			sPoint.y = mfBottom + ((fHeight < 0.0f) ? fHeight : 0.0f);
			Show(pcPage, &sPoint);
		}
		return;
	}

	if (!FindGround(pcPage, psPointer->x, psPointer->y, &sPoint))
	{
		return;
	}
	fLength = sPoint.z - msStart.z;
	fWidth = sPoint.x - msStart.x;
	if (psStep->eAlong == SCA_Radius)
	{
		pPanel->SetSetting(psStep->iSetting, sqrtf(fLength * fLength + fWidth * fWidth));
		Show(pcPage, &msStart);
		return;
	}
	if (bControl)
	{
		//As far each way as it's furthest, the way it went.
		fHeight = (fabsf(fLength) > fabsf(fWidth)) ? fabsf(fLength) : fabsf(fWidth);
		fLength = (fLength < 0.0f) ? -fHeight : fHeight;
		fWidth = (fWidth < 0.0f) ? -fHeight : fHeight;
	}
	pPanel->SetSetting(psStep->iSetting, fabsf(fLength));
	pPanel->SetSetting(psStep->iOther, fabsf(fWidth));
	sPoint.Init(msStart.x + fWidth * 0.5f, msStart.y, msStart.z + fLength * 0.5f);
	Show(pcPage, &sPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// The step's done: the next begins where the pointer is, or after the
// last what's made is the scene's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Next(CSculptPage* pcPage, SInt32Vec2* psPointer)
{
	Ptr<CSculptInstance>	pMade;
	SFloat32Ray				sRay;

	miStep++;
	if (miStep < GetSculptPrimitive(meKind)->iNumSteps)
	{
		msFrom = *psPointer;
		msFoot = msStart;
		FindGround(pcPage, psPointer->x, psPointer->y, &msFoot);
		mbDown = pcPage->GetView()->GetDraw()->ScreenRay(psPointer->x, psPointer->y, &sRay) &&
			(fabsf(sRay.sDirection.y) > SCULPT_CREATE_DOWN * (float32)sRay.sDirection.Magnitude());
		pcPage->GetView()->SetHoverTold(true);
		return;
	}
	pMade = mpMaking;
	mpMaking = NULL;
	Cancel(pcPage);
	pcPage->KeepMaking(pMade);
}


//////////////////////////////////////////////////////////////////////////
//
// What's being made is of the settings there are now, at psPosition.  The
// first time it's made, and what the later steps set is nothing until
// they do.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Show(CSculptPage* pcPage, SFloat32Vec3* psPosition)
{
	const SSculptPrimitive*		psKind;
	Ptr<CSculptCreatePanel>		pPanel;
	Ptr<CSculptPrimitiveBase>	pBase;
	Ptr<CMeshModifier>			pSettings;
	int32						i;
	SSculptPlace				sPlace;

	psKind = GetSculptPrimitive(meKind);
	pPanel = pcPage->GetCreatePanel();
	if (mpMaking.IsNull())
	{
		for (i = miStep + 1; i < psKind->iNumSteps; i++)
		{
			pPanel->SetSetting(psKind->pasSteps[i].iSetting, 0.0);
		}
	}
	pSettings = pPanel->GetSettings();
	pBase = OPMalloc<CSculptPrimitiveBase>(meKind, &pSettings);
	if (mpMaking.IsNull())
	{
		mfBottom = psPosition->y;
		mpMaking = pcPage->DrawMaking(pBase, psPosition);
	}
	else
	{
		sPlace.Get(&mpMaking);
		sPlace.sPosition = *psPosition;
		pcPage->ApplyPlace(mpMaking, &sPlace);
		pcPage->ApplyBase(mpMaking->mpObject, pBase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every setting the first step sets is more than nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCreateTool::HasSize(CSculptPage* pcPage)
{
	const SSculptCreateStep*	psStep;
	Ptr<CMeshModifier>			pSettings;

	psStep = &GetSculptPrimitive(meKind)->pasSteps[0];
	pSettings = pcPage->GetCreatePanel()->GetSettings();
	return (pSettings->GetParameterValue(psStep->iSetting) >= SCULPT_CREATE_SMALLEST) &&
		((psStep->iOther == -1) || (pSettings->GetParameterValue(psStep->iOther) >= SCULPT_CREATE_SMALLEST));
}


//////////////////////////////////////////////////////////////////////////
//
// The ground's point at the view's x, y, false if there's none there: it
// looks along the ground or up from it, or it's by the horizon.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCreateTool::FindGround(CSculptPage* pcPage, int32 x, int32 y, SFloat32Vec3* psDest)
{
	SFloat32Ray	sRay;
	float32		fAlong;

	if (!pcPage->GetView()->GetDraw()->ScreenRay(x, y, &sRay) || (sRay.sDirection.y == 0.0f))
	{
		return false;
	}
	fAlong = -sRay.sOrigin.y / sRay.sDirection.y;
	if ((fAlong <= 0.0f) || (fAlong * (float32)sRay.sDirection.Magnitude() > SCULPT_CREATE_FURTHEST))
	{
		return false;
	}
	sRay.GetPoint(psDest, fAlong);
	psDest->y = 0.0f;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How far up from the ground the pointer is: at the point of the upright
// line through the height's foot nearest the line of sight.  Looked at
// from above that line is a point, and it's how far up the picture the
// pointer has gone, on the ground, from where the height began.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCreateTool::FindHeight(CSculptPage* pcPage, SInt32Vec2* psPointer, float32* pfHeight)
{
	SFloat32Ray		sRay;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sFrom;
	float32			fSquare;
	float32			fBelow;

	if (mbDown)
	{
		if (!FindGround(pcPage, msFrom.x, psPointer->y, &sPoint))
		{
			return false;
		}
		sPoint -= msFoot;
		*pfHeight = (psPointer->y > msFrom.y) ? -(float32)sPoint.Magnitude() : (float32)sPoint.Magnitude();
		return true;
	}

	if (!pcPage->GetView()->GetDraw()->ScreenRay(psPointer->x, psPointer->y, &sRay))
	{
		return false;
	}
	sFrom = sRay.sOrigin - msFoot;
	fSquare = Float32Vec3Dot(&sRay.sDirection, &sRay.sDirection);
	fBelow = fSquare - sRay.sDirection.y * sRay.sDirection.y;
	if (fBelow <= 0.0f)
	{
		return false;
	}
	*pfHeight = (fSquare * sFrom.y - sRay.sDirection.y * Float32Vec3Dot(&sRay.sDirection, &sFrom)) / fBelow;
	return fabsf(*pfHeight) <= SCULPT_CREATE_FURTHEST;
}

