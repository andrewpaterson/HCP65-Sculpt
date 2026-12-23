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
#include "SupportLib/Box.h"
#include "SupportLib/ShapeUnion.h"
#include "SupportLib/Sphere.h"
#include "SculptScene.h"
#include "SculptBase.h"


const char* gaszSculptShapes[SS_NumShapes] = { "Sphere", "Box", "Sphere and Box", "Sculpted" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBase::Init(void)
{
	PreInit();
	PostInit();
}


void CSculptBase::Class(void) {}
void CSculptBase::Free(void) {}
bool CSculptBase::MakesMesh(void) { return false; }
bool CSculptBase::HasInside(void) { return true; }
bool CSculptBase::CanBeOperand(void) { return MakesMesh() && HasInside() && !ReadsMade(); }
void CSculptBase::AddOutline(CArrayFloat32Vec3* pasEnds) {}
Ptr<CShape> CSculptBase::MakeShape(void) { return NULL; }
Ptr<CMeshModifier> CSculptBase::MakeSource(ELifetime eLifetime) { return NULL; }
const char* CSculptBase::GetKindName(void) { return "Object"; }
size CSculptBase::NumReads(void) { return 0; }
Ptr<CSculptObject> CSculptBase::GetRead(size uiRead) { return NULL; }
ESculptRead CSculptBase::GetReadKind(size uiRead) { return SR_Settings; }


//////////////////////////////////////////////////////////////////////////
//
// The shape, for a base that reads what is made of others: pcJob's maker
// calls it once those are made (CSculptJob::GetMade).  A base that reads
// nothing made has its shape made when its job is described, MakeShape.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptBase::MakeShapeFrom(CSculptJob* pcJob)
{
	return MakeShape();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some read is of what is made (SR_Made), so the shape waits for
// it to be made.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBase::ReadsMade(void)
{
	return NumReadsMade() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSculptBase::NumReadsMade(void)
{
	size	uiMade;
	size	i;

	uiMade = 0;
	for (i = 0; i < NumReads(); i++)
	{
		if (GetReadKind(i) == SR_Made)
		{
			uiMade++;
		}
	}
	return uiMade;
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere, as Sculpt starts.
//
//////////////////////////////////////////////////////////////////////////
void CSculptShapeBase::Init(void)
{
	Init(SS_Sphere, NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// pSculpted, the spheres dropped, iSpheres of them, is kept whatever
// eShape is: the Shape set back to Sculpted shows them again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptShapeBase::Init(ESculptShape eShape, Ptr<CShape> pSculpted, int32 iSpheres)
{
	PreInit();
	CSculptBase::Init();
	miShape = eShape;
	mpSculpted = pSculpted;
	miSpheres = iSpheres;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptShapeBase::Class(void)
{
	CSculptBase::Class();
	U_Int32(miShape);
	M_Pointer(mpSculpted);
	U_Int32(miSpheres);
}


void CSculptShapeBase::Free(void) {}
bool CSculptShapeBase::MakesMesh(void) { return true; }
const char* CSculptShapeBase::GetKindName(void) { return gaszSculptShapes[GetShape()]; }


//////////////////////////////////////////////////////////////////////////
//
// The shape:
// a sphere a unit in radius, a box, the two met as the gallery has them
// (the box turned about y, up, so its sides aren't square to the
// texture's axes), or the spheres dropped, NULL for none.  A box's top
// and bottom are kept off the tenths of a unit, where bricks' courses
// meet: a face that lies in the mortar between two courses is all mortar.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptShapeBase::MakeShape(void)
{
	Ptr<CShapeUnion>	pUnion;
	SFloat32Box			sBox;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		asAxes[3];
	ESculptShape		eShape;

	eShape = GetShape();
	if (eShape == SS_Sculpted)
	{
		return mpSculpted;
	}
	if (eShape == SS_Sphere)
	{
		sCentre.Init(0, 0, 0);
		return OPMalloc<CSphere>(&sCentre, SCULPT_SPHERE_RADIUS);
	}
	if (eShape == SS_Box)
	{
		sCentre.Init(0, 0, 0);
		asAxes[0].Init(1, 0, 0);
		asAxes[1].Init(0, 1, 0);
		asAxes[2].Init(0, 0, 1);
		sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.75f, &asAxes[2], 0.8f);
		return OPMalloc<CBox>(&sBox);
	}

	pUnion = OPMalloc<CShapeUnion>();
	sCentre.Init(-1.05f, 0.0f, 0.0f);
	pUnion->Add(OPMalloc<CSphere>(&sCentre, SCULPT_SPHERE_RADIUS));
	sCentre.Init(1.0f, -0.25f, 0.0f);
	asAxes[0].Init(0.5f, 0.0f, -0.8660254f);
	asAxes[1].Init(-0.8660254f, 0.0f, -0.5f);
	asAxes[2].Init(0, 1, 0);
	sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.8f, &asAxes[2], 0.8f);
	pUnion->Add(OPMalloc<CBox>(&sBox));
	return pUnion;
}


//////////////////////////////////////////////////////////////////////////
//
// A shape a file says that Sculpt doesn't have is a sphere.
//
//////////////////////////////////////////////////////////////////////////
ESculptShape CSculptShapeBase::GetShape(void)
{
	if ((miShape < 0) || (miShape >= SS_NumShapes))
	{
		return SS_Sphere;
	}
	return (ESculptShape)miShape;
}

