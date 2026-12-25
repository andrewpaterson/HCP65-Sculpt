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
	if (!pObject->mpObject->mpBase->MakesMesh() || pObject->mpObject->mpBase->MakesCopies())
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
	const char*					szWhyNot;

	szWhyNot = WhyNotSurrounding(pPlant, pObject);
	if (szWhyNot != NULL)
	{
		return szWhyNot;
	}
	pBase = OPMalloc<CSculptSurroundedBase>(static_cast<CSculptGeneratorBase*>(&pPlant->mpObject->mpBase));
	pBase->Add(pObject);
	SetBase(pPlant, pBase, "Add Surrounding");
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
	CSculptSurroundedBase*	pcBase;

	pcBase = dynamic_cast<CSculptSurroundedBase*>(&pPlant->mpObject->mpBase);
	if ((pcBase == NULL) || (uiIndex >= pcBase->NumReads()))
	{
		return false;
	}
	pObjects = OLMalloc<CSculptSelection>(Lifetime(), pcBase->GetReadInstance(uiIndex));
	SetBase(pPlant, pcBase->MakeWithout(pObjects), "Remove Surrounding");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Added to pStep: what grows by any of pObjects, which are leaving the
// scene, or copies them or is scattered over them, does so no more.  Those leaving too are left as they are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddWithoutSurroundings(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptInstance>	pObject;
	Ptr<CSculptBase>		pWithout;
	size					i;

	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		if (pObjects->Has(pObject))
		{
			continue;
		}
		pWithout = pObject->mpObject->mpBase->MakeWithout(pObjects);
		if (pWithout.IsNotNull())
		{
			pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pObject->mpObject, pWithout));
		}
	}
}


Ptr<CSculptSurroundingsForm> CSculptPage::GetSurroundingsForm(void) const { return mpSurroundings; }


//////////////////////////////////////////////////////////////////////////
//
// The current object's rows, there while it's one that grows by what's
// about it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowSurroundings(void)
{
	ShowModifyRow(mpSurroundings, SMR_Surroundings, mpSurroundings->Show(mpCurrent));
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
