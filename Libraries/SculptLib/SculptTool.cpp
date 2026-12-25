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
#include "SceneViewLib/SceneGuides.h"
#include "SculptPage.h"
#include "SculptTool.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTool::Init(void)
{
	PreInit();
	PostInit();
}


void CSculptTool::Class(void)
{
	Transient();
}


void CSculptTool::Free(void) {}
void CSculptTool::AddLines(CSculptPage* pcPage, CRenderLines* pcLines, SRenderLinesView* psView, bool bActive) {}
bool CSculptTool::CanBeUsed(CSculptPage* pcPage) { return true; }
bool CSculptTool::Cancel(CSculptPage* pcPage) { return false; }
bool CSculptTool::IsPartWay(void) { return false; }
bool CSculptTool::Stays(void) { return false; }
bool CSculptTool::WantsHover(void) { return false; }
ETransformGizmo CSculptTool::GetNumbers(void) { return TG_Move; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelectTool::Init(void)
{
	PreInit();
	CSculptTool::Init();
	msFrom.Init(0, 0);
	msTo.Init(0, 0);
	mbDragging = false;
	PostInit();
}


void CSculptSelectTool::Class(void)
{
	CSculptTool::Class();
	U_2Int32(msFrom);
	U_2Int32(msTo);
	U_Bool(mbDragging);
}


void CSculptSelectTool::Free(void) { CSculptTool::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// The rectangle is drawn from the first movement that's a drag until the
// button is let go, when what it meets is selected, or the drag is
// cancelled.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelectTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	msFrom = psLeft->sPressed;
	msTo = psLeft->sPointer;
	mbDragging = psLeft->bDragged && (psLeft->ePhase == SVL_Moved);
	if (psLeft->bDragged)
	{
		pcPage->GetView()->GetDraw()->LinesChanged();
	}
	if (psLeft->ePhase == SVL_Released)
	{
		if (psLeft->bDragged)
		{
			pcPage->SelectInside(&msFrom, &msTo, psLeft->bControl, psLeft->bAlt);
		}
		else
		{
			pcPage->SelectAt(msFrom.x, msFrom.y, psLeft->bControl, psLeft->bAlt);
		}
	}
}


void CSculptSelectTool::AddLines(CSculptPage* pcPage, CRenderLines* pcLines, SRenderLinesView* psView, bool bActive)
{
	if (mbDragging && bActive)
	{
		MakePictureRectangle(pcLines, psView, &msFrom, &msTo, Set32BitColour((uint8)255, (uint8)255, (uint8)255));
	}
}


bool CSculptSelectTool::IsPartWay(void) { return mbDragging; }
bool CSculptSelectTool::Stays(void) { return true; }


const char* CSculptSelectTool::GetPrompt(void)
{
	return mbDragging ? "Let go to select what the rectangle meets, with Control to add it, with Alt to remove it; right click gives it up." : "Click or drag selects, with Control adds, with Alt removes.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOperandTool::Init(void)
{
	PreInit();
	CSculptTool::Init();
	PostInit();
}


void CSculptOperandTool::Class(void) { CSculptTool::Class(); }
void CSculptOperandTool::Free(void) { CSculptTool::Free(); }


void CSculptOperandTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	if ((psLeft->ePhase == SVL_Released) && !psLeft->bDragged)
	{
		pcPage->AddOperandAt(psLeft->sPressed.x, psLeft->sPressed.y);
	}
}


bool CSculptOperandTool::CanBeUsed(CSculptPage* pcPage) { return pcPage->FindCompound(pcPage->GetCurrent()).IsNotNull(); }
const char* CSculptOperandTool::GetPrompt(void) { return "Click an object to make it an operand; right click ends."; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSurroundingTool::Init(void)
{
	PreInit();
	CSculptTool::Init();
	PostInit();
}


void CSculptSurroundingTool::Class(void) { CSculptTool::Class(); }
void CSculptSurroundingTool::Free(void) { CSculptTool::Free(); }


void CSculptSurroundingTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	if ((psLeft->ePhase == SVL_Released) && !psLeft->bDragged)
	{
		pcPage->AddSurroundingAt(psLeft->sPressed.x, psLeft->sPressed.y);
	}
}


bool CSculptSurroundingTool::CanBeUsed(CSculptPage* pcPage) { return pcPage->GetCurrent().IsNotNull() && pcPage->GetCurrent()->mpObject->mpBase->UsesSurroundings(); }
const char* CSculptSurroundingTool::GetPrompt(void) { return "Click an object to have the plant grow by it; right click ends."; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptScatterTool::Init(ESculptScatterPick ePick)
{
	PreInit();
	CSculptTool::Init();
	mePick = ePick;
	PostInit();
}


void CSculptScatterTool::Class(void)
{
	CSculptTool::Class();
	U_Enum(mePick);
}


void CSculptScatterTool::Free(void) { CSculptTool::Free(); }
ESculptScatterPick CSculptScatterTool::GetPick(void) const { return mePick; }


void CSculptScatterTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	if ((psLeft->ePhase == SVL_Released) && !psLeft->bDragged)
	{
		pcPage->PickScatterAt(mePick, psLeft->sPressed.x, psLeft->sPressed.y);
	}
}


bool CSculptScatterTool::CanBeUsed(CSculptPage* pcPage)
{
	return pcPage->GetCurrent().IsNotNull() && ((mePick == SCP_Make) || pcPage->GetCurrent()->mpObject->mpBase->MakesCopies());
}


const char* CSculptScatterTool::GetPrompt(void)
{
	return (mePick == SCP_Copied) ? "Click an object to have copies of it scattered too; right click ends." : "Click the object to scatter the copies over; right click ends.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptAlignTool::Init(CSculptPage* pcPage)
{
	PreInit();
	CSculptTool::Init();
	mpcPage = pcPage;
	PostInit();
}


void CSculptAlignTool::Class(void)
{
	CSculptTool::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpTarget);
}


void CSculptAlignTool::Free(void) { CSculptTool::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// The question is posted, as a dialog can't be shown from input.
//
//////////////////////////////////////////////////////////////////////////
void CSculptAlignTool::Left(CSculptPage* pcPage, SSceneViewLeft* psLeft)
{
	Ptr<CSculptInstance>	pTarget;

	if ((psLeft->ePhase != SVL_Released) || psLeft->bDragged)
	{
		return;
	}
	pTarget = pcPage->PickObject(psLeft->sPressed.x, psLeft->sPressed.y);
	if (pTarget.IsNotNull() && pcPage->CanAlignWith(pTarget))
	{
		Cancel(pcPage);
		mpTarget = pTarget;
		pcPage->GetWindow()->Post(this, &CSculptAlignTool::Ask);
	}
}


bool CSculptAlignTool::CanBeUsed(CSculptPage* pcPage) { return pcPage->GetSelection()->NumObjects() > 0; }


//What it's yet to ask about is let go of.
bool CSculptAlignTool::Cancel(CSculptPage* pcPage)
{
	if (mpTarget.IsNull())
	{
		return false;
	}
	pcPage->GetWindow()->CancelPosted(this);
	mpTarget = NULL;
	return true;
}


bool CSculptAlignTool::IsPartWay(void) { return mpTarget.IsNotNull(); }


void CSculptAlignTool::Ask(void)
{
	Ptr<CSculptInstance>	pTarget;

	pTarget = mpTarget;
	mpTarget = NULL;
	if (pTarget.IsNotNull())
	{
		mpcPage->AskToAlign(pTarget);
	}
}


const char* CSculptAlignTool::GetPrompt(void) { return "Click the object to align with; right click ends."; }
