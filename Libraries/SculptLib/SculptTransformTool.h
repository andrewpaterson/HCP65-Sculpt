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
#ifndef __SCULPT_TRANSFORM_TOOL_H__
#define __SCULPT_TRANSFORM_TOOL_H__
#include "SceneViewLib/TransformGizmo.h"
#include "SculptTool.h"
#include "SculptTransform.h"


//Max's Select and Move, Rotate and Scale: draws the gizmo at what's selected, and drags it.  A drag of a part of the gizmo, or of an
//object, which it selects first if it isn't, is one step of the page's history; a right click part way puts everything back.  An object
//is dragged by the part of the gizmo used last: to begin with over the ground, about y, or all three ways alike.  With the selection
//locked a drag that starts anywhere is of what's selected.  With Shift held when it starts, clones of it are dragged and it stays
//(CSculptPage::BeginClones).  Everything else is the select tool's: a click, and a rectangle.
//Design page: Docs/sculpt/design.md
class CSculptTransformTool : public CSculptSelectTool
{
CONSTRUCTABLE(CSculptTransformTool);
DESTRUCTABLE(CSculptTransformTool);
protected:
	ETransformGizmo			meKind;
	int32					miHot;  //The part of the gizmo under the pointer, or being dragged.
	int32					miGrabbed;  //The one the button went down on,
	int32					miLast;  //and the one dragged last, NONE for none yet.
	bool					mbGivenUp;  //The button's drag was cancelled, and it isn't up yet.
	Ptr<CSculptTransform>	mpTransform;  //While something's dragged,
	STransformDrag			msDrag;
	SSculptTransformAmount	msAmount;  //and what it has come to.

public:
	void				Init(ETransformGizmo eKind);
	void				Class(void) override;
	void				Free(void) override;

	ETransformGizmo		GetKind(void) const;
	int32				GetHot(void) const;

	void				Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) override;
	void				AddLines(CSculptPage* pcPage, CRenderLines* pcLines, SRenderLinesView* psView, bool bActive) override;
	bool				Cancel(CSculptPage* pcPage) override;
	bool				IsPartWay(void) override;
	bool				WantsHover(void) override;
	ETransformGizmo		GetNumbers(void) override;
	const char*			GetPrompt(CSculptPage* pcPage) override;

protected:
	int32				HandleAt(CSculptPage* pcPage, SInt32Vec2* psPointer);
	void				SetHot(CSculptPage* pcPage, int32 iHandle);
	bool				Begin(CSculptPage* pcPage, SSceneViewLeft* psLeft);
	void				Drag(CSculptPage* pcPage, SInt32Vec2* psPointer);
	void				Released(CSculptPage* pcPage, SSceneViewLeft* psLeft);
	int32				GetStarting(STransformGizmo* psGizmo, SRenderLinesView* psView);
};


#endif // __SCULPT_TRANSFORM_TOOL_H__

