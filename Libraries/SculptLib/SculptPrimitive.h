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
#ifndef __SCULPT_PRIMITIVE_H__
#define __SCULPT_PRIMITIVE_H__
#include "SculptBase.h"


#define SCULPT_PRIMITIVE_VALUES		8	//The most settings a primitive may have.


//The primitives Create makes, 3ds Max's Standard Primitives.  A file holds the number: a new one goes at the end.
enum ESculptPrimitive
{
	SP_Box,
	SP_Sphere,

	SP_NumPrimitives,
};


//What a step of making a primitive with the mouse sets, from where the pointer is.
enum ESculptCreateAlong
{
	SCA_Rectangle,	//A drag on the ground from corner to corner: iSetting is its length, along z, and iOther its width, along x.  With Control a square.
	SCA_Radius,		//A drag on the ground from the middle: how far.
	SCA_Height,		//Movement with the button up, ended by a click: how far up, or down, which moves the object down.
};


struct SSculptCreateStep
{
	ESculptCreateAlong	eAlong;
	int32				iSetting;  //Which of the primitive's settings,
	int32				iOther;  //and the second it sets, -1 for none.
};


//What there is to know of each: its name, a modifier of its class that makes its mesh, y up, its settings its parameters (CMeshModifier::
//GetParameter) at their defaults; its shape of such settings, NULL for one that has none; and the
//steps that make it with the mouse, the first a drag (CSculptCreateTool), and how the page's help says them.
struct SSculptPrimitive
{
	const char*			szName;
	Ptr<CMeshModifier>	(*fMakeSource)(ELifetime eLifetime);
	Ptr<CShape>			(*fMakeShape)(const float64* pafValues);
	const SSculptCreateStep*	pasSteps;
	int32				iNumSteps;
	const char*			szHelp;
};


const SSculptPrimitive*	GetSculptPrimitive(int32 iPrimitive);


//A primitive: which, and its settings, its dimensions and segments.  Its mesh is exactly the one SupportLib's modifier makes of them
//(MakeSource), where the pivot is as 3ds Max has it (a box's in the middle of its base, a sphere's its centre), and its shape
//gives it its normals.  With a material that displaces it, it's meshed from its shape instead (CSculptJob).
class CSculptPrimitiveBase : public CSculptBase
{
CONSTRUCTABLE(CSculptPrimitiveBase);
DESTRUCTABLE(CSculptPrimitiveBase);
protected:
	int32		miPrimitive;  //An ESculptPrimitive.
	float64		mafValues[SCULPT_PRIMITIVE_VALUES];  //The source's parameters, in its order, 0 past the last.

public:
	void				Init(void);
	void				Init(ESculptPrimitive ePrimitive, CMeshModifier* pcSettings = NULL);  //pcSettings is a source of it, whose settings it has; NULL for the defaults.
	void				Class(void) override;
	void				Free(void) override;

	bool				MakesMesh(void) override;
	Ptr<CShape>			MakeShape(void) override;
	Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime) override;
	const char*			GetKindName(void) override;
	ESculptPrimitive	GetPrimitive(void);
	float64				GetValue(int32 iValue);
	bool				IsSame(CMeshModifier* pcSettings);
};


#endif // __SCULPT_PRIMITIVE_H__

