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
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Box.h"
#include "SupportLib/Capsule.h"
#include "SupportLib/Cone.h"
#include "SupportLib/Cylinder.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshCapsuleEditor.h"
#include "SupportLib/MeshConeEditor.h"
#include "SupportLib/MeshCylinderEditor.h"
#include "SupportLib/MeshDiscEditor.h"
#include "SupportLib/MeshGeosphereEditor.h"
#include "SupportLib/MeshPlaneEditor.h"
#include "SupportLib/MeshRingEditor.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/MeshTorusEditor.h"
#include "SupportLib/MeshTubeEditor.h"
#include "SupportLib/Sphere.h"
#include "SupportLib/Torus.h"
#include "SupportLib/Tube.h"
#include "SculptPrimitive.h"


#define SCULPT_OUTLINE_SEGMENTS		32		//Of a whole circle.
#define SCULPT_PRIMITIVE_THICKNESS	0.0001f	//Of the shapes an open, flat mesh's normals are from.


static float32 SculptLength(float64 fValue) { return (float32)((fValue < MESH_SHAPE_SMALLEST_LENGTH) ? MESH_SHAPE_SMALLEST_LENGTH : fValue); }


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


//A box of the length, width and height in pafValues, on y = fBottom.
static Ptr<CShape> MakeBoxOn(const float64* pafValues, float32 fBottom)
{
	SFloat32Box		sBox;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	asAxes[3];
	float32			afHalves[3];
	int32			i;

	for (i = 0; i < 3; i++)
	{
		afHalves[i] = SculptLength(pafValues[i]) * 0.5f;
	}
	sCentre.Init(0.0f, fBottom + afHalves[2], 0.0f);
	asAxes[0].Init(0, 0, 1);
	asAxes[1].Init(1, 0, 0);
	asAxes[2].Init(0, 1, 0);
	sBox.Init(&sCentre, &asAxes[0], afHalves[0], &asAxes[1], afHalves[1], &asAxes[2], afHalves[2]);
	return OPMalloc<CBox>(&sBox);
}


static Ptr<CShape> MakeBoxShape(const float64* pafValues) { return MakeBoxOn(pafValues, 0.0f); }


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
	return OPMalloc<CSphere>(&sCentre, SculptLength(pafValues[0]));
}


//////////////////////////////////////////////////////////////////////////
//
// The rest stand on their pivots, y up, but for the geosphere, the torus
// and the plane, which are about them.  Each source starts as anything
// it can be, and is given its class's defaults.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshModifier> WithDefaults(Ptr<CMeshModifier> pSource)
{
	pSource->SetParameterDefaults(1.0);
	return pSource;
}


static SFloat32Vec3 gsSculptUp(0.0f, 1.0f, 0.0f);
static SFloat32Vec3 gsSculptOrigin(0.0f, 0.0f, 0.0f);


static Ptr<CMeshModifier> MakeGeoSphereSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshGeosphereEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 1.0f, 1)); }
static Ptr<CMeshModifier> MakeCylinderSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshCylinderEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 1.0f, 1.0f, 3, 1, 2)); }
static Ptr<CMeshModifier> MakeConeSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshConeEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 1.0f, 1.0f, 1.0f, 3, 1, 1, 2)); }
static Ptr<CMeshModifier> MakeTubeSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshTubeEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 0.5f, 1.0f, 1.0f, 3, 1, 2)); }
static Ptr<CMeshModifier> MakeTorusSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshTorusEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 1.0f, 0.5f, 3, 3)); }
static Ptr<CMeshModifier> MakeCapsuleSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshCapsuleEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 0.5f, 2.0f, 3, 1)); }
static Ptr<CMeshModifier> MakeDiscSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshDiscEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 0.0f, 1.0f, 3, 1)); }
static Ptr<CMeshModifier> MakeRingSource(ELifetime eLifetime) { return WithDefaults(OLMalloc<CMeshRingEditor>(eLifetime, &gsSculptUp, &gsSculptOrigin, 1.0f, 1.0f, 1.0f, 3, 2)); }


static Ptr<CMeshModifier> MakePlaneSource(ELifetime eLifetime)
{
	SFloat32Vec3	sWidth;
	SFloat32Vec3	sLength;
	SFloat32Vec3	sStart;

	sWidth.Init(1.0f, 0.0f, 0.0f);
	sLength.Init(0.0f, 0.0f, -1.0f);
	sStart.Init(-0.5f, 0.0f, 0.5f);
	return WithDefaults(OLMalloc<CMeshPlaneEditor>(eLifetime, &sWidth, &sLength, &sStart, 1, 1));
}


