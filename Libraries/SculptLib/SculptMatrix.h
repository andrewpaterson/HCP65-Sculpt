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
#ifndef __SCULPT_MATRIX_H__
#define __SCULPT_MATRIX_H__
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float4x4.h"


//Matrices from what Sculpt keeps of where an object is, and back: a turn as three angles in radians, about x, then y, then z, as Max's Euler
//XYZ, with vectors on the left, as SupportLib's matrices are (CSculptInstance::GetLocalMatrix).
void	SculptTurnMatrix(SFloat32Vec3* psRotation, SFloat4x4* psDest);
void	SculptTurnFromMatrix(SFloat4x4* psMatrix, SFloat32Vec3* psRotation);
bool	SculptLocalFromWorld(SFloat4x4* psWorld, SFloat4x4* psParent, SFloat4x4* psDest);


#endif // __SCULPT_MATRIX_H__
