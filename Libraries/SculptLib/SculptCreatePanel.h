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
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"
#include "SceneViewLib/ModifierParameterRows.h"
#include "SculptNameRow.h"
#include "SculptPrimitive.h"


//The command panel's Create tab, as 3ds Max's: a button for each primitive (Geometry), which its page starts making with the
//mouse (CSculptCreateTool); the current object's name and colour; and the chosen primitive's settings.
//
//The settings are what the next is made with, those the mouse doesn't set, and the page has them be the last one made's while it's
//current, so a change of one changes it.  Each primitive keeps its own from one time it's chosen to the next.
class CSculptCreatePanel : public CGridContainer
{
CONSTRUCTABLE(CSculptCreatePanel);
DESTRUCTABLE(CSculptCreatePanel);
protected:
	CArray<CButton>							mapKinds;  //A button for each ESculptPrimitive,
	CArray<CMeshModifier>					mapSettings;  //and its settings, a source of it (SSculptPrimitive::fMakeSource).
	int32									miKind;  //The one whose settings are shown, -1 for none yet.
	int32									miClicked;  //The one whose button was clicked last.
	Ptr<CSculptNameRow>						mpNameRow;
	Ptr<CForm>								mpRollout;
	Ptr<CModifierParameterRows>				mpRows;  //mpRollout's.
	CComponentEvent<CSculptCreatePanel>		mcKindClicked;
	CComponentEvent<CSculptCreatePanel>		mcSettingChanged;

public:
	void									Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void									Class(void) override;
	void									Free(void) override;

	void									ShowKind(ESculptPrimitive eKind);
	int32									GetKind(void) const;
	void									SetHighlighted(int32 iKind);  //The one being made with the mouse, -1 for none.
	Ptr<CMeshModifier>						GetSettings(void);  //The shown kind's, NULL for none.
	void									SetSetting(int32 iSetting, float64 fValue);
	Ptr<CButton>							GetKindButton(ESculptPrimitive eKind);
	Ptr<CSculptNameRow>						GetNameRow(void) const;
	Ptr<CModifierParameterRows>				GetRows(void) const;
	int32									GetClicked(void) const;
	CComponentEvent<CSculptCreatePanel>*	GetKindEvent(void);  //A kind's button was clicked: GetClicked.
	CComponentEvent<CSculptCreatePanel>*	GetSettingEvent(void);  //A setting was changed in the rollout.

	void									KindClicked(CButton* pcButton);
	void									SettingChanged(void);
};


#endif // __SCULPT_CREATE_PANEL_H__

