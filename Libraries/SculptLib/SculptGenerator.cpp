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
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshRock.h"
#include "ProceduralLib/MeshScatter.h"
#include "ProceduralLib/MeshTile.h"
#include "ProceduralLib/MeshTree.h"
#include "SculptGenerator.h"
#include "SculptScatter.h"


#define SCULPT_TREE_JOINT	0.043	//A tree's joints, a share of how far out it's dragged: about where its branches reach at its first settings.
#define SCULPT_CLIMBER_JOINT	0.04	//A climber's, the same.


//Its source, whether what it makes is a solid with an inside, and the steps.
struct SSculptGenerator
{
	SSculptKind		sKind;
	bool			bInside;
};


static Ptr<CMeshModifier> MakeRockSource(ELifetime eLifetime) { return OLMalloc<CMeshRock>(eLifetime); }
static Ptr<CMeshModifier> MakeTreeSource(ELifetime eLifetime) { return OLMalloc<CMeshTree>(eLifetime); }
static Ptr<CMeshModifier> MakePlantSource(ELifetime eLifetime) { return OLMalloc<CMeshPlant>(eLifetime); }
static Ptr<CMeshModifier> MakeClimberSource(ELifetime eLifetime) { return OLMalloc<CMeshClimber>(eLifetime); }
static Ptr<CMeshModifier> MakeScatterSource(ELifetime eLifetime) { return OLMalloc<CMeshScatter>(eLifetime); }
static Ptr<CMeshModifier> MakeTileSource(ELifetime eLifetime) { return OLMalloc<CMeshTile>(eLifetime); }


static const SSculptCreateStep gasSculptRockSteps[] =
{
	{ SCA_Radius,	MRS_Radius,	-1,	1.0 },
};


static const SSculptCreateStep gasSculptTreeSteps[] =
{
	{ SCA_Share,	MTS_Joint,	-1,	SCULPT_TREE_JOINT },
};


static const SSculptCreateStep gasSculptPlantSteps[] =
{
	{ SCA_Radius,	MPS_Size,	-1,	1.0 },
};


static const SSculptCreateStep gasSculptClimberSteps[] =
{
	{ SCA_Share,	MCS_Joint,	-1,	SCULPT_CLIMBER_JOINT },
};


static const SSculptCreateStep gasSculptTileSteps[] =
{
	{ SCA_Share,	MTL_Size,	-1,	2.0 },  //From its middle to its edge.
};


static const SSculptGenerator gasSculptGenerators[SG_NumGenerators] =
{
	{ { "Rock",	MakeRockSource,	gasSculptRockSteps,	1,	"Drag a rock from its middle; right click ends." },	true },
	{ { "Tree",	MakeTreeSource,	gasSculptTreeSteps,	1,	"Drag a tree from its foot to how far its branches reach; right click ends." },	false },
	{ { "Plant",	MakePlantSource,	gasSculptPlantSteps,	1,	"Drag a plant from its foot, as far as it's to be tall; right click ends." },	false },
	{ { "Climber",	MakeClimberSource,	gasSculptClimberSteps,	1,	"Drag a climber from its foot, beside what it's to climb, to how far it goes; right click ends." },	false },
	{ { "Scatter",	MakeScatterSource,	NULL,	0,	"" },	false },
	{ { "Tile",	MakeTileSource,	gasSculptTileSteps,	1,	"Drag a tile, a square of a material to lay side by side, from its middle; right click ends." },	false },
};


static const SSculptGenerator* GetSculptGenerator(int32 iGenerator)
{
	if ((iGenerator < 0) || (iGenerator >= SG_NumGenerators))
	{
		iGenerator = SG_Rock;
	}
	return &gasSculptGenerators[iGenerator];
}


