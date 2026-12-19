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
#ifndef __SCULPT_UPGRADE_H__
#define __SCULPT_UPGRADE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Float32Vec3.h"
#include "StandardLib/BaseObject.h"


//What SculptUpgradeFile did with a file.
enum ESculptUpgrade
{
	SU_Upgraded,	//Turned to y up and written again with field descriptions, the file as it was kept beside it.
	SU_New,			//Written with field descriptions already, so y up: left as it is.
	SU_NotSculpt,	//No such file, or not read as a Sculpt file or a material's (one holding a class neither may): left as it is.
	SU_Failed,		//It couldn't be turned, kept or written: left as it is.
};


#define SCULPT_UPGRADE_KEPT		".zup"	//What the file as it was is kept as: its name and this.


//The tool SculptUpgrade's work (EditorPlan.txt F8): a Sculpt file or a material's written before y was up (F7) is read the
//old way, as the classes still read a file without field descriptions, turned to y up and written again with them.  Sculpt
//never calls it: an old file is refused as it's opened, and brought over only by running the tool on it (question E22).
//
//Turning is what F7 did to the code, done to a file's values: a point or a direction (x, y, z) becomes (x, z, -y), so what
//was up, z, is y and what faced the view, -y, is +z.  The sculpted spheres, the shapes Cavity nodes are of and the light are
//turned; each texture's placement is turned, its own space with it, as F7 turned the textures' axes in code (a gradient's
//rings, a slope's start, a brick's height), so a slope's direction is turned and a brick's size has its height and depth
//swapped.  A texture then samples at a turned point what it did at the point before (bricks count their layers in depth from
//the other side), but for a noise or cells, whose code F7 left as it was: a placement as it starts (as ProceduralLib's
//materials have) turns into itself, so a noise stays where it is in space and falls differently on the turned shape, though
//it looks the same in kind (question E31).  A file then holds what a Sculpt with y up would have made: a material made by
//ProceduralLib's functions turns into what they make now.  bBack turns the other way, for tests that make an old file.
//Design page: Docs/sculpt/design.md
void			SculptTurnUp(SFloat32Vec3* psVector, bool bBack = false);
bool			SculptTurnObjectsUp(CBaseObject* pcFrom, CChars* pszError, bool bBack = false);  //pcFrom and every object it reaches, each once; false, nothing turned and why added to *pszError, if one can't be.
ESculptUpgrade	SculptUpgradeFile(const char* szFilename, CChars* pszMessage);  //*pszMessage, Init'd, says what was done.


#endif // __SCULPT_UPGRADE_H__

