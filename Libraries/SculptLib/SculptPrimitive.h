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
	SP_GeoSphere,
	SP_Cylinder,
	SP_Cone,
	SP_Tube,
	SP_Torus,
	SP_Capsule,
	SP_Plane,
	SP_Disc,
	SP_Ring,

	SP_NumPrimitives,
};


//What a step of making a primitive with the mouse sets, from where the pointer is.  The first is a drag and the rest are movement with
//the button up, each ended by a click.  The plane is the one it's made on, the ground or with AutoGrid a face's.
enum ESculptCreateAlong
{
	SCA_Rectangle,	//From corner to corner on the plane: iSetting is its length, along z, and iOther its width, along x.  With Control a square.
	SCA_Radius,		//How far from the middle on the plane.
	SCA_Share,		//A share of that, fBefore: iSetting isn't the size of what's made, but goes with it.
	SCA_Height,		//How far up, or down, which moves the object down.
	SCA_TopRadius,	//How far from the axis on the plane of its top, iOther its height.
	SCA_Thickness,	//How far on the plane from the circle iOther is the radius of.
};


struct SSculptCreateStep
{
	ESculptCreateAlong	eAlong;
	int32				iSetting;  //Which of the primitive's settings,
	int32				iOther;  //and another, as eAlong says, -1 for none.
	float64				fBefore;  //What iSetting is until this step, a share of what the first step sets, or SCA_Share's share.
};


//What Create needs of each kind of object it makes: its name, a modifier that makes its mesh, y up, whose parameters are its settings
//(CMeshModifier::GetParameter) at their defaults, and the steps that make it with the mouse (CSculptCreateTool) and how the page's help
//says them.
struct SSculptKind
{
	const char*					szName;
	Ptr<CMeshModifier>			(*fMakeSource)(ELifetime eLifetime);
	const SSculptCreateStep*	pasSteps;
	int32						iNumSteps;  //0 for one that isn't made with the mouse alone: a scatter, of objects there are.
	const char*					szHelp;
};


//A primitive's kind, its shape of such settings, and whether that has an inside, or is only for the normals of a mesh that's open.
struct SSculptPrimitive
{
	SSculptKind		sKind;
	Ptr<CShape>		(*fMakeShape)(const float64* pafValues);
	bool			bInside;
};


const SSculptPrimitive*	GetSculptPrimitive(int32 iPrimitive);


//A base's settings, as it keeps them, are its source's parameters.  Read gives pafValues pcSettings' own, or fMakeSource's defaults for NULL,
//0 past the last of them up to iMost, and returns how many there are.  Give sets as many of pcSource's as there are.
int32	ReadSculptSettings(const SSculptKind* psKind, CMeshModifier* pcSettings, float64* pafValues, int32 iMost);
void	GiveSculptSettings(CMeshModifier* pcSource, const float64* pafValues, int32 iNumValues);


//A primitive: which, and its settings, its dimensions and segments.  Its mesh is exactly the one SupportLib's modifier makes of them
//(MakeSource), where the pivot is as 3ds Max has it (in the middle of its base, or a sphere's, a torus's and a plane's centre), and its
//shape gives it its normals.  With a material that displaces it, it's meshed from its shape instead (CSculptJob).
class CSculptPrimitiveBase : public CSculptBase
{
CONSTRUCTABLE(CSculptPrimitiveBase);
DESTRUCTABLE(CSculptPrimitiveBase);
protected:
	int32		miPrimitive;  //An ESculptPrimitive.
	float64		mafValues[SCULPT_PRIMITIVE_VALUES];  //The source's parameters, in its order, 0 past the last.

public:
	void				Init(ESculptPrimitive ePrimitive, CMeshModifier* pcSettings = NULL);  //pcSettings is a source of it, whose settings it has; NULL for the defaults.
	void				Class(void) override;

	bool				MakesMesh(void) override;
	Ptr<CShape>			MakeShape(void) override;
	bool				HasInside(void) override;
	Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime) override;
	const char*			GetKindName(void) override;
	int32				GetKind(void) override;
	void				AddOutline(CArrayFloat32Vec3* pasEnds) override;
	ESculptPrimitive	GetPrimitive(void);
	float64				GetValue(int32 iValue);
};


#endif // __SCULPT_PRIMITIVE_H__

