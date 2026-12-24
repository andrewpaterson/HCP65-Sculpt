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
#ifndef __SCULPT_TILE_FORM_H__
#define __SCULPT_TILE_FORM_H__
#include "WindowLib/Form.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "SculptBase.h"


//The Modify tab's lines that say whether the current object, a tile, repeats with no seam, and what of its material doesn't.
class CSculptTileForm : public CGridContainer
{
CONSTRUCTABLE(CSculptTileForm);
DESTRUCTABLE(CSculptTileForm);
protected:
	Ptr<CLabel>		mpHow;
	Ptr<CLabel>		mpUnfit;

public:
	void			Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void			Class(void) override;
	void			Free(void) override;

	bool			Show(CSculptBase* pcBase, Ptr<CSolidTexture> pSurface);  //False, with nothing said, for one that isn't a tile.
	Ptr<CLabel>		GetHowLabel(void) const;
	Ptr<CLabel>		GetUnfitLabel(void) const;
};


#endif // __SCULPT_TILE_FORM_H__

