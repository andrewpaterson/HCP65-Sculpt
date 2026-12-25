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
#include "WindowLib/Window.h"
#include "SculptPage.h"


//CSculptPage's functions for cloning.


//////////////////////////////////////////////////////////////////////////
//
// Edit's Clone: the selected objects again, where they are.  Posted, as it
// shows a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CloneCommand(void)
{
	mpTool->Cancel(this);
	if (!HasSelection())
	{
		return;
	}
	MakeClones();
	AskForClones();
}


//////////////////////////////////////////////////////////////////////////
//
// Clones of what's selected are to be dragged: drawn where it is, and moved
// by what's returned.  They're drawn until they're kept or dropped.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptTransform> CSculptPage::BeginClones(void)
{
	MakeClones();
	return mpClones->Drag();
}


//////////////////////////////////////////////////////////////////////////
//
// Clones of what's selected, moved by the page's settings.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeClones(void)
{
	SSculptTransformBy	sBy;

	DescribeTransform(&sBy);
	mpClones = OLMalloc<CSculptClones>(Lifetime(), this, WithoutInner(mpSelection), &sBy);
}


bool CSculptPage::IsCloning(void) { return mpClones.IsNotNull(); }


//////////////////////////////////////////////////////////////////////////
//
// The drag of them has ended, psAmount from where it began.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ClonesDragged(SSculptTransformAmount* psAmount)
{
	mpClones->Dragged(psAmount);
	mpWindow->Post(&mpClones, &CSculptClones::Ask);
}


//////////////////////////////////////////////////////////////////////////
//
// False if nothing was being cloned.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DropClones(void)
{
	Ptr<CSculptClones>	pClones;

	if (mpClones.IsNull())
	{
		return false;
	}
	pClones = mpClones;
	mpClones = NULL;
	mpWindow->CancelPosted(&pClones);
	pClones->Drop();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Asks how they're to be cloned, and does it or drops them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AskForClones(void)
{
	SSculptCloneOptions	sOptions;
	bool				bOne;

	if (mpClones.IsNull())
	{
		return;
	}
	sOptions.Init();
	sOptions.bInstance = mbCloneInstances;
	sOptions.bCanInstance = CanInstance(mpClones->GetOf());
	bOne = (mpClones->GetOf()->NumObjects() == 1);
	if (bOne)
	{
		sOptions.szName.Kill();
		mpScene->NewNameLike(mpClones->GetOf()->GetLast()->mszName.Text(), false, &sOptions.szName);
	}
	if (AskCloneOptions(&sOptions, mpClones->IsDragged(), bOne))
	{
		KeepClones(&sOptions);
	}
	else
	{
		DropClones();
	}
	sOptions.Kill();
}


bool CSculptPage::AskCloneOptions(SSculptCloneOptions* psOptions, bool bCopies, bool bName)
{
	return AskSculptDialog(OTMalloc<CSculptCloneDialog>(mpWindow, mpsLook, psOptions, bCopies, bName), psOptions);
}


//////////////////////////////////////////////////////////////////////////
//
// One of them at least can be an instance: neither a compound nor an
// operand is ever one, nor what depends on where it stands from others.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::CanInstance(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptInstance>	pObject;
	size					i;

	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		if ((CSculptCompoundBase::From(&pObject) == NULL) && pObject->mpObject->mpBase->CanBeShared() && !CSculptCompoundBase::IsOperand(&pObject))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The clones are added to the scene and selected, as one step.  The first of
// one object has the name it was given.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepClones(SSculptCloneOptions* psOptions)
{
	Ptr<CSculptClones>		pClones;
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptStep>		pStep;
	int32					iTimes;

	pClones = mpClones;
	if (!DropClones())
	{
		return;
	}
	mbCloneInstances = psOptions->bInstance;
	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Clone");
	for (iTimes = 1; iTimes <= psOptions->iCopies; iTimes++)
	{
		AddCloneSet(pStep, pClones->GetOf(), pClones->Make(psOptions->bInstance, iTimes), psOptions->szName.Empty() ? NULL : psOptions->szName.Text(), iTimes, pAfter);
	}
	AddedClones(pStep, pAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// A set of clones of pOf, the iTimes-th, put in the scene, in pStep and in
// pAfter.  Each has the next name like its original's; or with a szName the
// first set has that, and those after it the next like it.  An operand's
// clone is another of its compound's operands, and a compound's clone has
// clones of its operands.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCloneSet(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pOf, Ptr<CSculptSelection> pSet, const char* szName, int32 iTimes, Ptr<CSculptSelection> pAfter)
{
	Ptr<CSculptInstance>	pClone;
	CChars					szNext;
	size					i;

	for (i = 0; i < pSet->NumObjects(); i++)
	{
		pClone = pSet->GetObjectAt(i);
		if ((iTimes == 1) && (szName != NULL))
		{
			pClone->mszName.Set(szName);
		}
		else
		{
			mpScene->NewNameLike((szName == NULL) ? pClone->mszName.Text() : szName, false, &szNext);
			pClone->mszName.Set(szNext.Text());
			szNext.Kill();
		}
		pAfter->AddNew(pClone);
		if (!CSculptCompoundBase::IsOperand(&pOf->GetObjectAt(i)))
		{
			pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pClone, mpScene->NumObjects(), true));
			mpScene->mpObjects->Add(pClone);
		}
	}
	AddOperandClones(pStep, pOf, pSet, iTimes);
	for (i = 0; i < pSet->NumObjects(); i++)
	{
		NameOperands(pSet->GetObjectAt(i));
	}
}


//pStep's clones are all in the scene: they're selected, and it's done.
void CSculptPage::AddedClones(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pAfter)
{
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	mpExplorer->Changed(true);
	mpHistory->Add(pStep);
	ApplySelection(pAfter);
	AskForMoved();  //They were drawn as their originals are.
	mpViews->GetViewed()->SceneChanged(NULL);
}

