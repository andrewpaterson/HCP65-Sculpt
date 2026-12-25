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
#ifndef __SCULPT_SHAPE_NORMALS_H__
#define __SCULPT_SHAPE_NORMALS_H__
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/MeshShapeNormals.h"


//The shape's normals, second at the bottom of a CSculptObject's stack (CSculptStack::MakeEditor), which also keeps how the
//shape is meshed while a base's own modifier is first: a primitive that its material displaces is meshed from its shape
//(CSculptStack::SetDisplaced), by these settings rather than its segments.  They're a CMeshShapeEditor's, which makes nothing
//itself, and are this modifier's parameters while mbDisplaced, so the Modify tab's base row shows them after the primitive's.
//Design page: Docs/sculpt/design.md
class CSculptShapeNormals : public CMeshShapeNormals
{
CONSTRUCTABLE(CSculptShapeNormals);
DESTRUCTABLE(CSculptShapeNormals);
public:
	Ptr<CMeshShapeEditor>	mpMeshing;
	bool					mbDisplaced;

	void	Init(Ptr<CMeshShapeEditor> pMeshing);
	void	Class(void) override;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
};


#endif // __SCULPT_SHAPE_NORMALS_H__
