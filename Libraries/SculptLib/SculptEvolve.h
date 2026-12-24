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
#ifndef __SCULPT_EVOLVE_H__
#define __SCULPT_EVOLVE_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Evolver.h"


//The database evolver's table for Sculpt's schema (StandardLib's evolver.md): the rows that bring a file of the major
//version before SCULPT_SCHEMA_MAJOR to it.  An evolver program knows the classes only as they are now, so it takes a
//file one major version on; each raise of the version replaces these rows with its own, and the rows before are in the
//history of this file, built again from the commit that raised the version before.  Sculpt files and the materials
//Sculpt exports are both of Sculpt's schema, so both are evolved by them; a material's file holds none of the classes a
//row is of, and is brought over with its version raised.
//
//7 to 8: no material there was is two sided, and a tree, plant or climber may have half as many leaf and flower faces, which are as many
//leaves as before now that a leaf has its faces once.  A mesh collapsed from one had its leaves' faces both ways, and keeps them.  (6 to 7
//made an object's one material the first of a list, one for each of its base's slots: SculptEvolve.cpp at HCP65-Sculpt b04e5f2.  5 to 6 made the panel's four
//shapes primitives and compounds: at 49759ba.  4 to 5 took the shape out of each cavity: at 69b57cf.
//3 to 4 gave objects colours and pivots, and materials their images' sizes: at a4f70e3.  2 to 3 made the scene of a CSculptDocument:
//at 7af94a0.  1 to 2 moved the material's Displacement onto its graph's Output node: at 2265cd7.)
void	AddSculptEvolverRows(CEvolver* pcEvolver);

//Evolves the file szFilename, a Sculpt file or a material Sculpt exported, from the major version before
//SCULPT_SCHEMA_MAJOR to it, in place.  Before anything is written the file is copied beside it as it was, its name and
//".v" and the major version it was (Mine.DRG.v7), so a rule found wrong later loses nothing; a copy of that name there
//already is left alone and the file isn't evolved.  pszMessage, initialised, says what was done or why nothing was.
//It makes an object system of its own over the file, so it's called with none made (SculptEvolver's main does, and the
//tests between theirs).  True if the file was evolved.
bool	EvolveSculptFile(const char* szFilename, CChars* pszMessage);

void	SculptEvolvedCopyName(const char* szFilename, CChars* pszDest);  //The copy EvolveSculptFile keeps, initialised.


#endif // __SCULPT_EVOLVE_H__

