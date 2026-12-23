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
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/Sphere.h"
#include "SculptPrimitive.h"


//////////////////////////////////////////////////////////////////////////
//
// A box on its base: its length towards the viewer, z, its width across, x,
// and its height up, y.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshModifier> MakeBoxSource(ELifetime eLifetime)
{
	SFloat32Vec3	sWidth;
	SFloat32Vec3	sLength;
	SFloat32Vec3	sHeight;
	SFloat32Vec3	sStart;

	sWidth.Init(1.0f, 0.0f, 0.0f);
	sLength.Init(0.0f, 0.0f, -1.0f);
	sHeight.Init(0.0f, 1.0f, 0.0f);
	sStart.Init(-0.5f, 0.0f, 0.5f);
	return OLMalloc<CMeshBoxEditor>(eLifetime, &sWidth, &sLength, &sHeight, &sStart, 1, 1, 1);
}


static Ptr<CShape> MakeBoxShape(const float64* pafValues)
{
	SFloat32Box		sBox;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	asAxes[3];
	float32			afHalves[3];
	int32			i;

	for (i = 0; i < 3; i++)
	{
		afHalves[i] = (float32)(((pafValues[i] < MESH_SHAPE_SMALLEST_LENGTH) ? MESH_SHAPE_SMALLEST_LENGTH : pafValues[i]) * 0.5);
	}
	sCentre.Init(0.0f, afHalves[2], 0.0f);
	asAxes[0].Init(0, 0, 1);
	asAxes[1].Init(1, 0, 0);
	asAxes[2].Init(0, 1, 0);
	sBox.Init(&sCentre, &asAxes[0], afHalves[0], &asAxes[1], afHalves[1], &asAxes[2], afHalves[2]);
	return OPMalloc<CBox>(&sBox);
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere about its pivot, its poles up and down.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshModifier> MakeSphereSource(ELifetime eLifetime)
{
	Ptr<CMeshSphereEditor>	pSphere;
	SFloat32Vec3			sUp;
	SFloat32Vec3			sCentre;

	sUp.Init(0.0f, 1.0f, 0.0f);
	sCentre.Init(0.0f, 0.0f, 0.0f);
	pSphere = OLMalloc<CMeshSphereEditor>(eLifetime, &sUp, &sCentre, 1.0f, 4, 2);
	pSphere->SetParameterDefaults(1.0);
	return pSphere;
}


static Ptr<CShape> MakeSphereShape(const float64* pafValues)
{
	SFloat32Vec3	sCentre;

	sCentre.Init(0.0f, 0.0f, 0.0f);
	return OPMalloc<CSphere>(&sCentre, (float32)((pafValues[0] < MESH_SHAPE_SMALLEST_LENGTH) ? MESH_SHAPE_SMALLEST_LENGTH : pafValues[0]));
}


//Each number is of the primitive's modifier's settings.
static const SSculptCreateStep gasSculptBoxSteps[] =
{
	{ SCA_Rectangle,	0,	1 },
	{ SCA_Height,		2,	-1 },
};


static const SSculptCreateStep gasSculptSphereSteps[] =
{
	{ SCA_Radius,		0,	-1 },
};


static const SSculptPrimitive gasSculptPrimitives[SP_NumPrimitives] =
{
	{ "Box",	MakeBoxSource,		MakeBoxShape,		gasSculptBoxSteps,		2,	"Drag a box's base, with Control a square, then move to its height and click; right click ends." },
	{ "Sphere",	MakeSphereSource,	MakeSphereShape,	gasSculptSphereSteps,	1,	"Drag a sphere from its middle; right click ends." },
};


//////////////////////////////////////////////////////////////////////////
//
// One a file says that Sculpt doesn't have is a box.
//
//////////////////////////////////////////////////////////////////////////
const SSculptPrimitive* GetSculptPrimitive(int32 iPrimitive)
{
	if ((iPrimitive < 0) || (iPrimitive >= SP_NumPrimitives))
	{
		iPrimitive = SP_Box;
	}
	return &gasSculptPrimitives[iPrimitive];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPrimitiveBase::Init(void)
{
	Init(SP_Box);
}


void CSculptPrimitiveBase::Init(ESculptPrimitive ePrimitive, CMeshModifier* pcSettings)
{
	Ptr<CMeshModifier>	pDefaults;
	int32				i;

	PreInit();
	CSculptBase::Init();
	miPrimitive = ePrimitive;
	if (pcSettings == NULL)
	{
		pDefaults = GetSculptPrimitive(ePrimitive)->fMakeSource(LT_Transient);
		pcSettings = &pDefaults;
	}
	for (i = 0; i < SCULPT_PRIMITIVE_VALUES; i++)
	{
		mafValues[i] = (i < pcSettings->NumParameters()) ? pcSettings->GetParameterValue(i) : 0.0;
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPrimitiveBase::Class(void)
{
	CSculptBase::Class();
	U_Int32(miPrimitive);
	U_Float64Array(mafValues, SCULPT_PRIMITIVE_VALUES);
}


void CSculptPrimitiveBase::Free(void) {}
bool CSculptPrimitiveBase::MakesMesh(void) { return true; }
Ptr<CShape> CSculptPrimitiveBase::MakeShape(void) { return GetSculptPrimitive(miPrimitive)->fMakeShape(mafValues); }
const char* CSculptPrimitiveBase::GetKindName(void) { return GetSculptPrimitive(miPrimitive)->szName; }
float64 CSculptPrimitiveBase::GetValue(int32 iValue) { return mafValues[iValue]; }


ESculptPrimitive CSculptPrimitiveBase::GetPrimitive(void)
{
	return ((miPrimitive < 0) || (miPrimitive >= SP_NumPrimitives)) ? SP_Box : (ESculptPrimitive)miPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> CSculptPrimitiveBase::MakeSource(ELifetime eLifetime)
{
	Ptr<CMeshModifier>	pSource;
	int32				i;

	pSource = GetSculptPrimitive(miPrimitive)->fMakeSource(eLifetime);
	for (i = 0; (i < pSource->NumParameters()) && (i < SCULPT_PRIMITIVE_VALUES); i++)
	{
		pSource->SetParameterValue(i, mafValues[i]);
	}
	return pSource;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcSettings, a source of the same primitive, has its settings.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPrimitiveBase::IsSame(CMeshModifier* pcSettings)
{
	Ptr<CMeshModifier>	pMine;
	int32				i;

	pMine = MakeSource(LT_Transient);  //Asked of it and not of the values, which it may have kept to what it allows.
	for (i = 0; i < pMine->NumParameters(); i++)
	{
		if (pMine->GetParameterValue(i) != pcSettings->GetParameterValue(i))
		{
			return false;
		}
	}
	return true;
}

