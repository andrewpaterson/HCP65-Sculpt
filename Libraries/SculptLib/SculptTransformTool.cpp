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
#include "StandardLib/ClassDefines.h"
#include "SculptPage.h"
#include "SculptTransformTool.h"


#define SCULPT_TRANSFORM_LEAST_DOWN	0.2f	//How much down on the ground the view has to look for an object to be dragged over it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransformTool::Init(ETransformGizmo eKind)
{
	PreInit();
	CSculptSelectTool::Init();
	meKind = eKind;
	miHot = TRANSFORM_GIZMO_NONE;
	miGrabbed = TRANSFORM_GIZMO_NONE;
	miLast = TRANSFORM_GIZMO_NONE;
	mbGivenUp = false;
	memset(&msDrag, 0, sizeof(STransformDrag));
	msAmount.Init();
	PostInit();
}


void CSculptTransformTool::Class(void)
{
	CSculptSelectTool::Class();
	U_Enum(meKind);
	U_Int32(miHot);
	U_Int32(miGrabbed);
	U_Int32(miLast);
	U_Bool(mbGivenUp);
	M_Pointer(mpTransform);
	U_Unknown(STransformDrag, msDrag);
	U_Unknown(SSculptTransformAmount, msAmount);
}


void CSculptTransformTool::Free(void) { CSculptSelectTool::Free(); }
ETransformGizmo CSculptTransformTool::GetKind(void) const { return meKind; }
int32 CSculptTransformTool::GetHot(void) const { return miHot; }
bool CSculptTransformTool::WantsHover(void) { return true; }
ETransformGizmo CSculptTransformTool::GetNumbers(void) { return meKind; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransformTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	switch (psLeft->ePhase)
	{
	case SVL_Hovered:
		SetHot(pcPage, HandleAt(pcPage, &psLeft->sPointer));
		break;

	case SVL_Pressed:
		mbDragging = false;
		mbGivenUp = false;
		miGrabbed = HandleAt(pcPage, &psLeft->sPressed);
		SetHot(pcPage, miGrabbed);
		break;

	case SVL_Moved:
		if (!psLeft->bDragged || mbGivenUp)
		{
			break;
		}
		if (mpTransform.IsNotNull() || (!mbDragging && Begin(pcPage, psLeft)))
		{
			Drag(pcPage, &psLeft->sPointer);
		}
		else
		{
			CSculptSelectTool::Left(pcPage, psLeft);
		}
		break;

	case SVL_Released:
		Released(pcPage, psLeft);
		break;

	case SVL_Cancelled:
		if (mbDragging)
		{
			CSculptSelectTool::Left(pcPage, psLeft);
		}
		Cancel(pcPage);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A click on a line of the gizmo has it be what an object is dragged by.
// One in the ball inside Rotate's rings selects, as there's no seeing it's
// there.  The end of a drag that was given up does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransformTool::Released(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	Ptr<CSculptTransform>	pTransform;
	static const char*		aszNames[] = { "Move", "Rotate", "Scale" };
	static const char*		aszPivotNames[] = { "Move Pivot", "Rotate Pivot", "Scale" };

	if (mpTransform.IsNotNull())
	{
		Drag(pcPage, &psLeft->sPointer);
		pTransform = mpTransform;
		mpTransform = NULL;
		if (pcPage->IsCloning())
		{
			pcPage->ClonesDragged(&msAmount);
		}
		else
		{
			pcPage->KeepTransform(pTransform, pcPage->IsPivotOnly() ? aszPivotNames[meKind] : aszNames[meKind]);
		}
		SetHot(pcPage, HandleAt(pcPage, &psLeft->sPointer));
	}
	else if (mbGivenUp)
	{
		mbGivenUp = false;
	}
	else if (mbDragging || (miGrabbed == TRANSFORM_GIZMO_NONE) || (miGrabbed == TRANSFORM_GIZMO_FREE))
	{
		CSculptSelectTool::Left(pcPage, psLeft);
	}
	else
	{
		miLast = miGrabbed;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's selected starts to be dragged from where the button went down.
// False if a rectangle is to be instead: neither the gizmo nor an object
// was there, or one of the keys that add to what's selected and take from
// it was held.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptTransformTool::Begin(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	Ptr<CSculptInstance>	pObject;
	STransformGizmo			sGizmo;
	SRenderLinesView		sView;

	if (miGrabbed == TRANSFORM_GIZMO_NONE)
	{
		if (psLeft->bControl || psLeft->bAlt)
		{
			return false;
		}
		if (!pcPage->IsSelectionLocked())
		{
			pObject = pcPage->PickObject(psLeft->sPressed.x, psLeft->sPressed.y, true);
			if (pObject.IsNull())
			{
				return false;
			}
			if (!pcPage->IsSelectedIn(pObject))
			{
				pcPage->SelectAt(psLeft->sPressed.x, psLeft->sPressed.y, false, false);
			}
		}
	}
	if (!pcPage->GetGizmo(meKind, &sGizmo) || !pcPage->GetView()->GetDraw()->GetLinesView(&sView))
	{
		return false;
	}
	if (miGrabbed != TRANSFORM_GIZMO_NONE)
	{
		miLast = miGrabbed;
	}
	pcPage->DropClones();
	mpTransform = (psLeft->bShift && !pcPage->IsPivotOnly()) ? pcPage->BeginClones() : pcPage->MakeTransform();
	msAmount.Init();
	msAmount.eKind = meKind;
	msDrag.Init(&sGizmo, &sView, (miLast != TRANSFORM_GIZMO_NONE) ? miLast : GetStarting(&sGizmo, &sView), psLeft->sPressed.x, psLeft->sPressed.y);
	SetHot(pcPage, msDrag.iHandle);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The part an object is dragged by before any has been: for Move the two
// axes of the ground, unless they're seen edge on, and then the two that
// face the eye most.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptTransformTool::GetStarting(STransformGizmo* psGizmo, SRenderLinesView* psView)
{
	if (meKind == TG_Rotate)
	{
		return TRANSFORM_GIZMO_Y;
	}
	if (meKind == TG_Scale)
	{
		return TRANSFORM_GIZMO_ALL;
	}
	if (fabsf(Float32Vec3Dot(&psGizmo->asAxes[1], &psView->sForward)) >= SCULPT_TRANSFORM_LEAST_DOWN)
	{
		return TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Z;
	}
	if (fabsf(Float32Vec3Dot(&psGizmo->asAxes[0], &psView->sForward)) > fabsf(Float32Vec3Dot(&psGizmo->asAxes[2], &psView->sForward)))
	{
		return TRANSFORM_GIZMO_Y | TRANSFORM_GIZMO_Z;
	}
	return TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransformTool::Drag(CSculptPage* pcPage, SInt32Vec2* psPointer)
{
	SRenderLinesView	sView;

	if (!pcPage->GetView()->GetDraw()->GetLinesView(&sView))
	{
		return;
	}
	if (meKind == TG_Move)
	{
		if (!msDrag.Move(&sView, psPointer->x, psPointer->y, &msAmount.sAmount))
		{
			return;
		}
	}
	else if (meKind == TG_Rotate)
	{
		msDrag.Turn(&sView, psPointer->x, psPointer->y, &msAmount.sAmount, &msAmount.fRadians);
		msAmount.iAxis = (msDrag.iHandle == TRANSFORM_GIZMO_X) ? 0 : ((msDrag.iHandle == TRANSFORM_GIZMO_Y) ? 1 : ((msDrag.iHandle == TRANSFORM_GIZMO_Z) ? 2 : -1));
	}
	else
	{
		msDrag.Scale(psPointer->x, psPointer->y, &msAmount.sAmount);
	}
	mpTransform->Apply(pcPage, &msAmount);
}


//////////////////////////////////////////////////////////////////////////
//
// Clones still to be asked about are dropped too.  A drag is given up: the
// button is still down, but what it does until it's up is nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptTransformTool::Cancel(CSculptPage* pcPage)
{
	Ptr<CSculptTransform>	pTransform;

	pTransform = mpTransform;
	mpTransform = NULL;
	mbGivenUp = mbGivenUp || pTransform.IsNotNull();
	if (pcPage->DropClones())
	{
		return true;
	}
	if (pTransform.IsNull())
	{
		return false;
	}
	pTransform->Restore(pcPage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptTransformTool::HandleAt(CSculptPage* pcPage, SInt32Vec2* psPointer)
{
	STransformGizmo		sGizmo;
	SRenderLinesView	sView;

	if (!pcPage->GetGizmo(meKind, &sGizmo) || !pcPage->GetView()->GetDraw()->GetLinesView(&sView))
	{
		return TRANSFORM_GIZMO_NONE;
	}
	return sGizmo.HandleAt(&sView, psPointer->x, psPointer->y);
}


void CSculptTransformTool::SetHot(CSculptPage* pcPage, int32 iHandle)
{
	if (iHandle != miHot)
	{
		miHot = iHandle;
		pcPage->GetView()->GetDraw()->LinesChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While it's dragged the gizmo goes with what it moves and otherwise stays
// where it was, as the middle of a box round things that turn isn't still.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTransformTool::AddLines(CSculptPage* pcPage, CRenderLines* pcLines, SRenderLinesView* psView, bool bActive)
{
	STransformGizmo		sGizmo;

	CSculptSelectTool::AddLines(pcPage, pcLines, psView, bActive);
	if (!pcPage->GetGizmo(meKind, &sGizmo))
	{
		return;
	}
	if (mpTransform.IsNotNull())
	{
		sGizmo.sCentre = msDrag.sGizmo.sCentre;
		if (meKind == TG_Move)
		{
			sGizmo.sCentre = sGizmo.sCentre + msDrag.sGizmo.asAxes[0] * msAmount.sAmount.x + msDrag.sGizmo.asAxes[1] * msAmount.sAmount.y + msDrag.sGizmo.asAxes[2] * msAmount.sAmount.z;
		}
	}
	sGizmo.AddLines(pcLines, psView, miHot);
}


const char* CSculptTransformTool::GetPrompt(void)
{
	static const char*	aszPrompts[] =
	{
		"Drag moves, with Shift clones; click selects.",
		"Drag turns, with Shift clones; click selects.",
		"Drag scales, with Shift clones; click selects.",
	};

	if (mpTransform.IsNotNull())
	{
		return "Let go to leave it so; right click puts it back.";
	}
	return mbDragging ? CSculptSelectTool::GetPrompt() : aszPrompts[meKind];
}


bool CSculptTransformTool::IsPartWay(void) { return mbDragging || mpTransform.IsNotNull(); }

