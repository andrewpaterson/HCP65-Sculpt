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
#include "SculptPage.h"
#include "SculptClones.h"
#include "SculptCompound.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptClones::Init(CSculptPage* pcPage, Ptr<CSculptSelection> pOf, SSculptTransformBy* psBy)
{
	PreInit();
	mpcPage = pcPage;
	mpOf = pOf;
	msBy = *psBy;
	msAmount.Init();
	mbDragged = false;
	PostInit();
}


void CSculptClones::Class(void)
{
	Transient();
	U_Pointer(mpcPage);
	M_Pointer(mpOf);
	M_Pointer(mpDrawn);
	U_Unknown(SSculptTransformBy, msBy);
	U_Unknown(SSculptTransformAmount, msAmount);
	U_Bool(mbDragged);
}


void CSculptClones::Free(void) {}
Ptr<CSculptSelection> CSculptClones::GetOf(void) const { return mpOf; }
bool CSculptClones::IsDragged(void) const { return mbDragged; }


//////////////////////////////////////////////////////////////////////////
//
// Draws a set where the originals are, and gives what moves it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptTransform> CSculptClones::Drag(void)
{
	mpDrawn = MakeSet(true);
	return OLMalloc<CSculptTransform>(Lifetime(), mpDrawn, &msBy);
}


void CSculptClones::Dragged(SSculptTransformAmount* psAmount)
{
	msAmount = *psAmount;
	mbDragged = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes away the set that's only drawn.
//
//////////////////////////////////////////////////////////////////////////
void CSculptClones::Drop(void)
{
	size	i;

	for (i = 0; mpDrawn.IsNotNull() && (i < mpDrawn->NumObjects()); i++)
	{
		mpcPage->DropMaking(mpDrawn->GetObjectAt(i));
	}
	mpDrawn = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A set drawn iTimes as far along as the drag went.  It's in no scene yet,
// and each clone has its original's name.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptSelection> CSculptClones::Make(bool bInstances, int32 iTimes)
{
	Ptr<CSculptSelection>	pSet;
	Ptr<CSculptTransform>	pTransform;
	SSculptTransformAmount	sAmount;

	pSet = MakeSet(bInstances);
	if (mbDragged)
	{
		msAmount.Times(iTimes, &sAmount);
		pTransform = OLMalloc<CSculptTransform>(Lifetime(), pSet, &msBy);
		pTransform->Apply(mpcPage, &sAmount);
	}
	return pSet;
}


//////////////////////////////////////////////////////////////////////////
//
// A set where the originals are, which is in no scene yet.  The clones are
// in their originals' order, and drawn once all are made,
// as one may be under another that comes after it.  One that reads or copies
// others that are cloned with it does their clones, as Max's references do.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptSelection> CSculptClones::MakeSet(bool bInstances)
{
	Ptr<CSculptSelection>	pSet;
	Ptr<CSculptInstance>	pParent;
	Ptr<CSculptBase>		pWith;
	size					i;
	size					j;

	pSet = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < mpOf->NumObjects(); i++)
	{
		pSet->AddNew(MakeClone(mpOf->GetObjectAt(i), bInstances));
	}
	for (i = 0; i < mpOf->NumObjects(); i++)
	{
		pParent = mpOf->GetObjectAt(i)->mpParent;
		for (j = 0; pParent.IsNotNull() && (j < mpOf->NumObjects()); j++)
		{
			if (mpOf->GetObjectAt(j) == pParent)
			{
				pSet->GetObjectAt(i)->mpParent = pSet->GetObjectAt(j);
				break;
			}
		}
	}
	for (i = 0; i < pSet->NumObjects(); i++)
	{
		pWith = pSet->GetObjectAt(i)->mpObject->mpBase->MakeWith(mpOf, pSet);
		if (pWith.IsNotNull())
		{
			pSet->GetObjectAt(i)->mpObject->mpBase = pWith;  //Its own, as it can't be shared.
		}
	}
	for (i = 0; i < mpOf->NumObjects(); i++)
	{
		mpcPage->DrawObject(pSet->GetObjectAt(i), mpOf->GetObjectAt(i)->mpObject);
	}
	return pSet;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy's base and stack values are its original's, as neither is ever
// changed once made: a change to either's is another in its place.  But a
// compound's operands are its own, so a clone of one is always a copy, with
// copies of them, and so is a clone of an operand.  So is one of what depends
// on where it stands from others (CSculptBase::CanBeShared).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptClones::MakeClone(Ptr<CSculptInstance> pOriginal, bool bInstance)
{
	Ptr<CSculptInstance>	pClone;
	Ptr<CSculptObject>		pObject;
	CSculptCompoundBase*	pcCompound;

	pcCompound = dynamic_cast<CSculptCompoundBase*>(&pOriginal->mpObject->mpBase);
	pObject = pOriginal->mpObject;
	if (!bInstance || (pcCompound != NULL) || !pObject->mpBase->CanBeShared() || CSculptCompoundBase::Of(&pOriginal).IsNotNull())
	{
		pObject = pObject->Copy();
	}
	pClone = CopySculptInstance(&pOriginal, pObject, pOriginal->mpParent);
	if (pcCompound != NULL)
	{
		pObject->mpBase = pcCompound->CopyFor(pClone);
	}
	return pClone;
}


//////////////////////////////////////////////////////////////////////////
//
// Posted when the drag ends, as a dialog can't be shown from input.  It's
// not the page's own function that is, as a bake asked for meanwhile takes
// back what the page has posted (CSculptPage::Rebake).
//
//////////////////////////////////////////////////////////////////////////
void CSculptClones::Ask(void) { mpcPage->AskForClones(); }

