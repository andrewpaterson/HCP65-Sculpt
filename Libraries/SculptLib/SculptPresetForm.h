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
#ifndef __SCULPT_PRESET_FORM_H__
#define __SCULPT_PRESET_FORM_H__
#include "WindowLib/ComboBox.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"


//A generator's presets to choose from (CMeshGenerator::GetPresetsName): a tree's species.  Choosing one is something done, not something
//that's so from then on, as the settings it gives can be changed after it.  So the box goes back to showing none.
//
//The Create tab has one in its rollout and the Modify tab one over the stack.  What choosing does is their holders' (GetChosenEvent).
//Design page: Docs/sculpt/design.md
class CSculptPresetForm : public CForm
{
CONSTRUCTABLE(CSculptPresetForm);
DESTRUCTABLE(CSculptPresetForm);
protected:
	int32									miKind;  //Whose they are, SCULPT_NO_KIND for none.
	Ptr<CComboBox>							mpPresets;  //NULL for a kind that has none.
	int32									miChosen;  //The last.
	CComponentEvent<CSculptPresetForm>		mcChosen;

public:
	void									Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void									Class(void) override;
	void									Free(void) override;

	bool									Show(int32 iKind);  //GetSculptKind's.  False, with no row, for one with no presets, or SCULPT_NO_KIND.
	Ptr<CComboBox>							GetBox(void) const;
	int32									GetChosen(void) const;
	CComponentEvent<CSculptPresetForm>*		GetChosenEvent(void);

	void									PresetChosen(void);
};


#endif // __SCULPT_PRESET_FORM_H__

