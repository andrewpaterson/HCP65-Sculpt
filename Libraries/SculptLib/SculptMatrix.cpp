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
#include <math.h>
#include "SculptMatrix.h"


//////////////////////////////////////////////////////////////////////////
//
// The matrix of a turn of three angles: about x, then y, then z (Max's
// Euler XYZ), with vectors on the left.  Unturned it is exactly the
// identity: a turn of 0 is left out, as cosf(0) is a little under 1 with
// floats compiled fast (/fp:fast, Common.props).
//
//////////////////////////////////////////////////////////////////////////
void SculptTurnMatrix(SFloat32Vec3* psRotation, SFloat4x4* psDest)
{
	SFloat4x4	sTurn;
	SFloat4x4	sSoFar;

	psDest->Identity();
	if (psRotation->x != 0.0f)
	{
		Float4x4RotationX(psDest, psRotation->x);
	}
	if (psRotation->y != 0.0f)
	{
		Float4x4RotationY(&sTurn, psRotation->y);
		sSoFar = *psDest;
		Float4x4Multiply(psDest, &sSoFar, &sTurn);
	}
	if (psRotation->z != 0.0f)
	{
		Float4x4RotationZ(&sTurn, psRotation->z);
		sSoFar = *psDest;
		Float4x4Multiply(psDest, &sSoFar, &sTurn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The three angles of a matrix that's a turn and nothing else.  The one
// about y is from x's row by atan2, not asin, which near a quarter turn is
// out by a thousandth.  Turned a quarter about y, x and z are one axis,
// and the turn about z is taken as none.
//
//////////////////////////////////////////////////////////////////////////
void SculptTurnFromMatrix(SFloat4x4* psMatrix, SFloat32Vec3* psRotation)
{
	float32		fCosY;

	fCosY = sqrtf((psMatrix->x.x * psMatrix->x.x) + (psMatrix->x.y * psMatrix->x.y));
	psRotation->y = atan2f(-psMatrix->x.z, fCosY);
	if (fCosY > 1e-5f)
	{
		psRotation->x = atan2f(psMatrix->y.z, psMatrix->z.z);
		psRotation->z = atan2f(psMatrix->x.y, psMatrix->x.x);
	}
	else
	{
		psRotation->x = atan2f((psMatrix->x.z < 0.0f) ? psMatrix->y.x : -psMatrix->y.x, psMatrix->y.y);
		psRotation->z = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a matrix in the world, psWorld, is from a parent's, psParent.
// The parent's is made about a unit in size before it's inverted, and
// the other with it, as SFloat4x4::Inverse refuses a determinant under
// SMALL_NUMBER, which a parent a fiftieth its size has.  False for a
// parent that flattens its children.
//
//////////////////////////////////////////////////////////////////////////
bool SculptLocalFromWorld(SFloat4x4* psWorld, SFloat4x4* psParent, SFloat4x4* psDest)
{
	SFloat4x4	sParent;
	SFloat4x4	sInverse;
	SFloat4x4	sWorld;
	float32		fLargest;
	float32		fScale;
	float32*	pfRow;
	int			i;
	int			j;

	fLargest = 0.0f;
	for (i = 0; i < 3; i++)
	{
		pfRow = (float32*)(&psParent->x + i);
		for (j = 0; j < 3; j++)
		{
			fLargest = fmaxf(fLargest, fabsf(pfRow[j]));
		}
	}
	if (fLargest == 0.0f)
	{
		return false;
	}
	fScale = 1.0f / fLargest;
	sParent = *psParent;
	sParent.x *= fScale;
	sParent.y *= fScale;
	sParent.z *= fScale;
	sParent.pos *= fScale;
	sParent.pos.w = 1.0f;
	if (!sParent.Inverse(&sInverse, NULL))
	{
		return false;
	}
	sWorld = *psWorld;
	sWorld.x *= fScale;
	sWorld.y *= fScale;
	sWorld.z *= fScale;
	sWorld.pos *= fScale;
	sWorld.pos.w = 1.0f;
	Float4x4Multiply(psDest, &sWorld, &sInverse);
	return true;
}
