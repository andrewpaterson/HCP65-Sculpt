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
#ifndef __SCULPT_CREATE_TOOL_H__
#define __SCULPT_CREATE_TOOL_H__
#include "BaseLib/Float32Vec3.h"
#include "SculptPrimitive.h"
#include "SculptScene.h"
#include "SculptTool.h"


#define SCULPT_CREATE_FURTHEST	1000.0f		//Units from the eye: a point of the ground further than this, by the horizon, isn't taken.
#define SCULPT_CREATE_SMALLEST	0.0002		//Units: what's dragged smaller makes nothing.  Over MESH_SHAPE_SMALLEST_LENGTH, the least a setting is.
#define SCULPT_CREATE_DOWN		0.9f		//Looking down more steeply than this, the sine of the angle, a height is the pointer's way up the picture.


//Makes a primitive with the mouse, as 3ds Max's Create does: the kind's steps (SSculptPrimitive), a table, each setting one or two of its
//settings from where the pointer is.  The first is a drag on the ground, the home grid's plane; each after it follows the pointer
//with the button up and ends with a click.  The rest of the settings are the Create tab's, which shows them all as they change.
//
//The object is drawn while it's made and is the scene's only at the end, as one step (CSculptPage::KeepMaking), selected.  A
//right click part way drops it and leaves the tool, and another ends the tool.
class CSculptCreateTool : public CSculptTool
{
CONSTRUCTABLE(CSculptCreateTool);
DESTRUCTABLE(CSculptCreateTool);
protected:
	ESculptPrimitive		meKind;
	int32					miStep;  //The step of the kind's being done, 0 before the first drag too.
	bool					mbPressed;  //The first step's drag has begun, on the ground.
	SFloat32Vec3			msStart;  //Where on the ground it did.
	Ptr<CSculptInstance>	mpMaking;  //NULL until it has moved.
	SFloat32Vec3			msFoot;  //A height's: the ground's point under the pointer when it began,
	SInt32Vec2				msFrom;  //where the pointer was,
	bool					mbDown;  //and whether the eye looked down on it steeply.
	float32					mfBottom;  //The ground, y of what's made.

public:
	void					Init(ESculptPrimitive eKind);
	void					Class(void) override;
	void					Free(void) override;

	void					Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) override;
	bool					Cancel(CSculptPage* pcPage) override;
	const char*				GetHelp(void) override;

	ESculptPrimitive		GetKind(void) const;
	Ptr<CSculptInstance>	GetMaking(void) const;

protected:
	void					Set(CSculptPage* pcPage, SInt32Vec2* psPointer, bool bControl);
	void					Next(CSculptPage* pcPage, SInt32Vec2* psPointer);
	void					Show(CSculptPage* pcPage, SFloat32Vec3* psPosition);
	bool					HasSize(CSculptPage* pcPage);
	bool					FindGround(CSculptPage* pcPage, int32 x, int32 y, SFloat32Vec3* psDest);
	bool					FindHeight(CSculptPage* pcPage, SInt32Vec2* psPointer, float32* pfHeight);
};


#endif // __SCULPT_CREATE_TOOL_H__

