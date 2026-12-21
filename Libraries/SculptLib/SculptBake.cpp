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
#include "BaseLib/Atomic.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshUnwrap.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/MeshShapeNormals.h"
#include "SculptBake.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::Init(Ptr<CShape> pShape, Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, int iSamples, float32 fRelief, SFloat32Vec3* psLight, bool bCoarse, ESculptBakeNormals eNormals)
{
	PreInit();
	mpShape = pShape;
	mpTexture = pTexture;
	mfTexelsPerUnit = fTexelsPerUnit;
	miSamples = iSamples;
	mfRelief = fRelief;
	msLight = *psLight;
	mbCoarse = bCoarse;
	meNormals = eNormals;
	mapModifiers.Init();
	mfSmallest = SCULPT_SMALLEST_CELL;
	mfLargest = SCULPT_LARGEST_CELL;
	mfSplitAngle = MESH_SHAPE_SPLIT_ANGLE;
	mfCentreTolerance = SCULPT_SMALLEST_CELL * 0.1f;
	mpMesh = NULL;
	mpCooked = NULL;
	miState = SBS_Described;
	miStop = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::Class(void)
{
	M_Pointer(mpShape);
	M_Pointer(mpTexture);
	U_Float32(mfTexelsPerUnit);
	U_SInt(miSamples);
	U_Float32(mfRelief);
	U_3Float32(msLight);
	U_Bool(mbCoarse);
	U_Enum(meNormals);
	M_Embedded(mapModifiers);
	U_Float32(mfSmallest);
	U_Float32(mfLargest);
	U_Float32(mfSplitAngle);
	U_Float32(mfCentreTolerance);
	M_Pointer(mpMesh);
	M_TransientPointer(mpCooked);  //Not saved: after a load the draw cooks the mesh itself (CRenderSceneMesh::TakeCooked).
	U_Int32(miState);
	U_Int32(miStop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// An editor of an empty mesh whose stack meshes a shape, gives the mesh
// the shape's normals (so it's smooth), unwraps it and bakes a texture
// onto it.  Apply says which shape and texture, and how.  The user's
// modifiers go between the normals and the unwrap.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshEditor> CSculptBake::MakeEditor(void)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(Ptr<CShape>(), SCULPT_SMALLEST_CELL, SCULPT_LARGEST_CELL);
	pEditor->AddModifier<CMeshShapeNormals>(Ptr<CShape>());
	pEditor->AddModifier<CMeshUnwrap>(1.0f);
	pEditor->AddModifier<CMeshBake>(Ptr<CSolidTexture>());
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a stack MakeEditor made are the user's.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptBake::NumUserModifiers(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.NumModifiers() - SCULPT_SHAPE_MODIFIERS - SCULPT_BAKE_MODIFIERS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptBake::UserModifierIndex(int32 iModifier)
{
	return SCULPT_SHAPE_MODIFIERS + iModifier;
}


//////////////////////////////////////////////////////////////////////////
//
// A stack MakeEditor made: its bake is last and its unwrap before it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshBake> CSculptBake::GetBake(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.GetModifier(pcEditor->mcModifiers.NumModifiers() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshUnwrap> CSculptBake::GetUnwrap(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.GetModifier(pcEditor->mcModifiers.NumModifiers() - 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A stack MakeEditor made: the shape editor is first.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshShapeEditor> CSculptBake::GetShapeEditor(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.GetModifier(0);
}


//////////////////////////////////////////////////////////////////////////
//
// The shape is meshed as MakeEditor meshes it, as before the meshing
// could be changed.  The stack isn't touched.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::DefaultMeshing(CMeshEditor* pcEditor)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;

	pShapeEditor = GetShapeEditor(pcEditor);
	pShapeEditor->mfSmallest = SCULPT_SMALLEST_CELL;
	pShapeEditor->mfLargest = SCULPT_LARGEST_CELL;
	pShapeEditor->mfSplitAngle = MESH_SHAPE_SPLIT_ANGLE;
	pShapeEditor->mfCentreTolerance = SCULPT_SMALLEST_CELL * 0.1f;
}


//////////////////////////////////////////////////////////////////////////
//
// pcEditor's stack meshes the shape as DefaultMeshing has it.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBake::IsDefaultMeshing(CMeshEditor* pcEditor)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;

	pShapeEditor = GetShapeEditor(pcEditor);
	return (pShapeEditor->mfSmallest == SCULPT_SMALLEST_CELL) && (pShapeEditor->mfLargest == SCULPT_LARGEST_CELL) &&
		   (pShapeEditor->mfSplitAngle == MESH_SHAPE_SPLIT_ANGLE) && (pShapeEditor->mfCentreTolerance == SCULPT_SMALLEST_CELL * 0.1f);
}


