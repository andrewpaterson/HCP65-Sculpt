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
#include "SupportLib/Instance.h"
#include "SculptPage.h"


//CSculptPage's functions for what's selected, and what can be.


//////////////////////////////////////////////////////////////////////////
//
// Only pObject is selected, or nothing for NULL, and it's the current
// object.  Not a step: what a scene is shown with.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetCurrent(Ptr<CSculptInstance> pObject)
{
	mpSelection = OLMalloc<CSculptSelection>(Lifetime(), pObject);
	ShowSelection();
	ShowCurrent(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
// pSelection is what's selected, and its last object the current one.
// Not a step: a step's doing, undoing or redoing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplySelection(Ptr<CSculptSelection> pSelection)
{
	mpSelection = pSelection;
	ShowSelection();
	ShowCurrent(mpSelection->GetLast());
}


//////////////////////////////////////////////////////////////////////////
//
// pSelection is what's selected now, as a step that only selects.  False,
// and no step, if that's what was.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Select(Ptr<CSculptSelection> pSelection)
{
	Ptr<CSculptStep>	pStep;

	if (mpSelection->IsSame(pSelection))
	{
		return false;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Select", false, true);
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pSelection));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every object that can be selected is, or none, or those that weren't
// (Edit's Select All, Select None and Select Invert, as Max's).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectAll(void) { SelectAllBut(Ptr<CSculptSelection>()); }
void CSculptPage::SelectNone(void) { Select(OLMalloc<CSculptSelection>(Lifetime())); }
void CSculptPage::SelectInvert(void) { SelectAllBut(mpSelection); }


//////////////////////////////////////////////////////////////////////////
//
// Every object that can be selected is, but those of pBut (NULL for none).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectAllBut(Ptr<CSculptSelection> pBut)
{
	Ptr<CSculptSelection>	pSelection;
	Ptr<CSculptInstance>	pObject;
	size					i;

	pSelection = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		if (IsSelectable(pObject) && (pBut.IsNull() || !pBut->Has(pObject)))
		{
			pSelection->AddNew(pObject);
		}
	}
	Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// The view shows what's selected now.  With nothing, there's nothing for
// the lock to keep.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowSelection(void)
{
	mpBuilder->SetSelected(mpSelection);
	mpViews->LinesChanged();
	mpExplorer->Changed(false);
	mpStatusBar->Changed();
	if (!HasSelection())
	{
		mbLocked = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Selection Lock Toggle: while it's on, clicks and rectangles in
// the view select nothing else.  Edit's commands and undoing still do.
// It can't be put on with nothing selected.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetSelectionLocked(bool bLocked) { mbLocked = bLocked && HasSelection(); }
bool CSculptPage::IsSelectionLocked(void) { return mbLocked; }
void CSculptPage::LockCommand(void) { SetSelectionLocked(!mbLocked); }


//////////////////////////////////////////////////////////////////////////
//
// Max's Isolate Selection: everything but what's selected is hidden until
// the command is given again, or there's another scene.  It's how the
// scene is looked at, and not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::IsolateCommand(void)
{
	if (mpBuilder->IsIsolated())
	{
		mpBuilder->EndIsolate();
	}
	else if (!mpBuilder->Isolate())
	{
		return;
	}
	mpViews->GetViewed()->SceneChanged(NULL);
	mpBaker->Prioritise(true);
}


bool CSculptPage::IsIsolated(void) { return mpBuilder->IsIsolated(); }


//////////////////////////////////////////////////////////////////////////
//
// The left button was clicked at the view's x, y: the object there that
// may be selected is, alone, or nothing if there's none.  bAdd adds it to
// what's selected, or takes it out if it is, as Max's Control does;
// bRemove takes it out.  A click on nothing with either changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectAt(int32 x, int32 y, bool bAdd, bool bRemove)
{
	Ptr<CSculptSelection>	pSelection;
	Ptr<CSculptInstance>	pObject;

	if (mbLocked)
	{
		return;
	}
	pObject = PickObject(x, y, true);
	if (!bAdd && !bRemove)
	{
		pSelection = OLMalloc<CSculptSelection>(Lifetime());
		if (pObject.IsNotNull())
		{
			pSelection->AddNew(FindOperandAt(pObject, x, y));
		}
	}
	else
	{
		if (pObject.IsNull())
		{
			return;
		}
		pSelection = OLMalloc<CSculptSelection>(Lifetime(), mpSelection);
		if (!pSelection->Remove(pObject) && !bRemove)
		{
			pSelection->AddNew(pObject);
		}
	}
	Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// A rectangle was dragged from psFrom to psTo: the objects it meets that
// may be selected are, in the scene's order, alone, or added to what is
// selected, or taken out of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectInside(SInt32Vec2* psFrom, SInt32Vec2* psTo, bool bAdd, bool bRemove)
{
	SRenderLinesView			sView;
	CArray<CSculptInstance>		apInside;
	Ptr<CSculptSelection>		pInside;
	Ptr<CSculptSelection>		pSelection;
	Ptr<CSculptInstance>		pObject;
	size						i;

	if (mbLocked || !GetView()->GetDraw()->GetLinesView(&sView))
	{
		return;
	}
	apInside.Init();
	mpBuilder->FindInside(&apInside, &sView, psFrom, psTo);
	pSelection = (bAdd || bRemove) ? OLMalloc<CSculptSelection>(Lifetime(), mpSelection) : OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < apInside.NumElements(); i++)
	{
		pObject = apInside.Get(i);
		if (!IsSelectable(pObject))
		{
			continue;
		}
		if (bRemove)
		{
			pSelection->Remove(pObject);
		}
		else if (bAdd)
		{
			pSelection->Add(pObject);
		}
		else
		{
			pSelection->AddNew(pObject);
		}
	}
	apInside.Kill();
	Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// If any of pObjects is selected, pStep has it not be, before what else the step
// does: undone, it's selected again last.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddDeselect(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptSelection>	pAfter;
	bool					bChanged;
	size					i;

	pAfter = OLMalloc<CSculptSelection>(Lifetime(), mpSelection);
	bChanged = false;
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		bChanged |= pAfter->Remove(pObjects->GetObjectAt(i));
	}
	if (bChanged)
	{
		pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	}
}


bool CSculptPage::IsSelectable(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptPlaced>	pPlaced;

	if (pObject->mbHidden || pObject->mbFrozen)
	{
		return false;
	}
	if (!mpBuilder->IsIsolated())
	{
		return true;
	}
	pPlaced = mpBuilder->FindPlaced(pObject);
	return pPlaced.IsNotNull() && pPlaced->IsShown();
}
Ptr<CSculptSelection> CSculptPage::GetSelection(void) const { return mpSelection; }


//////////////////////////////////////////////////////////////////////////
//
// pObject is the current object: the Modify tab shows its stack and the
// other selected objects', the node editor its material's graph, moved to
// only if it's another, and the panel its shape; NULL, or an object with
// no material, leaves empty what there's none of.  Not a step, and
// nothing is baked: but if the tab showed only part of the stacks it had
// ("Show end result" off), they're made whole again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowCurrent(Ptr<CSculptInstance> pObject)
{
	bool	bOther;

	if ((mapModified.NumElements() > 0) && (mapModified.Get(0)->mpEditor->mcModifiers.GetShown() != MESH_MODIFIER_STACK_ALL))
	{
		mpModify->GetStack()->SetShowEndResult(true);
	}

	bOther = (mpCurrent != pObject);
	mpCurrent = pObject;
	if (mpMade != pObject)
	{
		mpMade = NULL;
	}
	ShowNames();
	ShowStacks();
	if (GetMeshEditor().IsNotNull())
	{
		ShowShapeInStack(GetShape());
	}
	ShowMade();
	EndUnusableTool();

	if (bOther && pObject.IsNotNull())
	{
		mbMaterialChosen = false;
	}
	ShowCurrentMaterial();
	ShowModifyRows();
	ShowStatus();
}


//What the current object shares; NULL if there's none.
Ptr<CSculptObject> CSculptPage::GetCurrentObject(void) { return mpCurrent.IsNull() ? Ptr<CSculptObject>() : mpCurrent->mpObject; }


//////////////////////////////////////////////////////////////////////////
//
// Whether each command has anything to act on: it's greyed if not.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::HasObjects(void) { return mpScene->NumObjects() > 0; }
bool CSculptPage::HasSelection(void) { return mpSelection->NumObjects() > 0; }
bool CSculptPage::HasHidden(void) { return HasFlag(SOF_Hidden); }
bool CSculptPage::HasFrozen(void) { return HasFlag(SOF_Frozen); }
bool CSculptPage::CanIsolate(void) { return HasSelection() || IsIsolated(); }


bool CSculptPage::HasFlag(ESculptObjectFlag eFlag)
{
	CArray<CSculptInstance>	apAll;
	bool					bHas;
	size					i;

	apAll.Init();
	mpScene->GetAll(&apAll);
	bHas = false;
	for (i = 0; !bHas && (i < apAll.NumElements()); i++)
	{
		bHas = (eFlag == SOF_Hidden) ? apAll.Get(i)->mbHidden : apAll.Get(i)->mbFrozen;
	}
	apAll.Kill();
	return bHas;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object that's drawn may not be selected (CScenePick::Pick),
// pvPage the page: a click goes through it to what's behind.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptPassOver(CInstanceMesh* pcInstanceMesh, void* pvPage)
{
	CSculptPage*			pcPage;
	Ptr<CSculptInstance>	pObject;

	pcPage = (CSculptPage*)pvPage;
	pObject = pcPage->GetBuilder()->FindObject(Ptr<CInstanceMesh>(pcInstanceMesh));
	return pObject.IsNull() || !pcPage->IsSelectable(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
// The object drawn at the view's point x, y (CSceneCanvasDraw::PickAt);
// NULL for none, or before the view has been drawn.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::PickObject(int32 x, int32 y, bool bSelectable)
{
	return mpBuilder->FindObject(GetView()->GetDraw()->PickAt(x, y, NULL, bSelectable ? SculptPassOver : NULL, this));
}


//////////////////////////////////////////////////////////////////////////
//
// The point of an object drawn at the view's x, y, and the way out of its
// face there.  Any object that's drawn, selectable or not.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::FindSurface(int32 x, int32 y, SFloat32Vec3* psPoint, SFloat32Vec3* psNormal)
{
	SScenePickHit	sHit;
	SFloat32Ray		sRay;

	if (GetView()->GetDraw()->PickAt(x, y, &sHit).IsNull() || !GetView()->GetDraw()->ScreenRay(x, y, &sRay) || !mpBuilder->FindFacing(&sHit, &sRay.sDirection, psNormal))
	{
		return false;
	}
	*psPoint = sHit.sPoint;
	return true;
}

