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
#ifndef __SCULPT_MODIFIERS_H__
#define __SCULPT_MODIFIERS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayFloat64.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "SupportLib/MeshEditor.h"


#define SCULPT_MODIFIERS_SAME	1e-6	//Parameters closer than this share of the larger are the same (Same).


//The user's modifiers in a Sculpt stack (CSculptBake::MakeEditor's, between Sculpt's own at the bottom and the top) as
//values: each one's class, its flags (on, always shown) and its parameters.  It holds no modifier, so the stack changing
//doesn't change it: a step of the page's history keeps one (CSculptStep), and a Sculpt file holds one (CSculptDocument).
//Give puts modifiers of those classes, made from SupportLib's Modifier list and given those parameters, in place of a
//stack's own, as every listed modifier's settings are its parameters; a class that isn't listed (a newer Sculpt's) is
//passed over.  Same says whether a stack's modifiers are these, and if not whether only their parameters differ (a
//setting changed, which the page's history keeps as one step while it's dragged).  Parameters are the same within
//SCULPT_MODIFIERS_SAME of each other, as an angle kept in radians and given in degrees comes back a little different.
//"Show end result" isn't kept: it says what's looked at, not what's made, as which tab is shown.
//
//Its own Save writes the values, so a file holds no modifier objects and needs none of their classes to be read; in a
//file with field descriptions that's a block of the version SaveVersion says, so it may gain more later.
//Design page: Docs/sculpt/design.md
class CSculptModifiers : public CObject
{
CONSTRUCTABLE(CSculptModifiers);
DESTRUCTABLE(CSculptModifiers);
protected:
	CArrayChars		maszClasses;  //Each modifier's class, from the bottom up,
	CArrayInt		maiFlags;  //its flags (MESH_MODIFIER_ENABLED and MESH_MODIFIER_ALWAYS_SHOWN),
	CArrayInt		maiNumParameters;  //how many parameters it has,
	CArrayFloat64	mafParameters;  //and their values, all the modifiers' one after another.

public:
	void	Init(void);  //None.
	void	Init(CMeshEditor* pcEditor);  //pcEditor's, a stack CSculptBake::MakeEditor made.
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	int32		NumModifiers(void);
	const char*	GetModifierClass(int32 iModifier);
	float64		GetParameter(int32 iModifier, int32 iParameter);
	void		Give(CMeshEditor* pcEditor);
	bool		Same(CMeshEditor* pcEditor, bool* pbSameKinds = NULL);

protected:
	void		InitArrays(void);
	int32		FirstParameter(int32 iModifier);
	int32		ListedIndex(int32 iModifier);
	static int	StackFlags(CMeshEditor* pcEditor, int32 iModifier);
};


#endif // __SCULPT_MODIFIERS_H__

