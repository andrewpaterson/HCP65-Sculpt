/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SCULPT_TEST_SHAPE_H__
#define __SCULPT_TEST_SHAPE_H__
#include "SculptLib/SculptPage.h"


//What a CTestSculptShapeBase is.
enum ESculptTestShape
{
	STS_Sphere,			//A unit in radius.
	STS_Box,			//About its middle.  Its top and bottom are kept off the tenths of a unit, where bricks' courses meet.
	STS_SphereAndBox,	//The two, met: where they meet is a hollow.
	STS_Nothing,		//No shape.

	STS_NumShapes,
};


//A base for the tests that has a shape and no mesh of its own, so it's meshed from the shape, and any number of objects may share
//it: what a primitive isn't in the one and a compound isn't in the other.  SculptTestWindow lets Open read one.
class CTestSculptShapeBase : public CSculptBase
{
CONSTRUCTABLE(CTestSculptShapeBase);
DESTRUCTABLE(CTestSculptShapeBase);
public:
	int32			miShape;  //An ESculptTestShape.

	void			Init(void);
	void			Init(ESculptTestShape eShape);
	void			Class(void) override;
	void			Free(void) override;

	bool			MakesMesh(void) override;
	Ptr<CShape>		MakeShape(void) override;
	const char*		GetKindName(void) override;
};


//Boxes of side 1 in a row along x about the origin, each of a material slot of its own, in cells of a quarter: up to three.
class CTestSculptSlotsBase : public CSculptBase
{
CONSTRUCTABLE(CTestSculptSlotsBase);
DESTRUCTABLE(CTestSculptSlotsBase);
public:
	int32				miSlots;

	void				Init(void);
	void				Init(int32 iSlots);
	void				Class(void) override;
	void				Free(void) override;

	bool				MakesMesh(void) override;
	Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime) override;
	const char*			GetKindName(void) override;
	int32				NumSlots(void) override;
	const char*			GetSlotName(int32 iSlot) override;
};


float32	TestSculptSlotsX(int32 iSlot, int32 iSlots);  //Where that slot's box's middle is.


//The current object's base made one of eShape, a step called Shape, as a setting changed in the Modify tab is; and which it is,
//-1 for another kind of base or none.
void	SculptTestSetShape(Ptr<CSculptPage> pPage, ESculptTestShape eShape);
int32	SculptTestShape(Ptr<CSculptPage> pPage);


#endif // __SCULPT_TEST_SHAPE_H__

