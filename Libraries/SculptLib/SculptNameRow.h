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
#ifndef __SCULPT_NAME_ROW_H__
#define __SCULPT_NAME_ROW_H__
#include "StandardLib/Pointer.h"
#include "WindowLib/ColourField.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"
#include "SculptScene.h"


//An object's name and its colour, a swatch beside it, as 3ds Max has them at the top of the Modify tab and in the Create tab.  There's
//nothing in the row while it's of no object.  Its events are called when either is changed with it, not when Show shows them.
class CSculptNameRow : public CForm
{
CONSTRUCTABLE(CSculptNameRow);
DESTRUCTABLE(CSculptNameRow);
protected:
	Ptr<CTextField>						mpName;
	Ptr<CColourField>					mpColour;
	bool								mbShowing;  //It's being given an object's, which isn't the user's change.
	CComponentEvent<CSculptNameRow>		mcNamed;
	CComponentEvent<CSculptNameRow>		mcColoured;

public:
	void								Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void								Class(void) override;
	void								Free(void) override;

	void								Show(Ptr<CSculptInstance> pObject);  //NULL for none.
	Ptr<CTextField>						GetNameField(void) const;
	Ptr<CColourField>					GetColourField(void) const;
	ARGB32								GetColour(void);
	CComponentEvent<CSculptNameRow>*	GetNameEvent(void);
	CComponentEvent<CSculptNameRow>*	GetColourEvent(void);

	static ARGB32						ColourOf(Ptr<CColourField> pField);
	static void							ShowColour(Ptr<CColourField> pField, ARGB32 uiColour);

	void								NameEdited(void);
	void								ColourEdited(void);
};


#endif // __SCULPT_NAME_ROW_H__

