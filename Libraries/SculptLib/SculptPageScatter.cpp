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
#include "StandardLib/Objects.h"
#include "SculptPage.h"
#include "SculptScatter.h"

//CSculptPage's functions for scatters (CSculptScatterBase): each change is a step of the history that gives one another base.


//////////////////////////////////////////////////////////////////////////
//
// Why pObject can't be what a scatter copies, or the surface it's over:
// NULL if it can.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::WhyNotScattered(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = mpBuilder->FindPlaced(pObject);
	if (pPlaced.IsNull() || pPlaced->mpBuilt.IsNull())
	{
		return "It has no mesh.";
	}
	if (pPlaced->mbOperand)
	{
		return "It's an operand, and has no mesh of its own.  Its compound can be used.";
	}
	return pObject->mpObject->mpBase->MakesCopies() ? "It's a scatter, and has no mesh of its own." : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A scatter of the selected objects over pSurface, which isn't copied if
// it's one of them, with the settings it has at first: a step.  It's linked
// to the surface, so it goes with it, but starts at the world's own turn and
// scale.  It's all that's selected.  Or why there can't be one, with nothing
// changed.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::MakeScatter(Ptr<CSculptInstance> pSurface)
{
	Ptr<CSculptScatterBase>	pBase;
	Ptr<CSculptInstance>	pScatter;
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptStep>		pStep;
	SFloat4x4				sSurface;
	SFloat4x4				sWorld;
	SFloat4x4				sLocal;
	CChars					szName;
	const char*				szWhyNot;
	size					i;

	szWhyNot = WhyNotScattered(pSurface);
	pBase = OPMalloc<CSculptScatterBase>();
	pBase->SetSurface(pSurface);
	for (i = 0; (szWhyNot == NULL) && (i < mpSelection->NumObjects()); i++)
	{
		if (mpSelection->GetObjectAt(i) != pSurface)
		{
			szWhyNot = WhyNotScattered(mpSelection->GetObjectAt(i));
			pBase->AddCopied(mpSelection->GetObjectAt(i));
		}
	}
	if (szWhyNot != NULL)
	{
		return szWhyNot;
	}
	if (pBase->NumCopied() == 0)
	{
		return "That's what is to be copied.  Click the object to scatter it over.";
	}

	mpTool->Cancel(this);
	mpScene->NewName(pBase->GetKindName(), false, &szName);
	pScatter = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
	szName.Kill();
	pScatter->muiColour = SculptObjectColour(mpScene->NumObjects());
	CSculptBuilder::WorldMatrix(&pSurface, &sSurface);
	sWorld.Identity();
	sWorld.pos = sSurface.pos;
	if (CSculptBuilder::LocalFromWorld(&sWorld, &sSurface, &sLocal))
	{
		pScatter->mpParent = pSurface;
		sWorld = sLocal;
	}
	CSculptBuilder::SetPlace(&pScatter, &sWorld);

	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pAfter->AddNew(pScatter);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Create Scatter");
	pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pScatter, mpScene->NumObjects(), true));
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	Do(pStep);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pScatter is over pSurface's surface: a step, and nothing if it was
// already.  One linked to the surface it had is linked to this one, where it
// is.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::SetSurface(Ptr<CSculptInstance> pScatter, Ptr<CSculptInstance> pSurface)
{
	Ptr<CSculptPlaceEdit>		pPlace;
	Ptr<CSculptPropertiesEdit>	pLinks;
	Ptr<CSculptScatterBase>		pBase;
	Ptr<CSculptInstance>		pAbove;
	Ptr<CSculptStep>			pStep;
	CSculptScatterBase*			pcBase;
	const char*					szWhyNot;

	szWhyNot = WhyNotScattered(pSurface);
	pcBase = static_cast<CSculptScatterBase*>(&pScatter->mpObject->mpBase);
	if ((szWhyNot != NULL) || (pcBase->GetSurface() == pSurface))
	{
		return szWhyNot;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Pick Surface");
	for (pAbove = pSurface; pAbove.IsNotNull() && (pAbove != pScatter); pAbove = pAbove->mpParent) {}
	if (pAbove.IsNull() && pScatter->mpParent.IsNotNull() && (pScatter->mpParent == pcBase->GetSurface()))
	{
		pPlace = OLMalloc<CSculptPlaceEdit>(Lifetime());
		pLinks = OLMalloc<CSculptPropertiesEdit>(Lifetime());
		AddLink(pScatter, pSurface, pPlace, pLinks);
		pStep->Add(pPlace);
		pStep->Add(pLinks);
	}
	pBase = OPMalloc<CSculptScatterBase>(pcBase);
	pBase->SetSurface(pSurface);
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pScatter->mpObject, pScatter->mpObject->mpBase, pBase));
	Do(pStep);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pScatter copies pObject too: a step.  Its surface can be one, as pebbles
