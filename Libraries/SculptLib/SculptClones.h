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
#ifndef __SCULPT_CLONES_H__
#define __SCULPT_CLONES_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SculptSelection.h"
#include "SculptTransform.h"


//The selected objects being cloned, from the drag, or the command, that began it until the dialog is answered.
//
//While they're dragged one set of them is drawn, as instances, which only the builder has: the originals stay where they are.  Make then
//makes the sets that are kept, the first as far along as the drag went, the second twice as far, and so on.  A clone of one selected
//object under another is under that one's clone, and any other is under the parent its original is.
//Design page: Docs/sculpt/design.md
class CSculptClones : public CObject
{
CONSTRUCTABLE(CSculptClones);
DESTRUCTABLE(CSculptClones);
protected:
	CSculptPage*			mpcPage;
	Ptr<CSculptSelection>	mpOf;
	Ptr<CSculptSelection>	mpDrawn;  //NULL for none.
	SSculptTransformBy		msBy;
	SSculptTransformAmount	msAmount;
	bool					mbDragged;

public:
	void					Init(CSculptPage* pcPage, Ptr<CSculptSelection> pOf, SSculptTransformBy* psBy);
	void					Class(void) override;
	void					Free(void) override;

	Ptr<CSculptTransform>	Drag(void);
	void					Dragged(SSculptTransformAmount* psAmount);
	void					Drop(void);
	Ptr<CSculptSelection>	Make(bool bInstances, int32 iTimes);
	void					Ask(void);

	Ptr<CSculptSelection>	GetOf(void) const;
	bool					IsDragged(void) const;

protected:
	Ptr<CSculptSelection>	MakeSet(bool bInstances);
	Ptr<CSculptInstance>	MakeClone(Ptr<CSculptInstance> pOriginal, bool bInstance);
};


#endif // __SCULPT_CLONES_H__

