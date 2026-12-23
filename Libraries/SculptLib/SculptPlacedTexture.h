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
#ifndef __SCULPT_PLACED_TEXTURE_H__
#define __SCULPT_PLACED_TEXTURE_H__
#include "BaseLib/Float4x4.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/SolidTexture.h"


//Another texture as it is on a surface a matrix has moved, turned, scaled or mirrored: what an object's material is above an XForm
//in its stack (CSculptJob).  Its pattern goes with the mesh, as it does when the object itself is turned and scaled, so it stays on
//the relief it made under the XForm, and dirt and wear stay in their places.  Its height is scaled with the surface, along the
//surface's normal.
//
//A CSolidTexture's own place has one scale and mirrors nothing, so it can't do it.  A maker's thread samples it on several
//threads at once: it only reads.
//Design page: Docs/sculpt/design.md
class CSculptPlacedTexture : public CSolidTexture
{
CONSTRUCTABLE(CSculptPlacedTexture);
DESTRUCTABLE(CSculptPlacedTexture);
protected:
	Ptr<CSolidTexture>	mpTexture;
	SFloat4x4			msMatrix;
	SFloat4x4			msInverse;
	float32				mfSize;  //How many times as large it is, as one scale for all three axes.

public:
	void						Init(Ptr<CSolidTexture> pTexture, SFloat4x4* psMatrix, SFloat4x4* psInverse, float32 fDeterminant);
	void						Class(void) override;
	void						Free(void) override;

	static Ptr<CSolidTexture>	Place(ELifetime eLifetime, Ptr<CSolidTexture> pTexture, SFloat4x4* psMatrix);

protected:
	void						TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
};


#endif // __SCULPT_PLACED_TEXTURE_H__

