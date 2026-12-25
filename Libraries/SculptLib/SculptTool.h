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
#ifndef __SCULPT_TOOL_H__
#define __SCULPT_TOOL_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "RenderLib/RenderLines.h"
#include "SceneViewLib/SceneView.h"
#include "SceneViewLib/TransformGizmo.h"


class CSculptPage;
class CSculptInstance;


//What the left button does in the view: the page has one at a time (CSculptPage::SetTool), told of the button's press, movement
//and release, or its cancelling (CSceneView::GetLeftEvent).  A right click ends it, and the page goes back to selecting, but for one
//that Stays.  A new tool is another class.
//
//AddLines is called before each frame, for what it draws over everything; bActive is whether the view is the one being worked in.  CanBeUsed is asked whenever what's selected or its
//base changes: a tool that can't be any more is ended.  Cancel is called by a right click, and before it's let go of:
//true if it was part way through something, which it has dropped; IsPartWay is whether it is.  WantsHover is asked for one told of the pointer's movements with
//the button up too.  GetNumbers is what the status bar's three numbers are while it's the tool: Move's are positions, and so on.
//GetPrompt is what the user's to do next with it, at each step of what it's part way through: a text that stays, which the page's
//line of help starts with.
//Design page: Docs/sculpt/design.md
class CSculptTool : public CObject
{
DESTRUCTABLE(CSculptTool);
public:
	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;

	virtual void			Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) =0;
	virtual void			AddLines(CSculptPage* pcPage, CRenderLines* pcLines, SRenderLinesView* psView, bool bActive);
	virtual bool			CanBeUsed(CSculptPage* pcPage);
	virtual bool			Cancel(CSculptPage* pcPage);
	virtual bool			IsPartWay(void);
	virtual bool			Stays(void);
	virtual bool			WantsHover(void);
	virtual ETransformGizmo	GetNumbers(void);
	virtual const char*		GetPrompt(CSculptPage* pcPage) =0;
};


//Selects as Max's Select Object does, the tool there is when no other is chosen: a click the object under it, or none; a rectangle
//dragged those it meets.  With Control held they are added to what's selected, a click on a selected one taking it out; with Alt
//they are taken out.
class CSculptSelectTool : public CSculptTool
{
CONSTRUCTABLE(CSculptSelectTool);
DESTRUCTABLE(CSculptSelectTool);
protected:
	SInt32Vec2	msFrom;  //The rectangle being dragged,
	SInt32Vec2	msTo;
	bool		mbDragging;  //if one is.

public:
	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;

	void			Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) override;
	void			AddLines(CSculptPage* pcPage, CRenderLines* pcLines, SRenderLinesView* psView, bool bActive) override;
	bool			IsPartWay(void) override;
	bool			Stays(void) override;
	const char*		GetPrompt(CSculptPage* pcPage) override;
};


//What an object clicked with CSculptPickTool is for.
enum ESculptPick
{
	SPK_Operand,		//It's made an operand of the current compound, as Max's Add Operands does.
	SPK_Surrounding,	//The current object grows by it.
	SPK_Copied,			//The current object, a scatter, copies it too,
	SPK_Surface,		//or is over it.
	SPK_Scatter,		//A new scatter of the selected objects is over it.
};


//An object clicked is what the page is after (CSculptPage::PickAt), while what's current is something it can be for.  The first three are
//clicked one after another, and one of the others ends it.  A right click ends it too.
class CSculptPickTool : public CSculptTool
{
CONSTRUCTABLE(CSculptPickTool);
DESTRUCTABLE(CSculptPickTool);
protected:
	ESculptPick		mePick;

public:
	void			Init(ESculptPick ePick);
	void			Class(void) override;
	void			Free(void) override;

	void			Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) override;
	bool			CanBeUsed(CSculptPage* pcPage) override;
	const char*		GetPrompt(CSculptPage* pcPage) override;
	ESculptPick		GetPick(void) const;
};


//Picks what the selected objects are aligned with, Max's Align: a click on an object asks how, and then it's back to selecting.  One
//that would be moved itself isn't picked.
class CSculptAlignTool : public CSculptTool
{
CONSTRUCTABLE(CSculptAlignTool);
DESTRUCTABLE(CSculptAlignTool);
protected:
	CSculptPage*			mpcPage;
	Ptr<CSculptInstance>	mpTarget;  //While it's to be asked about.

public:
	void			Init(CSculptPage* pcPage);
	void			Class(void) override;
	void			Free(void) override;

	void			Left(CSculptPage* pcPage, SSceneViewLeft* psLeft) override;
	bool			CanBeUsed(CSculptPage* pcPage) override;
	bool			Cancel(CSculptPage* pcPage) override;
	bool			IsPartWay(void) override;
	const char*		GetPrompt(CSculptPage* pcPage) override;
	void			Ask(void);
};


#endif // __SCULPT_TOOL_H__

