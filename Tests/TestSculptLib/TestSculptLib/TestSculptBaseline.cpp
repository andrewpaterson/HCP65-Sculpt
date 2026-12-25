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
#include "BaseLib/Chars.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FNVHash.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Image.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_BASELINE_DISPLACEMENT	1.0f	//The Output node's Displacement of a displaced case.
#define TEST_SCULPT_BASELINE_SPHERES		3		//The Sculpted shape's.
#define TEST_SCULPT_BASELINE_BLEND			0.5f	//The radius of the smooth unions that join them.
#define TEST_SCULPT_BASELINE_WINDOW_WIDTH	334	//Whatever gives the view the size below, with no panels shown: change them when what's about the view does.
#define TEST_SCULPT_BASELINE_WINDOW_HEIGHT	310
#define TEST_SCULPT_BASELINE_VIEW_WIDTH		320
#define TEST_SCULPT_BASELINE_VIEW_HEIGHT	254


//The page whose window ticks, and where its spheres are, once it's known.
struct STestSculptBaseline
{
	CSculptPage*	pcPage;  //Held by the test.
	bool			bPlaced;
	SFloat32Vec3	asCentres[TEST_SCULPT_BASELINE_SPHERES];
};


//The cases' shapes, each made as Sculpt makes it now, a compound.  The names are the baseline's.
enum ETestSculptBaselineShape
{
	TSB_Sphere,
	TSB_Box,
	TSB_Both,		//A sphere and a box, met: where they meet is a hollow.
	TSB_Spheres,	//Joined by smooth unions.

	TSB_NumShapes,
};


static const char* gaszTestSculptBaselineShapes[TSB_NumShapes] = { "Sphere", "Box", "Sphere and Box", "Sculpted" };


//////////////////////////////////////////////////////////////////////////
//
// At the third tick, once the view has been drawn, it's known where the
// three spheres are: in the middle of the view, to its left and above it,
// as when the baseline was made of spheres dropped there.  Two ticks on
// the window closes.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBaselineTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptBaseline*	psTest;
	SInt32Vec2				sSize;
	SInt32Vec2				asAt[TEST_SCULPT_BASELINE_SPHERES];
	size					i;

	psTest = (STestSculptBaseline*)pvData;
	if (iTick == 3)
	{
		sSize = psTest->pcPage->GetView()->GetActualSize();
		AssertInt(TEST_SCULPT_BASELINE_VIEW_WIDTH, sSize.x);  //As when the baseline was made: the spheres are where these pixels are.
		AssertInt(TEST_SCULPT_BASELINE_VIEW_HEIGHT, sSize.y);
		asAt[0].Init(sSize.x / 2, sSize.y / 2);
		asAt[1].Init(sSize.x / 2 - sSize.x / 8, sSize.y / 2);
		asAt[2].Init(sSize.x / 2, sSize.y / 2 - sSize.y / 8);
		psTest->bPlaced = true;
		for (i = 0; i < TEST_SCULPT_BASELINE_SPHERES; i++)
		{
			psTest->bPlaced &= psTest->pcPage->GetView()->GetDraw()->ScreenToPlane(asAt[i].x, asAt[i].y, &psTest->asCentres[i]);
		}
	}
	return iTick < 5;
}


