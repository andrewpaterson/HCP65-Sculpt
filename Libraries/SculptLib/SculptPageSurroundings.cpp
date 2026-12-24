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
#include "StandardLib/Objects.h"
#include "SculptCompound.h"
#include "SculptPage.h"
#include "SculptSurrounded.h"

//CSculptPage's functions for what's about an object that grows (CSculptSurroundedBase): each is a step of the history that gives it another
//base.


//////////////////////////////////////////////////////////////////////////
//
// Why pObject can't be one of pPlant's surroundings, NULL if it can.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::WhyNotSurrounding(Ptr<CSculptInstance> pPlant, Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptSurroundedBase>	pBase;
	CSculptSurroundedBase*		pcBase;
	CSculptGeneratorBase*		pcPlant;
	size						uiUses;
	size						i;

	pcPlant = dynamic_cast<CSculptGeneratorBase*>(&pPlant->mpObject->mpBase);
	if ((pcPlant == NULL) || !pcPlant->UsesSurroundings())
	{
		return "What's selected doesn't grow by what's about it.";
	}
	uiUses = 0;
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		uiUses += (mpScene->GetObjectAt(i)->mpObject == pPlant->mpObject) ? 1 : 0;
	}
	if (uiUses > 1)
	{
		return "It's an instance, and what's about each of them isn't the same.  Make it unique first.";
	}
	if (pObject == pPlant)
	{
		return "It can't grow round itself.";
	}
	if (!pObject->mpObject->mpBase->MakesMesh())
	{
		return "It has no mesh to be in the way.";
	}
	pcBase = dynamic_cast<CSculptSurroundedBase*>(pcPlant);
	if ((pcBase != NULL) && (pcBase->FindSurrounding(&pObject) != ARRAY_ELEMENT_NOT_FOUND))
	{
		return "It's one of its surroundings already.";
	}
	pBase = OPMalloc<CSculptSurroundedBase>(pcPlant);
	pBase->Add(pObject);
	return mpBuilder->WouldRing(pPlant->mpObject, pBase) ? "It grows round this one, or is made of it, so neither could be made first." : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pPlant grows by pObject too: a step.  Or why it can't, with nothing
// changed.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::AddSurrounding(Ptr<CSculptInstance> pPlant, Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptSurroundedBase>	pBase;
	Ptr<CSculptStep>			pStep;
	const char*					szWhyNot;

	szWhyNot = WhyNotSurrounding(pPlant, pObject);
	if (szWhyNot != NULL)
	{
		return szWhyNot;
	}
	pBase = OPMalloc<CSculptSurroundedBase>(static_cast<CSculptGeneratorBase*>(&pPlant->mpObject->mpBase));
	pBase->Add(pObject);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Add Surrounding");
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pPlant->mpObject, pPlant->mpObject->mpBase, pBase));
	Do(pStep);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pPlant grows without the uiIndex'th of its surroundings: a step.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveSurrounding(Ptr<CSculptInstance> pPlant, size uiIndex)
{
	Ptr<CSculptSelection>	pObjects;
	Ptr<CSculptStep>		pStep;
	CSculptSurroundedBase*	pcBase;

	pcBase = dynamic_cast<CSculptSurroundedBase*>(&pPlant->mpObject->mpBase);
	if ((pcBase == NULL) || (uiIndex >= pcBase->NumReads()))
	{
		return false;
	}
	pObjects = OLMalloc<CSculptSelection>(Lifetime());
	pObjects->AddNew(pcBase->GetReadInstance(uiIndex));
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Remove Surrounding");
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pPlant->mpObject, pPlant->mpObject->mpBase, pcBase->MakeWithout(pObjects)));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Added to pStep: what grows by any of pObjects, which are leaving the
// scene, does so no more.  Those leaving too are left as they are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddWithoutSurroundings(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptInstance>	pObject;
	Ptr<CSculptBase>		pWithout;
	CSculptSurroundedBase*	pcBase;
	size					i;

	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		pcBase = dynamic_cast<CSculptSurroundedBase*>(&pObject->mpObject->mpBase);
		if ((pcBase == NULL) || pObjects->Has(pObject))
		{
			continue;
		}
		pWithout = pcBase->MakeWithout(pObjects);
		if (pWithout.IsNotNull())
		{
			pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pObject->mpObject, pObject->mpObject->mpBase, pWithout));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Add Object: each object clicked from now on is one of the current
// object's surroundings, until it's clicked again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddSurroundingClicked(void)
{
	SetTool(IsAddingSurroundings() ? Ptr<CSculptTool>() : Ptr<CSculptTool>(OLMalloc<CSculptSurroundingTool>(Lifetime())));
}


bool CSculptPage::IsAddingSurroundings(void) { return dynamic_cast<CSculptSurroundingTool*>(&mpTool) != NULL; }
Ptr<CSculptSurroundingsForm> CSculptPage::GetSurroundingsForm(void) const { return mpSurroundings; }


//////////////////////////////////////////////////////////////////////////
//
// The object at the view's x, y is one of the current object's
// surroundings: a step, or why it can't be is said.  Nothing for no object
// there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddSurroundingAt(int32 x, int32 y)
{
	Ptr<CSculptInstance>	pObject;
	const char*				szWhyNot;

	pObject = PickObject(x, y, true);
	if (mpCurrent.IsNull() || pObject.IsNull())
	{
		return;
	}
	szWhyNot = AddSurrounding(mpCurrent, pObject);
	if (szWhyNot != NULL)
	{
		mpOperandForm->Refuse(szWhyNot, "Surroundings");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's rows, there while it's one that grows by what's
// about it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowSurroundings(void)
{
	bool	bShown;

	bShown = mpSurroundings->Show(mpCurrent);
	mpSurroundings->SetAdding(IsAddingSurroundings());
	if (bShown == mpSurroundings->GetParent().IsNotNull())
	{
		return;
	}
	if (bShown)
	{
		mpModify->AddComponent(mpSurroundings, 0, 5, 1, 1, 1, 0);
	}
	else
	{
		mpModify->RemoveComponent(mpSurroundings);
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A step that was made as it was dragged is done: what grows by something
// that moved, or was itself moved from beside it, is made again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AskForMoved(void)
{
	if (mpBuilder->FindMoved())
	{
		Rebake(true, SRB_Applied);
	}
}
