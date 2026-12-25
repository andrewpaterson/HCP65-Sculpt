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
#include "WindowLib/Label.h"
#include "SculptButtons.h"
#include "SculptTransform.h"
#include "SculptCreatePanel.h"


#define SCULPT_CREATE_COLUMNS	2	//Of the kinds' buttons.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	Ptr<CForm>	pKinds;
	int32		iGap;
	int32		i;

	PreInit();
	CGridContainer::Init(pWindow);
	SetSizedByContent(true);  //What it scrolls over.
	mapKinds.Init();
	mapSettings.Init();
	mapTyped.Init();
	mbTyping = false;
	mcTypedClicked.Init();
	miKind = SCULPT_NO_KIND;
	miClicked = -1;
	mcKindClicked.Init();
	mcSettingChanged.Init();
	mcPresetChosen.Init();

	iGap = psLook->pcTheme->GetMetric(TM_DialogRowGap);
	for (i = 0; i < SCULPT_NUM_KINDS; i++)
	{
		mapSettings.Add(GetSculptKind(i)->fMakeSource(LT_Transient));
		mapTyped.Add(GetSculptKind(i)->fMakeSource(LT_Transient));
		maiPresets[i] = -1;
	}

	pKinds = MakeKinds(psLook);
	mpNameRow = OTMalloc<CSculptNameRow>(pWindow, psLook);
	MakeTyped(psLook);
	mpRollout = OTMalloc<CForm>(pWindow, psLook);
	mpRows = OTMalloc<CModifierParameterRows>(mpRollout, psLook->pcTheme);
	mpRows->GetChangeEvent()->Add(this, &CSculptCreatePanel::SettingChanged);
	mpPresets = OTMalloc<CSculptPresetForm>(pWindow, psLook);
	mpPresets->GetChosenEvent()->Add(this, &CSculptCreatePanel::PresetChosen);

	AddComponent(pKinds, 0, 0, 1, 1, 1, 0);
	AddGap(0, 1, 1, iGap);
	AddComponent(mpNameRow, 0, 2, 1, 1, 1, 0);
	AddGap(0, 3, 1, iGap);
	AddComponent(mpTyped, 0, 4, 1, 1, 1, 0);
	AddGap(0, 5, 1, iGap);
	AddComponent(mpRollout, 0, 6, 1, 1, 1, 0);
	AddComponent(OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), ""), 0, 7, 1, 1, 1, 1);  //What room is left is under the rows.
	SetInsets(4, 6, 4, 6);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// What can be made, a button for each under the heading it's of.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CForm> CSculptCreatePanel::MakeKinds(SDialogLook* psLook)
{
	Ptr<CForm>	pKinds;

	pKinds = OTMalloc<CForm>(mpWindow, psLook);
	pKinds->AddDivider("Geometry");
	mpAutoGrid = pKinds->AddCheckBox("AutoGrid", false);
	pKinds->AddRow(NULL, AddKinds(psLook, 0, SP_NumPrimitives));
	pKinds->AddDivider("Generators");
	pKinds->AddRow(NULL, AddKinds(psLook, SP_NumPrimitives, SG_NumGenerators));
	pKinds->AddDivider("Compound Objects");
	mpCompound = CreateSculptButton(mpWindow, psLook, "Compound");
	mpScatter = CreateSculptButton(mpWindow, psLook, "Scatter");
	pKinds->AddRow(NULL, CreateSculptButtonPair(mpWindow, psLook, mpCompound, mpScatter));
	return pKinds;
}


