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
#ifndef __SCULPT_REPEAT_H__
#define __SCULPT_REPEAT_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/SolidTexture.h"


typedef CArrayTemplate<SSolidPeriod>	CArraySolidPeriod;


//Makes a material the same again a period on, as far as what it's made of can be: Make gives a material's surface as it's to be baked.
//Nothing it's given is changed.  Each texture is asked (CSolidTexture::Repeats), and then its inputs, with the period in its own space:
//one whose lattice is to be wrapped has a CSolidRepeated in its place, and what reads it is copied to read that.  One that can't be is
//left as it is, and kept to be named (GetUnfitNames).
//Design page: Docs/sculpt/design.md
class CSculptRepeater : public CObject
{
CONSTRUCTABLE(CSculptRepeater);
DESTRUCTABLE(CSculptRepeater);
protected:
	SSolidPeriod			msPeriod;
	CArray<CSolidTexture>	mapFrom;  //What's been made of each texture and period so far: one read twice is made once.
	CArray<CSolidTexture>	mapTo;
	CArraySolidPeriod		masPeriods;
	CArray<CSolidTexture>	mapUnfit;

public:
	void				Init(SSolidPeriod* psPeriod);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CSolidTexture>	Make(Ptr<CSolidTexture> pSurface);
	size				NumUnfit(void);
	void				GetUnfitNames(CChars* pszDest);  //Adds their nodes' titles, each once.

protected:
	Ptr<CSolidTexture>	MakeFor(Ptr<CSolidTexture> pTexture, SSolidPeriod* psPeriod);
	Ptr<CSolidTexture>	MakeOperator(Ptr<CSolidTexture> pTexture, SSolidPeriod* psOwn);
};


#endif // __SCULPT_REPEAT_H__

