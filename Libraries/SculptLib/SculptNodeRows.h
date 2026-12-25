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
#ifndef __SCULPT_NODE_ROWS_H__
#define __SCULPT_NODE_ROWS_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "WindowLib/ComponentEvent.h"
#include "SculptField.h"
#include "SculptGraph.h"
#include "SculptRamp.h"
#include "SculptRow.h"
#include "SculptValue.h"


//The components that show the settings of a material's nodes and change them, wherever they're put: a node's box
//(CSculptNodes) or the Material tab (CSculptMaterialForm).
//
//MakeSettings makes a texture's: a row for each field its Class() names that a node can show (CSculptField), a number
//field for a number, three for a vector, a tick for a bool, a combo box for an enum, and for a ramp its keys, which are
//an array and no field of that kind, a colour ramp bar (CSculptRamp).  MakeValue makes the one that shows an input's own
//value (CSculptValue).  What they're put in is their holder's.
//
//A row changed puts what it says in the texture and calls the change event.  ShowValues shows what the textures have
//now, when something else set them: the same setting's row in the other place, or another row of it here.
//Design page: Docs/sculpt/design.md
class CSculptNodeRows : public CObject
{
CONSTRUCTABLE(CSculptNodeRows);
DESTRUCTABLE(CSculptNodeRows);
protected:
	CComponent*							mpcIn;  //The rows are made in its window, which is another once its panel is floated.  Not held.
	Ptr<CWindowTheme>					mpTheme;
	CArray<CSculptRow>					mapRows;  //Every one:
	CArray<CSculptField>				mapFields;  //the settings,
	CArray<CSculptValue>				mapValues;  //the inputs' own values
	CArray<CSculptRamp>					mapRamps;  //and the ramps' keys.
	CSculptRow*							mpcChanging;  //One of them, while it says it's changed; not held.
	CComponentEvent<CSculptNodeRows>	mcChanged;

public:
	void								Init(CComponent* pcIn, Ptr<CWindowTheme> pTheme);
	void								Class(void) override;
	void								Free(void) override;

	void								MakeSettings(Ptr<CSolidTexture> pTexture, CArray<CComponent>* papRows);
	Ptr<CComponent>						MakeValue(Ptr<CSculptGraph> pGraph, Ptr<CSculptNode> pNode, size uiInput, const char* szLabel);
	void								Forget(void);
	void								ShowValues(void);
	CComponentEvent<CSculptNodeRows>*	GetChangeEvent(void);

	size								NumFields(void);
	Ptr<CSculptField>					GetField(size uiIndex);
	Ptr<CSculptValue>					FindValue(CSculptNode* pcNode, size uiInput);
	Ptr<CSculptRamp>					FindRamp(CSolidTexture* pcTexture);

	Ptr<CWindow>						GetWindow(void);  //What the rows are made with.
	Ptr<CWindowTheme>					GetTheme(void) const;
	void								RowChanged(CSculptRow* pcRow);

protected:
	void								AddField(CArray<CComponent>* papRows, Ptr<CSolidTexture> pTexture, CUnmanagedField* pcField, size uiElement, SSolidFieldShow* psShow, const char* szLabel);
};


#endif // __SCULPT_NODE_ROWS_H__