//////////////////////////////////////////////////////////////////////////
//
// Keyboard Entry: its button, and what it opens.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::MakeTyped(SDialogLook* psLook)
{
	int32	i;

	mpTyped = OTMalloc<CForm>(mpWindow, psLook);
	mpTypedRows = OTMalloc<CModifierParameterRows>(mpTyped, psLook->pcTheme);
	mpTyping = CreateSculptButton(mpWindow, psLook, "Keyboard Entry");
	mpTyping->GetClickEvent()->Add(this, &CSculptCreatePanel::TypingClicked);
	mpCreateTyped = CreateSculptButton(mpWindow, psLook, "Create");
	mpCreateTyped->GetClickEvent()->Add(this, &CSculptCreatePanel::TypedClicked);
	for (i = 0; i < 3; i++)
	{
		mapPlace[i] = OTMalloc<CNumberField>(mpWindow, psLook->pcTheme, gaszSculptAxes[i], 0.0);
		mapPlace[i]->SetAlignment(CSH_Stretch, CSV_Center);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A button for each of the kinds from iFirst that's made with the mouse, in
// columns as wide as each other.  A kind that isn't has none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CSculptCreatePanel::AddKinds(SDialogLook* psLook, int32 iFirst, int32 iNumKinds)
{
	Ptr<CGridContainer>	pButtons;
	Ptr<CButton>		pButton;
	int32				iButton;
	int32				iColumn;
	int32				iRow;
	int32				i;

	pButtons = OTMalloc<CGridContainer>(mpWindow);
	pButtons->SetAlignment(CSH_Stretch, CSV_Center);
	iButton = 0;
	for (i = 0; i < iNumKinds; i++)
	{
		if (GetSculptKind(iFirst + i)->iNumSteps == 0)
		{
			mapKinds.Add(Ptr<CButton>());
			continue;
		}
		iColumn = iButton % SCULPT_CREATE_COLUMNS;
		iRow = iButton / SCULPT_CREATE_COLUMNS;
		iButton++;
		pButton = CreateSculptButton(mpWindow, psLook, GetSculptKind(iFirst + i)->szName);
		pButton->SetDesiredSize(0, -1);  //So the columns are as wide as each other.
		pButton->GetClickEvent()->Add(this, &CSculptCreatePanel::KindClicked);
		pButtons->AddComponent(pButton, 2 * iColumn, 2 * iRow, 1, 1, 1, 0);
		if (iColumn == 0)
		{
			pButtons->AddGap(1, 2 * iRow, psLook->pcTheme->GetMetric(TM_DialogRowGap), 1);
		}
		mapKinds.Add(pButton);
	}
	return pButtons;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::Class(void)
{
	CGridContainer::Class();
	M_Embedded(mapKinds);
	M_Embedded(mapSettings);
	U_Int32(miKind);
	U_Int32(miClicked);
	M_Pointer(mpNameRow);
	M_Pointer(mpRollout);
	M_Pointer(mpRows);
	M_Pointer(mpPresets);
	U_Data(int32[SCULPT_NUM_KINDS], maiPresets);
	M_Pointer(mpAutoGrid);
	M_Pointer(mpCompound);
	M_Pointer(mpScatter);
	M_Pointer(mpTyped);
	M_Pointer(mpTyping);
	M_Pointer(mapPlace[0]);
	M_Pointer(mapPlace[1]);
	M_Pointer(mapPlace[2]);
	M_Pointer(mpTypedRows);
	M_Pointer(mpCreateTyped);
	M_Embedded(mapTyped);
	U_Bool(mbTyping);
	U_Unknown(CComponentEvent<CSculptCreatePanel>, mcKindClicked);
	U_Unknown(CComponentEvent<CSculptCreatePanel>, mcSettingChanged);
	U_Unknown(CComponentEvent<CSculptCreatePanel>, mcTypedClicked);
	U_Unknown(CComponentEvent<CSculptCreatePanel>, mcPresetChosen);
}


void CSculptCreatePanel::Free(void)
{
	size	i;

	for (i = 0; i < mapKinds.NumElements(); i++)
	{
		if (mapKinds.Get(i).IsNotNull())
		{
			mapKinds.Get(i)->GetClickEvent()->Remove(this);
		}
	}
	if (mpRows.IsNotNull())
	{
		mpRows->GetChangeEvent()->Remove(this);
	}
	if (mpPresets.IsNotNull())
	{
		mpPresets->GetChosenEvent()->Remove(this);
	}
	if (mpTyping.IsNotNull())
	{
		mpTyping->GetClickEvent()->Remove(this);
	}
	if (mpCreateTyped.IsNotNull())
	{
		mpCreateTyped->GetClickEvent()->Remove(this);
	}
	mcPresetChosen.Kill();
	mcTypedClicked.Kill();
	mcSettingChanged.Kill();
	mcKindClicked.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The rollout has iKind's settings.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::ShowKind(int32 iKind)
{
	if (miKind == iKind)
	{
		return;
	}
	miKind = iKind;
	mpRollout->RemoveAllRows();
	mpRows->Forget();
	mpRollout->AddDivider(GetSculptKind(iKind)->szName);
	if (mpPresets->Show(iKind))
	{
		mpRollout->AddRow(NULL, mpPresets);
	}
	mpRows->Add(mapSettings.Get(iKind));
	mpRollout->InvalidateLayout();
	ShowTyped();
}


//////////////////////////////////////////////////////////////////////////
//
// Keyboard Entry's rows: its button once there's a primitive to make, and
// while it's open where it's to be, its dimensions and Create.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::ShowTyped(void)
{
	Ptr<CMeshModifier>	pTyped;
	int32				i;

	mpTyped->RemoveAllRows();
	mpTypedRows->Forget();
	mpTyping->SetHighlighted(mbTyping);
	if (miKind != SCULPT_NO_KIND)
	{
		mpTyped->AddRow(NULL, mpTyping);
		if (mbTyping)
		{
			for (i = 0; i < 3; i++)
			{
				mpTyped->AddRow(NULL, mapPlace[i]);
			}
			pTyped = mapTyped.Get(miKind);
			for (i = 0; i < pTyped->NumParameters(); i++)
			{
				if (pTyped->GetParameter(i)->eUnits == MMPU_Length)
				{
					mpTypedRows->AddParameter(pTyped, i);
				}
			}
			mpTyped->AddRow(NULL, mpCreateTyped);
		}
	}
	mpTyped->InvalidateLayout();
}


void CSculptCreatePanel::SetTyping(bool bTyping)
{
	mbTyping = bTyping;
	ShowTyped();
}


Ptr<CMeshModifier> CSculptCreatePanel::GetTyped(SFloat32Vec3* psPosition)
{
	Ptr<CMeshModifier>	pTyped;
	int32				i;

	pTyped = mapTyped.Get(miKind);
	for (i = 0; i < pTyped->NumParameters(); i++)
	{
		if (pTyped->GetParameter(i)->eUnits != MMPU_Length)
		{
			pTyped->SetParameterValue(i, GetSettings()->GetParameterValue(i));
		}
	}
	psPosition->Init((float32)mapPlace[0]->GetValue(), (float32)mapPlace[1]->GetValue(), (float32)mapPlace[2]->GetValue());
	return pTyped;
}


void CSculptCreatePanel::SetHighlighted(int32 iKind)
{
	int32	i;

	for (i = 0; i < SCULPT_NUM_KINDS; i++)
	{
		if (mapKinds.Get(i).IsNotNull())
		{
			mapKinds.Get(i)->SetHighlighted(i == iKind);
		}
	}
}


Ptr<CMeshModifier> CSculptCreatePanel::GetSettings(void)
{
	return (miKind == SCULPT_NO_KIND) ? Ptr<CMeshModifier>() : mapSettings.Get(miKind);
}


//////////////////////////////////////////////////////////////////////////
//
// Set by the mouse, or by the object whose they are: no change of the
// user's in the rollout, which shows it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::SetSetting(int32 iSetting, float64 fValue)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSettings();
	if (pSettings->GetParameterValue(iSetting) != fValue)
	{
		pSettings->SetParameterValue(iSetting, fValue);
		mpRows->ShowValues();
	}
}


int32 CSculptCreatePanel::GetPreset(void) const { return (miKind == SCULPT_NO_KIND) ? -1 : maiPresets[miKind]; }
Ptr<CSculptPresetForm> CSculptCreatePanel::GetPresetForm(void) const { return mpPresets; }
CComponentEvent<CSculptCreatePanel>* CSculptCreatePanel::GetPresetEvent(void) { return &mcPresetChosen; }
int32 CSculptCreatePanel::GetKind(void) const { return miKind; }
int32 CSculptCreatePanel::GetClicked(void) const { return miClicked; }
Ptr<CButton> CSculptCreatePanel::GetKindButton(int32 iKind) { return mapKinds.Get(iKind); }
Ptr<CSculptNameRow> CSculptCreatePanel::GetNameRow(void) const { return mpNameRow; }
Ptr<CModifierParameterRows> CSculptCreatePanel::GetRows(void) const { return mpRows; }
CComponentEvent<CSculptCreatePanel>* CSculptCreatePanel::GetKindEvent(void) { return &mcKindClicked; }
CComponentEvent<CSculptCreatePanel>* CSculptCreatePanel::GetSettingEvent(void) { return &mcSettingChanged; }
CComponentEvent<CSculptCreatePanel>* CSculptCreatePanel::GetTypedEvent(void) { return &mcTypedClicked; }
bool CSculptCreatePanel::IsAutoGrid(void) { return mpAutoGrid->IsTicked(); }
Ptr<CCheckBox> CSculptCreatePanel::GetAutoGrid(void) const { return mpAutoGrid; }
Ptr<CButton> CSculptCreatePanel::GetCompoundButton(void) const { return mpCompound; }
Ptr<CButton> CSculptCreatePanel::GetScatterButton(void) const { return mpScatter; }
Ptr<CButton> CSculptCreatePanel::GetTypingButton(void) const { return mpTyping; }
Ptr<CButton> CSculptCreatePanel::GetCreateTypedButton(void) const { return mpCreateTyped; }
Ptr<CNumberField> CSculptCreatePanel::GetPlaceField(int32 iAxis) const { return mapPlace[iAxis]; }
Ptr<CModifierParameterRows> CSculptCreatePanel::GetTypedRows(void) const { return mpTypedRows; }
void CSculptCreatePanel::SettingChanged(void) { mcSettingChanged.Call(this); }
void CSculptCreatePanel::TypedClicked(void) { mcTypedClicked.Call(this); }
void CSculptCreatePanel::TypingClicked(void) { SetTyping(!mbTyping); }


void CSculptCreatePanel::PresetChosen(void)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSettings();
	maiPresets[miKind] = mpPresets->GetChosen();
	static_cast<CMeshGenerator*>(&pSettings)->UsePreset(maiPresets[miKind]);
	mpRows->ShowValues();
	pSettings = mapTyped.Get(miKind);
	static_cast<CMeshGenerator*>(&pSettings)->UsePreset(maiPresets[miKind]);
	mpTypedRows->ShowValues();
	mcPresetChosen.Call(this);
}


void CSculptCreatePanel::KindClicked(CButton* pcButton)
{
	int32	i;

	for (i = 0; i < SCULPT_NUM_KINDS; i++)
	{
		if (&mapKinds.Get(i) == pcButton)
		{
			miClicked = i;
			mcKindClicked.Call(this);
			return;
		}
	}
}

