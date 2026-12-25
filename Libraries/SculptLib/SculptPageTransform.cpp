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
#include "SculptCreateTool.h"
#include "SculptPage.h"


//CSculptPage's functions for the tools, and moving, turning and scaling with them.


#define SCULPT_LEAST_PERCENT	0.01f	//The least an object can be scaled to by a number: at 0 it would be flat, with no way back.


//////////////////////////////////////////////////////////////////////////
//
// The left button did something in the view: what, is for the tool.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::LeftButton(CSceneView* pcView)
{
	Ptr<CSculptTool>	pTool;

	pTool = mpTool;  //Held, as what it does may end it.
	pTool->Left(this, pcView->GetLeft());
	TellHover();  //It may be at a step that wants it.
	ShowPrompt();
}


//////////////////////////////////////////////////////////////////////////
//
// pTool is what the left button does from now, NULL for selecting.  The
// one there was is let go of with whatever it was in the middle of.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetTool(Ptr<CSculptTool> pTool)
{
	CSculptCreateTool*	pcCreate;

	mpTool->Cancel(this);
	mpTool = pTool.IsNotNull() ? pTool : Ptr<CSculptTool>(OLMalloc<CSculptSelectTool>(Lifetime()));
	TellHover();
	mpModify->ShowTool();
	mpCreate->GetScatterButton()->SetHighlighted(IsPicking(SPK_Scatter));
	mpStatusBar->Changed();
	pcCreate = dynamic_cast<CSculptCreateTool*>(&mpTool);
	mpCreate->SetHighlighted((pcCreate != NULL) ? pcCreate->GetKind() : SCULPT_NO_KIND);
	mpViews->LinesChanged();
	KeysChanged();
}


Ptr<CSculptTool> CSculptPage::GetTool(void) const { return mpTool; }


