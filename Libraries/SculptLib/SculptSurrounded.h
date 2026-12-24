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
#ifndef __SCULPT_SURROUNDED_H__
#define __SCULPT_SURROUNDED_H__
#include "SculptGenerator.h"
#include "SculptSelection.h"


//A generator's base that grows by what's about it: which objects of the scene those are, picked by the user (CSculptPage::AddSurrounding).
//What's made of each is read where it stands from its own object (SR_Placed), so it's made again when one of them changes or either is
//moved (CSculptBuilder::FindMoved).
//
//Without any it's a CSculptGeneratorBase again, which is what Create makes.  Where it stands is its object's, so two objects can't share one: a
//clone is always a copy, with the same surroundings, or their clones if they're cloned with it.
//Design page: Docs/sculpt/design.md
class CSculptSurroundedBase : public CSculptGeneratorBase
{
CONSTRUCTABLE(CSculptSurroundedBase);
DESTRUCTABLE(CSculptSurroundedBase);
protected:
	CArray<CSculptInstance>	mapSurroundings;

public:
	void						Init(void);
	void						Init(CSculptGeneratorBase* pcLike, CMeshModifier* pcSettings = NULL);  //pcLike's generator and surroundings, with its settings or pcSettings'.
	void						Class(void) override;
	void						Free(void) override;

	size						NumReads(void) override;
	Ptr<CSculptObject>			GetRead(size uiRead) override;
	ESculptRead					GetReadKind(size uiRead) override;
	Ptr<CSculptInstance>		GetReadInstance(size uiRead) override;
	Ptr<CSculptBase>			MakeLike(CMeshModifier* pcSettings) override;
	Ptr<CSculptBase>			MakeWithout(Ptr<CSculptSelection> pObjects) override;
	Ptr<CSculptBase>			MakeWith(Ptr<CSculptSelection> pObjects, Ptr<CSculptSelection> pOthers) override;

	size						FindSurrounding(CSculptInstance* pcInstance);  //ARRAY_ELEMENT_NOT_FOUND for one that isn't.
	void						Add(Ptr<CSculptInstance> pInstance);  //While it's being made, before it's any object's.
};


#endif // __SCULPT_SURROUNDED_H__

