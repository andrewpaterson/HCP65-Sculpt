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


//CSculptPage's functions for making an object with the mouse or from the Create tab.


//////////////////////////////////////////////////////////////////////////
//
// An object of its own CSculptObject, of pBase with no modifiers, named and
// coloured as the scene's next.  It's in no scene yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::NewInstance(Ptr<CSculptBase> pBase, Ptr<CSculptMaterial> pMaterial, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pInstance;
	CChars					szName;

	mpScene->NewName(pBase->GetKindName(), false, &szName);
	pInstance = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), pMaterial), pParent);
	szName.Kill();
	pInstance->muiColour = SculptObjectColour(mpScene->NumObjects());
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// An object of pBase, with no material, being made with the mouse: it's
// drawn, and isn't the scene's until it's kept, so nothing else that's
// done meanwhile meets it.  Its name and colour are the next.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::DrawMaking(Ptr<CSculptBase> pBase, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation)
{
	Ptr<CSculptInstance>	pMaking;

	pMaking = NewInstance(pBase, Ptr<CSculptMaterial>(), Ptr<CSculptInstance>());
	pMaking->msPosition = *psPosition;
	pMaking->msRotation = *psRotation;
	DrawObject(pMaking);
	return pMaking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DropMaking(Ptr<CSculptInstance> pObject)
{
	mpBuilder->Removed(pObject);
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What was being made is the scene's, and all that's selected: a step,
// Create, already done.  Or, made on a compound's surface, it's pCompound's
// last operand, a union, where it is.  The Create tab's settings are its.
// It has the materials of the preset chosen in Create, if one was.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepMaking(Ptr<CSculptInstance> pObject, Ptr<CSculptInstance> pCompound)
{
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptStep>		pStep;

	if (pCompound.IsNotNull())
	{
		mpBuilder->Removed(pObject);
		CSculptBuilder::PlaceUnder(&pObject, pCompound);
		pObject->mpParent = pCompound;
		KeepOperand(pCompound, pObject, SOO_Union);
		mpMade = pObject;
		ShowMade();
		return;
	}
	pAfter = OLMalloc<CSculptSelection>(Lifetime(), pObject);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Create");
	pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pObject, mpScene->NumObjects(), true));
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	mpScene->mpObjects->Add(pObject);
	mpExplorer->Changed(true);
	GiveCreatePreset(pStep, pObject);
	mpHistory->Add(pStep);
	mpMade = pObject;
	ApplySelection(pAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the Create tab's buttons: its kind is made with the mouse
// from now, or no longer if it was already.  What was made last isn't
// what the settings are of, as the next will be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreateClicked(CSculptCreatePanel* pcPanel)
{
	CSculptCreateTool*	pcTool;
	int32				iKind;

	iKind = pcPanel->GetClicked();
	pcTool = dynamic_cast<CSculptCreateTool*>(&mpTool);
	if ((pcTool != NULL) && (pcTool->GetKind() == iKind))
	{
		SetTool(NULL);
		return;
	}
	mpMade = NULL;
	pcPanel->ShowKind(iKind);
	SetTool(OLMalloc<CSculptCreateTool>(Lifetime(), iKind));
}


//////////////////////////////////////////////////////////////////////////
//
// The base of what Create made last, while it's current and of the kind
// Create shows.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBase> CSculptPage::GetMadeBase(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	if (mpMade.IsNull() || pObject.IsNull() || (pObject->mpBase->GetKind() == SCULPT_NO_KIND) || (pObject->mpBase->GetKind() != mpCreate->GetKind()))
	{
		return NULL;
	}
	return pObject->mpBase;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting in the Create tab is the object's it made last, while that's
// current: another base, a step, a drag's changes being one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreateSettingChanged(CSculptCreatePanel* pcPanel)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptBase>	pAfter;
	Ptr<CMeshModifier>	pSettings;

	pBase = GetMadeBase();
	pSettings = pcPanel->GetSettings();
	if (pBase.IsNull() || pBase->IsSame(&pSettings))
	{
		return;
	}
	pAfter = pBase->MakeLike(&pSettings);
	DoEdit("Parameter Change", OLMalloc<CSculptBaseEdit>(Lifetime(), mpMade->mpObject, pAfter), true);
}


//////////////////////////////////////////////////////////////////////////
//
// Keyboard Entry's Create: what's typed is made, as one the mouse
// makes is.  Something part way made with the mouse is dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreateTyped(CSculptCreatePanel* pcPanel)
{
	Ptr<CMeshModifier>	pTyped;
	SFloat32Vec3		sPosition;
	SFloat32Vec3		sRotation;

	mpTool->Cancel(this);
	pTyped = pcPanel->GetTyped(&sPosition);
	sRotation.Zero();
	KeepMaking(DrawMaking(MakeSculptBase(pcPanel->GetKind(), &pTyped), &sPosition, &sRotation));
	ShowMade();
}


//////////////////////////////////////////////////////////////////////////
//
// The Create tab's settings are as what it made last has them, if they
// were changed elsewhere: undone, or in the Modify tab.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowMade(void)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CMeshModifier>	pSettings;
	int32				i;

	pBase = GetMadeBase();
	if (pBase.IsNull())
	{
		return;
	}
	pSettings = pBase->MakeSource(LT_Transient);
	for (i = 0; i < pSettings->NumParameters(); i++)
	{
		mpCreate->SetSetting(i, pSettings->GetParameterValue(i));
	}
}