int32 SculptGeneratorKind(ESculptGenerator eGenerator) { return (int32)SP_NumPrimitives + (int32)eGenerator; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSculptKind GetSculptKind(int32 iKind)
{
	const SSculptPrimitive*	psPrimitive;
	SSculptKind				sKind;

	if (iKind >= SP_NumPrimitives)
	{
		return GetSculptGenerator(iKind - SP_NumPrimitives)->sKind;
	}
	psPrimitive = GetSculptPrimitive(iKind);
	sKind.szName = psPrimitive->szName;
	sKind.fMakeSource = psPrimitive->fMakeSource;
	sKind.pasSteps = psPrimitive->pasSteps;
	sKind.iNumSteps = psPrimitive->iNumSteps;
	sKind.szHelp = psPrimitive->szHelp;
	return sKind;
}


Ptr<CSculptBase> MakeSculptBase(int32 iKind, CMeshModifier* pcSettings)
{
	if (iKind == SculptGeneratorKind(SG_Scatter))
	{
		return OPMalloc<CSculptScatterBase>(pcSettings);
	}
	if (iKind >= SP_NumPrimitives)
	{
		return OPMalloc<CSculptGeneratorBase>((ESculptGenerator)(iKind - SP_NumPrimitives), pcSettings);
	}
	return OPMalloc<CSculptPrimitiveBase>((ESculptPrimitive)iKind, pcSettings);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneratorBase::Init(void)
{
	Init(SG_Rock);
}


void CSculptGeneratorBase::Init(ESculptGenerator eGenerator, CMeshModifier* pcSettings)
{
	Ptr<CMeshModifier>	pDefaults;
	int32				i;

	PreInit();
	CSculptBase::Init();
	miGenerator = eGenerator;
	if (pcSettings == NULL)
	{
		pDefaults = GetSculptGenerator(eGenerator)->sKind.fMakeSource(LT_Transient);
		pcSettings = &pDefaults;
	}
	miValues = pcSettings->NumParameters();
	for (i = 0; i < SCULPT_GENERATOR_VALUES; i++)
	{
		mafValues[i] = (i < miValues) ? pcSettings->GetParameterValue(i) : 0.0;
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneratorBase::Class(void)
{
	CSculptBase::Class();
	U_Int32(miGenerator);
	U_Int32(miValues);
	U_Float64Array(mafValues, SCULPT_GENERATOR_VALUES);
}


void CSculptGeneratorBase::Free(void) {}
bool CSculptGeneratorBase::MakesMesh(void) { return true; }
bool CSculptGeneratorBase::HasInside(void) { return GetSculptGenerator(miGenerator)->bInside; }
const char* CSculptGeneratorBase::GetKindName(void) { return GetSculptGenerator(miGenerator)->sKind.szName; }
int32 CSculptGeneratorBase::GetKind(void) { return SculptGeneratorKind(GetGenerator()); }
float64 CSculptGeneratorBase::GetValue(int32 iValue) { return MakeSource(LT_Transient)->GetParameterValue(iValue); }


ESculptGenerator CSculptGeneratorBase::GetGenerator(void)
{
	return ((miGenerator < 0) || (miGenerator >= SG_NumGenerators)) ? SG_Rock : (ESculptGenerator)miGenerator;
}


void CSculptGeneratorBase::ForgetValues(int32 iFrom)
{
	int32	i;

	miValues = iFrom;
	for (i = iFrom; i < SCULPT_GENERATOR_VALUES; i++)
	{
		mafValues[i] = 0.0;
	}
}


void CSculptGeneratorBase::HalveValue(int32 iValue)
{
	if (iValue < miValues)
	{
		mafValues[iValue] = floor(mafValues[iValue] * 0.5);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The generator with the settings given, and any it has gained since at
// their defaults.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> CSculptGeneratorBase::MakeSource(ELifetime eLifetime)
{
	Ptr<CMeshModifier>	pSource;
	int32				i;

	pSource = GetSculptGenerator(miGenerator)->sKind.fMakeSource(eLifetime);
	for (i = 0; (i < pSource->NumParameters()) && (i < miValues) && (i < SCULPT_GENERATOR_VALUES); i++)
	{
		pSource->SetParameterValue(i, mafValues[i]);
	}
	return pSource;
}


//////////////////////////////////////////////////////////////////////////
//
// The generator's.  Its names are constants, there after it's gone.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptGeneratorBase::NumSlots(void) { return static_cast<CMeshGenerator*>(&MakeSource(LT_Transient))->NumSlots(); }
const char* CSculptGeneratorBase::GetSlotName(int32 iSlot) { return static_cast<CMeshGenerator*>(&MakeSource(LT_Transient))->GetSlotName(iSlot); }
int32 CSculptGeneratorBase::NumSheets(void) { return static_cast<CMeshGenerator*>(&MakeSource(LT_Transient))->NumSheets(); }
int32 CSculptGeneratorBase::GetSheetSlot(int32 iSheet) { return static_cast<CMeshGenerator*>(&MakeSource(LT_Transient))->GetSheetSlot(iSheet); }
bool CSculptGeneratorBase::IsSheetTwoSided(int32 iSheet) { return static_cast<CMeshGenerator*>(&MakeSource(LT_Transient))->IsSheetTwoSided(iSheet); }
bool CSculptGeneratorBase::UsesSurroundings(void) { return static_cast<CMeshGenerator*>(&MakeSource(LT_Transient))->UsesSurroundings(); }


bool CSculptGeneratorBase::GetTilePeriod(SSolidPeriod* psDest, bool* pbBlended)
{
	Ptr<CMeshTile>	pTile;

	if (GetGenerator() != SG_Tile)
	{
		return false;
	}
	pTile = MakeSource(LT_Transient);
	pTile->GetPeriod(psDest);
	*pbBlended = pTile->IsBlended();
	return true;
}


Ptr<CShape> CSculptGeneratorBase::MakeShape(void)
{
	Ptr<CMeshModifier>	pSource;

	pSource = MakeSource(LT_Transient);
	return static_cast<CMeshGenerator*>(&pSource)->MakeShape(LT_Persistent);
}


//////////////////////////////////////////////////////////////////////////
//
// The edges of its shape's bounds.
//
//////////////////////////////////////////////////////////////////////////
void CSculptGeneratorBase::AddOutline(CArrayFloat32Vec3* pasEnds)
{
	Ptr<CShape>		pShape;
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	int32			i;

	pShape = MakeShape();
	if (pShape.IsNull())
	{
		return;
	}
	pShape->GetBounds(&sBounds);
	for (i = 0; i < 8; i++)
	{
		sFrom.Init((i & 1) ? sBounds.sMaximum.x : sBounds.sMinimum.x, (i & 2) ? sBounds.sMaximum.y : sBounds.sMinimum.y, (i & 4) ? sBounds.sMaximum.z : sBounds.sMinimum.z);
		if ((i & 1) == 0)
		{
			sTo.Init(sBounds.sMaximum.x, sFrom.y, sFrom.z);
			pasEnds->Add(&sFrom);
			pasEnds->Add(&sTo);
		}
		if ((i & 2) == 0)
		{
			sTo.Init(sFrom.x, sBounds.sMaximum.y, sFrom.z);
			pasEnds->Add(&sFrom);
			pasEnds->Add(&sTo);
		}
		if ((i & 4) == 0)
		{
			sTo.Init(sFrom.x, sFrom.y, sBounds.sMaximum.z);
			pasEnds->Add(&sFrom);
			pasEnds->Add(&sTo);
		}
	}
}

