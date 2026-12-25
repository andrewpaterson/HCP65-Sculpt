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
#ifndef __SCULPT_SELECTION_H__
#define __SCULPT_SELECTION_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "BaseLib/HashSetTemplate.h"
#include "StandardLib/Pointer.h"
#include "SculptScene.h"


//What a selection is of, as Max's sub-object levels.  Objects are the only level built: vertices, edges and faces come with
//editing a mesh by hand.
enum ESculptLevel
{
	SLV_Object,
};


typedef CHashSetTemplate<CSculptInstance*>	CHashSetSculptSelected;


//What's selected: some of the scene's objects, in the order they were.  The last is the current object, whose stack the Modify
//tab shows and whose material the node editor does.  It's the page's and never the file's, so a scene opens with nothing
//selected.  One the page has been given isn't changed after, as the history's edits hold it (CSculptSelectEdit): a change is
//made to a copy.
//Design page: Docs/sculpt/design.md
class CSculptSelection : public CObject
{
CONSTRUCTABLE(CSculptSelection);
DESTRUCTABLE(CSculptSelection);
protected:
	CArray<CSculptInstance>	mapObjects;
	CHashSetSculptSelected	mcHas;  //The same objects, for Has: asked of every object drawn, of thousands selected.
	ESculptLevel			meLevel;

public:
	void					Init(void);
	void					Init(Ptr<CSculptSelection> pOther);
	void					Class(void) override;
	void					Free(void) override;

	void					Add(Ptr<CSculptInstance> pObject);
	void					AddNew(Ptr<CSculptInstance> pObject);
	bool					Remove(Ptr<CSculptInstance> pObject);

	bool					Has(Ptr<CSculptInstance> pObject);
	Ptr<CSculptInstance>	FindMatch(Ptr<CSculptInstance> pObject, Ptr<CSculptSelection> pOthers, bool* pbFound);  //The one of pOthers' that's where pObject is in this, and *pbFound set; pObject itself if it isn't.
	bool					IsSame(Ptr<CSculptSelection> pOther);
	size					NumObjects(void);
	Ptr<CSculptInstance>	GetObjectAt(size uiIndex);
	Ptr<CSculptInstance>	GetLast(void);
	ESculptLevel			GetLevel(void) const;
};


#endif // __SCULPT_SELECTION_H__

