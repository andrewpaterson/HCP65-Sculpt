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


//The Modify tab's stack (CSculptJob::MakeEditor's) as values: the parameters of Sculpt's own at the bottom, the base row
//(the shape's meshing, SculptPlan.txt M5, kept for a primitive too though it's shown only while its material displaces it), and the user's modifiers between them and Sculpt's at the top, each one's
//class, its flags (on, always shown) and its parameters.  It holds no modifier, so the stack changing
//doesn't change it: an edit of the history keeps two (CSculptStackEdit), and a Sculpt file holds one (CSculptObject).
//Give puts the base row's parameters in a stack's own modifiers at the bottom, MakeEditor's if it has none (it was
//written before they were kept), and modifiers of those classes, made from SupportLib's Modifier list and given those
//parameters, in place of a stack's own user's, as every listed modifier's settings are its parameters; a class that isn't listed (a newer Sculpt's) is
//passed over.  Same says whether a stack's are these, and if not whether only their parameters differ (a
//setting changed, which the page's history keeps as one step while it's dragged).  Parameters are the same within
//SCULPT_MODIFIERS_SAME of each other, as an angle kept in radians and given in degrees comes back a little different.
//"Show end result" isn't kept: it says what's looked at, not what's made, as which tab is shown.
//
//Its own Save writes the values, so a file holds no modifier objects and needs none of their classes to be read; in a
//file that's a block of the version SaveVersion says (1: the base row's parameters follow the
//user's modifiers).  A file written with another version doesn't open (EditorPlan.txt E36), so Load reads only this.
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
	CArrayFloat64	mafBaseParameters;  //How the shape is meshed (CSculptJob::GetMeshing); none in an older file.

public:
	void	Init(void);  //None.
	void	Init(CMeshEditor* pcEditor);  //pcEditor's, a stack CSculptJob::MakeEditor made.
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
	uint32	SaveVersion(void) const override;

	int32		NumModifiers(void);
	const char*	GetModifierClass(int32 iModifier);
	float64		GetParameter(int32 iModifier, int32 iParameter);
	int32		NumBaseParameters(void);
	float64		GetBaseParameter(int32 iParameter);
	void		Give(CMeshEditor* pcEditor);
	Ptr<CSculptModifiers>	CopyAbove(int32 iModifiers);  //Without the first iModifiers.
	Ptr<CSculptModifiers>	CopyWith(CMeshModifier* pcModifier);  //With pcModifier on top, turned on.
	bool		Same(CMeshEditor* pcEditor, bool* pbSameKinds = NULL);

protected:
	void		InitArrays(void);
	void		AddModifier(CMeshModifier* pcModifier, int iFlags);
	int32		FirstParameter(int32 iModifier);
	int32		ListedIndex(int32 iModifier);
	bool		SameBase(CMeshEditor* pcEditor);
	static bool	SameValue(float64 fMine, float64 fTheirs);
	static int32	NumStackBaseParameters(CMeshEditor* pcEditor);
	static float64	GetStackBaseParameter(CMeshEditor* pcEditor, int32 iParameter);
	static void		SetStackBaseParameter(CMeshEditor* pcEditor, int32 iParameter, float64 fValue);
	static int	StackFlags(CMeshEditor* pcEditor, int32 iModifier);
};


#endif // __SCULPT_MODIFIERS_H__

