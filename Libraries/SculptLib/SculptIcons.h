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
#ifndef __SCULPT_ICONS_H__
#define __SCULPT_ICONS_H__
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/ColourFormat.h"
#include "SupportLib/ImageCel.h"
#include "WindowLib/Window.h"


//The toolbar's icons.
enum ESculptIcon
{
	SIC_Undo,	//An arrow curling back to the left.
	SIC_Redo,	//And on to the right.
	SIC_Select,	//A pointer.
	SIC_Move,	//Arrows four ways.
	SIC_Rotate,	//An arrow round a circle.
	SIC_Scale,	//A small square, and an arrow out of it to a larger one's corner.

	SIC_Count,
};


Ptr<CImageCel>	CreateSculptIcon(ESculptIcon eIcon, ARGB32 sColour, CColourFormatHelper* pcFormat);  //16 x 16.
Ptr<CImageCel>	CreateSculptCommandIcon(Ptr<CWindow> pWindow, const char* szCommand, ARGB32 sColour);  //A command's (its name): NULL for one that has none.


#endif // __SCULPT_ICONS_H__

