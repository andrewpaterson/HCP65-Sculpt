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
#include "SculptBuilder.h"
#include "SculptMatrix.h"
#include "SculptPage.h"
#include "SculptCreatePanel.h"
#include "SculptCreateTool.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Init(int32 iKind)
{
	PreInit();
	CSculptTool::Init();
	miKind = iKind;
	miStep = 0;
	mbPressed = false;
	msStart.Zero();
	msFoot.Zero();
	msFrom.Init(0, 0);
	mbDown = false;
	msPlane.Identity();
	msFromWorld.Identity();
	msAt.Zero();
	PostInit();
}


void CSculptCreateTool::Class(void)
{
	CSculptTool::Class();
	U_Int32(miKind);
	U_Int32(miStep);
	U_Bool(mbPressed);
	U_3Float32(msStart);
	M_Pointer(mpMaking);
	M_Pointer(mpCompound);
	U_3Float32(msFoot);
	U_2Int32(msFrom);
	U_Bool(mbDown);
	U_Unknown(SFloat4x4, msPlane);
	U_Unknown(SFloat4x4, msFromWorld);
	U_3Float32(msAt);
}


void CSculptCreateTool::Free(void) { CSculptTool::Free(); }
int32 CSculptCreateTool::GetKind(void) const { return miKind; }
Ptr<CSculptInstance> CSculptCreateTool::GetMaking(void) const { return mpMaking; }
bool CSculptCreateTool::WantsHover(void) { return miStep > 0; }  //The steps after the drag follow the pointer to a click.


