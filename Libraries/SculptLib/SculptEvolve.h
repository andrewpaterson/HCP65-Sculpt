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
//3 to 4 (EditorPlan.txt S0): a CSculptInstance gains its colour, the palette's by its place in the scene's list, and its
//pivot, none; a CSculptMaterial its image's density and largest size.  (2 to 3, F2a's, made the scene of a
//CSculptDocument: SculptEvolve.cpp at HCP65-Sculpt 7af94a0.  1 to 2, F9's, moved the material's Displacement onto its
//graph's Output node: at 2265cd7.)
void	AddSculptEvolverRows(CEvolver* pcEvolver);

//Evolves the file szFilename, a Sculpt file or a material Sculpt exported, from the major version before
//SCULPT_SCHEMA_MAJOR to it, in place.  Before anything is written the file is copied beside it as it was, its name and
//".v" and the major version it was (Mine.DRG.v3), so a rule found wrong later loses nothing; a copy of that name there
//already is left alone and the file isn't evolved.  pszMessage, initialised, says what was done or why nothing was.
//It makes an object system of its own over the file, so it's called with none made (SculptEvolver's main does, and the
//tests between theirs).  True if the file was evolved.
bool	EvolveSculptFile(const char* szFilename, CChars* pszMessage);

void	SculptEvolvedCopyName(const char* szFilename, CChars* pszDest);  //The copy EvolveSculptFile keeps, initialised.


#endif // __SCULPT_EVOLVE_H__

