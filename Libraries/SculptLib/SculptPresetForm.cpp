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
#include "WindowLib/Window.h"
#include "SculptGenerator.h"
#include "SculptPresetForm.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPresetForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	PreInit();
	CForm::Init(pWindow, psLook);
	SetAlignment(CSH_Stretch, CSV_Center);
	miKind = SCULPT_NO_KIND;
	mpPresets = NULL;
	miChosen = -1;
	mcChosen.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPresetForm::Class(void)
{
	CForm::Class();
	U_Int32(miKind);
	M_Pointer(mpPresets);
	U_Int32(miChosen);
	U_Unknown(CComponentEvent<CSculptPresetForm>, mcChosen);
}


void CSculptPresetForm::Free(void)
{
	if (mpPresets.IsNotNull())
	{
		mpPresets->GetSelectionEvent()->Remove(this);
	}
	mcChosen.Kill();
	CForm::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The row is made again only for another kind.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPresetForm::Show(int32 iKind)
{
	Ptr<CMeshModifier>	pSource;
	CMeshGenerator*		pcGenerator;
	int32				i;

	if (iKind == miKind)
	{
		return mpPresets.IsNotNull();
	}
	miKind = iKind;
	RemoveAllRows();
	if (mpPresets.IsNotNull())
	{
		mpPresets->GetSelectionEvent()->Remove(this);
		mpPresets = NULL;
	}
	if (iKind == SCULPT_NO_KIND)
	{
		return false;
	}
	pSource = GetSculptKind(iKind)->fMakeSource(LT_Transient);
	pcGenerator = dynamic_cast<CMeshGenerator*>(&pSource);
	if ((pcGenerator == NULL) || (pcGenerator->GetPresetsName() == NULL))
	{
		return false;
	}
	mpPresets = AddComboBox(pcGenerator->GetPresetsName(), NULL, 0, -1);
	for (i = 0; i < pcGenerator->NumPresets(); i++)
	{
		mpPresets->AddItem(pcGenerator->GetPresetName(i));
	}
	mpPresets->Select(-1);  //The first item added was selected.
	mpPresets->GetSelectionEvent()->Add(this, &CSculptPresetForm::PresetChosen);
	return true;
}


Ptr<CComboBox> CSculptPresetForm::GetBox(void) const { return mpPresets; }
int32 CSculptPresetForm::GetChosen(void) const { return miChosen; }
CComponentEvent<CSculptPresetForm>* CSculptPresetForm::GetChosenEvent(void) { return &mcChosen; }


void CSculptPresetForm::PresetChosen(void)
{
	miChosen = mpPresets->GetSelected();
	mpPresets->Select(-1);
	mcChosen.Call(this);
}