//////////////////////////////////////////////////////////////////////////
//
// Before its first drag the kind says how the whole of it is made.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptCreateTool::GetPrompt(CSculptPage* pcPage)
{
	const SSculptKind*	psKind;

	psKind = GetSculptKind(miKind);
	if (mpMaking.IsNull())
	{
		return psKind->szHelp;
	}
	if (miStep == 0)
	{
		return "Let go at the size it's to be; right click drops it.";
	}
	switch (psKind->pasSteps[miStep].eAlong)
	{
	case SCA_Height:
		return "Move to its height and click; right click drops it.";

	case SCA_TopRadius:
		return "Move to its top's radius and click; right click drops it.";

	case SCA_Thickness:
		return "Move to its thickness and click; right click drops it.";

	default:
		return "Move to its other radius and click; right click drops it.";
	}
}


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
		FindPlane(pcPage, psLeft->sPressed.x, psLeft->sPressed.y);
		mbPressed = FindOnPlane(pcPage, psLeft->sPressed.x, psLeft->sPressed.y, 0.0f, &msStart);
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
	mpCompound = NULL;
	miStep = 0;
	mbPressed = false;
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
// were if that's nowhere on the plane.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Set(CSculptPage* pcPage, SInt32Vec2* psPointer, bool bControl)
{
	const SSculptCreateStep*	psStep;
	Ptr<CSculptCreatePanel>		pPanel;
	SFloat32Vec3				sPoint;
	float64						fOther;
	float32						fLength;
	float32						fWidth;
	float32						fHeight;

	psStep = &GetSculptKind(miKind)->pasSteps[miStep];
	pPanel = pcPage->GetCreatePanel();
	fOther = (psStep->iOther == -1) ? 0.0 : pPanel->GetSettings()->GetParameterValue(psStep->iOther);
	if (psStep->eAlong == SCA_Height)
	{
		if (FindHeight(pcPage, psPointer, &fHeight))
		{
			pPanel->SetSetting(psStep->iSetting, fabsf(fHeight));
			sPoint = msAt;
			sPoint.y = (fHeight < 0.0f) ? fHeight : 0.0f;
			Show(pcPage, &sPoint);
		}
		return;
	}

	if (!FindOnPlane(pcPage, psPointer->x, psPointer->y, (psStep->eAlong == SCA_TopRadius) ? msAt.y + (float32)fOther : 0.0f, &sPoint))
	{
		return;
	}
	fLength = sPoint.z - msStart.z;
	fWidth = sPoint.x - msStart.x;
	if (psStep->eAlong != SCA_Rectangle)
	{
		fLength = sqrtf(fLength * fLength + fWidth * fWidth) * ((psStep->eAlong == SCA_Share) ? (float32)psStep->fBefore : 1.0f);
		pPanel->SetSetting(psStep->iSetting, (psStep->eAlong == SCA_Thickness) ? fabs(fLength - fOther) : fLength);
		sPoint = (miStep == 0) ? msStart : msAt;
		Show(pcPage, &sPoint);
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
	sPoint.Init(msStart.x + fWidth * 0.5f, 0.0f, msStart.z + fLength * 0.5f);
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
	Ptr<CSculptInstance>	pCompound;
	SFloat32Ray				sRay;

	miStep++;
	if (miStep < GetSculptKind(miKind)->iNumSteps)
	{
		msFrom = *psPointer;
		msFoot = msStart;
		FindOnPlane(pcPage, psPointer->x, psPointer->y, 0.0f, &msFoot);
		mbDown = FindRay(pcPage, psPointer->x, psPointer->y, &sRay) &&
			(fabsf(sRay.sDirection.y) > SCULPT_CREATE_DOWN * (float32)sRay.sDirection.Magnitude());
		return;
	}
	pMade = mpMaking;
	pCompound = pMade->mpObject->mpBase->CanBeOperand() ? mpCompound : Ptr<CSculptInstance>();
	mpMaking = NULL;
	Cancel(pcPage);
	pcPage->KeepMaking(pMade, pCompound);
}


//////////////////////////////////////////////////////////////////////////
//
// What's being made is of the settings there are now, at psPosition.  What
// the later steps set follows what the first does until they do.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::Show(CSculptPage* pcPage, SFloat32Vec3* psPosition)
{
	const SSculptKind*			psKind;
	Ptr<CSculptCreatePanel>		pPanel;
	Ptr<CSculptBase>			pBase;
	Ptr<CMeshModifier>			pSettings;
	SSculptPlace				sPlace;
	SFloat32Vec3				sPosition;
	SFloat32Vec3				sRotation;
	int32						i;

	psKind = GetSculptKind(miKind);
	pPanel = pcPage->GetCreatePanel();
	pSettings = pPanel->GetSettings();
	for (i = miStep + 1; i < psKind->iNumSteps; i++)
	{
		pPanel->SetSetting(psKind->pasSteps[i].iSetting, psKind->pasSteps[i].fBefore * pSettings->GetParameterValue(psKind->pasSteps[0].iSetting));
	}
	pBase = MakeSculptBase(miKind, &pSettings);
	msAt = *psPosition;
	Float32Vec3TransformCoord(&sPosition, &msAt, &msPlane);
	if (mpMaking.IsNull())
	{
		SculptTurnFromMatrix(&msPlane, &sRotation);
		mpMaking = pcPage->DrawMaking(pBase, &sPosition, &sRotation);
	}
	else
	{
		sPlace.Get(&mpMaking);
		sPlace.sPosition = sPosition;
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

	psStep = &GetSculptKind(miKind)->pasSteps[0];
	pSettings = pcPage->GetCreatePanel()->GetSettings();
	return (pSettings->GetParameterValue(psStep->iSetting) >= SCULPT_CREATE_SMALLEST) &&
		((psStep->iOther == -1) || (pSettings->GetParameterValue(psStep->iOther) >= SCULPT_CREATE_SMALLEST));
}


//////////////////////////////////////////////////////////////////////////
//
// The view's grid's plane through the origin: the ground, or a named flat
// view's, x across the picture, up towards the eye and z down the picture,
// which for Top is the ground.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::FindGridPlane(CSculptPage* pcPage)
{
	STurntable		sView;
	SFloat4x4		sCamera;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sUp;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sOrigin;

	msPlane.Identity();
	msFromWorld.Identity();
	sView = pcPage->GetView()->GetDraw()->GetView();
	if (!sView.IsNamed())
	{
		return;
	}
	sView.World(&sCamera);
	sAcross.Init(sCamera.x.x, sCamera.x.y, sCamera.x.z);
	sUp.Init(sCamera.z.x, sCamera.z.y, sCamera.z.z);
	sAlong.Init(-sCamera.y.x, -sCamera.y.y, -sCamera.y.z);
	sOrigin.Zero();
	msPlane.Init(&sAcross, &sUp, &sAlong, &sOrigin);
	msPlane.Inverse(&msFromWorld, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What a drag begun at the view's x, y is made on: the view's grid, or with
// AutoGrid the face there, if there's one.  Its up is out of the face, and
// the ground's axes are turned the least that takes them to it.  If the
// face is the selected compound's, or that of the one an operand selected
// is in, what's made is an operand of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreateTool::FindPlane(CSculptPage* pcPage, int32 x, int32 y)
{
	Ptr<CSculptInstance>	pCompound;
	SFloat32Vec3			sPoint;
	SFloat32Vec3			sUp;
	SFloat32Vec3			sAcross;
	SFloat32Vec3			sAlong;
	float32					fShare;

	mpCompound = NULL;
	FindGridPlane(pcPage);
	if (!pcPage->GetCreatePanel()->IsAutoGrid() || !pcPage->FindSurface(x, y, &sPoint, &sUp))
	{
		return;
	}
	pCompound = pcPage->FindCompound(pcPage->GetCurrent());
	if (pCompound.IsNotNull() && (CSculptCompoundBase::TopOf(pCompound) == pcPage->PickObject(x, y)))
	{
		mpCompound = pCompound;
	}
	if (sUp.y < -0.9999f)
	{
		sAcross.Init(1.0f, 0.0f, 0.0f);
		sAlong.Init(0.0f, 0.0f, -1.0f);
	}
	else
	{
		fShare = 1.0f / (1.0f + sUp.y);
		sAcross.Init(sUp.y + sUp.z * sUp.z * fShare, -sUp.x, -sUp.x * sUp.z * fShare);
		sAlong.Init(-sUp.x * sUp.z * fShare, -sUp.z, sUp.y + sUp.x * sUp.x * fShare);
	}
	msPlane.Init(&sAcross, &sUp, &sAlong, &sPoint);
	msPlane.Inverse(&msFromWorld, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The line of sight through the view's x, y, in the plane's space.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCreateTool::FindRay(CSculptPage* pcPage, int32 x, int32 y, SFloat32Ray* psDest)
{
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sDirection;

	if (!pcPage->GetView()->GetDraw()->ScreenRay(x, y, psDest))
	{
		return false;
	}
	Float32Vec3TransformCoord(&sOrigin, &psDest->sOrigin, &msFromWorld);
	Float32Vec3TransformNormal(&sDirection, &psDest->sDirection, &msFromWorld);
	return psDest->Init(&sOrigin, &sDirection);
}


//////////////////////////////////////////////////////////////////////////
//
// The point at the view's x, y that's fHeight over the plane, false if
// there's none: it looks along the plane or away from it, or it's by the
// horizon.  A flat view sees both sides of its eye.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCreateTool::FindOnPlane(CSculptPage* pcPage, int32 x, int32 y, float32 fHeight, SFloat32Vec3* psDest)
{
	SFloat32Ray	sRay;
	float32		fAlong;
	bool		bFlat;

	bFlat = pcPage->GetView()->GetDraw()->GetView().IsFlat();
	if (!FindRay(pcPage, x, y, &sRay) || (fabsf(sRay.sDirection.y) <= (bFlat ? SCULPT_CREATE_EDGE_ON : 0.0f)))
	{
		return false;
	}
	fAlong = (fHeight - sRay.sOrigin.y) / sRay.sDirection.y;
	if (!bFlat && ((fAlong <= 0.0f) || (fAlong * (float32)sRay.sDirection.Magnitude() > SCULPT_CREATE_FURTHEST)))
	{
		return false;
	}
	sRay.GetPoint(psDest, fAlong);
	psDest->y = fHeight;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How far up from the plane the pointer is: at the point of the upright
// line through the height's foot nearest the line of sight.  Looked at
// from above that line is a point, and it's how far up the picture the
// pointer has gone, on the plane, from where the height began.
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
		if (!FindOnPlane(pcPage, msFrom.x, psPointer->y, 0.0f, &sPoint))
		{
			return false;
		}
		sPoint -= msFoot;
		*pfHeight = (psPointer->y > msFrom.y) ? -(float32)sPoint.Magnitude() : (float32)sPoint.Magnitude();
		return true;
	}

	if (!FindRay(pcPage, psPointer->x, psPointer->y, &sRay))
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


bool CSculptCreateTool::IsPartWay(void) { return mbPressed || mpMaking.IsNotNull(); }