static Ptr<CShape> MakeCylinderShape(const float64* pafValues) { return OPMalloc<CCylinder>(&gsSculptUp, &gsSculptOrigin, SculptLength(pafValues[0]), SculptLength(pafValues[1])); }
static Ptr<CShape> MakeConeShape(const float64* pafValues) { return OPMalloc<CCone>(&gsSculptUp, &gsSculptOrigin, SculptLength(pafValues[1]), SculptLength(pafValues[0]), SculptLength(pafValues[2])); }
static Ptr<CShape> MakeTorusShape(const float64* pafValues) { return OPMalloc<CTorus>(&gsSculptUp, &gsSculptOrigin, SculptLength(pafValues[0]), SculptLength(pafValues[1])); }


static Ptr<CShape> MakeTubeShape(const float64* pafValues)
{
	float32	fFirst;
	float32	fSecond;

	fFirst = SculptLength(pafValues[0]);
	fSecond = SculptLength(pafValues[1]);
	return OPMalloc<CTube>(&gsSculptUp, &gsSculptOrigin, (fFirst < fSecond) ? fFirst : fSecond, (fFirst < fSecond) ? fSecond : fFirst, SculptLength(pafValues[2]));
}


static Ptr<CShape> MakeCapsuleShape(const float64* pafValues)
{
	SFloat32Vec3	sFrom;
	float32			fRadius;
	float32			fHeight;

	fRadius = SculptLength(pafValues[0]);
	fHeight = SculptLength(pafValues[1]);
	sFrom.Init(0.0f, fRadius, 0.0f);
	if (fHeight <= 2.0f * fRadius)
	{
		return OPMalloc<CSphere>(&sFrom, fRadius);  //As CMeshCapsuleEditor's mesh is.
	}
	return OPMalloc<CCapsule>(&gsSculptUp, &sFrom, fRadius, fHeight - 2.0f * fRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// The open ones' normals: a plane's and a disc's are the top of something
// very thin, and a ring's the wall of a cone.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CShape> MakePlaneShape(const float64* pafValues)
{
	float64	afValues[3];

	afValues[0] = pafValues[0];
	afValues[1] = pafValues[1];
	afValues[2] = SCULPT_PRIMITIVE_THICKNESS;
	return MakeBoxOn(afValues, -SculptLength(SCULPT_PRIMITIVE_THICKNESS));
}


static Ptr<CShape> MakeDiscShape(const float64* pafValues)
{
	SFloat32Vec3	sUnder;

	sUnder.Init(0.0f, -SCULPT_PRIMITIVE_THICKNESS, 0.0f);
	return OPMalloc<CCylinder>(&gsSculptUp, &sUnder, SculptLength(pafValues[0]), SCULPT_PRIMITIVE_THICKNESS);
}


//Each number is of the primitive's modifier's settings.
static const SSculptCreateStep gasSculptBoxSteps[] =
{
	{ SCA_Rectangle,	0,	1,	1.0 },
	{ SCA_Height,		2,	-1,	0.0 },
};
static const SSculptCreateStep gasSculptRadiusSteps[] =  //A cylinder's and a capsule's, and the first alone a sphere's and a disc's.
{
	{ SCA_Radius,		0,	-1,	1.0 },
	{ SCA_Height,		1,	-1,	0.0 },
};
static const SSculptCreateStep gasSculptConeSteps[] =  //And a ring's: upright until its top is set.
{
	{ SCA_Radius,		0,	-1,	1.0 },
	{ SCA_Height,		2,	-1,	0.0 },
	{ SCA_TopRadius,	1,	2,	1.0 },
};
static const SSculptCreateStep gasSculptTubeSteps[] =
{
	{ SCA_Radius,		0,	-1,	1.0 },
	{ SCA_Radius,		1,	-1,	0.5 },
	{ SCA_Height,		2,	-1,	0.0 },
};
static const SSculptCreateStep gasSculptTorusSteps[] =
{
	{ SCA_Radius,		0,	-1,	1.0 },
	{ SCA_Thickness,	1,	0,	0.25 },
};


static const SSculptPrimitive gasSculptPrimitives[SP_NumPrimitives] =
{
	{ "Box",		MakeBoxSource,			MakeBoxShape,		true,	gasSculptBoxSteps,		2,	"Drag a box's base, with Control a square, then move to its height and click; right click ends." },
	{ "Sphere",		MakeSphereSource,		MakeSphereShape,	true,	gasSculptRadiusSteps,	1,	"Drag a sphere from its middle; right click ends." },
	{ "GeoSphere",	MakeGeoSphereSource,	MakeSphereShape,	true,	gasSculptRadiusSteps,	1,	"Drag a geosphere from its middle; right click ends." },
	{ "Cylinder",	MakeCylinderSource,		MakeCylinderShape,	true,	gasSculptRadiusSteps,	2,	"Drag a cylinder's base from its middle, then move to its height and click; right click ends." },
	{ "Cone",		MakeConeSource,			MakeConeShape,		true,	gasSculptConeSteps,		3,	"Drag a cone's base from its middle, move to its height and click, then to its top's radius and click; right click ends." },
	{ "Tube",		MakeTubeSource,			MakeTubeShape,		true,	gasSculptTubeSteps,		3,	"Drag a tube from its middle, move to its other radius and click, then to its height and click; right click ends." },
	{ "Torus",		MakeTorusSource,		MakeTorusShape,		true,	gasSculptTorusSteps,	2,	"Drag a torus from its middle, then move to its thickness and click; right click ends." },
	{ "Capsule",	MakeCapsuleSource,		MakeCapsuleShape,	true,	gasSculptRadiusSteps,	2,	"Drag a capsule's radius from its middle, then move to its height and click; right click ends." },
	{ "Plane",		MakePlaneSource,		MakePlaneShape,		false,	gasSculptBoxSteps,		1,	"Drag a plane from corner to corner, with Control a square; right click ends." },
	{ "Disc",		MakeDiscSource,			MakeDiscShape,		false,	gasSculptRadiusSteps,	1,	"Drag a disc from its middle; right click ends." },
	{ "Ring",		MakeRingSource,			MakeConeShape,		false,	gasSculptConeSteps,		3,	"Drag a ring from its middle, move to its height and click, then to its top's radius and click; right click ends." },
};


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
bool CSculptPrimitiveBase::HasInside(void) { return GetSculptPrimitive(miPrimitive)->bInside; }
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


//////////////////////////////////////////////////////////////////////////
//
// Part of a circle about sMiddle, from sFirst from it, fTurn round towards
// sSecond.
//
//////////////////////////////////////////////////////////////////////////
static void AddOutlineArc(CArrayFloat32Vec3* pasEnds, SFloat32Vec3 sMiddle, SFloat32Vec3 sFirst, SFloat32Vec3 sSecond, float32 fTurn)
{
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	float32			fAngle;
	int32			iSegments;
	int32			i;

	iSegments = (int32)(SCULPT_OUTLINE_SEGMENTS * fTurn / (2.0f * N_PI) + 0.5f);
	sFrom = sMiddle + sFirst;
	for (i = 1; i <= iSegments; i++)
	{
		fAngle = fTurn * i / iSegments;
		sTo = sMiddle + sFirst * cosf(fAngle) + sSecond * sinf(fAngle);
		pasEnds->Add(&sFrom);
		pasEnds->Add(&sTo);
		sFrom = sTo;
	}
}


static void AddOutlineRing(CArrayFloat32Vec3* pasEnds, float32 fRadius, float32 fHeight)
{
	AddOutlineArc(pasEnds, SFloat32Vec3(0, fHeight, 0), SFloat32Vec3(fRadius, 0, 0), SFloat32Vec3(0, 0, fRadius), 2.0f * N_PI);
}


//////////////////////////////////////////////////////////////////////////
//
// A wall between two rings: they, and a line down each of four sides.
//
//////////////////////////////////////////////////////////////////////////
static void AddOutlineWall(CArrayFloat32Vec3* pasEnds, float32 fBottomRadius, float32 fBottom, float32 fTopRadius, float32 fTop)
{
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	float32			x;
	float32			z;
	int32			i;

	AddOutlineRing(pasEnds, fBottomRadius, fBottom);
	AddOutlineRing(pasEnds, fTopRadius, fTop);
	for (i = 0; i < 4; i++)
	{
		x = (i == 0) ? 1.0f : ((i == 1) ? -1.0f : 0.0f);
		z = (i == 2) ? 1.0f : ((i == 3) ? -1.0f : 0.0f);
		sFrom.Init(x * fBottomRadius, fBottom, z * fBottomRadius);
		sTo.Init(x * fTopRadius, fTop, z * fTopRadius);
		pasEnds->Add(&sFrom);
		pasEnds->Add(&sTo);
	}
}


static void AddOutlineBox(CArrayFloat32Vec3* pasEnds, float32 fLength, float32 fWidth, float32 fHeight)
{
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	int32			i;
	int32			j;

	for (i = 0; i < 8; i++)
	{
		sFrom.Init(((i & 1) ? 0.5f : -0.5f) * fWidth, (i & 2) ? fHeight : 0.0f, ((i & 4) ? 0.5f : -0.5f) * fLength);
		for (j = 1; j < 8; j <<= 1)
		{
			if ((i & j) == 0)
			{
				sTo.Init((((i | j) & 1) ? 0.5f : -0.5f) * fWidth, ((i | j) & 2) ? fHeight : 0.0f, (((i | j) & 4) ? 0.5f : -0.5f) * fLength);
				pasEnds->Add(&sFrom);
				pasEnds->Add(&sTo);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its edges, and circles round it where it has none.  The open kinds have
// no outline, as they can't be operands.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPrimitiveBase::AddOutline(CArrayFloat32Vec3* pasEnds)
{
	SFloat32Vec3	sMiddle;
	float32			afValues[3];
	float32			x;
	float32			z;
	int32			i;

	for (i = 0; i < 3; i++)
	{
		afValues[i] = SculptLength(mafValues[i]);
	}
	switch (GetPrimitive())
	{
	case SP_Box:
		AddOutlineBox(pasEnds, afValues[0], afValues[1], afValues[2]);
		break;

	case SP_Sphere:
	case SP_GeoSphere:
		AddOutlineRing(pasEnds, afValues[0], 0.0f);
		AddOutlineArc(pasEnds, SFloat32Vec3(0, 0, 0), SFloat32Vec3(afValues[0], 0, 0), SFloat32Vec3(0, afValues[0], 0), 2.0f * N_PI);
		AddOutlineArc(pasEnds, SFloat32Vec3(0, 0, 0), SFloat32Vec3(0, 0, afValues[0]), SFloat32Vec3(0, afValues[0], 0), 2.0f * N_PI);
		break;

	case SP_Cylinder:
		AddOutlineWall(pasEnds, afValues[0], 0.0f, afValues[0], afValues[1]);
		break;

	case SP_Cone:
		AddOutlineWall(pasEnds, afValues[0], 0.0f, afValues[1], afValues[2]);
		break;

	case SP_Tube:
		AddOutlineWall(pasEnds, afValues[0], 0.0f, afValues[0], afValues[2]);
		AddOutlineWall(pasEnds, afValues[1], 0.0f, afValues[1], afValues[2]);
		break;

	case SP_Torus:
		AddOutlineRing(pasEnds, afValues[0] + afValues[1], 0.0f);
		AddOutlineRing(pasEnds, fabsf(afValues[0] - afValues[1]), 0.0f);
		for (i = 0; i < 4; i++)
		{
			x = (i == 0) ? 1.0f : ((i == 1) ? -1.0f : 0.0f);
			z = (i == 2) ? 1.0f : ((i == 3) ? -1.0f : 0.0f);
			sMiddle.Init(x * afValues[0], 0.0f, z * afValues[0]);
			AddOutlineArc(pasEnds, sMiddle, SFloat32Vec3(x * afValues[1], 0, z * afValues[1]), SFloat32Vec3(0, afValues[1], 0), 2.0f * N_PI);
		}
		break;

	case SP_Capsule:
		if (afValues[1] < 2.0f * afValues[0])
		{
			afValues[1] = 2.0f * afValues[0];
		}
		AddOutlineWall(pasEnds, afValues[0], afValues[0], afValues[0], afValues[1] - afValues[0]);
		for (i = 0; i < 2; i++)
		{
			x = (i == 0) ? afValues[0] : 0.0f;
			z = (i == 0) ? 0.0f : afValues[0];
			AddOutlineArc(pasEnds, SFloat32Vec3(0, afValues[0], 0), SFloat32Vec3(x, 0, z), SFloat32Vec3(0, -afValues[0], 0), N_PI);
			AddOutlineArc(pasEnds, SFloat32Vec3(0, afValues[1] - afValues[0], 0), SFloat32Vec3(x, 0, z), SFloat32Vec3(0, afValues[0], 0), N_PI);
		}
		break;

	default:
		break;
	}
}
