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

//CSculptPage's functions for compounds and their operands (CSculptCompoundBase): each is a step of the history that gives a compound
//another base.


//////////////////////////////////////////////////////////////////////////
//
// The compound a new operand goes in: pObject, if it's one, or the one
// it's an operand of.  NULL for neither.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::FindCompound(Ptr<CSculptInstance> pObject)
{
	if (pObject.IsNull())
	{
		return NULL;
	}
	if (GetCompoundBase(pObject) != NULL)
	{
		return pObject;
	}
	return CSculptCompoundBase::Of(&pObject).IsNull() ? Ptr<CSculptInstance>() : pObject->mpParent;
}


//pObject's base, if it's a compound's.
CSculptCompoundBase* CSculptPage::GetCompoundBase(Ptr<CSculptInstance> pObject) { return dynamic_cast<CSculptCompoundBase*>(&pObject->mpObject->mpBase); }


//////////////////////////////////////////////////////////////////////////
//
// Why pObject can't be an operand of pCompound, for the user to read; NULL
// if it can.  pCompound is NULL for one yet to be made, which has the
// current object's material and so may have been displaced by it.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::WhyNotOperand(Ptr<CSculptInstance> pObject, Ptr<CSculptInstance> pCompound)
{
	Ptr<CSculptObject>	pShared;

	pShared = pObject->mpObject;
	if (FindObject(pObject) == ARRAY_ELEMENT_NOT_FOUND)
	{
		return "It's an operand already.";
	}
	if (pShared->mpBase->GetMesh().IsNotNull())
	{
		return "It's a plain mesh, and an operand gives its shape alone.";
	}
	if (!pShared->mpBase->CanBeOperand())
	{
		return "An operand's shape has an inside, and it has none.";
	}
	if (pShared->mpModifiers->NumModifiers() > 0)
	{
		return "It has modifiers, and an operand gives its shape alone.  Remove them first.";
	}
	if (pCompound.IsNotNull() && pShared->HasAnyMaterial() && (GetGraph(pShared->GetMaterial())->GetOutput()->mfDisplacement != 0.0f))
	{
		return "Its material displaces it, and an operand gives its shape alone.  Take the material off first.";
	}
	if (pCompound.IsNotNull() && (CSculptCompoundBase::TopOf(pCompound) == pObject))
	{
		return "The compound is in it.";
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Added to pStep: each of pObjects goes from the scene's list to being
// pCompound's, where it is in the world, and is of a CSculptObject of its
// own, of its base alone.  What hangs from it hangs from pCompound, or
// from the world if pCompound hangs from it.  The operand is put in
// pCompound's base by whoever calls this.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddToCompound(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects, Ptr<CSculptInstance> pCompound)
{
	Ptr<CSculptPlaceEdit>		pPlace;
	Ptr<CSculptPropertiesEdit>	pLinks;
	Ptr<CSculptObjectsEdit>		pOwn;
	Ptr<CSculptInstance>		pObject;
	Ptr<CSculptInstance>		pAbove;
	size						i;

	AddDeselect(pStep, pObjects);
	AddWithoutSurroundings(pStep, pObjects);
	pPlace = OLMalloc<CSculptPlaceEdit>(Lifetime());
	pLinks = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	pOwn = OLMalloc<CSculptObjectsEdit>(Lifetime());
	for (i = mpScene->NumObjects(); i > 0; i--)
	{
		pObject = mpScene->GetObjectAt(i - 1);
		if (pObjects->Has(pObject))
		{
			pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pObject, i - 1, false));
			pOwn->Add(pObject, OPMalloc<CSculptObject>(pObject->mpObject->mpBase, OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()));
			AddLink(pObject, pCompound, pPlace, pLinks);
		}
		else if (pObject->mpParent.IsNotNull() && pObjects->Has(pObject->mpParent))
		{
			for (pAbove = pCompound; pAbove.IsNotNull() && (pAbove != pObject); pAbove = pAbove->mpParent) {}
			AddLink(pObject, pAbove.IsNull() ? pCompound : Ptr<CSculptInstance>(), pPlace, pLinks);
		}
	}
	pStep->Add(pPlace);
	pStep->Add(pLinks);
	pStep->Add(pOwn);
}