//////////////////////////////////////////////////////////////////////////
//
// The shape's meshing in pcEditor's stack (one MakeEditor made).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::CopyMeshing(CMeshEditor* pcEditor)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;

	pShapeEditor = GetShapeEditor(pcEditor);
	mfSmallest = pShapeEditor->mfSmallest;
	mfLargest = pShapeEditor->mfLargest;
	mfSplitAngle = pShapeEditor->mfSplitAngle;
	mfCentreTolerance = pShapeEditor->mfCentreTolerance;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's modifiers in pcEditor's stack (one MakeEditor made) that
// are on and shown, copied.  A modifier the Modifier list hasn't (which
// only code could have added) isn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::CopyModifiers(CMeshEditor* pcEditor)
{
	CMeshModifierStack*	pcStack;
	Ptr<CMeshModifier>	pCopy;
	int32				i;
	int32				iIndex;
	int32				iNumModifiers;

	pcStack = &pcEditor->mcModifiers;
	mapModifiers.RemoveAll();
	iNumModifiers = NumUserModifiers(pcEditor);
	for (i = 0; i < iNumModifiers; i++)
	{
		iIndex = UserModifierIndex(i);
		if (pcStack->IsEnabled(iIndex) && ((pcStack->GetShown() == MESH_MODIFIER_STACK_ALL) || (iIndex < pcStack->GetShown())))
		{
			pCopy = CopyListedMeshModifier(Lifetime(), &pcStack->GetModifier(iIndex));
			if (pCopy.IsNotNull())
			{
				mapModifiers.Add(pCopy);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// MakeEditor's modifiers are given what this describes.  The stack isn't
// touched: whether its output is to be made again is the caller's to say.
// Nor are the user's modifiers.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::Apply(CMeshEditor* pcEditor)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;
	Ptr<CMeshShapeNormals>	pNormals;
	Ptr<CMeshBake>			pBake;

	pShapeEditor = GetShapeEditor(pcEditor);
	pShapeEditor->mpShape = mpShape;
	pShapeEditor->mfSmallest = mfSmallest;
	pShapeEditor->mfLargest = mfLargest;
	pShapeEditor->mfSplitAngle = mfSplitAngle;
	pShapeEditor->mfCentreTolerance = mfCentreTolerance;
	pNormals = pcEditor->mcModifiers.GetModifier(1);
	pNormals->mpShape = mpShape;
	GetUnwrap(pcEditor)->mfTexelsPerUnit = mfTexelsPerUnit;
	pBake = GetBake(pcEditor);
	pBake->mpTexture = mpTexture;
	pBake->miSamples = miSamples;
	pBake->mfRelief = mfRelief;
	pBake->msLight = msLight;
	pBake->mbNormals = (meNormals == SBN_Bumps);
	pBake->mbNormalColours = (meNormals == SBN_Colours);
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh is made by a stack of the calling thread's own, which it lets
// go of, with copies of its own of the user's modifiers.  On a worker the stack and what it makes on the way are the
// worker's objects, freed there; the mesh, with its material and images,
// is adopted by the main object system before this, a main object, is
// pointed at it, and so is the mesh cooked.  Stopped, what the stack made
// isn't whole and goes with the stack.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::Make(CJobs* pcJobs)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshBake>		pBake;
	Ptr<CMesh>			pMesh;
	Ptr<CCookedMesh>	pCooked;
	size				i;

	pEditor = MakeEditor();
	for (i = 0; i < mapModifiers.NumElements(); i++)
	{
		pEditor->mcModifiers.InsertModifier(UserModifierIndex((int32)i), CopyListedMeshModifier(Lifetime(), &mapModifiers.Get(i)));
	}
	Apply(&pEditor);
	pBake = GetBake(&pEditor);
	pBake->SetJobs(pcJobs);
	pBake->SetStop(&miStop);
	pMesh = pEditor->GetOutput();
	if (AtomicLoad(&miStop) != 0)
	{
		SetState(SBS_Dropped);
		return;
	}

	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pMesh);
	if ((ObjectsOwn() != NULL) && (!ObjectsAdopt(pMesh) || !ObjectsAdopt(pCooked)))
	{
		pMesh = NULL;  //Adopt has said why.  A main object can't point at a worker's.
		pCooked = NULL;
	}
	mpMesh = pMesh;
	mpCooked = pCooked;
	SetState(SBS_Baked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::Stop(void)
{
	AtomicStore(&miStop, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ESculptBakeState CSculptBake::GetState(void)
{
	return (ESculptBakeState)AtomicLoad(&miState);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBake::SetState(ESculptBakeState eState)
{
	AtomicStore(&miState, (int32)eState);
}


bool CSculptBake::IsBaked(void) { return GetState() == SBS_Baked; }
bool CSculptBake::IsDropped(void) { return GetState() == SBS_Dropped; }