//////////////////////////////////////////////////////////////////////////
//
// The tool is told of the pointer's movements in the active view alone, if
// it wants to be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::TellHover(void)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mpViews->GetView(i)->SetHoverTold((i == mpViews->GetActiveIndex()) && mpTool->WantsHover());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another view is the active one: what the tool was part way through in
// the one that was, a cylinder yet to be given its height, is dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ViewActivated(void)
{
	mpTool->Cancel(this);
	TellHover();
	mpViews->LinesChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A right click in the view is for the tool, or with nothing for it to do
// opens the view's menu (AddViewMenus).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RightClicked(CSceneView* pcView)
{
	if (!EndTool())
	{
		pcView->OpenMenu();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the tool is part way through is dropped, or with nothing part way it's
// back to selecting.  False if it's a tool that stays, with nothing to drop.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::EndTool(void)
{
	if (mpTool->Cancel(this))
	{
		return true;
	}
	if (mpTool->Stays())
	{
		return false;
	}
	SetTool(NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's four: Select Object, and Select and Move, Rotate and Scale.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectCommand(void) { SetTool(NULL); }
void CSculptPage::MoveCommand(void) { SetTool(OLMalloc<CSculptTransformTool>(Lifetime(), TG_Move)); }
void CSculptPage::RotateCommand(void) { SetTool(OLMalloc<CSculptTransformTool>(Lifetime(), TG_Rotate)); }
void CSculptPage::ScaleCommand(void) { SetTool(OLMalloc<CSculptTransformTool>(Lifetime(), TG_Scale)); }
bool CSculptPage::IsMoving(void) { return IsTransforming(TG_Move); }
bool CSculptPage::IsRotating(void) { return IsTransforming(TG_Rotate); }
bool CSculptPage::IsScaling(void) { return IsTransforming(TG_Scale); }


bool CSculptPage::IsSelecting(void)
{
	return (dynamic_cast<CSculptSelectTool*>(&mpTool) != NULL) && (dynamic_cast<CSculptTransformTool*>(&mpTool) == NULL);
}


bool CSculptPage::IsTransforming(ETransformGizmo eKind)
{
	CSculptTransformTool*	pcTool;

	pcTool = dynamic_cast<CSculptTransformTool*>(&mpTool);
	return (pcTool != NULL) && (pcTool->GetKind() == eKind);
}


//////////////////////////////////////////////////////////////////////////
//
// What the transform tools and the status bar's numbers go along, and what
// they turn and scale about.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetTransformAxes(ESculptAxes eAxes)
{
	mpTool->Cancel(this);
	meAxes = eAxes;
	TransformSettingsChanged();
}


void CSculptPage::SetTransformCentre(ESculptCentre eCentre)
{
	mpTool->Cancel(this);
	if (mpSelection->NumObjects() > 1)
	{
		meCentreOfSeveral = eCentre;
	}
	else
	{
		meCentreOfOne = eCentre;
	}
	TransformSettingsChanged();
}


void CSculptPage::TransformSettingsChanged(void)
{
	mpStatusBar->Changed();
	mpViews->LinesChanged();
}


ESculptAxes CSculptPage::GetTransformAxes(void) const { return meAxes; }
ESculptCentre CSculptPage::GetTransformCentre(void) { return (mpSelection->NumObjects() > 1) ? meCentreOfSeveral : meCentreOfOne; }


//////////////////////////////////////////////////////////////////////////
//
// Max's Affect Pivot Only: the transform tools and the numbers move and
// turn the selected objects' pivots, and the objects stay.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetPivotOnly(bool bPivotOnly)
{
	if (mbPivotOnly == bPivotOnly)
	{
		return;
	}
	mpTool->Cancel(this);
	mbPivotOnly = bPivotOnly;
	mpHierarchy->GetPivotOnlyButton()->SetHighlighted(bPivotOnly);
	TransformSettingsChanged();
	ShowPrompt();
}


bool CSculptPage::IsPivotOnly(void) const { return mbPivotOnly; }
void CSculptPage::PivotOnlyClicked(void) { SetPivotOnly(!mbPivotOnly); }


//////////////////////////////////////////////////////////////////////////
//
// The selected objects' pivots are put back at their objects' own middles,
// unturned.  A step, if any wasn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ResetPivot(void)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	SSculptPlace			sBefore;
	SSculptPlace			sAfter;
	size					i;

	mpTool->Cancel(this);
	pEdit = OLMalloc<CSculptPlaceEdit>(Lifetime());
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		sBefore.Get(&mpSelection->GetObjectAt(i));
		sAfter = sBefore;
		sAfter.sPivotPosition.Zero();
		sAfter.sPivotRotation.Zero();
		if (!sAfter.IsSame(&sBefore))
		{
			pEdit->Add(mpSelection->GetObjectAt(i), &sBefore, &sAfter);
		}
	}
	if (pEdit->mapObjects.NumElements() > 0)
	{
		PlaceObjects(pEdit, "Reset Pivot");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing seen of what's selected to have a middle, each is turned
// about its own pivot.  A pivot is always turned about itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DescribeTransform(SSculptTransformBy* psBy)
{
	SFloat32Bounds	sBounds;

	psBy->eAxes = meAxes;
	psBy->eCentre = mbPivotOnly ? SC_Pivot : GetTransformCentre();
	psBy->bPivot = mbPivotOnly;
	psBy->sMiddle.Zero();
	if (psBy->eCentre == SC_Selection)
	{
		if (mpBuilder->GetSelectedBounds(&sBounds))
		{
			sBounds.GetCenter(&psBy->sMiddle);
		}
		else
		{
			psBy->eCentre = SC_Pivot;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The gizmo of what's selected: at the selection's middle, or the pivot of
// the object selected last of those that are moved.  False for none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::GetGizmo(ETransformGizmo eKind, STransformGizmo* psGizmo)
{
	SSculptTransformBy	sBy;
	SSculptMoved		sLast;

	if (!HasSelection())
	{
		return false;
	}
	DescribeTransform(&sBy);
	sLast.Describe(&CSculptTransform::FindLastMoved(mpSelection, mbPivotOnly), mbPivotOnly);
	psGizmo->Init(eKind, (sBy.eCentre == SC_Selection) ? &sBy.sMiddle : &sLast.sPivot);
	if (meAxes == SA_Local)
	{
		sLast.GetAxes(psGizmo->asAxes);
	}
	return true;
}


//What moves, turns and scales what's selected, by the page's settings: it moves nothing until it's told to.
Ptr<CSculptTransform> CSculptPage::MakeTransform(void)
{
	SSculptTransformBy	sBy;

	DescribeTransform(&sBy);
	return OLMalloc<CSculptTransform>(Lifetime(), mpSelection, &sBy);
}


//////////////////////////////////////////////////////////////////////////
//
// What pTransform did is a step; false for nothing.  A setting's merges
// with the one before (CSculptHistory::SettingHandled).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::KeepTransform(Ptr<CSculptTransform> pTransform, const char* szName, bool bSetting)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	Ptr<CSculptStep>		pStep;

	pEdit = pTransform->MakeEdit();
	if (pEdit.IsNull())
	{
		return false;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), szName, bSetting);
	pStep->Add(pEdit);
	mpHistory->Add(pStep);
	AskForMoved();
	mpHistory->SettingHandled();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The status bar's numbers, of the kind the tool says: a position, degrees
// or percent.  Along an object's own axes where it is and how it's turned
// are 0, and what's set is how much further it goes (AreNumbersFurther).
// False, and 0s, with nothing selected.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::GetTransformNumbers(SFloat32Vec3* psNumbers)
{
	SSculptMoved	sLast;
	ETransformGizmo	eKind;

	psNumbers->Zero();
	if (!HasSelection())
	{
		return false;
	}
	if (AreNumbersFurther())
	{
		return true;
	}
	eKind = mpTool->GetNumbers();
	sLast.Describe(&CSculptTransform::FindLastMoved(mpSelection, mbPivotOnly), mbPivotOnly);
	sLast.GetNumbers(eKind, psNumbers);
	if (eKind == TG_Rotate)
	{
		*psNumbers *= 180.0f / N_PI;
	}
	else if (eKind == TG_Scale)
	{
		*psNumbers *= 100.0f;
	}
	return true;
}


void CSculptPage::SetTransformNumber(int32 iAxis, float32 fNumber)
{
	Ptr<CSculptTransform>	pTransform;
	SFloat32Vec3			sFurther;
	ETransformGizmo			eKind;

	if (!HasSelection())
	{
		return;
	}
	mpTool->Cancel(this);
	pTransform = MakeTransform();
	sFurther.Zero();
	eKind = mpTool->GetNumbers();
	switch (eKind)
	{
	case TG_Rotate:
		if (AreNumbersFurther())
		{
			pTransform->Turn(this, iAxis, NULL, Deg2Rad(fNumber));
		}
		else
		{
			pTransform->SetRotation(this, iAxis, Deg2Rad(fNumber));
		}
		break;

	case TG_Scale:
		pTransform->SetScale(this, iAxis, (fabsf(fNumber) < SCULPT_LEAST_PERCENT) ? SCULPT_LEAST_PERCENT / 100.0f : fNumber / 100.0f);
		break;

	default:
		if (AreNumbersFurther())
		{
			(&sFurther.x)[iAxis] = fNumber;
			pTransform->Move(this, &sFurther);
		}
		else
		{
			pTransform->SetPosition(this, iAxis, fNumber);
		}
		break;
	}
	KeepTransform(pTransform, SculptTransformName(eKind, mbPivotOnly), true);
}


bool CSculptPage::AreNumbersFurther(void) { return (meAxes == SA_Local) && (mpTool->GetNumbers() != TG_Scale); }


//////////////////////////////////////////////////////////////////////////
//
// The current object, or its base, is another: a tool that can't be used
// on it is ended.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::EndUnusableTool(void)
{
	if (!mpTool->CanBeUsed(this))
	{
		SetTool(NULL);
	}
}


bool CSculptPage::IsToolPartWay(void) { return mpTool->IsPartWay(); }