//////////////////////////////////////////////////////////////////////////
//
// pCompound's base is pBase, added to pStep.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddBase(Ptr<CSculptStep> pStep, Ptr<CSculptInstance> pCompound, Ptr<CSculptCompoundBase> pBase)
{
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pCompound->mpObject, pCompound->mpObject->mpBase, pBase));
}


//////////////////////////////////////////////////////////////////////////
//
// Added to pStep: those of pObjects that are operands aren't any more.
// How many were.
//
//////////////////////////////////////////////////////////////////////////
size CSculptPage::AddWithoutOperands(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptSelection>		pCompounds;
	Ptr<CSculptInstance>		pObject;
	Ptr<CSculptCompoundBase>	pBase;
	size						uiOperands;
	size						i;
	size						j;

	pCompounds = OLMalloc<CSculptSelection>(Lifetime());
	uiOperands = 0;
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		if (CSculptCompoundBase::Of(&pObject).IsNotNull())
		{
			uiOperands++;
			if (!pCompounds->Has(pObject->mpParent))
			{
				pCompounds->AddNew(pObject->mpParent);
			}
		}
	}
	for (i = 0; i < pCompounds->NumObjects(); i++)
	{
		pBase = GetCompoundBase(pCompounds->GetObjectAt(i))->Copy();
		for (j = pBase->NumOperands(); j > 0; j--)
		{
			if (pObjects->Has(pBase->GetOperand(j - 1)->mpInstance))
			{
				pBase->Remove(j - 1);
			}
		}
		AddBase(pStep, pCompounds->GetObjectAt(i), pBase);
	}
	return uiOperands;
}


//////////////////////////////////////////////////////////////////////////
//
// pObject, an object of the scene, is pCompound's last operand from now,
// where it is: a step, Add Operand.  NULL, or why it can't be
// (WhyNotOperand), with nothing changed.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::AddOperand(Ptr<CSculptInstance> pCompound, Ptr<CSculptInstance> pObject, ESculptOperation eOperation)
{
	Ptr<CSculptSelection>		pObjects;
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptStep>			pStep;
	const char*					szWhyNot;

	szWhyNot = WhyNotOperand(pObject, pCompound);
	if (szWhyNot != NULL)
	{
		return szWhyNot;
	}
	mpTool->Cancel(this);
	pObjects = OLMalloc<CSculptSelection>(Lifetime());
	pObjects->AddNew(pObject);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Add Operand");
	AddToCompound(pStep, pObjects, pCompound);
	pBase = GetCompoundBase(pCompound)->Copy();
	pBase->Add(pObject, eOperation);
	AddBase(pStep, pCompound, pBase);
	Do(pStep);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Boolean on what's selected: a new compound, where the current
// object is and with its material, whose operands are the selected
// objects, a union, in the order they were selected with the current one
// first.  It's selected.  A step, Create Compound.  NULL, or why one of
// them can't be an operand, with nothing changed.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::MakeCompound(void)
{
	Ptr<CSculptSelection>		pObjects;
	Ptr<CSculptSelection>		pAfter;
	Ptr<CSculptInstance>		pCompound;
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptStep>			pStep;
	SFloat4x4					sWorld;
	CChars						szName;
	const char*					szWhyNot;
	size						i;

	if (mpCurrent.IsNull())
	{
		return "Select what it's to be made of first.";
	}
	pObjects = mpSelection;
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		szWhyNot = WhyNotOperand(pObjects->GetObjectAt(i), Ptr<CSculptInstance>());
		if (szWhyNot != NULL)
		{
			return szWhyNot;
		}
	}
	mpTool->Cancel(this);

	pBase = OPMalloc<CSculptCompoundBase>();
	pBase->Add(mpCurrent);
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		if (pObjects->GetObjectAt(i) != mpCurrent)
		{
			pBase->Add(pObjects->GetObjectAt(i));
		}
	}
	mpScene->NewName(pBase->GetKindName(), false, &szName);
	pCompound = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), mpCurrent->mpObject->GetMaterial()), Ptr<CSculptInstance>());
	szName.Kill();
	pCompound->muiColour = mpCurrent->muiColour;
	CSculptBuilder::WorldMatrix(&mpCurrent, &sWorld);
	pCompound->msPosition.Init(sWorld.pos.x, sWorld.pos.y, sWorld.pos.z);

	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pAfter->AddNew(pCompound);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Create Compound");
	AddToCompound(pStep, pObjects, pCompound);
	pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pCompound, mpScene->NumObjects() - pObjects->NumObjects(), true));
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), OLMalloc<CSculptSelection>(Lifetime()), pAfter));
	Do(pStep);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A half space, a cut away of what's above it, is pCompound's last
