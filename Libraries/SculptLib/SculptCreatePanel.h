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
#ifndef __SCULPT_CREATE_PANEL_H__
#define __SCULPT_CREATE_PANEL_H__
#include "StandardLib/Pointer.h"
#include "WindowLib/Button.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"
#include "WindowLib/NumberField.h"
#include "SceneViewLib/ModifierParameterRows.h"
#include "SculptNameRow.h"
#include "SculptGenerator.h"
#include "SculptPresetForm.h"


//The command panel's Create tab, as 3ds Max's: a button for each primitive (Geometry) and each generator, which its page starts
//making with the mouse (CSculptCreateTool); the current object's name and colour; and the chosen kind's settings.
//
//AutoGrid has the next stand on the face its drag begins on.  Keyboard Entry, opened by its button, has where the next is to be and its
//dimensions as numbers of their own, and a button that makes it of them and of the settings' segments.
//
//The settings are what the next is made with, those the mouse doesn't set, and the page has them be the last one made's while it's
//current, so a change of one changes it.  Each kind keeps its own from one time it's chosen to the next, and the preset last chosen for it
//(CSculptPresetForm), whose materials the next is given.
class CSculptCreatePanel : public CGridContainer
{
CONSTRUCTABLE(CSculptCreatePanel);
DESTRUCTABLE(CSculptCreatePanel);
protected:
	CArray<CButton>							mapKinds;  //A button for each of GetSculptKind's,
	CArray<CMeshModifier>					mapSettings;  //and its settings, a source of it (SSculptKind::fMakeSource).
	int32									miKind;  //The one whose settings are shown, SCULPT_NO_KIND for none yet.
	int32									miClicked;  //The one whose button was clicked last.
	Ptr<CSculptNameRow>						mpNameRow;
	Ptr<CForm>								mpRollout;
	Ptr<CSculptPresetForm>					mpPresets;  //In mpRollout, for a kind that has some.
	int32									maiPresets[SCULPT_NUM_KINDS];  //Each kind's last chosen, -1 for none.
	Ptr<CModifierParameterRows>				mpRows;  //mpRollout's.
	Ptr<CCheckBox>							mpAutoGrid;
	Ptr<CButton>							mpCompound;  //Compound Objects, a list of their own as in Max,
	Ptr<CButton>							mpScatter;  //and the other of them.
	Ptr<CForm>								mpTyped;  //Keyboard Entry: its button, and under it while it's open
	Ptr<CButton>							mpTyping;
	Ptr<CNumberField>						mapPlace[3];  //where, x, y and z,
	Ptr<CModifierParameterRows>				mpTypedRows;  //the dimensions,
	Ptr<CButton>							mpCreateTyped;  //and the button that makes it.
	CArray<CMeshModifier>					mapTyped;  //Each kind's typed dimensions, in a source of it.
	bool									mbTyping;  //It's open.
	CComponentEvent<CSculptCreatePanel>		mcKindClicked;
	CComponentEvent<CSculptCreatePanel>		mcSettingChanged;
	CComponentEvent<CSculptCreatePanel>		mcTypedClicked;
	CComponentEvent<CSculptCreatePanel>		mcPresetChosen;

public:
	void									Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void									Class(void) override;
	void									Free(void) override;

	void									ShowKind(int32 iKind);
	int32									GetKind(void) const;
	void									SetHighlighted(int32 iKind);  //The one being made with the mouse, SCULPT_NO_KIND for none.
	Ptr<CMeshModifier>						GetSettings(void);  //The shown kind's, NULL for none.
	void									SetSetting(int32 iSetting, float64 fValue);
	int32									GetPreset(void) const;  //The shown kind's last chosen, -1 for none.
	Ptr<CSculptPresetForm>					GetPresetForm(void) const;
	Ptr<CButton>							GetKindButton(int32 iKind);
	Ptr<CSculptNameRow>						GetNameRow(void) const;
	Ptr<CModifierParameterRows>				GetRows(void) const;
	int32									GetClicked(void) const;
	bool									IsAutoGrid(void);
	Ptr<CCheckBox>							GetAutoGrid(void) const;
	Ptr<CButton>							GetCompoundButton(void) const;  //The page listens to its clicks.
	Ptr<CButton>							GetScatterButton(void) const;  //The page listens to its clicks.
	void									SetTyping(bool bTyping);  //Keyboard Entry is open.
	Ptr<CButton>							GetTypingButton(void) const;
	Ptr<CButton>							GetCreateTypedButton(void) const;
	Ptr<CNumberField>						GetPlaceField(int32 iAxis) const;
	Ptr<CModifierParameterRows>				GetTypedRows(void) const;
	Ptr<CMeshModifier>						GetTyped(SFloat32Vec3* psPosition);  //What's typed, with the settings' segments.
	CComponentEvent<CSculptCreatePanel>*	GetKindEvent(void);  //A kind's button was clicked: GetClicked.
	CComponentEvent<CSculptCreatePanel>*	GetSettingEvent(void);  //A setting was changed in the rollout.
	CComponentEvent<CSculptCreatePanel>*	GetPresetEvent(void);  //A preset was chosen, and the settings are its: GetPreset.
	CComponentEvent<CSculptCreatePanel>*	GetTypedEvent(void);  //Keyboard Entry's Create was clicked.

	void									KindClicked(CButton* pcButton);
	void									SettingChanged(void);
	void									PresetChosen(void);
	void									TypingClicked(void);
	void									TypedClicked(void);

protected:
	void									ShowTyped(void);
	Ptr<CForm>								MakeKinds(SDialogLook* psLook);
	void									MakeTyped(SDialogLook* psLook);
	Ptr<CGridContainer>						AddKinds(SDialogLook* psLook, int32 iFirst, int32 iNumKinds);
};


#endif // __SCULPT_CREATE_PANEL_H__