//////////////////////////////////////////////////////////////////////////
//
// pcMesh's positions, faces, normals and texture coordinates, hashed:
// what the stack made, as the renderer draws it.
//
//////////////////////////////////////////////////////////////////////////
uint64 TestSculptBaselineMeshHash(CMesh* pcMesh)
{
	uint64			ulliHash;
	CMeshUVLayer*	pcLayer;
	int				iIndex;
	size			i;

	ulliHash = FNV_HASH64_START;
	for (iIndex = 0; iIndex < pcMesh->NumCorners(); iIndex++)
	{
		ulliHash = FNVHash64(pcMesh->GetPosition(iIndex), sizeof(SFloat32Vec3), ulliHash);
	}
	for (iIndex = 0; iIndex < pcMesh->NumFaces(); iIndex++)
	{
		ulliHash = FNVHash64(pcMesh->GetFaceCorners(iIndex), NUM_FACE_CORNERS * sizeof(int), ulliHash);
	}
	ulliHash = FNVHash64(pcMesh->mcNormals.mcNormals.GetData(), pcMesh->mcNormals.mcNormals.NumElements() * sizeof(SFloat32Vec3), ulliHash);
	ulliHash = FNVHash64(pcMesh->mcNormals.mcFaces.GetData(), pcMesh->mcNormals.mcFaces.NumElements() * sizeof(SMeshNormalFace), ulliHash);
	for (i = 0; i < (size)pcMesh->mcUVs.mcLayers.NumElements(); i++)
	{
		pcLayer = pcMesh->mcUVs.mcLayers.Get(i);
		ulliHash = FNVHash64(pcLayer->mcUVs.GetData(), pcLayer->mcUVs.NumElements() * sizeof(SFloat32Vec2), ulliHash);
		ulliHash = FNVHash64(pcLayer->mcFaces.GetData(), pcLayer->mcFaces.NumElements() * sizeof(SMeshUVFace), ulliHash);
		ulliHash = FNVHash64(&pcLayer->miLayoutWidth, sizeof(pcLayer->miLayoutWidth), ulliHash);
		ulliHash = FNVHash64(&pcLayer->miLayoutHeight, sizeof(pcLayer->miLayoutHeight), ulliHash);
	}
	return ulliHash;
}


//////////////////////////////////////////////////////////////////////////
//
// pImage's size and pixels hashed; 0 for no image.
//
//////////////////////////////////////////////////////////////////////////
uint64 TestSculptBaselineImageHash(Ptr<CImage> pImage)
{
	uint64	ulliHash;
	uint32	auiSize[2];

	if (pImage.IsNull())
	{
		return 0;
	}
	auiSize[0] = pImage->GetWidth();
	auiSize[1] = pImage->GetHeight();
	ulliHash = FNVHash64(auiSize, sizeof(auiSize));
	return FNVHash64(pImage->GetData(), pImage->GetByteSize(), ulliHash);
}


//////////////////////////////////////////////////////////////////////////
//
// szName's data in a file of that name and szExtension, in the folder
// SCULPT_BASELINE_KEEP says.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBaselineKeep(const char* szName, const char* szExtension, const void* pvData, lsize uiSize)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	CChars		szFile;
	CChars		szPath;

	szFile.Init(szName);
	szFile.Replace('/', '_');
	szFile.Append(szExtension);
	szPath.Init(getenv("SCULPT_BASELINE_KEEP"));
	cFileUtil.AppendToPath(&szPath, szFile.Text());
	cFile.Init(DiskFile(szPath.Text()));
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertTrue(cFile.Write(pvData, uiSize, 1) == 1);
	AssertTrue(cFile.Close());
	cFile.Kill();
	szPath.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The case's image, a byte a channel, and where its mesh's corners are,
