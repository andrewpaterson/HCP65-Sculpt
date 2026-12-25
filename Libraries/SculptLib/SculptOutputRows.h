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
#ifndef __SCULPT_OUTPUT_ROWS_H__
#define __SCULPT_OUTPUT_ROWS_H__
#include "StandardLib/Object.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/NumberField.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTheme.h"


class CSculptNodes;


#define SCULPT_OUTPUT_TITLE	"Material Output"	//What the Output node is called, as Blender calls it.


//The components that show a material's Output node's own settings and change them, wherever they're put, as CSculptNodeRows' are:
//its Displacement, how large the material's image is, and whether the material is two sided.  There are none until Make.
//
//One changed sets it in the nodes it's of (CSculptNodes::SetDisplacement and the like), which show it wherever else it's shown.
//Design page: Docs/sculpt/design.md
class CSculptOutputRows : public CObject
{
CONSTRUCTABLE(CSculptOutputRows);
DESTRUCTABLE(CSculptOutputRows);
protected:
	CSculptNodes*			mpcNodes;  //Held by what holds this.
	Ptr<CNumberField>		mpDisplacement;
	Ptr<CNumberField>		mpTexelsPerUnit;  //The image's texels to a unit,
	Ptr<CNumberField>		mpLargestImage;  //and most a side.
	Ptr<CCheckBox>			mpTwoSided;

public:
	void					Init(CSculptNodes* pcNodes);
	void					Class(void) override;
	void					Free(void) override;

	void					Make(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme);  //Of what the nodes say now, for whoever asked to put somewhere.
	void					Forget(void);
	void					ShowValues(void);

	Ptr<CNumberField>		GetDisplacement(void) const;  //These are NULL while there are none.
	Ptr<CNumberField>		GetTexelsPerUnit(void) const;
	Ptr<CNumberField>		GetLargestImage(void) const;
	Ptr<CCheckBox>			GetTwoSided(void) const;

	void					DisplacementChanged(CNumberField* pcField);
	void					ImageSizeChanged(CNumberField* pcField);
	void					TwoSidedTicked(CCheckBox* pcBox);

protected:
	Ptr<CNumberField>		MakeNumber(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szLabel, float64 fValue, float64 fLeast, float64 fMost, void (CSculptOutputRows::*fChanged)(CNumberField*));
};


#endif // __SCULPT_OUTPUT_ROWS_H__