// operand, across its middle and selected.  A step.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::AddHalfSpace(Ptr<CSculptInstance> pCompound)
{
	Ptr<CSculptInstance>	pHalf;
	CChars					szName;
	Ptr<CSculptBase>		pBase;

	mpTool->Cancel(this);
	pBase = OPMalloc<CSculptHalfSpaceBase>();
	mpScene->NewName(pBase->GetKindName(), false, &szName);
	pHalf = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pCompound);
	szName.Kill();
	KeepOperand(pCompound, pHalf, SOO_Intersection);
	return pHalf;
}


//////////////////////////////////////////////////////////////////////////
//
// pOperand, new and under pCompound, is its last operand, and is what's
// selected: a step, Create.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepOperand(Ptr<CSculptInstance> pCompound, Ptr<CSculptInstance> pOperand, ESculptOperation eOperation)
{
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptSelection>		pAfter;
	Ptr<CSculptStep>			pStep;

	pBase = GetCompoundBase(pCompound)->Copy();
	pBase->Add(pOperand, eOperation);
	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pAfter->AddNew(pOperand);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Create");
	AddBase(pStep, pCompound, pBase);
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	Do(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Extract Operand: those of pObjects that are operands are objects
// of the scene again, where they are, and selected.  A half space stays,
// as only an operand can be one.  A step; false if there's none to.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ExtractOperands(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptSelection>		pOperands;
	Ptr<CSculptSelection>		pNone;
	Ptr<CSculptPlaceEdit>		pPlace;
	Ptr<CSculptPropertiesEdit>	pLinks;
	Ptr<CSculptStep>			pStep;
	Ptr<CSculptInstance>		pObject;
	size						i;

	pOperands = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		if (CSculptCompoundBase::Of(&pObject).IsNotNull() && pObject->mpObject->mpBase->MakesMesh())
		{
			pOperands->AddNew(pObject);
		}
	}
	if (pOperands->NumObjects() == 0)
	{
		return false;
	}
	mpTool->Cancel(this);

	pNone = OLMalloc<CSculptSelection>(Lifetime());
	pPlace = OLMalloc<CSculptPlaceEdit>(Lifetime());
	pLinks = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Extract Operand");
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pNone));
	AddWithoutOperands(pStep, pOperands);
	for (i = 0; i < pOperands->NumObjects(); i++)
	{
		AddLink(pOperands->GetObjectAt(i), Ptr<CSculptInstance>(), pPlace, pLinks);
	}
	pStep->Add(pPlace);
	pStep->Add(pLinks);
	for (i = 0; i < pOperands->NumObjects(); i++)
	{
		pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pOperands->GetObjectAt(i), mpScene->NumObjects() + i, true));
	}
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), pNone, pOperands));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What pOperand does to those before it.  A step, a setting's if only its
// blend radius is another, so a drag's changes are one.  False if it's no
// operand, or does that already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::SetOperation(Ptr<CSculptInstance> pOperand, ESculptOperation eOperation, float32 fBlend)
{
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptOperand>			pWas;
	Ptr<CSculptStep>			pStep;
	size						uiIndex;
	bool						bSetting;

	pBase = CSculptCompoundBase::Of(&pOperand);
	if (pBase.IsNull())
	{
		return false;
	}
	uiIndex = pBase->FindOperand(&pOperand);
	pWas = pBase->GetOperand(uiIndex);
	bSetting = (pWas->GetOperation() == eOperation);
	if (bSetting && (pWas->mfBlend == fBlend))
	{
		return false;
	}
	pBase = pBase->Copy();
	pBase->SetOperation(uiIndex, eOperation, fBlend);
	pStep = OLMalloc<CSculptStep>(Lifetime(), bSetting ? "Blend Radius" : "Operation", bSetting);
	AddBase(pStep, pOperand->mpParent, pBase);
	Do(pStep);
	if (bSetting)
	{
		mpHistory->SettingHandled();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pOperand is done uiTo'th of its compound's operands.  A step.  False if
// it's no operand, or is there already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::MoveOperand(Ptr<CSculptInstance> pOperand, size uiTo)
{
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptStep>			pStep;
	size						uiFrom;

	pBase = CSculptCompoundBase::Of(&pOperand);
	if (pBase.IsNull())
	{
		return false;
	}
	uiFrom = pBase->FindOperand(&pOperand);
	uiTo = (uiTo >= pBase->NumOperands()) ? pBase->NumOperands() - 1 : uiTo;
	if (uiFrom == uiTo)
	{
		return false;
	}
	pBase = pBase->Copy();
	pBase->Move(uiFrom, uiTo);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Order of Operands");
	AddBase(pStep, pOperand->mpParent, pBase);
	Do(pStep);
	return true;
}


void CSculptPage::ExtractCommand(void) { ExtractOperands(mpSelection); }


//////////////////////////////////////////////////////////////////////////
//
// An operand is selected that Extract Operand can take out.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::HasOperand(void)
{
	Ptr<CSculptInstance>	pObject;
	size					i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pObject = mpSelection->GetObjectAt(i);
		if (CSculptCompoundBase::Of(&pObject).IsNotNull() && pObject->mpObject->mpBase->MakesMesh())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What of pObjects is cloned, or anything else done to on its own: all but
// the operands of a compound that's in it too, which go with it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptSelection> CSculptPage::WithoutInner(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptSelection>	pOuter;
	Ptr<CSculptInstance>	pAbove;
	size					i;

	pOuter = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pAbove = pObjects->GetObjectAt(i);
		do
		{
			pAbove = CSculptCompoundBase::Of(&pAbove).IsNull() ? Ptr<CSculptInstance>() : pAbove->mpParent;
		} while (pAbove.IsNotNull() && !pObjects->Has(pAbove));
		if (pAbove.IsNull())
		{
			pOuter->AddNew(pObjects->GetObjectAt(i));
		}
	}
	return pOuter;
}


//////////////////////////////////////////////////////////////////////////
//
// Clones of operands are operands of the same compounds, each after the
// one it's a clone of and doing what it does, those cloned iTimes after
// the ones before.  They've been drawn as objects, and are no longer.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddOperandClones(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pOf, Ptr<CSculptSelection> pClones, int32 iTimes)
{
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptInstance>		pOriginal;
	Ptr<CSculptBaseEdit>		pEdit;
	size						uiIndex;
	size						i;

	for (i = 0; i < pOf->NumObjects(); i++)
	{
		pOriginal = pOf->GetObjectAt(i);
		pBase = CSculptCompoundBase::Of(&pOriginal);
		if (pBase.IsNull())
		{
			continue;
		}
		uiIndex = pBase->FindOperand(&pOriginal);
		mpBuilder->Removed(pClones->GetObjectAt(i));
		pBase = pBase->Copy();
		pBase->Add(pClones->GetObjectAt(i), pBase->GetOperand(uiIndex)->GetOperation(), pBase->GetOperand(uiIndex)->mfBlend);
		pBase->Move(pBase->NumOperands() - 1, uiIndex + iTimes);
		pEdit = OLMalloc<CSculptBaseEdit>(Lifetime(), pOriginal->mpParent->mpObject, pOriginal->mpParent->mpObject->mpBase, pBase);
		pStep->Add(pEdit);
		pEdit->Redo(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pCompound's operands, a clone's, have the next names like their
// originals', which they have until now, and theirs in turn.  Nothing if
// it's no compound.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NameOperands(Ptr<CSculptInstance> pCompound)
{
	CSculptCompoundBase*	pcBase;
	Ptr<CSculptInstance>	pOperand;
	CChars					szName;
	size					i;

	pcBase = GetCompoundBase(pCompound);
	for (i = 0; (pcBase != NULL) && (i < pcBase->NumOperands()); i++)
	{
		pOperand = pcBase->GetOperand(i)->mpInstance;
		mpScene->NewNameLike(pOperand->mszName.Text(), false, &szName);
		pOperand->mszName.Set(szName.Text());
		szName.Kill();
		NameOperands(pOperand);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SculptOperandSelectable(CSculptInstance* pcOperand, void* pvPage) { return ((CSculptPage*)pvPage)->IsSelectable(Ptr<CSculptInstance>(pcOperand)); }


//////////////////////////////////////////////////////////////////////////
//
// What a click at the view's x, y selects, pObject being what's drawn there:
// pObject, unless it alone is selected already and is a compound, when it's
// the operand of it whose surface is there.  Each click more there goes one
// compound further in; one on another operand goes no further in than the
// selected one is.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::FindOperandAt(Ptr<CSculptInstance> pObject, int32 x, int32 y)
{
	Ptr<CSculptInstance>	pAt;
	Ptr<CSculptInstance>	pIn;
	Ptr<CSculptInstance>	pAbove;
	SScenePickHit			sHit;
	int32					iDeep;

	if ((mpSelection->NumObjects() != 1) || (CSculptCompoundBase::TopOf(mpCurrent) != pObject) || mpView->GetDraw()->PickAt(x, y, &sHit).IsNull())
	{
		return pObject;
	}
	iDeep = 0;
	for (pAbove = mpCurrent; pAbove != pObject; pAbove = pAbove->mpParent)
	{
		iDeep++;
	}
	pAt = pObject;
	for (;;)
	{
		if (pAt == mpCurrent)
		{
			iDeep++;
		}
		if (iDeep == 0)
		{
			return pAt;
		}
		iDeep--;
		pIn = (GetCompoundBase(pAt) == NULL) ? Ptr<CSculptInstance>() : GetCompoundBase(pAt)->FindNearest(&sHit.sPoint, SculptOperandSelectable, this);
		if (pIn.IsNull())
		{
			return pAt;
		}
		pAt = pIn;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject is selected, or an operand in it is: a drag of it moves what's
// selected.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsSelectedIn(Ptr<CSculptInstance> pObject)
{
	size	i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		if (CSculptCompoundBase::TopOf(mpSelection->GetObjectAt(i)) == pObject)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Make Compound, saying so if it can't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CompoundCommand(void)
{
	const char*	szWhyNot;

	szWhyNot = MakeCompound();
	if (szWhyNot != NULL)
	{
		mpOperandForm->Refuse(szWhyNot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Add Operand: the objects clicked from now on are made operands, until
// it's clicked again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddOperandClicked(void)
{
	SetTool(IsAddingOperands() ? Ptr<CSculptTool>() : Ptr<CSculptTool>(OLMalloc<CSculptOperandTool>(Lifetime())));
}


bool CSculptPage::IsAddingOperands(void) { return dynamic_cast<CSculptOperandTool*>(&mpTool) != NULL; }


//////////////////////////////////////////////////////////////////////////
//
// The object at the view's x, y is an operand of the current compound, a
// union: a step, or why it can't be is said.  Nothing for no object there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddOperandAt(int32 x, int32 y)
{
	Ptr<CSculptInstance>	pCompound;
	Ptr<CSculptInstance>	pObject;
	const char*				szWhyNot;

	pCompound = FindCompound(mpCurrent);
	pObject = PickObject(x, y, true);
	if (pCompound.IsNull() || pObject.IsNull())
	{
		return;
	}
	szWhyNot = AddOperand(pCompound, pObject);
	if (szWhyNot != NULL)
	{
		mpOperandForm->Refuse(szWhyNot);
	}
}


Ptr<CSculptOperandForm> CSculptPage::GetOperandForm(void) const { return mpOperandForm; }


//////////////////////////////////////////////////////////////////////////
//
// The current object's rows, there while it's a compound or an operand.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowOperandForm(void)
{
	bool	bShown;

	bShown = mpOperandForm->Show(mpCurrent);
	mpOperandForm->SetAdding(IsAddingOperands());
	if (bShown == mpOperandForm->GetParent().IsNotNull())
	{
		return;
	}
	if (bShown)
	{
		mpModify->AddComponent(mpOperandForm, 0, 3, 1, 1, 1, 0);
	}
	else
	{
		mpModify->RemoveComponent(mpOperandForm);
	}
	LayoutChanged();
}