// if SCULPT_BASELINE_KEEP is set: two builds whose hashes differ are
// compared by those, to see how far apart what they make is.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBaselineKeepCase(const char* szName, CMesh* pcMesh, Ptr<CImage> pImage)
{
	CArrayFloat32Vec3	asCorners;
	int					i;

	if (getenv("SCULPT_BASELINE_KEEP") == NULL)
	{
		return;
	}
	asCorners.Init();
	for (i = 0; i < pcMesh->NumCorners(); i++)
	{
		asCorners.Add(pcMesh->GetPosition(i));
	}
	TestSculptBaselineKeep(szName, ".image", pImage->GetData(), pImage->GetByteSize());
	TestSculptBaselineKeep(szName, ".corners", asCorners.GetData(), (lsize)asCorners.NumElements() * sizeof(SFloat32Vec3));
	asCorners.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line for what the page shows now, made by its queue on this thread
// (it isn't started): the case's name, the mesh's faces, and the hashes
// of the mesh and of the image baked onto it.  TestSculptScene's too.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest)
{
	Ptr<CMesh>	pMesh;
	char		szHashes[64];

	pMesh = pPage->GetMeshEditor()->GetOutput();
	AssertTrue(pMesh->NumFaces() > 0);
	pszDest->Append(szName);
	pszDest->Append(' ');
	pszDest->Append(pMesh->NumFaces());
	snprintf(szHashes, sizeof(szHashes), " %016llx %016llx", (unsigned long long)TestSculptBaselineMeshHash(&pMesh), (unsigned long long)TestSculptBaselineImageHash(pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage));
	pszDest->Append(szHashes);
	pszDest->AppendNewLine();
	TestSculptBaselineKeepCase(szName, &pMesh, pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage);
}


//////////////////////////////////////////////////////////////////////////
//
// A primitive placed at x, y, z and turned by fTurn about y is pBase's
// next operand.  fSize is a sphere's radius, or a box's length and width,
// whose height is fHeight.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBaselineAdd(Ptr<CSculptCompoundBase> pBase, Ptr<CSculptInstance> pCompound, float64 fSize, float64 fHeight, float32 x, float32 y, float32 z, float32 fTurn, ESculptOperation eOperation)
{
	ESculptPrimitive		ePrimitive;
	Ptr<CMeshModifier>		pSettings;
	Ptr<CSculptInstance>	pOperand;

	ePrimitive = (fHeight == 0.0) ? SP_Sphere : SP_Box;
	pSettings = GetSculptPrimitive(ePrimitive)->sKind.fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fSize);
	if (ePrimitive == SP_Box)
	{
		pSettings->SetParameterValue(1, fSize);
		pSettings->SetParameterValue(2, fHeight);
	}
	pOperand = OPMalloc<CSculptInstance>("Operand", OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(ePrimitive, &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pCompound);
	pOperand->msPosition.Init(x, y, z);
	pOperand->msRotation.Init(0.0f, fTurn, 0.0f);
	pBase->Add(pOperand, eOperation, TEST_SCULPT_BASELINE_BLEND);
}


//////////////////////////////////////////////////////////////////////////
//
// The case's shape, pCompound's operands: a sphere a unit in radius; a
// box about the middle, whose top and bottom are kept off the tenths of a
// unit, where bricks' courses meet; the two met, the box turned so its
// sides aren't square to the texture's axes; or the spheres.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptBase> TestSculptBaselineBase(ETestSculptBaselineShape eShape, Ptr<CSculptInstance> pCompound, SFloat32Vec3* pasCentres)
{
	Ptr<CSculptCompoundBase>	pBase;
	size						i;

	pBase = OPMalloc<CSculptCompoundBase>();
	switch (eShape)
	{
	case TSB_Sphere:
		TestSculptBaselineAdd(pBase, pCompound, 1.0, 0.0, 0.0f, 0.0f, 0.0f, 0.0f, SOO_Union);
		break;
	case TSB_Box:
		TestSculptBaselineAdd(pBase, pCompound, 1.6, 1.5, 0.0f, -0.75f, 0.0f, 0.0f, SOO_Union);
		break;
	case TSB_Both:
		TestSculptBaselineAdd(pBase, pCompound, 1.0, 0.0, -1.05f, 0.0f, 0.0f, 0.0f, SOO_Union);
		TestSculptBaselineAdd(pBase, pCompound, 1.6, 1.6, 1.0f, -1.05f, 0.0f, (float32)(N_PI / 3.0), SOO_Union);
		break;
	default:
		for (i = 0; i < TEST_SCULPT_BASELINE_SPHERES; i++)
		{
			TestSculptBaselineAdd(pBase, pCompound, 1.0, 0.0, pasCentres[i].x, pasCentres[i].y, pasCentres[i].z, 0.0f, SOO_SmoothUnion);
		}
		break;
	}
	return pBase;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines of every case into pszDest: each of the six materials on
// each of the four shapes, plain and displaced, coarse and
// whole.  With bOne, only marble on the sphere, plain and coarse; with
// iOnly not less than 0, only the material of that index.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptBaselineLines(CJobs* pcJobs, bool bOne, int32 iOnly, int32 iOnlyShape, CChars* pszDest)
{
	bool	bPlaced;

	bPlaced = false;
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		STestSculptBaseline			sTest;
		CChars						szName;
		size						uiMaterials;
		size						uiShapes;
		size						uiDisplacements;
		size						uiMaterial;
		size						uiShape;
		size						uiDisplaced;
		size						uiWhole;
		float32						fDisplacement;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_BASELINE_WINDOW_WIDTH, TEST_SCULPT_BASELINE_WINDOW_HEIGHT, TestSculptBaselineTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		SculptTestOneView(pPage);
		pPage->GetLayout()->Show(SPN_Command, false);
		pPage->GetLayout()->Show(SPN_Nodes, false);
		pPage->GetBaker()->GetQueue()->SetJobs(pcJobs);
		SculptTestViewFront(pPage);  //As when the baseline was made: the spheres are on the plane that faces the view.
		sTest.pcPage = &pPage;
		sTest.bPlaced = false;
		pWindow->SetContainer(pPage);
		pWindow->Show();
		bPlaced = sTest.bPlaced;

		uiMaterials = bOne ? 1 : NumStartingMaterials();
		uiShapes = bOne ? 1 : TSB_NumShapes;
		uiDisplacements = bOne ? 1 : 2;
		for (uiMaterial = 0; uiMaterial < uiMaterials; uiMaterial++)
		{
			if ((iOnly >= 0) && (uiMaterial != (size)iOnly))
			{
				continue;
			}
			for (uiShape = 0; uiShape < uiShapes; uiShape++)
			{
				if ((iOnlyShape >= 0) && (uiShape != (size)iOnlyShape))
				{
					continue;
				}
				for (uiDisplaced = 0; uiDisplaced < uiDisplacements; uiDisplaced++)
				{
					fDisplacement = (uiDisplaced == 0) ? 0.0f : TEST_SCULPT_BASELINE_DISPLACEMENT;
					pPage->ApplyBase(pPage->GetCurrent()->mpObject, TestSculptBaselineBase((ETestSculptBaselineShape)uiShape, pPage->GetCurrent(), sTest.asCentres));
					pPage->SetMaterial(MakeStartingMaterial(LT_Persistent, uiMaterial, SCULPT_MATERIAL_SEED), fDisplacement);
					for (uiWhole = 0; uiWhole < (bOne ? 1u : 2u); uiWhole++)
					{
						if (uiWhole == 1)
						{
							pPage->GetBaker()->BakeFine();
						}
						szName.Init(GetStartingMaterialName(uiMaterial));
						szName.Append('/');
						szName.Append(gaszTestSculptBaselineShapes[uiShape]);
						szName.Append((uiDisplaced == 0) ? "/plain" : "/displaced");
						szName.Append((uiWhole == 0) ? "/coarse" : "/whole");
						szName.Replace(' ', '_');
						TestSculptBaselineLine(pPage, szName.Text(), pszDest);
						szName.Kill();
					}
				}
			}
		}

		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	return bPlaced;
}


//////////////////////////////////////////////////////////////////////////
//
// The baseline's lines for the material of index iOnly, which start with
// its name, and of those the shape of index iOnlyShape's; all of them if
// iOnly is less than 0, and every shape's if iOnlyShape is.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptBaselineExpected(const char* szBaseline, int32 iOnly, int32 iOnlyShape, CChars* pszDest)
{
	CChars		szStart;
	const char*	szEnd;

	if (iOnly < 0)
	{
		pszDest->Append(szBaseline);
		return;
	}
	szStart.Init(GetStartingMaterialName((size)iOnly));
	szStart.Append('/');
	if (iOnlyShape >= 0)
	{
		szStart.Append(gaszTestSculptBaselineShapes[iOnlyShape]);
		szStart.Append('/');
	}
	szStart.Replace(' ', '_');
	while (*szBaseline != 0)
	{
		szEnd = strchr(szBaseline, '\n');
		szEnd = (szEnd == NULL) ? (szBaseline + strlen(szBaseline)) : (szEnd + 1);
		if (strncmp(szBaseline, szStart.Text(), szStart.Length()) == 0)
		{
			pszDest->Append(szBaseline, (int)(szEnd - szBaseline));
		}
		szBaseline = szEnd;
	}
	szStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Sculpt makes, held to while the page, its file and its bakes are
// rewritten: they are to make the same meshes and images.  No test can
// hold bytes across configurations, as a Release build's floats differ
// from a Debug one's in the last bits, so the hashes are kept in a file
// of the user's, not in the tests.
//
// SCULPT_BASELINE=file: with no such file, every case's line is written to it; with one, each line
// made now must be the file's.  It is made in Release x64 before such work is begun and compared
// after each part of it; a line that differs is explained before the next is begun.  The bakes'
// rows are shared among a pool of threads, which bakes the same bytes (TestSculptJobRows).  It
// takes minutes, so SCULPT_BASELINE_MATERIAL=index makes one material's cases and compares them
// with the file's lines for it, for several runs side by side, and SCULPT_BASELINE_SHAPE=index with
// it one of its shapes'; neither writes a file.  SCULPT_BASELINE_KEEP=folder keeps what they're of.
//
// Unset, one case is made, so the code stays working.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBaselineCompare(void)
{
	const char*			szFile;
	const char*			szOnly;
	CWorkerThreadJobs	cJobs;
	CChars				szLines;
	CChars				szExpected;
	int32				iOnly;
	int32				iOnlyShape;
	CTextFile			cFile;
	CFileUtil			cFileUtil;

	szFile = getenv("SCULPT_BASELINE");
	szLines.Init();
	if (szFile == NULL)
	{
		AssertTrue(TestSculptBaselineLines(NULL, true, -1, -1, &szLines));
		AssertTrue(szLines.StartsWith("Marble/Sphere/plain/coarse "));
		szLines.Kill();
		return;
	}

	szOnly = getenv("SCULPT_BASELINE_MATERIAL");
	iOnly = (szOnly == NULL) ? -1 : atoi(szOnly);
	szOnly = getenv("SCULPT_BASELINE_SHAPE");
	iOnlyShape = ((szOnly == NULL) || (iOnly < 0)) ? -1 : atoi(szOnly);
	cJobs.Init();
	AssertTrue(TestSculptBaselineLines(&cJobs, false, iOnly, iOnlyShape, &szLines));
	cJobs.Kill();
	if ((iOnly < 0) && !cFileUtil.Exists(szFile))
	{
		cFile.Init(szLines.Text());
		AssertTrue(cFile.Write(szFile));
		cFile.Kill();
		printf("The baseline is written to %s.\n", szFile);
	}
	else
	{
		cFile.Init();
		AssertTrue(cFile.Read(szFile));
		szExpected.Init();
		TestSculptBaselineExpected(cFile.Text(), iOnly, iOnlyShape, &szExpected);
		if (!szExpected.Equals(szLines))
		{
			printf("Not as the baseline in %s.  Made now:\n%s", szFile, szLines.Text());
		}
		AssertFalse(szExpected.Empty());
		AssertString(szExpected.Text(), szLines.Text());
		szExpected.Kill();
		cFile.Kill();
	}
	fflush(stdout);
	szLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptBaseline(void)
{
	BeginTests();

	TestSculptBaselineCompare();

	TestStatistics();
}
