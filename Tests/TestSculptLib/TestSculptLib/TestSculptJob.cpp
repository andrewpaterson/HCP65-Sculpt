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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/ShapeUnion.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/MeshShapeNormals.h"
#include "ProceduralLib/ShapeDisplaced.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptLib/SculptPage.h"
#include "TestLib/Assert.h"
#include "SculptTestJobs.h"


#define TEST_SCULPT_BAKE_MATERIALS	6
#define TEST_SCULPT_JOB_RADIUS		1.0f	//The spheres'.


//A texture that takes a Ptr to its input at every sample, and so counts on it there: what a texture mustn't do under
//threads that aren't registered with the object system (SupportLib's MeshBake.h), and may under threads that are.
class CTestSculptHolder : public CSolidTexture
{
CONSTRUCTABLE(CTestSculptHolder);
DESTRUCTABLE(CTestSculptHolder);
public:
	Ptr<CSolidTexture>	mpInput;

	void Init(Ptr<CSolidTexture> pInput)
	{
		PreInit();
		CSolidTexture::Init();
		mpInput = pInput;
		PostInit();
	}

	void Class(void) override
	{
		CSolidTexture::Class();
		M_Pointer(mpInput);
	}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		Ptr<CSolidTexture>	pHeld = mpInput;

		pHeld->Sample(psPosition, psNormal, fWidth, psSample);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The uiIndex'th material and its name.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> TestSculptJobMaterial(size uiIndex, const char** pszName)
{
	static const char*	aszNames[TEST_SCULPT_BAKE_MATERIALS] = { "Marble", "Wood", "Stone", "Rust", "Bricks", "Tiles" };

	*pszName = aszNames[uiIndex];
	switch (uiIndex)
	{
	case 0:		return MakeSolidMarble(LT_Persistent, 1);
	case 1:		return MakeSolidWood(LT_Persistent, 1);
	case 2:		return MakeSolidStone(LT_Persistent, 1);
	case 3:		return MakeSolidRust(LT_Persistent, 1);
	case 4:		return MakeSolidBricks(LT_Persistent, 1);
	default:	return MakeSolidTiles(LT_Persistent, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The milliseconds a sphere a unit in radius takes to be given pTexture
// at fTexelsPerUnit: meshed, unwrapped and baked first with a texture
// (the whole), then baked again with pTexture, the mesh and its UVs as
// they were (the bake alone, which is what a setting changed costs).
// With pcJobs the bake's rows are shared among its threads.  Returns the
// image baked.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CImage> TestSculptJobTimes(Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, int32 iSamples, CJobs* pcJobs, int64* piWhole, int64* piBake)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMeshShapeEditor>	pShape;
	Ptr<CMeshShapeNormals>	pNormals;
	Ptr<CMeshUnwrap>		pUnwrap;
	Ptr<CMeshBake>			pBake;
	Ptr<CMesh>				pUnwrapped;
	Ptr<CSphere>			pSphere;
	SFloat32Vec3			sCentre;
	int64					iStart;

	sCentre.Init(0, 0, 0);
	pSphere = OPMalloc<CSphere>(&sCentre, TEST_SCULPT_JOB_RADIUS);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pShape = pEditor->AddModifier<CMeshShapeEditor>(pSphere, SCULPT_SMALLEST_CELL, SCULPT_LARGEST_CELL);
	pNormals = pEditor->AddModifier<CMeshShapeNormals>(pSphere);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(fTexelsPerUnit);
	pBake = pEditor->AddModifier<CMeshBake>(pTexture);
	pBake->miSamples = iSamples;
	pBake->SetJobs(pcJobs);

	iStart = GetDebugTickCount();
	pEditor->GetOutput();
	*piWhole = GetDebugTickCount() - iStart;

	pUnwrapped = pUnwrap->Modify(LT_Persistent, pNormals->Modify(LT_Persistent, pShape->Modify(LT_Persistent, pEditor->mpMesh)));
	iStart = GetDebugTickCount();
	pBake->Modify(LT_Persistent, pUnwrapped);
	*piBake = GetDebugTickCount() - iStart;
	return pBake->mpImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool TestSculptJobSameImage(Ptr<CImage> pFirst, Ptr<CImage> pSecond)
{
	if ((pFirst->GetWidth() != pSecond->GetWidth()) || (pFirst->GetHeight() != pSecond->GetHeight()) || (pFirst->GetByteSize() != pSecond->GetByteSize()))
	{
		return false;
	}
	return memcmp(pFirst->GetData(), pSecond->GetData(), (size_t)pFirst->GetByteSize()) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Every material baked on a pool of threads is the image, byte for byte,
// that it is baked on one.  (Its textures are sampled by several threads
// at once: a ThreadSanitizer build says if any of them isn't only read.)
//
//////////////////////////////////////////////////////////////////////////
void TestSculptJobRows(void)
{
	CWorkerThreadJobs	cJobs;
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CImage>			pAlone;
	Ptr<CImage>			pShared;
	const char*			szName;
	int64				iWhole;
	int64				iBake;
	size				uiThreadErrors;
	size				i;

	uiThreadErrors = ObjectsNumThreadErrors();
	cJobs.Init(4);
	for (i = 0; i < TEST_SCULPT_BAKE_MATERIALS; i++)
	{
		pMaterial = TestSculptJobMaterial(i, &szName);
		pAlone = TestSculptJobTimes(pMaterial, 16.0f, 2, NULL, &iWhole, &iBake);
		pShared = TestSculptJobTimes(pMaterial, 16.0f, 2, &cJobs, &iWhole, &iBake);
		AssertTrue(pAlone->GetHeight() > 16);
		AssertTrue(TestSculptJobSameImage(pAlone, pShared));
	}
	cJobs.Kill();
	AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
}


//////////////////////////////////////////////////////////////////////////
//
// The marble behind a texture that takes a Ptr to it at every sample, held by the root as a material in use is.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> TestSculptJobHeldMarble(void)
{
	Ptr<CTestSculptHolder>	pHolder;

	pHolder = OPMalloc<CTestSculptHolder>(MakeSolidMarble(LT_Persistent, 1));
	ORoot()->Add(pHolder);
	return pHolder;
}


//////////////////////////////////////////////////////////////////////////
//
// A pool whose threads are registered with the object system, its locking on (StandardLib's level 2, readers
// and writers), bakes a texture that takes a Ptr at every sample, on every thread at once, to the one object:
// the image is the one baked alone, and no thread is told it did wrong.  Each Ptr is taken without the object
// system's lock, as the object is held by the root.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptJobRegisteredRows(void)
{
	CWorkerThreadJobs	cJobs;
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CImage>			pAlone;
	Ptr<CImage>			pShared;
	int64				iWhole;
	int64				iBake;
	size				uiThreadErrors;

	uiThreadErrors = ObjectsNumThreadErrors();
	pMaterial = TestSculptJobHeldMarble();
	pAlone = TestSculptJobTimes(pMaterial, 16.0f, 2, NULL, &iWhole, &iBake);

	AssertTrue(ObjectsLocking(true));
	cJobs.Init(4, ObjectsThreadInit, ObjectsThreadKill);
	pShared = TestSculptJobTimes(pMaterial, 16.0f, 2, &cJobs, &iWhole, &iBake);
	cJobs.Kill();
	AssertSize(0, ObjectsNumThreads());
	AssertTrue(ObjectsLocking(false));

	AssertTrue(TestSculptJobSameImage(pAlone, pShared));
	AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
	AssertSize(1, pMaterial.NumStackFroms());
	pAlone = NULL;
	pShared = NULL;
	pMaterial = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A bake of a unit sphere and pTexture, as a page would describe it:
// with relief fRelief, and what eNormals says of the height.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> TestSculptJobDescribed(Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, float32 fRelief, ESculptBakeNormals eNormals)
{
	Ptr<CSphere>	pSphere;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sLight;

	sCentre.Init(0, 0, 0);
	pSphere = OPMalloc<CSphere>(&sCentre, TEST_SCULPT_JOB_RADIUS);
	sLight.Init(MESH_BAKE_LIGHT_X, MESH_BAKE_LIGHT_Y, MESH_BAKE_LIGHT_Z);
	sLight.Normalize();
	return OPMalloc<CSculptJob>(pSphere, pTexture, fTexelsPerUnit, 2, fRelief, &sLight, false, eNormals);
}


//////////////////////////////////////////////////////////////////////////
//
// A bake of a unit sphere moved by pTexture's height fAmount times over
// (the Output node's Displacement), as the page describes one, meshed
// with fSmallest the smallest cell (the shape row's Smallest cell).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> TestSculptJobDisplaced(Ptr<CSolidTexture> pTexture, float32 fAmount, float32 fSmallest)
{
	Ptr<CSculptJob>	pBake;
	Ptr<CShape>			pSphere;

	pBake = TestSculptJobDescribed(pTexture, 16.0f);
	pBake->msMeshing.fSmallest = fSmallest;
	pSphere = pBake->mpShape;
	pBake->mpShape = OPMalloc<CShapeDisplaced>(pSphere, pTexture, fAmount, fSmallest);
	return pBake;
}


//////////////////////////////////////////////////////////////////////////
//
// A bake of two unit spheres met, an isosurface, with pTexture.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> TestSculptJobUnion(Ptr<CSolidTexture> pTexture)
{
	Ptr<CSculptJob>	pBake;
	Ptr<CShapeUnion>	pUnion;
	SFloat32Vec3		sCentre;

	pBake = TestSculptJobDescribed(pTexture, 16.0f);
	pUnion = OPMalloc<CShapeUnion>();
	sCentre.Init(-0.5f, 0.0f, 0.0f);
	pUnion->Add(OPMalloc<CSphere>(&sCentre, TEST_SCULPT_JOB_RADIUS));
	sCentre.Init(0.6f, 0.1f, 0.0f);
	pUnion->Add(OPMalloc<CSphere>(&sCentre, 0.8f));
	pBake->mpShape = pUnion;
	return pBake;
}


//////////////////////////////////////////////////////////////////////////
//
// The milliseconds a unit sphere takes to mesh, with its normals, moved
// by pTexture's height fAmount times over, and how many faces it has.
// A texture whose height moves it nowhere leaves it the sphere, as the
// page does (CSculptJob::Displace).
//
//////////////////////////////////////////////////////////////////////////
static int64 TestSculptJobMeshTime(Ptr<CSolidTexture> pTexture, float32 fAmount, int* piFaces)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CShape>				pShape;
	Ptr<CShapeDisplaced>	pDisplaced;
	SFloat32Vec3			sCentre;
	int64					iStart;

	sCentre.Init(0, 0, 0);
	pShape = OPMalloc<CSphere>(&sCentre, TEST_SCULPT_JOB_RADIUS);
	if (fAmount != 0.0f)
	{
		pDisplaced = OPMalloc<CShapeDisplaced>(pShape, pTexture, fAmount, SCULPT_SMALLEST_CELL);
		if (pDisplaced->mfReach != 0.0f)
		{
			pShape = pDisplaced;
		}
	}
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(pShape, SCULPT_SMALLEST_CELL, SCULPT_LARGEST_CELL);
	pEditor->AddModifier<CMeshShapeNormals>(pShape);
	iStart = GetDebugTickCount();
	*piFaces = pEditor->GetOutput()->NumFaces();
	return GetDebugTickCount() - iStart;
}


//////////////////////////////////////////////////////////////////////////
//
// The image a made bake's mesh is textured with.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> TestSculptJobImage(Ptr<CSculptJob> pBake, EMaterialImage eImage)
{
	return pBake->mpMesh->mcMaterials.mapMaterials.Get(0)->GetImage(eImage)->mpImage;
}


bool TestSculptJobBegun(Ptr<CSculptJob> pBake)
{
	int32	i;

	for (i = 0; (i < 10000 * TEST_SCULPT_WAIT_SCALE) && (pBake->GetState() != SJS_Baking) && !pBake->IsBaked() && !pBake->IsDropped(); i++)
	{
		ThreadSleep(1);
	}
	return pBake->GetState() == SJS_Baking;
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for a queue to have made pBake, or dropped it: false if it does
// neither in five minutes (TEST_SCULPT_WAIT_SCALE times that under
// ThreadSanitizer).  A displaced job at the smallest cell outlasted a
// wait of ten seconds in a Debug build on a busy machine.
//
//////////////////////////////////////////////////////////////////////////
bool TestSculptJobWait(Ptr<CSculptJob> pBake)
{
	int32	i;

	for (i = 0; (i < 300000 * TEST_SCULPT_WAIT_SCALE) && !pBake->IsBaked() && !pBake->IsDropped(); i++)
	{
		ThreadSleep(1);
	}
	return pBake->IsBaked() || pBake->IsDropped();
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier of the Modifier list, by its class's name, at its defaults
// for a mesh of fSize.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> TestSculptJobListed(const char* szClassName, float64 fSize)
{
	int32	i;

	for (i = 0; i < NumListedMeshModifiers(); i++)
	{
		if (StringCompare(GetListedMeshModifier(i)->szClassName, szClassName) == 0)
		{
			return MakeListedMeshModifier(LT_Persistent, i, fSize);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's modifiers are copied from a stack MakeEditor made, those on
// and shown, and the bake runs its copies between the shape's normals
// and the unwrap: an edge collapse leaves fewer faces, off or not shown
// it leaves as many as none.  The copies aren't the stack's, and a
// change to the stack's after the copy isn't the bake's.  A bake stopped
// with them is dropped, with no mesh.  Sculpt's own modifiers are found
// by where they are, though the user adds an unwrap of their own.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptJobModifiers(void)
{
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshModifier>	pCollapse;
	Ptr<CSculptJob>	pNone;
	Ptr<CSculptJob>	pBake;
	int					iNoneFaces;
	int					iCollapsedFaces;

	pMaterial = MakeSolidMarble(LT_Persistent, 1);
	ORoot()->Add(pMaterial);
	pNone = TestSculptJobDescribed(pMaterial, 16.0f);
	pNone->Make(NULL);
	iNoneFaces = pNone->mpMesh->NumFaces();
	AssertTrue(iNoneFaces > 100);

	pEditor = CSculptStack::MakeEditor();
	AssertInt(0, CSculptStack::NumUserModifiers(&pEditor));
	pCollapse = TestSculptJobListed("CMeshEdgeCollapse", TEST_SCULPT_JOB_RADIUS);
	pCollapse->SetParameterValue(0, 0.1);
	AssertTrue(pEditor->mcModifiers.InsertModifier(CSculptStack::UserModifierIndex(0), pCollapse));
	AssertInt(1, CSculptStack::NumUserModifiers(&pEditor));
	AssertString("CMeshBake", CSculptStack::GetBake(&pEditor)->ClassName());
	AssertString("CMeshUnwrap", CSculptStack::GetUnwrap(&pEditor)->ClassName());

	pBake = TestSculptJobDescribed(pMaterial, 16.0f);
	pBake->CopyModifiers(&pEditor);
	AssertSize(1, pBake->mapModifiers.NumElements());
	AssertFalse(pBake->mapModifiers.Get(0) == pCollapse);
	AssertString("CMeshEdgeCollapse", pBake->mapModifiers.Get(0)->ClassName());
	AssertDouble(0.1, pBake->mapModifiers.Get(0)->GetParameterValue(0), 6);
	pCollapse->SetParameterValue(0, 0.0);
	AssertDouble(0.1, pBake->mapModifiers.Get(0)->GetParameterValue(0), 6);
	pCollapse->SetParameterValue(0, 0.1);
	pBake->Make(NULL);
	AssertTrue(pBake->IsBaked());
	iCollapsedFaces = pBake->mpMesh->NumFaces();
	AssertTrue(iCollapsedFaces > 0);
	AssertTrue(iCollapsedFaces < iNoneFaces);
	AssertTrue(TestSculptJobImage(pBake).IsNotNull());

	//Off, or not shown, it's passed over.
	pEditor->mcModifiers.SetEnabled(CSculptStack::UserModifierIndex(0), false);
	pBake = TestSculptJobDescribed(pMaterial, 16.0f);
	pBake->CopyModifiers(&pEditor);
	AssertSize(0, pBake->mapModifiers.NumElements());
	pBake->Make(NULL);
	AssertInt(iNoneFaces, pBake->mpMesh->NumFaces());
	pEditor->mcModifiers.SetEnabled(CSculptStack::UserModifierIndex(0), true);
	pEditor->mcModifiers.SetShown(CSculptStack::UserModifierIndex(0));
	pBake = TestSculptJobDescribed(pMaterial, 16.0f);
	pBake->CopyModifiers(&pEditor);
	AssertSize(0, pBake->mapModifiers.NumElements());
	pEditor->mcModifiers.SetShown(MESH_MODIFIER_STACK_ALL);

	//The user's own unwrap, under Sculpt's: Sculpt's is still the one given the bake's density.
	AssertTrue(pEditor->mcModifiers.InsertModifier(CSculptStack::UserModifierIndex(1), TestSculptJobListed("CMeshUnwrap", TEST_SCULPT_JOB_RADIUS)));
	pBake = TestSculptJobDescribed(pMaterial, 24.0f);
	pBake->Apply(&pEditor);
	AssertFloat(24.0f, CSculptStack::GetUnwrap(&pEditor)->mfTexelsPerUnit, 3);
	pBake->CopyModifiers(&pEditor);
	AssertSize(2, pBake->mapModifiers.NumElements());
	pBake->Make(NULL);
	AssertInt(iCollapsedFaces, pBake->mpMesh->NumFaces());

	//Stopped, not made: its state is its queue's to say.
	pBake = TestSculptJobDescribed(pMaterial, 16.0f);
	pBake->CopyModifiers(&pEditor);
	pBake->Stop();
	AssertFalse(pBake->Make(NULL));
	AssertInt(SJS_Described, pBake->GetState());
	AssertTrue(pBake->mpMesh.IsNull());

	pBake = NULL;
	pNone = NULL;
	pCollapse = NULL;
	pEditor = NULL;
	pMaterial = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// SCULPT_BAKE_REPORT prints what a sphere takes to bake with each
// material at the densities a change could be shown at, on this thread
// and then on a thread for each the hardware runs at once.  Without it,
// one small bake says the stack works.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptJobReport(void)
{
	float32				afDensities[4] = { 128.0f, 64.0f, 32.0f, 16.0f };
	float32				afDisplacements[3] = { 1.0f, 10.0f, 40.0f };
	int					iFaces;
	CWorkerThreadJobs	cJobs;
	CJobs*				pcJobs;
	const char*			szName;
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CImage>			pImage;
	int64				iWhole;
	int64				iBake;
	size				i;
	size				j;
	size				k;

	if (getenv("SCULPT_BAKE_REPORT") == NULL)
	{
		pImage = TestSculptJobTimes(MakeSolidMarble(LT_Persistent, 1), 8.0f, 1, NULL, &iWhole, &iBake);
		AssertTrue(pImage.IsNotNull());
		AssertTrue(pImage->GetHeight() > 8);
		return;
	}

	cJobs.Init();
	for (k = 0; k < 2; k++)
	{
		pcJobs = (k == 0) ? NULL : &cJobs;
		printf("A sphere of radius %.1f on %d thread%s: milliseconds to mesh, unwrap and bake (whole), and to bake alone (bake)\n", TEST_SCULPT_JOB_RADIUS, (k == 0) ? 1 : cJobs.NumThreads(), (k == 0) ? "" : "s");
		printf("%-8s", "");
		for (j = 0; j < 4; j++)
		{
			printf("  %3.0f/unit whole  bake", afDensities[j]);
		}
		printf("\n");
		for (i = 0; i < TEST_SCULPT_BAKE_MATERIALS; i++)
		{
			pMaterial = TestSculptJobMaterial(i, &szName);
			printf("%-8s", szName);
			for (j = 0; j < 4; j++)
			{
				TestSculptJobTimes(pMaterial, afDensities[j], MESH_BAKE_SAMPLES, pcJobs, &iWhole, &iBake);
				printf("  %14d %5d", (int)iWhole, (int)iBake);
			}
			printf("\n");
		}
	}
	cJobs.Kill();

	//And the marble behind a texture that takes a Ptr at every sample: alone, then on threads registered with the
	//object system with its locking on.
	pMaterial = TestSculptJobHeldMarble();
	for (k = 0; k < 2; k++)
	{
		if (k == 1)
		{
			ObjectsLocking(true);
			cJobs.Init(NumHardwareThreads(), ObjectsThreadInit, ObjectsThreadKill);
		}
		printf("%-8s", (k == 0) ? "Ptr, 1" : "Ptr, all");
		for (j = 0; j < 4; j++)
		{
			TestSculptJobTimes(pMaterial, afDensities[j], MESH_BAKE_SAMPLES, (k == 0) ? NULL : &cJobs, &iWhole, &iBake);
			printf("  %14d %5d", (int)iWhole, (int)iBake);
		}
		printf("\n");
	}
	//noinspection KillPaths: the loop's second pass always Inits it again.
	cJobs.Kill();
	ObjectsLocking(false);
	pMaterial = NULL;
	ORoot()->RemoveAll();

	//Meshing displaced: a sphere's isosurface plain, and moved by each material's height.
	printf("A sphere of radius %.1f meshed with its normals: milliseconds and faces, plain and displaced\n", TEST_SCULPT_JOB_RADIUS);
	for (i = 0; i < TEST_SCULPT_BAKE_MATERIALS; i++)
	{
		pMaterial = TestSculptJobMaterial(i, &szName);
		iWhole = TestSculptJobMeshTime(pMaterial, 0.0f, &iFaces);
		printf("%-8s  plain %5d ms %7d faces", szName, (int)iWhole, iFaces);
		for (j = 0; j < 3; j++)
		{
			iWhole = TestSculptJobMeshTime(pMaterial, afDisplacements[j], &iFaces);
			printf("   x%-3.0f %5d ms %7d faces", afDisplacements[j], (int)iWhole, iFaces);
		}
		printf("\n");
	}
	pMaterial = NULL;
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The height as bumps (Lit Bumps): the material has a bump image of
// normals the size of its colour image, for the renderer to light, and
// its colour isn't shaded by relief.  Without, there's no bump image.
// Bricks stand proud of their mortar: their normals aren't marble's,
// which has no height, and shaded by relief their colour is another.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptJobNormals(void)
{
	Ptr<CSolidTexture>	pMarble;
	Ptr<CSolidTexture>	pBricks;
	Ptr<CSculptJob>	pFlat;
	Ptr<CSculptJob>	pBumps;
	Ptr<CSculptJob>	pShaded;
	Ptr<CSculptJob>	pColours;
	Ptr<CImage>			pNormals;
	CMesh*				pcMesh;
	SFloat32Vec2*		psTopUV;
	Ptr<CImage>			pImage;
	uint8*				puiTop;
	float32				fTop;
	int					iFace;
	int					k;
	int					x;
	int					y;

	pMarble = MakeSolidMarble(LT_Persistent, 1);
	pBricks = MakeSolidBricks(LT_Persistent, 1);
	ORoot()->Add(pMarble);
	ORoot()->Add(pBricks);
	pShaded = TestSculptJobDescribed(pBricks, 16.0f);
	pShaded->Make(NULL);
	AssertTrue(TestSculptJobImage(pShaded, MI_Bump).IsNull());

	pBumps = TestSculptJobDescribed(pBricks, 16.0f, 1.0f, SBN_Bumps);  //The relief is left out: the renderer lights the bumps.
	pBumps->Make(NULL);
	AssertTrue(pBumps->IsBaked());
	pNormals = TestSculptJobImage(pBumps, MI_Bump);
	AssertTrue(pNormals.IsNotNull());
	AssertInt(TestSculptJobImage(pBumps)->GetWidth(), pNormals->GetWidth());
	AssertInt(TestSculptJobImage(pBumps)->GetHeight(), pNormals->GetHeight());
	AssertFalse(TestSculptJobSameImage(TestSculptJobImage(pShaded), TestSculptJobImage(pBumps)));

	pFlat = TestSculptJobDescribed(pMarble, 16.0f, 1.0f, SBN_Bumps);
	pFlat->Make(NULL);
	AssertTrue(TestSculptJobImage(pFlat, MI_Bump).IsNotNull());
	AssertFalse(TestSculptJobSameImage(TestSculptJobImage(pFlat, MI_Bump), pNormals));

	//As colours (Show's Normals): unlit, with no bump image.  Marble's height is flat, so the texel under the highest
	//vertex, the sphere's top, has its normal, +y: (128, 255, 128).
	pColours = TestSculptJobDescribed(pMarble, 16.0f, 1.0f, SBN_Colours);
	pColours->Make(NULL);
	AssertTrue(TestSculptJobImage(pColours, MI_Bump).IsNull());
	AssertTrue(pColours->mpMesh->mcMaterials.mapMaterials.Get(0)->msProperties.mbUnlit);
	AssertTrue(TestSculptJobSameImage(TestSculptJobImage(pFlat, MI_Bump), TestSculptJobImage(pColours)));
	pcMesh = &pColours->mpMesh;
	psTopUV = NULL;
	fTop = -1.0f;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (k = 0; k < 3; k++)
		{
			if (pcMesh->GetPosition(pcMesh->GetFaceCorners(iFace)[k])->y > fTop)
			{
				fTop = pcMesh->GetPosition(pcMesh->GetFaceCorners(iFace)[k])->y;
				psTopUV = pcMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get((size)pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace)->aiUVs[k]);
			}
		}
	}
	AssertNotNull(psTopUV);
	pImage = TestSculptJobImage(pColours);
	x = (int)(psTopUV->x * pImage->GetWidth());
	y = (int)(psTopUV->y * pImage->GetHeight());
	x = (x >= (int)pImage->GetWidth()) ? (int)pImage->GetWidth() - 1 : x;
	y = (y >= (int)pImage->GetHeight()) ? (int)pImage->GetHeight() - 1 : y;
	puiTop = (uint8*)pImage->GetData() + ((size)y * pImage->GetWidth() + (size)x) * 3;
	AssertTrue(fTop > TEST_SCULPT_JOB_RADIUS * 0.95f);
	AssertTrue(puiTop[1] >= 250);
	AssertTrue(abs((int)puiTop[0] - 128) <= 8);
	AssertTrue(abs((int)puiTop[2] - 128) <= 8);

	pImage = NULL;
	pColours = NULL;
	pNormals = NULL;
	pFlat = NULL;
	pBumps = NULL;
	pShaded = NULL;
	pMarble = NULL;
	pBricks = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptJob(void)
{
	BeginTests();
	ObjectsInit();

	TestSculptJobReport();
	TestSculptJobRows();
	TestSculptJobRegisteredRows();
	TestSculptJobNormals();
	TestSculptJobModifiers();

	ObjectsDiscard();
	ObjectsKill(false);
	TestStatistics();
}

