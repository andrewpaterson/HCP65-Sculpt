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

//CSculptPage's functions for a generator's presets (CMeshGenerator::GetPresetsName), a tree's species.


//////////////////////////////////////////////////////////////////////////
//
// Added to pStep: papObjects, whose bases are pcGenerator's kind, have its
// iPreset'th preset's materials.  A material is called for the preset and
// the slot, Oak Bark, and made if the scene has none of that name, so all
// the oaks share one, as the user has since made it.  A slot the preset
// has no material for, a tree with no blossom's petals, is left as it is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddPresetMaterials(Ptr<CSculptStep> pStep, CArray<CSculptObject>* papObjects, CMeshGenerator* pcGenerator, int32 iPreset)
{
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSolidTexture>		pTexture;
	CChars					szName;
	size					uiNew;
	int32					iSlot;
	size					i;

	if (papObjects->NumElements() == 0)
	{
		return;
	}
	uiNew = 0;
	for (iSlot = 0; iSlot < pcGenerator->NumSlots(); iSlot++)
	{
		pTexture = pcGenerator->MakePresetMaterial(LT_Persistent, iPreset, iSlot);
		if (pTexture.IsNull())
		{
			continue;
		}
		szName.Init(pcGenerator->GetPresetName(iPreset));
		szName.Append(' ');
		szName.Append(pcGenerator->GetSlotName(iSlot));
		pMaterial = mpScene->GetMaterialNamed(szName.Text());
		if (pMaterial.IsNull())
		{
			pMaterial = MakeMaterial(szName.Text(), OPMalloc<CSculptGraph>(pTexture));
			pStep->Add(OLMalloc<CSculptMaterialListEdit>(Lifetime(), pMaterial, mpScene->NumMaterials() + uiNew, true));
			uiNew++;
		}
		szName.Kill();
		for (i = 0; i < papObjects->NumElements(); i++)
		{
			if (papObjects->Get(i)->GetMaterial(iSlot) != pMaterial)
			{
				pStep->Add(OLMalloc<CSculptAssignEdit>(Lifetime(), papObjects->Get(i), iSlot, pMaterial));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of papObjects that's of iKind has its generator's iPreset'th
// preset: its settings, and its materials but for an operand, which has
// none.  One step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::UsePreset(CArray<CSculptObject>* papObjects, int32 iKind, int32 iPreset)
{
	CArray<CSculptObject>	apGiven;
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptBuilt>		pBuilt;
	Ptr<CMeshModifier>		pSettings;
	Ptr<CSculptStep>		pStep;
	CMeshGenerator*			pcGenerator;
	size					i;

	pSettings = GetSculptKind(iKind).fMakeSource(LT_Transient);
	pStep = OLMalloc<CSculptStep>(Lifetime(), static_cast<CMeshGenerator*>(&pSettings)->GetPresetsName());
	apGiven.Init();
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		pObject = papObjects->Get(i);
		if (pObject->mpBase->GetKind() != iKind)
		{
			continue;
		}
		pSettings = pObject->mpBase->MakeSource(LT_Transient);
		pcGenerator = static_cast<CMeshGenerator*>(&pSettings);
		pcGenerator->UsePreset(iPreset);
		if (!pObject->mpBase->IsSame(pcGenerator))
		{
			pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pObject, pObject->mpBase->MakeLike(pcGenerator)));
		}
		pBuilt = mpBuilder->FindBuilt(pObject);
		if (pBuilt.IsNull() || !pBuilt->mbOperand)
		{
			apGiven.Add(pObject);
		}
	}
	AddPresetMaterials(pStep, &apGiven, static_cast<CMeshGenerator*>(&pSettings), iPreset);
	apGiven.Kill();
	if (pStep->mapEdits.NumElements() > 0)
	{
		mpTool->Cancel(this);
		Do(pStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject, just made, has the materials of the preset last chosen in
// Create.  Its settings are Create's, so they're the preset's already.
// Added to pStep, and done.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::GiveCreatePreset(Ptr<CSculptStep> pStep, Ptr<CSculptInstance> pObject)
{
	CArray<CSculptObject>	apObjects;
	Ptr<CMeshModifier>		pSettings;
	size					uiFirst;
	size					i;
	bool					bApplying;

	if ((pObject->mpObject->mpBase->GetKind() != mpCreate->GetKind()) || (mpCreate->GetPreset() == -1))
	{
		return;
	}
	pSettings = mpCreate->GetSettings();
	uiFirst = pStep->mapEdits.NumElements();
	apObjects.Init();
	apObjects.Add(pObject->mpObject);
	AddPresetMaterials(pStep, &apObjects, static_cast<CMeshGenerator*>(&pSettings), mpCreate->GetPreset());
	apObjects.Kill();
	bApplying = BeginApplying();
	for (i = uiFirst; i < pStep->mapEdits.NumElements(); i++)
	{
		pStep->mapEdits.Get(i)->Redo(this);
	}
	EndApplying(bApplying);
}


//////////////////////////////////////////////////////////////////////////
//
// One chosen in the Create tab is what's made next, and what was made last
// while that's current.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreatePresetChosen(CSculptCreatePanel* pcPanel)
{
	CArray<CSculptObject>	apObjects;

	if (GetMadeBase().IsNull())
	{
		return;
	}
	apObjects.Init();
	apObjects.Add(mpMade->mpObject);
	UsePreset(&apObjects, pcPanel->GetKind(), pcPanel->GetPreset());
	apObjects.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One chosen in the Modify tab is every selected object's that's of the
// current one's kind.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PresetChosen(CSculptPresetForm* pcForm)
{
	CArray<CSculptObject>	apObjects;
	size					i;

	apObjects.Init();
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		apObjects.Add(mapModified.Get(i)->mpObject);
	}
	UsePreset(&apObjects, mpCurrent->mpObject->mpBase->GetKind(), pcForm->GetChosen());
	apObjects.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's list, there while its generator has presets.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowPresets(void)
{
	ShowModifyRow(mpPresets, SMR_Presets, mpPresets->Show(mpCurrent.IsNull() ? -1 : mpCurrent->mpObject->mpBase->GetKind()));
}


Ptr<CSculptPresetForm> CSculptPage::GetPresetForm(void) const { return mpPresets; }

