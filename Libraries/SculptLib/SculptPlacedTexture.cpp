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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptPlacedTexture.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlacedTexture::Init(Ptr<CSolidTexture> pTexture, SFloat4x4* psMatrix, SFloat4x4* psInverse, float32 fDeterminant)
{
	PreInit();
	CSolidTexture::Init();
	mpTexture = pTexture;
	msMatrix = *psMatrix;
	msInverse = *psInverse;
	mfSize = cbrtf(fabsf(fDeterminant));
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlacedTexture::Class(void)
{
	Transient();  //A job's stack has it while it makes a mesh.
	CSolidTexture::Class();
	M_Pointer(mpTexture);
	U_4x4Float32(msMatrix);
	U_4x4Float32(msInverse);
	U_Float32(mfSize);
}


void CSculptPlacedTexture::Free(void) { CSolidTexture::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// pTexture as psMatrix moves it: itself, if that's nowhere or it's NULL,
// or if the matrix makes everything flat, as then nothing is the place it
// came from.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptPlacedTexture::Place(ELifetime eLifetime, Ptr<CSolidTexture> pTexture, SFloat4x4* psMatrix)
{
	SFloat4x4	sIdentity;
	SFloat4x4	sInverse;
	float32		fDeterminant;

	sIdentity.Identity();
	if (pTexture.IsNull() || Float4x4Equals(psMatrix, &sIdentity) || !Float4x4Inverse(&sInverse, &fDeterminant, psMatrix))
	{
		return pTexture;
	}
	return OLMalloc<CSculptPlacedTexture>(eLifetime, pTexture, psMatrix, &sInverse, fDeterminant);
}


//////////////////////////////////////////////////////////////////////////
//
// The normal there was is this one by the matrix the other way round.  How
// long that comes to is how far a height of 1 there raises the surface
// here.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlacedTexture::TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;
	float32			fRaise;

	Float32Vec3TransformCoord(&sPosition, psPosition, &msInverse);
	sNormal.Init(msMatrix.x.x * psNormal->x + msMatrix.x.y * psNormal->y + msMatrix.x.z * psNormal->z,
				 msMatrix.y.x * psNormal->x + msMatrix.y.y * psNormal->y + msMatrix.y.z * psNormal->z,
				 msMatrix.z.x * psNormal->x + msMatrix.z.y * psNormal->y + msMatrix.z.z * psNormal->z);
	fRaise = (float32)sNormal.Magnitude();
	if (fRaise > 0.0f)
	{
		sNormal *= 1.0f / fRaise;
	}
	mpTexture->Sample(&sPosition, &sNormal, fWidth / mfSize, psSample);
	psSample->fHeight *= fRaise;
}

