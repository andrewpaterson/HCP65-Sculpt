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


//Makes a CTestSculptSlotsBase's mesh.
class CTestSculptSlotsSource : public CMeshModifier
{
CONSTRUCTABLE(CTestSculptSlotsSource);
DESTRUCTABLE(CTestSculptSlotsSource);
public:
	int32	miSlots;

	void Init(int32 iSlots)
	{
		PreInit();
		CMeshModifier::Init();
		miSlots = iSlots;
		PostInit();
	}

	void Class(void) override
	{
		CMeshModifier::Class();
		U_Int32(miSlots);
	}

	Ptr<CMesh> Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;
};


float32 TestSculptSlotsX(int32 iSlot, int32 iSlots) { return 1.5f * iSlot - 0.75f * (iSlots - 1); }


Ptr<CMesh> CTestSculptSlotsSource::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMeshModifier>	pBox;
	Ptr<CMesh>			pMade;
	Ptr<CMesh>			pDest;
	SFloat32Vec3*		psPosition;
	int*				piCorners;
	int32				iSlot;
	int					iFirst;
	int					i;

	pBox = GetSculptPrimitive(SP_Box)->fMakeSource(eLifetime);
	for (i = 0; i < 3; i++)
	{
		pBox->SetParameterValue(i, 1.0);
		pBox->SetParameterValue(3 + i, 4.0);
	}
	pMade = pBox->Modify(eLifetime, OLMalloc<CMesh>(eLifetime));
	pDest = OLMalloc<CMesh>(eLifetime);
	pDest->mcNormals.mbInUse = true;
	pDest->mcMaterials.mbInUse = true;
	for (iSlot = 0; iSlot < miSlots; iSlot++)
	{
		iFirst = pDest->NumCorners();
		for (i = 0; i < pMade->NumCorners(); i++)
		{
			psPosition = pMade->GetPosition(i);
			pDest->AddCorner(psPosition->x + TestSculptSlotsX(iSlot, miSlots), psPosition->y - 0.5f, psPosition->z);
		}
		for (i = 0; i < pMade->NumFaces(); i++)
		{
			piCorners = pMade->GetFaceCorners(i);
			pDest->AddFace(piCorners[0] + iFirst, piCorners[1] + iFirst, piCorners[2] + iFirst);
			*pDest->mcMaterials.mcFaces.Get(pDest->NumFaces() - 1) = iSlot;
		}
	}
	return pDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestSculptSlotsBase::Init(void) { Init(2); }


void CTestSculptSlotsBase::Init(int32 iSlots)
{
	PreInit();
	CSculptBase::Init();
	miSlots = iSlots;
	PostInit();
}


void CTestSculptSlotsBase::Class(void)
{
	CSculptBase::Class();
	U_Int32(miSlots);
}


void CTestSculptSlotsBase::Free(void) {}
bool CTestSculptSlotsBase::MakesMesh(void) { return true; }
Ptr<CMeshModifier> CTestSculptSlotsBase::MakeSource(ELifetime eLifetime) { return OLMalloc<CTestSculptSlotsSource>(eLifetime, miSlots); }
const char* CTestSculptSlotsBase::GetKindName(void) { return "Slots"; }
int32 CTestSculptSlotsBase::NumSlots(void) { return miSlots; }
const char* CTestSculptSlotsBase::GetSlotName(int32 iSlot) { return (iSlot == 0) ? "First" : ((iSlot == 1) ? "Second" : "Third"); }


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
