/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Box.h"
#include "SupportLib/ShapeUnion.h"
#include "SupportLib/Sphere.h"
#include "SculptTestShape.h"


static const char* gaszSculptTestShapes[STS_NumShapes] = { "Sphere", "Box", "Sphere and Box", "Nothing" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestSculptShapeBase::Init(void) { Init(STS_Sphere); }


void CTestSculptShapeBase::Init(ESculptTestShape eShape)
{
	PreInit();
	CSculptBase::Init();
	miShape = eShape;
	PostInit();
}


void CTestSculptShapeBase::Class(void)
{
	CSculptBase::Class();
	U_Int32(miShape);
}


void CTestSculptShapeBase::Free(void) {}
bool CTestSculptShapeBase::MakesMesh(void) { return true; }
const char* CTestSculptShapeBase::GetKindName(void) { return gaszSculptTestShapes[miShape]; }


//////////////////////////////////////////////////////////////////////////
//
// The box met with the sphere is turned about y, so its sides aren't
// square to the texture's axes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CTestSculptShapeBase::MakeShape(void)
{
	Ptr<CShapeUnion>	pUnion;
	SFloat32Box			sBox;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		asAxes[3];

	sCentre.Init(0, 0, 0);
	switch (miShape)
	{
	case STS_Sphere:
		return OPMalloc<CSphere>(&sCentre, 1.0f);
	case STS_Box:
		asAxes[0].Init(1, 0, 0);
		asAxes[1].Init(0, 1, 0);
		asAxes[2].Init(0, 0, 1);
		sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.75f, &asAxes[2], 0.8f);
		return OPMalloc<CBox>(&sBox);
	case STS_SphereAndBox:
		pUnion = OPMalloc<CShapeUnion>();
		sCentre.Init(-1.05f, 0.0f, 0.0f);
		pUnion->Add(OPMalloc<CSphere>(&sCentre, 1.0f));
		sCentre.Init(1.0f, -0.25f, 0.0f);
		asAxes[0].Init(0.5f, 0.0f, -0.8660254f);
		asAxes[1].Init(-0.8660254f, 0.0f, -0.5f);
		asAxes[2].Init(0, 1, 0);
		sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.8f, &asAxes[2], 0.8f);
		pUnion->Add(OPMalloc<CBox>(&sBox));
		return pUnion;
	default:
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SculptTestSetShape(Ptr<CSculptPage> pPage, ESculptTestShape eShape)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptStep>	pStep;

	pObject = pPage->GetCurrent()->mpObject;
	pStep = OTMalloc<CSculptStep>("Shape");
	pStep->Add(OTMalloc<CSculptBaseEdit>(pObject, pObject->mpBase, OPMalloc<CTestSculptShapeBase>(eShape)));
	pPage->Do(pStep);
}


int32 SculptTestShape(Ptr<CSculptPage> pPage)
{
	CTestSculptShapeBase*	pcBase;

	if (pPage->GetCurrent().IsNull())
	{
		return -1;
	}
	pcBase = dynamic_cast<CTestSculptShapeBase*>(&pPage->GetCurrent()->mpObject->mpBase);
	return (pcBase == NULL) ? -1 : pcBase->miShape;
}