// on a rock are rocks.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptPage::AddCopied(Ptr<CSculptInstance> pScatter, Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptScatterBase>	pBase;
	Ptr<CSculptStep>		pStep;
	CSculptScatterBase*		pcBase;
	const char*				szWhyNot;

	szWhyNot = WhyNotScattered(pObject);
	pcBase = static_cast<CSculptScatterBase*>(&pScatter->mpObject->mpBase);
	if ((szWhyNot == NULL) && pcBase->IsCopied(&pObject))
	{
		szWhyNot = "It's copied already.";
	}
	if (szWhyNot != NULL)
	{
		return szWhyNot;
	}
	pBase = OPMalloc<CSculptScatterBase>(pcBase);
	pBase->AddCopied(pObject);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Add Copied Object");
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pScatter->mpObject, pScatter->mpObject->mpBase, pBase));
	Do(pStep);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pScatter no longer copies the uiIndex'th of what it does: a step.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveCopied(Ptr<CSculptInstance> pScatter, size uiIndex)
{
	Ptr<CSculptScatterBase>	pBase;
	Ptr<CSculptStep>		pStep;
	CSculptScatterBase*		pcBase;
	size					i;

	pcBase = dynamic_cast<CSculptScatterBase*>(&pScatter->mpObject->mpBase);
	if ((pcBase == NULL) || (uiIndex >= pcBase->NumCopied()))
	{
		return false;
	}
	pBase = OPMalloc<CSculptScatterBase>(&pcBase->MakeSource(LT_Transient));
	pBase->SetSurface(pcBase->GetSurface());
	for (i = 0; i < pcBase->NumCopied(); i++)
	{
		if (i != uiIndex)
		{
			pBase->AddCopied(pcBase->GetCopied(i));
		}
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Remove Copied Object");
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pScatter->mpObject, pScatter->mpObject->mpBase, pBase));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Create's Scatter, Max's: the selected objects are what's copied, and the
// next one clicked is what they're scattered over.  Or it says why they
// can't be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ScatterCommand(void)
{
	const char*	szWhyNot;
	size		i;

	szWhyNot = (mpSelection->NumObjects() == 0) ? "Select what's to be copied first." : NULL;
	for (i = 0; (szWhyNot == NULL) && (i < mpSelection->NumObjects()); i++)
	{
		szWhyNot = WhyNotScattered(mpSelection->GetObjectAt(i));
	}
	if (szWhyNot != NULL)
	{
		mpOperandForm->Refuse(szWhyNot, "Scatter");
		return;
	}
	PickScatter(SCP_Make);
}


//////////////////////////////////////////////////////////////////////////
//
// The next object clicked is for ePick, or if that's so already, no longer.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PickScatter(ESculptScatterPick ePick)
{
	SetTool(IsScatterPicking(ePick) ? Ptr<CSculptTool>() : Ptr<CSculptTool>(OLMalloc<CSculptScatterTool>(Lifetime(), ePick)));
}


bool CSculptPage::IsScatterPicking(ESculptScatterPick ePick)
{
	CSculptScatterTool*	pcTool;

	pcTool = dynamic_cast<CSculptScatterTool*>(&mpTool);
	return (pcTool != NULL) && (pcTool->GetPick() == ePick);
}


Ptr<CSculptScatterForm> CSculptPage::GetScatterForm(void) const { return mpScatterForm; }
Ptr<CSculptTileForm> CSculptPage::GetTileForm(void) const { return mpTileForm; }
Ptr<CSculptMaterialForm> CSculptPage::GetMaterialForm(void) const { return mpMaterialForm; }


//////////////////////////////////////////////////////////////////////////
//
// The object at the view's x, y is what the scatter tool was after, or why
// it can't be is said.  Nothing for no object there.  A surface once picked
// it's back to selecting; objects to copy are clicked one after another.  A
// frozen object can be the surface, as the ground may be frozen so as not to
// be moved by mistake.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PickScatterAt(ESculptScatterPick ePick, int32 x, int32 y)
{
	Ptr<CSculptInstance>	pObject;
	const char*				szWhyNot;

	pObject = PickObject(x, y, ePick == SCP_Copied);
	if (mpCurrent.IsNull() || pObject.IsNull())
	{
		return;
	}
	switch (ePick)
	{
	case SCP_Make:		szWhyNot = MakeScatter(pObject);			break;
	case SCP_Surface:	szWhyNot = SetSurface(mpCurrent, pObject);	break;
	default:			szWhyNot = AddCopied(mpCurrent, pObject);	break;
	}
	if (szWhyNot != NULL)
	{
		mpOperandForm->Refuse(szWhyNot, "Scatter");
	}
	else if (ePick != SCP_Copied)
	{
		SetTool(NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's rows, there while it's a scatter.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowScatter(void)
{
	ShowModifyRow(mpScatterForm, 7, mpScatterForm->Show(mpCurrent));
	mpScatterForm->SetAdding(IsScatterPicking(SCP_Copied));
	mpScatterForm->SetPicking(IsScatterPicking(SCP_Surface));
}

