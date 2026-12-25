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
#ifndef __SCULPT_FIELD_H__
#define __SCULPT_FIELD_H__
#include "StandardLib/Object.h"
#include "StandardLib/UnmanagedField.h"
#include "SupportLib/SolidTexture.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ColourField.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/NumberField.h"
#include "SculptRow.h"
#include "SolidShow.h"


//What kind of thing a field of a solid texture is, from the type its Class() gave it.
enum ESculptFieldKind
{
	SFK_None,		//Nothing a node shows: a structure, an array, a string.
	SFK_Number,		//A float.
	SFK_Whole,		//An integer.
	SFK_Tick,		//A bool.
	SFK_Enum,		//An enum.
	SFK_Vector,		//Three floats.
};


//One number of a solid texture, as a node shows it: a field its Class() names (or one of a vector's three floats), and
//the component it's shown and changed with: a number field, a tick, or for an enum a combo box of its names; or a
//vector said to be a colour (SFS_Colour, an RGB node's), all three floats, with a colour field.  The component's change is the field's: the number is put in the texture,
//the texture is told its fields changed (CSolidTexture::Changed) and the rows that this one has.
class CSculptField : public CSculptRow
{
CONSTRUCTABLE(CSculptField);
DESTRUCTABLE(CSculptField);
protected:
	Ptr<CSolidTexture>	mpTexture;
	CUnmanagedField*	mpcField;  //The texture's class's: there while the class is.
	size				muiElement;  //Which float of a vector.
	SSolidFieldShow*	mpsShow;  //How it is to be shown, NULL with nothing said of it.
	Ptr<CNumberField>	mpNumber;  //One of these four is what it's shown with.
	Ptr<CCheckBox>		mpTick;
	Ptr<CComboBox>		mpChoice;
	Ptr<CColourField>	mpColour;

public:
	void					Init(Ptr<CSolidTexture> pTexture, CUnmanagedField* pcField, size uiElement, SSolidFieldShow* psShow, CSculptNodeRows* pcRows);
	void					Class(void) override;
	void					Free(void) override;

	float64					Get(void);
	void					Set(float64 fValue);
	char*					GetFieldName(void) const;
	Ptr<CSolidTexture>		GetTexture(void) const;
	Ptr<CNumberField>		GetNumber(void) const;  //NULL if it's shown with another, as the next three.
	Ptr<CCheckBox>			GetTick(void) const;
	Ptr<CComboBox>			GetChoice(void) const;
	Ptr<CColourField>		GetColour(void) const;
	void					Show(void) override;

	Ptr<CComponent>			Make(const char* szLabel);
	void					NumberChanged(CNumberField* pcNumber);
	void					Ticked(CCheckBox* pcTick);
	void					Chosen(CComboBox* pcChoice);
	void					ColourChanged(CColourField* pcColour);

	static ESculptFieldKind	Kind(CUnmanagedField* pcField);
	static bool				CanShow(CUnmanagedField* pcField, SSolidFieldShow* psShow);

protected:
	Ptr<CComponent>			MakeNumber(const char* szLabel);
	Ptr<CComponent>			MakeTick(const char* szLabel);
	Ptr<CComponent>			MakeChoice(void);
	Ptr<CComponent>			MakeColour(const char* szLabel);
};


#endif // __SCULPT_FIELD_H__

