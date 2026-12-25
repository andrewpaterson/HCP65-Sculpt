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
#ifndef __SCULPT_SCATTER_H__
#define __SCULPT_SCATTER_H__
#include "StandardLib/Array.h"
#include "SculptGenerator.h"


//Copies of other objects spread over one's surface (ProceduralLib's CMeshScatter): which object's surface, picked by the user, and which
//are copied.  The surface is read where it stands from the scatter's own object (SR_Placed), so the copies are placed again when either
//changes or moves.  What's copied isn't read, as where a copy goes doesn't depend on it: the builder shows it as it is
//(CSculptBuilder::FindCopies).
//
//It has no mesh of its own.  Its material isn't seen: the copies are as thick as it's bright.
//
//With no surface, or nothing to copy, there's nothing to see, but it's still a scatter with its settings.
//Design page: Docs/sculpt/design.md
class CSculptScatterBase : public CSculptGeneratorBase
{
CONSTRUCTABLE(CSculptScatterBase);
DESTRUCTABLE(CSculptScatterBase);
protected:
	Ptr<CSculptInstance>	mpSurface;  //NULL for none.
	CArray<CSculptInstance>	mapCopied;

public:
	void						Init(void);
	void						Init(CMeshModifier* pcSettings);  //NULL for the defaults.  It has no surface and nothing to copy.
	void						Init(CSculptScatterBase* pcLike, CMeshModifier* pcSettings = NULL);  //pcLike's surface and what it copies, with its settings or pcSettings'.
	void						Class(void) override;

	size						NumReads(void) override;
	Ptr<CSculptObject>			GetRead(size uiRead) override;
	ESculptRead					GetReadKind(size uiRead) override;
	Ptr<CSculptInstance>		GetReadInstance(size uiRead) override;
	bool						CanBeShared(void) override;
	bool						MakesCopies(void) override;
	size						NumCopied(void) override;
	Ptr<CSculptInstance>		GetCopied(size uiIndex) override;
	Ptr<CSculptBase>			MakeLike(CMeshModifier* pcSettings) override;
	Ptr<CSculptBase>			MakeWithout(Ptr<CSculptSelection> pObjects) override;
	Ptr<CSculptBase>			MakeWith(Ptr<CSculptSelection> pObjects, Ptr<CSculptSelection> pOthers) override;

	static CSculptScatterBase*	From(CSculptInstance* pcInstance);  //pcInstance's own base, if it's a scatter's; else NULL.
	Ptr<CSculptInstance>		GetSurface(void) const;
	bool						IsCopied(CSculptInstance* pcInstance);
	void						SetSurface(Ptr<CSculptInstance> pSurface);  //These three while it's being made, before it's any object's.
	void						AddCopied(Ptr<CSculptInstance> pInstance);
	void						RemoveCopied(size uiIndex);
};


#endif // __SCULPT_SCATTER_H__

