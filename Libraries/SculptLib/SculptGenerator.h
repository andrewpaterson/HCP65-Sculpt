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
#ifndef __SCULPT_GENERATOR_H__
#define __SCULPT_GENERATOR_H__
#include "ProceduralLib/MeshGenerator.h"
#include "SculptPrimitive.h"


#define SCULPT_GENERATOR_VALUES		64	//The most settings a generator's base may have: a file holds this many.


//The generators Create makes.  A file holds the number: a new one goes at the end.
enum ESculptGenerator
{
	SG_Rock,
	SG_Tree,
	SG_Plant,
	SG_Climber,
	SG_Scatter,
	SG_Tile,

	SG_NumGenerators,
};


//What Create needs of each kind of object it makes: its name, a modifier that makes its mesh, whose parameters are its settings
//at their defaults, and the steps that make it with the mouse (CSculptCreateTool) and how the page's help says them.
struct SSculptKind
{
	const char*					szName;
	Ptr<CMeshModifier>			(*fMakeSource)(ELifetime eLifetime);
	const SSculptCreateStep*	pasSteps;
	int32						iNumSteps;  //0 for one that isn't made with the mouse alone: a scatter, of objects there are.
	const char*					szHelp;
};


//The kinds are the primitives, by ESculptPrimitive, and then the generators.  The number is never saved, as a primitive added moves
//the generators' (CSculptBase::GetKind).
#define SCULPT_NUM_KINDS	((int32)SP_NumPrimitives + (int32)SG_NumGenerators)


SSculptKind			GetSculptKind(int32 iKind);
int32				SculptGeneratorKind(ESculptGenerator eGenerator);

//A base of the kind, with the settings of pcSettings, a source of it; NULL for the defaults.
Ptr<CSculptBase>	MakeSculptBase(int32 iKind, CMeshModifier* pcSettings = NULL);


//Something made from a table of settings and a seed by one of ProceduralLib's generators (CMeshGenerator): which, and its settings.
//The generator is at the bottom of its stacks, as a primitive's modifier is, and gives it its shape too.
//
//The settings are numbers in the generator's order, and how many there were when they were given.  One it has gained since is its
//default, which makes what was made without it, so a file needs no rule for it.
//Design page: Docs/sculpt/design.md
class CSculptGeneratorBase : public CSculptBase
{
CONSTRUCTABLE(CSculptGeneratorBase);
DESTRUCTABLE(CSculptGeneratorBase);
protected:
	int32		miGenerator;  //An ESculptGenerator.
	int32		miValues;  //How many of mafValues are given.
	float64		mafValues[SCULPT_GENERATOR_VALUES];

public:
	void				Init(void);
	void				Init(ESculptGenerator eGenerator, CMeshModifier* pcSettings = NULL);  //pcSettings is a source of it, whose settings it has; NULL for the defaults.
	void				Class(void) override;
	void				Free(void) override;

	bool				MakesMesh(void) override;
	Ptr<CShape>			MakeShape(void) override;
	bool				HasInside(void) override;
	Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime) override;
	const char*			GetKindName(void) override;
	int32				GetKind(void) override;
	int32				NumSlots(void) override;
	const char*			GetSlotName(int32 iSlot) override;
	int32				NumSheets(void) override;
	int32				GetSheetSlot(int32 iSheet) override;
	bool				IsSheetTwoSided(int32 iSheet) override;
	void				AddOutline(CArrayFloat32Vec3* pasEnds) override;
	bool				UsesSurroundings(void) override;
	bool				GetTilePeriod(SSolidPeriod* psDest, bool* pbBlended) override;
	ESculptGenerator	GetGenerator(void);
	float64				GetValue(int32 iValue);
	void				ForgetValues(int32 iFrom);  //As one kept before the generator had those settings.
	void				HalveValue(int32 iValue);  //One given, of a whole number: the evolver's.
};


#endif // __SCULPT_GENERATOR_H__

