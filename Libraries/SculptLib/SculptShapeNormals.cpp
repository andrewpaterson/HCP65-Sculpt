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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptShapeNormals.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptShapeNormals::Init(Ptr<CMeshShapeEditor> pMeshing)
{
	PreInit();
	CMeshShapeNormals::Init(Ptr<CShape>());
	mpMeshing = pMeshing;
	mbDisplaced = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptShapeNormals::Class(void)
{
	CMeshShapeNormals::Class();
	M_Pointer(mpMeshing);
	U_Bool(mbDisplaced);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CSculptShapeNormals::GetParameters(int32* piNumParameters)
{
	*piNumParameters = mbDisplaced ? mpMeshing->NumParameters() : 0;
	return mbDisplaced ? mpMeshing->GetParameter(0) : NULL;
}


float64 CSculptShapeNormals::ReadParameter(int32 iIndex) { return mpMeshing->GetParameterValue(iIndex); }
void CSculptShapeNormals::WriteParameter(int32 iIndex, float64 fValue) { mpMeshing->SetParameterValue(iIndex, fValue); }
