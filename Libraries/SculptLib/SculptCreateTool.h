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
#include "BaseLib/Float32Ray.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float4x4.h"
#include "SculptGenerator.h"
#include "SculptScene.h"
#include "SculptTool.h"


#define SCULPT_CREATE_FURTHEST	1000.0f		//Units from the eye: a point of the ground further than this, by the horizon, isn't taken.  A flat view has none.
#define SCULPT_CREATE_EDGE_ON	0.0001f		//The sine of the angle a flat view looks along the plane at, under which it's seen edge on.
#define SCULPT_CREATE_SMALLEST	0.0002		//Units: what's dragged smaller makes nothing.  Over MESH_SHAPE_SMALLEST_LENGTH, the least a setting is.
#define SCULPT_CREATE_DOWN		0.9f		//Looking down more steeply than this, the sine of the angle, a height is the pointer's way up the picture.


//Makes a primitive or a generator with the mouse, as 3ds Max's Create does: the kind's steps (SSculptKind), a table, each setting one or two of its
//settings from where the pointer is.  The first is a drag on a plane, the view's grid's: the ground, or in Front, Left or another
//of the named flat views its own through the origin, which the object then stands out of towards the eye.  With the Create tab's
//AutoGrid it's the plane of the face the drag begins on, which the object then stands on.  Each after it follows the pointer
//with the button up and ends with a click.  The tool's places are all of the plane's space, where it's y = 0 and up is y.  The rest of the settings are the Create tab's, which shows them all as they change.
//
//The object is drawn while it's made and is the scene's only at the end, as one step (CSculptPage::KeepMaking), selected.
//With AutoGrid, one begun on the selected compound is the compound's operand instead, a union, if its kind can be one.  A
//right click part way drops it and leaves the tool, and another ends the tool.
class CSculptCreateTool : public CSculptTool
{
CONSTRUCTABLE(CSculptCreateTool);
DESTRUCTABLE(CSculptCreateTool);
protected:
	int32					miKind;  //Which of GetSculptKind's.
	int32					miStep;  //The step of the kind's being done, 0 before the first drag too.
	bool					mbPressed;  //The first step's drag has begun, on the plane.
	SFloat4x4				msPlane;  //The plane's space in the world,
	SFloat4x4				msFromWorld;  //and back.
	SFloat32Vec3			msStart;  //Where on the plane the drag began.
	SFloat32Vec3			msAt;  //Where what's being made is.
	Ptr<CSculptInstance>	mpMaking;  //NULL until it has moved.
	Ptr<CSculptInstance>	mpCompound;  //What it's to be an operand of: the drag began on it, with AutoGrid, while it was selected.  NULL for none.
	SFloat32Vec3			msFoot;  //A height's: the plane's point under the pointer when it began,
	SInt32Vec2				msFrom;  //where the pointer was,
	bool					mbDown;  //and whether the eye looked down on it steeply.

public:
	void					Init(int32 iKind);
	void					Class(void) override;
	void					Free(void) override;

	void					Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) override;
	bool					Cancel(CSculptPage* pcPage) override;
	bool					IsPartWay(void) override;
	bool					WantsHover(void) override;
	const char*				GetPrompt(CSculptPage* pcPage) override;

	int32					GetKind(void) const;
	Ptr<CSculptInstance>	GetMaking(void) const;

protected:
	void					Set(CSculptPage* pcPage, SInt32Vec2* psPointer, bool bControl);
	void					Next(CSculptPage* pcPage, SInt32Vec2* psPointer);
	void					Show(CSculptPage* pcPage, SFloat32Vec3* psPosition);
	bool					HasSize(CSculptPage* pcPage);
	void					FindGridPlane(CSculptPage* pcPage);
	void					FindPlane(CSculptPage* pcPage, int32 x, int32 y);
	bool					FindRay(CSculptPage* pcPage, int32 x, int32 y, SFloat32Ray* psDest);
	bool					FindOnPlane(CSculptPage* pcPage, int32 x, int32 y, float32 fHeight, SFloat32Vec3* psDest);
	bool					FindHeight(CSculptPage* pcPage, SInt32Vec2* psPointer, float32* pfHeight);
};


#endif // __SCULPT_CREATE_TOOL_H__

