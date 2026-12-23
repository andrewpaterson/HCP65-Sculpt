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
#include "SculptPanel.h"
#include "SculptCreatePanel.h"


#define SCULPT_CREATE_COLUMNS	2	//Of the kinds' buttons.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	Ptr<CForm>			pKinds;
	Ptr<CGridContainer>	pButtons;
	Ptr<CButton>		pButton;
	int32				iGap;
	int32				i;

	PreInit();
	CGridContainer::Init(pWindow);
	mapKinds.Init();
	mapSettings.Init();
	miKind = -1;
	miClicked = -1;
	mcKindClicked.Init();
	mcSettingChanged.Init();

	iGap = psLook->pcTheme->GetMetric(TM_DialogRowGap);
	pButtons = OTMalloc<CGridContainer>(pWindow);
	pButtons->SetAlignment(CSH_Stretch, CSV_Center);
	for (i = 0; i < SP_NumPrimitives; i++)
	{
		pButton = OTMalloc<CButton>(pWindow, psLook->pcTheme, GetSculptPrimitive(i)->szName);
		pButton->SetDesiredSize(0, -1);  //So the columns are as wide as each other.
		pButton->SetAlignment(CSH_Stretch, CSV_Center);
		pButton->GetClickEvent()->Add(this, &CSculptCreatePanel::KindClicked);
		pButtons->AddComponent(pButton, 2 * (i % SCULPT_CREATE_COLUMNS), 2 * (i / SCULPT_CREATE_COLUMNS), 1, 1, 1, 0);
		if (i % SCULPT_CREATE_COLUMNS == 0)
		{
			pButtons->AddGap(1, 2 * (i / SCULPT_CREATE_COLUMNS), iGap, 1);
		}
		mapKinds.Add(pButton);
		mapSettings.Add(GetSculptPrimitive(i)->fMakeSource(LT_Transient));
	}

	pKinds = OTMalloc<CForm>(pWindow, psLook);
	pKinds->AddDivider("Geometry");
	pKinds->AddRow(NULL, pButtons);
	mpNameRow = OTMalloc<CSculptNameRow>(pWindow, psLook);
	mpRollout = OTMalloc<CForm>(pWindow, psLook);
	mpRows = OTMalloc<CModifierParameterRows>(mpRollout, psLook->pcTheme);
	mpRows->GetChangeEvent()->Add(this, &CSculptCreatePanel::SettingChanged);

	AddComponent(pKinds, 0, 0, 1, 1, 1, 0);
	AddGap(0, 1, 1, iGap);
	AddComponent(mpNameRow, 0, 2, 1, 1, 1, 0);
	AddGap(0, 3, 1, iGap);
	AddComponent(mpRollout, 0, 4, 1, 1, 1, 0);
	AddComponent(OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), ""), 0, 5, 1, 1, 1, 1);  //What room is left is under the rows.
	SetInsets(4, 6, 4, 6);
	SetDesiredSize(SCULPT_PANEL_WIDTH, -1);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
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
	U_Unknown(CComponentEvent<CSculptCreatePanel>, mcKindClicked);
	U_Unknown(CComponentEvent<CSculptCreatePanel>, mcSettingChanged);
}


void CSculptCreatePanel::Free(void)
{
	size	i;

	for (i = 0; i < mapKinds.NumElements(); i++)
	{
		mapKinds.Get(i)->GetClickEvent()->Remove(this);
	}
	if (mpRows.IsNotNull())
	{
		mpRows->GetChangeEvent()->Remove(this);
	}
	mcSettingChanged.Kill();
	mcKindClicked.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The rollout has eKind's settings.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCreatePanel::ShowKind(ESculptPrimitive eKind)
{
	if (miKind == eKind)
	{
		return;
	}
	miKind = eKind;
	mpRollout->RemoveAllRows();
	mpRows->Forget();
	mpRollout->AddDivider(GetSculptPrimitive(eKind)->szName);
	mpRows->Add(mapSettings.Get(eKind));
	mpRollout->InvalidateLayout();
}


void CSculptCreatePanel::SetHighlighted(int32 iKind)
{
	int32	i;

	for (i = 0; i < SP_NumPrimitives; i++)
	{
		mapKinds.Get(i)->SetHighlighted(i == iKind);
	}
}


Ptr<CMeshModifier> CSculptCreatePanel::GetSettings(void)
{
	return (miKind == -1) ? Ptr<CMeshModifier>() : mapSettings.Get(miKind);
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


int32 CSculptCreatePanel::GetKind(void) const { return miKind; }
int32 CSculptCreatePanel::GetClicked(void) const { return miClicked; }
Ptr<CButton> CSculptCreatePanel::GetKindButton(ESculptPrimitive eKind) { return mapKinds.Get(eKind); }
Ptr<CSculptNameRow> CSculptCreatePanel::GetNameRow(void) const { return mpNameRow; }
Ptr<CModifierParameterRows> CSculptCreatePanel::GetRows(void) const { return mpRows; }
CComponentEvent<CSculptCreatePanel>* CSculptCreatePanel::GetKindEvent(void) { return &mcKindClicked; }
CComponentEvent<CSculptCreatePanel>* CSculptCreatePanel::GetSettingEvent(void) { return &mcSettingChanged; }
void CSculptCreatePanel::SettingChanged(void) { mcSettingChanged.Call(this); }


void CSculptCreatePanel::KindClicked(CButton* pcButton)
{
	int32	i;

	for (i = 0; i < SP_NumPrimitives; i++)
	{
		if (&mapKinds.Get(i) == pcButton)
		{
			miClicked = i;
			mcKindClicked.Call(this);
			return;
		}
	}
}

