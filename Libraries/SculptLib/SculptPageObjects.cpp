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


//CSculptPage's functions for changing the scene's objects, each a step.


//////////////////////////////////////////////////////////////////////////
//
// An object of the scene, the last, of pObject, which other objects may
// share, hung from pParent (NULL for the world), named szName (NULL for
// its base's kind and the next two digits, as Max names a new object).
// At the origin, unturned, at scale 1, shown, not frozen, casting and
// receiving shadows, its colour the palette's for its place in the
// scene's list.  Drawn once made: the queue is asked for its
// CSculptObject if no other object has it yet.  A step, Create.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::AddObject(const char* szName, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pInstance;
	CChars					szNew;

	if (szName == NULL)
	{
		mpScene->NewName(pObject->mpBase.IsNotNull() ? pObject->mpBase->GetKindName() : "Object", false, &szNew);
		pInstance = OPMalloc<CSculptInstance>(szNew.Text(), pObject, pParent);
		szNew.Kill();
	}
	else
	{
		pInstance = OPMalloc<CSculptInstance>(szName, pObject, pParent);
	}
	pInstance->muiColour = SculptObjectColour(mpScene->NumObjects());
	DoEdit("Create", OLMalloc<CSculptObjectEdit>(Lifetime(), pInstance, mpScene->NumObjects(), true));
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Where pObject is, from its parent: its position, its rotation (three
// angles in radians, Max's Euler XYZ) and its scale; NULL leaves one as
// it was.  Drawn there, its children with it.  A step, named for what
// was given, as Max's are: Move, Rotate, Scale, or Transform for more.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PlaceObject(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	const char*				szName;

	pEdit = OLMalloc<CSculptPlaceEdit>(Lifetime());
	pEdit->Add(pObject, psPosition, psRotation, psScale);
	szName = "Transform";
	if ((psRotation == NULL) && (psScale == NULL))
	{
		szName = "Move";
	}
	else if ((psPosition == NULL) && (psScale == NULL))
	{
		szName = "Rotate";
	}
	else if ((psPosition == NULL) && (psRotation == NULL))
	{
		szName = "Scale";
	}
	PlaceObjects(pEdit, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The objects of pEdit placed as it has them after, as one step named
// szName: one move of many objects is one step of one edit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PlaceObjects(Ptr<CSculptPlaceEdit> pEdit, const char* szName)
{
	DoEdit(szName, pEdit);
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden object isn't drawn.  A step, Object Properties, as Max's
// dialog is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetObjectFlags(Ptr<CSculptInstance> pObject, bool bHidden, bool bFrozen, bool bCastShadows, bool bReceiveShadows)
{
	Ptr<CSculptProperties>	pChosen;

	pChosen = OLMalloc<CSculptProperties>(Lifetime(), pObject);
	pChosen->mbHidden = bHidden;
	pChosen->mbFrozen = bFrozen;
	pChosen->mbCastShadows = bCastShadows;
	pChosen->mbReceiveShadows = bReceiveShadows;
	SetProperties(OLMalloc<CSculptSelection>(Lifetime(), pObject), OLMalloc<CSculptProperties>(Lifetime(), pObject), pChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's name is szName: a step, Rename, a name typed being one.  Two
// objects may have one name, as Max's may.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Rename(Ptr<CSculptInstance> pObject, const char* szName)
{
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;

	if (pObject->mszName.Equals(szName))
	{
		return;
	}
	pAfter = OLMalloc<CSculptProperties>(Lifetime(), pObject);
	pAfter->mszName.Set(szName);
	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	pEdit->Add(pObject, pAfter);
	DoEdit("Rename", pEdit, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Every selected object's colour is uiColour, as Max's swatch does: a
// step, Object Colour, a colour dragged being one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetSelectedColour(ARGB32 uiColour)
{
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;
	size						i;

	if (!HasSelection())
	{
		return;
	}
	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pAfter = OLMalloc<CSculptProperties>(Lifetime(), mpSelection->GetObjectAt(i));
		pAfter->muiColour = uiColour;
		pEdit->Add(mpSelection->GetObjectAt(i), pAfter);
	}
	DoEdit("Object Colour", pEdit, true);
}


//////////////////////////////////////////////////////////////////////////
//
// pChild linked to pParent, as Max's Select and Link, or with NULL to
// the world, as its Unlink: it stays where it is in the world, and moves
// with its parent from then.  A step, Link or Unlink.  False, with
// nothing changed, if either isn't in the scene, pParent is pChild or
// under it, which would close a ring, or it's linked there already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Link(Ptr<CSculptInstance> pChild, Ptr<CSculptInstance> pParent)
{
	if (pChild.IsNull())
	{
		return false;
	}
	return Link(OTMalloc<CSculptSelection>(pChild), pParent);
}


//////////////////////////////////////////////////////////////////////////
//
// Several as one step.  One that hangs from another of them, however far
// below, stays with it, as it does when they're moved.  If any would
// close a ring none are linked.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Link(Ptr<CSculptSelection> pChildren, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pChild;
	Ptr<CSculptLinkEdit>	pLinks;
	size					i;

	if (pParent.IsNotNull() && (!mpScene->mpObjects->Contains(pParent) || pChildren->Has(pParent) || pChildren->HasAbove(pParent)))
	{
		return false;
	}

	pLinks = OLMalloc<CSculptLinkEdit>(Lifetime());
	for (i = 0; i < pChildren->NumObjects(); i++)
	{
		pChild = pChildren->GetObjectAt(i);
		if (!pChildren->HasAbove(pChild) && (pChild->mpParent != pParent) && mpScene->mpObjects->Contains(pChild))
		{
			pLinks->Add(pChild, pParent);
		}
	}
	if (pLinks->NumObjects() == 0)
	{
		return false;
	}
	DoEdit(pParent.IsNull() ? "Unlink" : "Link", pLinks);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects hidden or frozen, or no longer: a step.  Those that become
// either aren't selected after it.  False if none of them change.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::SetObjectsFlag(Ptr<CSculptSelection> pObjects, ESculptObjectFlag eFlag, bool bSet)
{
	Ptr<CSculptInstance>		pObject;
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;
	const char*					szName;
	size						i;

	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		if (((eFlag == SOF_Hidden) ? pObject->mbHidden : pObject->mbFrozen) == bSet)
		{
			continue;
		}
		pAfter = OLMalloc<CSculptProperties>(Lifetime(), pObject);
		((eFlag == SOF_Hidden) ? pAfter->mbHidden : pAfter->mbFrozen) = bSet;
		pEdit->Add(pObject, pAfter);
	}
	szName = (eFlag == SOF_Hidden) ? (bSet ? "Hide" : "Unhide") : (bSet ? "Freeze" : "Unfreeze");
	return DoProperties(szName, pEdit, bSet ? pObjects : Ptr<CSculptSelection>());
}


//////////////////////////////////////////////////////////////////////////
//
// pEdit is a step, after which pGone, those of its objects that are hidden
// or frozen by it, aren't selected; NULL for none.  False, with no step, if
// it changes nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DoProperties(const char* szStep, Ptr<CSculptPropertiesEdit> pEdit, Ptr<CSculptSelection> pGone)
{
	Ptr<CSculptStep>	pStep;

	if (pEdit->mapObjects.NumElements() == 0)
	{
		return false;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), szStep);
	if (pGone.IsNotNull())
	{
		AddDeselect(pStep, pGone);
	}
	pStep->Add(pEdit);
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ClearFlag(ESculptObjectFlag eFlag)
{
	CArray<CSculptInstance>	apAll;
	Ptr<CSculptSelection>	pAll;
	size					i;

	apAll.Init();
	mpScene->GetAll(&apAll);
	pAll = OTMalloc<CSculptSelection>();
	for (i = 0; i < apAll.NumElements(); i++)
	{
		pAll->AddNew(apAll.Get(i));
	}
	apAll.Kill();
	SetObjectsFlag(pAll, eFlag, false);
}


void CSculptPage::HideCommand(void) { SetObjectsFlag(mpSelection, SOF_Hidden, true); }
void CSculptPage::UnhideAllCommand(void) { ClearFlag(SOF_Hidden); }
void CSculptPage::FreezeCommand(void) { SetObjectsFlag(mpSelection, SOF_Frozen, true); }
void CSculptPage::UnfreezeAllCommand(void) { ClearFlag(SOF_Frozen); }


void CSculptPage::UnlinkCommand(void) { Link(mpSelection, Ptr<CSculptInstance>()); }


//////////////////////////////////////////////////////////////////////////
//
// How many of the scene's objects are of each CSculptObject.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CountUses(CHashMapSculptUses* pcUses)
{
	CSculptObject*	pcObject;
	int32*			piUses;
	int32			iUses;
	size			i;

	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pcObject = &mpScene->GetPlainAt(i)->mpObject;
		piUses = pcUses->Get(pcObject);
		iUses = (piUses != NULL) ? *piUses + 1 : 1;
		*pcUses->Put(pcObject) = iUses;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Make Unique: each of pObjects that's an instance has a CSculptObject
// of its own, a copy of the one it shared, and is drawn as it was.  The last
// of an object's instances keeps it.  False if none is one.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::MakeUnique(Ptr<CSculptSelection> pObjects)
{
	CHashMapSculptUses		cUses;
	Ptr<CSculptObjectsEdit>	pEdit;
	Ptr<CSculptInstance>	pObject;
	int32*					piUses;
	size					i;

	cUses.Init();
	CountUses(&cUses);
	pEdit = OLMalloc<CSculptObjectsEdit>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		piUses = cUses.Get(&pObject->mpObject);
		if ((piUses != NULL) && (*piUses > 1))
		{
			(*piUses)--;
			pEdit->Add(pObject, pObject->mpObject->Copy());
		}
	}
	cUses.Kill();
	if (pEdit->mapInstances.NumElements() == 0)
	{
		return false;
	}
	mpTool->Cancel(this);
	DoEdit("Make Unique", pEdit);
	return true;
}


void CSculptPage::MakeUniqueCommand(void) { MakeUnique(mpSelection); }


bool CSculptPage::HasLinked(void)
{
	size	i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		if (mpSelection->GetObjectAt(i)->mpParent.IsNotNull() && !CSculptCompoundBase::IsOperand(&mpSelection->GetObjectAt(i)))
		{
			return true;
		}
	}
	return false;
}


bool CSculptPage::HasInstances(void)
{
	CHashMapSculptUses	cUses;  //Of the selected objects' alone.
	CSculptObject*		pcObject;
	int32*				piUses;
	size				i;
	bool				bFound;

	if (!HasSelection())
	{
		return false;
	}
	cUses.Init();
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pcObject = &mpSelection->GetObjectAt(i)->mpObject;
		*cUses.Put(pcObject) = 0;
	}
	bFound = false;
	for (i = 0; !bFound && (i < mpScene->NumObjects()); i++)
	{
		pcObject = &mpScene->GetPlainAt(i)->mpObject;
		piUses = cUses.Get(pcObject);
		if (piUses != NULL)
		{
			(*piUses)++;
			bFound = *piUses > 1;
		}
	}
	cUses.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveObject(Ptr<CSculptInstance> pObject)
{
	if (pObject.IsNull())
	{
		return false;
	}
	return RemoveObjects(OLMalloc<CSculptSelection>(Lifetime(), pObject));
}


//////////////////////////////////////////////////////////////////////////
//
// pObjects taken out of the scene, and out of what's drawn; a
// CSculptObject goes from the builder if no other object has it.  Their
// children that aren't among them stay where they are, linked to the
// world, as Max's Unlink leaves them (AddLink).  False, with nothing
// changed, if none is in the scene.  A step, Delete: they're
// deselected, the children placed and linked to the world, then the
// objects removed from the last in the scene's list to the first, so
// each goes back where it was.  An operand is taken out of its
// compound, and what grew by one of them does so no more.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveObjects(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptInstance>	pObject;
	Ptr<CSculptLinkEdit>	pLinks;
	Ptr<CSculptStep>		pStep;
	size					uiRemoved;
	size					i;

	pStep = OLMalloc<CSculptStep>(Lifetime(), "Delete");
	AddDeselect(pStep, pObjects);
	AddWithoutSurroundings(pStep, pObjects);
	uiRemoved = AddWithoutOperands(pStep, pObjects);
	pLinks = OLMalloc<CSculptLinkEdit>(Lifetime());
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		if (pObject->mpParent.IsNotNull() && pObjects->Has(pObject->mpParent) && !pObjects->Has(pObject))
		{
			pLinks->Add(pObject, Ptr<CSculptInstance>());
		}
	}
	if (pLinks->NumObjects() > 0)
	{
		pStep->Add(pLinks);
	}
	for (i = mpScene->NumObjects(); i > 0; i--)
	{
		pObject = mpScene->GetObjectAt(i - 1);
		if (pObjects->Has(pObject))
		{
			pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pObject, i - 1, false));
			uiRemoved++;
		}
	}
	if (uiRemoved == 0)
	{
		return false;
	}
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Delete: what's selected.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DeleteCommand(void)
{
	RemoveObjects(mpSelection);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowNames(void)
{
	mpCreate->GetNameRow()->Show(mpCurrent);
	mpModify->GetNameRow()->Show(mpCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
// The name typed is the current object's, once it has any letters.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NameEdited(CSculptNameRow* pcRow)
{
	if (mpCurrent.IsNotNull() && (pcRow->GetNameField()->GetText()[0] != 0))
	{
		Rename(mpCurrent, pcRow->GetNameField()->GetText());
	}
}


void CSculptPage::ColourEdited(CSculptNameRow* pcRow) { SetSelectedColour(pcRow->GetColour()); }

