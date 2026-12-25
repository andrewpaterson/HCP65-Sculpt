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
#include "SculptPage.h"


//CSculptPage's functions for doing, undoing and redoing a step: the Apply functions change the scene and what's drawn, and record nothing.


//////////////////////////////////////////////////////////////////////////
//
// pStep done, and added to the history: its edits made, first to last,
// through the Apply functions, and what they changed asked for together,
// as an undo's is.  A setting's step is timed from now, once shown
// (CSculptHistory::SettingHandled).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Do(Ptr<CSculptStep> pStep)
{
	BeginApplying();
	pStep->Redo(this);
	mpHistory->Add(pStep);
	Applied(true);
	mpHistory->SettingHandled();
}


//////////////////////////////////////////////////////////////////////////
//
// A step of the one edit, done.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DoEdit(const char* szName, Ptr<CSculptEdit> pEdit, bool bSetting)
{
	Ptr<CSculptStep>	pStep;

	pStep = OLMalloc<CSculptStep>(Lifetime(), szName, bSetting);
	pStep->Add(pEdit);
	Do(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's CSculptObject's base is pBase: a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetBase(Ptr<CSculptInstance> pObject, Ptr<CSculptBase> pBase, const char* szStep, bool bSetting)
{
	DoEdit(szStep, OLMalloc<CSculptBaseEdit>(Lifetime(), pObject->mpObject, pBase), bSetting);
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Undo and Redo, and with bStep its Undo Step and Redo Step
// (CSculptHistory).  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Undo(bool bStep)
{
	mpTool->Cancel(this);
	BeginApplying();
	return Applied(mpHistory->Undo(this, bStep));
}


bool CSculptPage::Redo(bool bStep)
{
	mpTool->Cancel(this);
	BeginApplying();
	return Applied(mpHistory->Redo(this, bStep));
}


//////////////////////////////////////////////////////////////////////////
//
// A step is done, undone or redone: what it changed is asked for, all together,
// and the Modify tab shows its stacks as they are.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Applied(bool bDone)
{
	mpBuilder->MarkMoved();
	EndApplying();
	ShowModifyRows();
	return bDone;
}


//////////////////////////////////////////////////////////////////////////
//
// Between these two the Apply functions only mark what they change, and at
// the end it's shown and asked for all together.  One pair may be inside
// another: the outermost's end asks.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::BeginApplying(void) { miApplying++; }


void CSculptPage::EndApplying(void)
{
	miApplying--;
	if ((miApplying == 0) && mbStacksApplied)
	{
		mbStacksApplied = false;
		mpModify->GetStack()->StacksChanged();
	}
	BakeMarked();
}


//////////////////////////////////////////////////////////////////////////
//
// What the baker has been told changed is baked again: now, or at the end of
// the step that's being done, undone or redone, with all else it changes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::BakeMarked(void)
{
	if (miApplying == 0)
	{
		mpBaker->BakeMarked(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window's undo and redo commands (Control+Z and Control+Shift+Z: a
// chord's key isn't given as a key, only as its command).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::UndoCommand(void) { Undo(); }
void CSculptPage::RedoCommand(void) { Redo(); }
void CSculptPage::UndoStepCommand(void) { Undo(true); }
void CSculptPage::RedoStepCommand(void) { Redo(true); }
bool CSculptPage::CanUndo(void) { return mpHistory->CanUndo(); }
bool CSculptPage::CanRedo(void) { return mpHistory->CanRedo(); }
bool CSculptPage::CanUndoStep(void) { return mpHistory->CanUndo(true); }
bool CSculptPage::CanRedoStep(void) { return mpHistory->CanRedo(true); }
Ptr<CSculptHistory> CSculptPage::GetHistory(void) const { return mpHistory; }


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's graph is a copy of pGraph, which the history holds, the
// node editor showing it if it's the current object's material, and
// every CSculptObject of it is made again.  Not a step: an undo or a
// redo of one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyGraph(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pGraph)
{
	pMaterial->mpGraph = pGraph->Copy(pMaterial->Lifetime());  //Persistent, as the graph it replaces.
	mpHistory->SetKept(pMaterial, pGraph);
	if (pMaterial == mpMaterial)
	{
		mpNodes->ShowGraph(pMaterial->mpGraph);
	}
	RebakeMaterial(pMaterial);
}


//////////////////////////////////////////////////////////////////////////
//
// Its name, its image's size and 2-Sided are pProperties'.  What it's on is
// made again if either of the last two is another.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyMaterial(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptMaterialProperties> pProperties)
{
	bool	bAnother;
	bool	bNamed;

	bNamed = !pMaterial->mszName.Equals(pProperties->mszName);
	bAnother = !pProperties->IsImageAs(pMaterial);
	pMaterial->mszName.Set(pProperties->mszName.Text());
	pProperties->GiveImage(pMaterial);
	if (pMaterial == mpMaterial)
	{
		mpNodes->ShowImageSize(pMaterial->mfTexelsPerUnit, pMaterial->miLargestImage);
		mpNodes->ShowTwoSided(pMaterial->mbTwoSided);
		mpMaterialForm->ShowName(pMaterial);
	}
	if (bNamed)
	{
		mpMaterialList->Changed(true);
	}
	if (bAnother)
	{
		RebakeMaterial(pMaterial);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial put in the scene's list at uiIndex.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyMaterialAdd(Ptr<CSculptMaterial> pMaterial, size uiIndex)
{
	if (uiIndex >= mpScene->NumMaterials())
	{
		mpScene->mpMaterials->Add(pMaterial);
	}
	else
	{
		mpScene->mpMaterials->Insert(uiIndex, pMaterial);
	}
	mpMaterialList->Changed(true);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial taken out of the scene's list; the objects that had it are its
// step's to take it off first.  If it was shown, the current object's is.
// Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyMaterialRemove(Ptr<CSculptMaterial> pMaterial)
{
	mpScene->mpMaterials->RemoveAt(mpScene->FindMaterial(pMaterial));
	mpMaterialList->Changed(true);
	if (pMaterial == mpMaterial)
	{
		ChooseMaterial(Ptr<CSculptMaterial>());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject has pMaterial in iSlot, or none for NULL: it's made again, baked
// with it or in its instances' colours.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyAssign(Ptr<CSculptObject> pObject, int32 iSlot, Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptBuilt>	pBuilt;

	pObject->SetMaterial(iSlot, pMaterial);
	mpBuilder->MaterialGiven(pObject);
	if (pObject == GetCurrentObject())
	{
		ShowCurrentMaterial();
	}
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (pBuilt.IsNotNull())
	{
		RebakeBuilt(pBuilt);
	}
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// Everything pMaterial is on is baked again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RebakeMaterial(Ptr<CSculptMaterial> pMaterial)
{
	mpBaker->MarkMaterial(pMaterial);
	BakeMarked();
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's modifiers are pModifiers, which the Modify tab shows if it's
// a selected object's, and it's made again.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyModifiers(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pModifiers)
{
	Ptr<CSculptBuilt>	pBuilt;

	pObject->mpModifiers = pModifiers;
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (pBuilt.IsNotNull())
	{
		ShowModifiers(pBuilt);
		RebakeBuilt(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's base is pBase, which the panel's Shape says if it's the
// current object's, and it's made again.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyBase(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pBase)
{
	Ptr<CSculptBuilt>	pBuilt;
	bool				bEditor;
	bool				bCompound;

	bCompound = (dynamic_cast<CSculptCompoundBase*>(&pObject->mpBase) != NULL) || (dynamic_cast<CSculptCompoundBase*>(&pBase) != NULL);  //A compound collapsed is one no longer.
	pObject->mpBase = pBase;
	if (mpBuilder->FindOperands(pObject))
	{
		mpBuilder->SetSelected(mpSelection);
	}
	if (bCompound)
	{
		mpExplorer->Changed(true);
		mpViews->LinesChanged();
		mpModify->ShowOperand();
	}
	bEditor = mpBuilder->GiveBase(pObject);
	mpBuilder->MaterialGiven(pObject);  //It may have other slots.
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (bEditor && pBuilt->mbModified)
	{
		ShowStacksApplied();
	}
	if (pObject == GetCurrentObject())
	{
		ShowCurrentMaterial();
		ShowDisplaced();
		ShowMade();
		EndUnusableTool();
	}
	if (pBuilt.IsNotNull())
	{
		RebakeBuilt(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where pObject is, from its parent, and its pivot.  Drawn there, its
// children with it; an operand's compound is made again.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyPlace(Ptr<CSculptInstance> pObject, SSculptPlace* psPlace)
{
	Ptr<CSculptBuilt>	pCompound;

	psPlace->Set(&pObject);
	pCompound = CSculptCompoundBase::IsOperand(&pObject) ? mpBuilder->FindBuilt(pObject->mpParent->mpObject) : Ptr<CSculptBuilt>();
	if (pCompound.IsNotNull())
	{
		RebakeBuilt(pCompound);
	}
	mpBuilder->Placed(pObject);
	mpViews->GetViewed()->SceneChanged(NULL);
	mpStatusBar->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Several, and what they change is asked for together: a drag of a
// thousand operands makes their compound once.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyPlaces(CArray<CSculptInstance>* papObjects, CArraySculptPlaces* pasPlaces)
{
	size	i;

	BeginApplying();
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		ApplyPlace(papObjects->Get(i), pasPlaces->Get(i));
	}
	EndApplying();
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's name, parent and flags are pProperties'.  A hidden object
// isn't drawn.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyProperties(Ptr<CSculptInstance> pObject, Ptr<CSculptProperties> pProperties)
{
	bool	bColour;

	bColour = (pObject->muiColour != pProperties->muiColour);
	pProperties->Give(pObject);
	if (bColour)
	{
		mpBuilder->ColourChanged(pObject);
	}
	mpBuilder->Placed(pObject);
	mpBuilder->FlagsChanged(pObject);
	if (pObject == mpCurrent)
	{
		ShowNames();
	}
	mpExplorer->Changed(true);
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject put in the scene's list at uiIndex, and drawn once made: the
// queue is asked for its CSculptObject if no other object has it yet.
// Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyAdd(Ptr<CSculptInstance> pObject, size uiIndex)
{
	if (uiIndex >= mpScene->NumObjects())
	{
		mpScene->mpObjects->Add(pObject);
	}
	else
	{
		mpScene->mpObjects->Insert(uiIndex, pObject);
	}
	mpExplorer->Changed(true);
	DrawObject(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DrawObject(Ptr<CSculptInstance> pObject, Ptr<CSculptObject> pLike)
{
	Ptr<CSculptBuilt>	pBuilt;

	mpBuilder->Added(pObject);
	pBuilt = mpBuilder->FindBuilt(pObject->mpObject);
	if (pBuilt.IsNotNull() && (pBuilt->muiAsked == 0) && (pLike.IsNull() || !mpBuilder->TakeMade(pBuilt, pLike)))
	{
		RebakeBuilt(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of papInstances is of the CSculptObject beside it in papObjects.
// What's made for the one it was of is its new one's too, as one is a copy
// of the other that nothing has changed since.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyObjects(CArray<CSculptInstance>* papInstances, CArray<CSculptObject>* papObjects)
{
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptObject>		pWas;
	Ptr<CSculptBuilt>		pBuilt;
	size					i;

	for (i = 0; i < papInstances->NumElements(); i++)
	{
		pInstance = papInstances->Get(i);
		pWas = pInstance->mpObject;
		pInstance->mpObject = papObjects->Get(i);
		mpBuilder->ObjectGiven(pInstance);
		pBuilt = mpBuilder->FindBuilt(pInstance->mpObject);
		if (pBuilt.IsNotNull() && (pBuilt->muiAsked == 0) && !mpBuilder->TakeMade(pBuilt, pWas))
		{
			RebakeBuilt(pBuilt);
		}
	}
	ShowCurrent(mpCurrent);
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject taken out of the scene, and out of what's drawn; its
// CSculptObject goes from the builder if no other object has it.  Its
// children are its step's to move first, and it's its step's to have it
// selected no more.  Nothing for one not in the scene.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyRemove(Ptr<CSculptInstance> pObject)
{
	if (!mpScene->mpObjects->Remove(pObject))
	{
		return;
	}
	mpExplorer->Changed(true);
	mpBuilder->Removed(pObject);
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt is made again (BakeMarked).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RebakeBuilt(Ptr<CSculptBuilt> pBuilt)
{
	mpBaker->Mark(pBuilt);
	BakeMarked();
}

