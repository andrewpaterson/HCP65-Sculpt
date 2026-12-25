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
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include <string.h>
#include "BaseLib/TextFile.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/OBJReader.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/SolidColour.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptGenerator.h"
#include "SculptLib/SculptMeshBase.h"
#include "SculptTestJobs.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_TREE_AGE	8
#define TEST_SCULPT_TREE_TWIGS	(PSL_NumSlots + MGH_Twigs)
#define TEST_SCULPT_TREE_LEAVES	(PSL_NumSlots + MGH_Leaves)
#define TEST_SCULPT_TREE_ALL	(PSL_NumSlots + MGH_NumSheets)
#define TEST_SCULPT_TREE_FACES	2000	//Of leaves, so the tests are quick.


//A new tree of an age, with a material for its bark and green for its leaves, or neither, current.
static Ptr<CSculptInstance> TestSculptTreeAdd(STestSculptStack* ps, int32 iAge, int32 iLeafFaces, Ptr<CSolidTexture> pTexture)
{
	Ptr<CSculptInstance>	pInstance;
	Ptr<CMeshModifier>		pSettings;

	pSettings = OTMalloc<CMeshTree>();
	pSettings->SetParameterValue(MTS_Age, iAge);
	pSettings->SetParameterValue(MTS_LeafFaces, iLeafFaces);
	pInstance = ps->pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree), &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
	ps->pPage->SetCurrent(pInstance);
	if (pTexture.IsNotNull())
	{
		ps->pPage->SetTexelsPerUnit(TEST_SCULPT_STACK_TEXELS);
		ps->pPage->SetMaterial(pTexture);
		ps->pPage->ChooseSlot(PSL_Leaf);
		ps->pPage->SetMaterial(OPMalloc<CSolidColour>(0.2f, 0.42f, 0.12f));
		ps->pPage->ChooseSlot(PSL_Stem);
	}
	return pInstance;
}


//The mesh made of the current object, whose bounds the builder has.
static Ptr<CMesh> TestSculptTreeMesh(STestSculptStack* ps)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CMesh>			pMesh;
	SFloat32Bounds		sBounds;
	int					i;

	ps->pPage->GetBaker()->BakeFine();
	pMesh = ps->pPage->GetMeshEditor()->GetOutput();
	pBuilt = ps->pPage->GetBuilder()->FindBuilt(ps->pPage->GetCurrentObject());
	sBounds.Init();
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		sBounds.Add(pMesh->GetPosition(i));
	}
	AssertFloat(sBounds.sMinimum.x, pBuilt->msBounds.sMinimum.x, 4);
	AssertFloat(sBounds.sMaximum.y, pBuilt->msBounds.sMaximum.y, 4);
	return pMesh;
}


//How many of a mesh's faces are of a slot, each with UVs inside the image if bUVs.
static int32 TestSculptTreeFaces(CMesh* pcMesh, int32 iSlot, bool bUVs)
{
	CMeshUVLayer*	pcLayer;
	SFloat32Vec2*	psUV;
	int32			iFaces;
	int32			iOutside;
	int				iFace;
	int				iUV;
	int				i;

	iFaces = 0;
	iOutside = 0;
	pcLayer = bUVs ? pcMesh->mcUVs.mcLayers.Get(0) : NULL;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		if (pcMesh->mcMaterials.mcFaces.GetValue(iFace) != iSlot)
		{
			continue;
		}
		iFaces++;
		for (i = 0; bUVs && (i < NUM_FACE_CORNERS); i++)
		{
			iUV = pcLayer->mcFaces.Get(iFace)->aiUVs[i];
			psUV = (iUV >= 0) ? pcLayer->mcUVs.Get(iUV) : NULL;
			iOutside += ((psUV != NULL) && (psUV->x >= 0.0f) && (psUV->x <= 1.0f) && (psUV->y >= 0.0f) && (psUV->y <= 1.0f)) ? 0 : 1;
		}
	}
	AssertInt(0, iOutside);
	return iFaces;
}


//Whether pcMesh's leaves' and petals' materials are two sided, their slots' and their sheets', and no other is.
static bool TestSculptTreeTwoSided(CMesh* pcMesh)
{
	int32	i;
	int32	iWrong;

	iWrong = 0;
	for (i = 0; i < TEST_SCULPT_TREE_ALL; i++)
	{
		iWrong += (pcMesh->mcMaterials.mapMaterials.Get(i)->msProperties.mbTwoSided == ((i == PSL_Leaf) || (i == PSL_Petal) || (i == TEST_SCULPT_TREE_LEAVES) || (i == PSL_NumSlots + MGH_Petals))) ? 0 : 1;
	}
	return iWrong == 0;
}


static Ptr<CImage> TestSculptTreeImage(CMesh* pcMesh, int32 iSlot, EMaterialImage eImage)
{
	return pcMesh->mcMaterials.mapMaterials.Get(iSlot)->GetImage(eImage)->mpImage;
}


//////////////////////////////////////////////////////////////////////////
//
// A tree's mesh has a material for each slot and one for each sheet, as its
// twigs share one and so do its leaves.  Plain, all are its object's colour.  Given
// materials, each slot with faces and each sheet has an image, a sheet's
// with its relief in its colour and no bump image.  Each setting's change makes it again, and undone it's as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTreeSheet(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CInstanceMesh>		pDrawn;
		Ptr<CMesh>				pMesh;
		Ptr<CMeshSheet>			pSheet;
		Ptr<CImage>				pImage;
		uint64					uiHash;
		int32					iWidth;
		int32					iHeight;
		int32					iTwigs;
		int32					iLeaves;

		s.Init();
		pTree = TestSculptTreeAdd(&s, TEST_SCULPT_TREE_AGE, TEST_SCULPT_TREE_FACES, NULL);
		AssertString("Tree01", pTree->mszName.Text());
		AssertInt(PSL_NumSlots, pTree->mpObject->NumSlots());
		AssertInt(TEST_SCULPT_TREE_ALL, pTree->mpObject->mpBase->NumMeshSlots());
		AssertInt(PSL_Leaf, pTree->mpObject->mpBase->GetMeshSlot(PSL_Leaf));
		AssertInt(PSL_Stem, pTree->mpObject->mpBase->GetMeshSlot(TEST_SCULPT_TREE_TWIGS));
		AssertInt(PSL_Leaf, pTree->mpObject->mpBase->GetMeshSlot(TEST_SCULPT_TREE_LEAVES));
		AssertFalse(pTree->mpObject->mpBase->HasInside());
		AssertFalse(pTree->mpObject->mpBase->CanBeOperand());
		AssertTrue(s.pPage->GetModifyPanel()->GetSlotList()->GetParent().IsNotNull());
		pMesh = TestSculptTreeMesh(&s);
		AssertSize(TEST_SCULPT_TREE_ALL, pMesh->mcMaterials.mapMaterials.NumElements());
		AssertTrue(TestSculptTreeFaces(&pMesh, PSL_Stem, false) > 1000);
		AssertInt(0, TestSculptTreeFaces(&pMesh, PSL_Leaf, false));
		iTwigs = TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_TWIGS, true);
		AssertTrue(iTwigs > 500);
		iLeaves = TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_LEAVES, true);
		AssertTrue(iLeaves > TEST_SCULPT_TREE_FACES / 2);
		pDrawn = s.pPage->GetBuilder()->FindPlaced(pTree)->mpDrawn->mapMeshes.Get(0);
		AssertSize(TEST_SCULPT_TREE_ALL, pDrawn->mapMaterials.NumElements());
		AssertTrue(pDrawn->mapMaterials.Get(0) == pDrawn->mapMaterials.Get(TEST_SCULPT_TREE_TWIGS));
		AssertTrue(pDrawn->mapMaterials.Get(PSL_Leaf) == pDrawn->mapMaterials.Get(TEST_SCULPT_TREE_LEAVES));
		AssertFalse(pDrawn->mapMaterials.Get(0)->msProperties.mbTwoSided);
		AssertTrue(pDrawn->mapMaterials.Get(TEST_SCULPT_TREE_LEAVES)->msProperties.mbTwoSided);
		AssertTrue(TestSculptTreeTwoSided(&pMesh));

		s.pPage->SetTexelsPerUnit(TEST_SCULPT_STACK_TEXELS);
		s.pPage->SetShow(SSH_LitBumps);
		s.pPage->PanelChanged();
		s.pPage->SetMaterial(MakeSolidStone(LT_Persistent, 1));
		s.pPage->ChooseSlot(PSL_Leaf);
		s.pPage->SetMaterial(MakeSolidWood(LT_Persistent, 1));
		pMesh = TestSculptTreeMesh(&s);
		AssertTrue(TestSculptTreeTwoSided(&pMesh));
		AssertTrue(pDrawn->mapMaterials.Get(PSL_Stem).IsNull());
		AssertTrue(pDrawn->mapMaterials.Get(TEST_SCULPT_TREE_TWIGS).IsNull());
		AssertTrue(pDrawn->mapMaterials.Get(TEST_SCULPT_TREE_LEAVES).IsNull());
		AssertTrue(pDrawn->mapMaterials.Get(PSL_Petal).IsNotNull());  //It has no blossom, so no faces of that.
		AssertInt(iTwigs, TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_TWIGS, true));
		AssertInt(iLeaves, TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_LEAVES, true));
		AssertInt(pMesh->NumFaces(), iTwigs + iLeaves + TestSculptTreeFaces(&pMesh, PSL_Stem, true));
		AssertTrue(TestSculptTreeImage(&pMesh, 0, MI_Diffuse).IsNotNull());
		AssertTrue(TestSculptTreeImage(&pMesh, 0, MI_Bump).IsNotNull());
		AssertTrue(TestSculptTreeImage(&pMesh, TEST_SCULPT_TREE_LEAVES, MI_Diffuse).IsNotNull());
		AssertTrue(TestSculptTreeImage(&pMesh, TEST_SCULPT_TREE_LEAVES, MI_Bump).IsNull());
		pImage = TestSculptTreeImage(&pMesh, TEST_SCULPT_TREE_TWIGS, MI_Diffuse);
		AssertFalse(pImage == TestSculptTreeImage(&pMesh, TEST_SCULPT_TREE_LEAVES, MI_Diffuse));
		AssertTrue(TestSculptTreeImage(&pMesh, TEST_SCULPT_TREE_TWIGS, MI_Bump).IsNull());
		pSheet = OTMalloc<CMeshTree>()->MakeSheet(LT_Transient, MGH_Twigs);
		pSheet->GetImageSize(&iWidth, &iHeight, TEST_SCULPT_STACK_TEXELS, 0);
		AssertInt(iWidth, pImage->GetWidth());
		AssertInt(iHeight, pImage->GetHeight());

		uiHash = TestSculptBaselineMeshHash(&pMesh);
		s.pPanel->SetParameter(MTS_Angle, 70);
		pMesh = TestSculptTreeMesh(&s);
		AssertFalse(uiHash == TestSculptBaselineMeshHash(&pMesh));
		AssertTrue(s.pPage->Undo());
		pMesh = TestSculptTreeMesh(&s);
		AssertTrue(uiHash == TestSculptBaselineMeshHash(&pMesh));

		pSheet = NULL;
		pImage = NULL;
		pMesh = NULL;
		pDrawn = NULL;
		pTree = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Under the user's modifiers.  A Displace moves twigs and trunk alike, by
// the one material, and leaves by theirs, which is flat.  An Unwrap lays the twigs and the
// leaves out as it does the rest, so they're their slots', and stay so when
// that's collapsed.  The leaves are drawn from both sides all the while.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTreeStack(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CMesh>				pBefore;
		Ptr<CMesh>				pMesh;
		SFloat32Vec3			sMoved;
		int32					aiMoved[PSL_NumSlots + MGH_NumSheets];
		int32					iSlot;
		int						iFace;

		s.Init();
		pTree = TestSculptTreeAdd(&s, TEST_SCULPT_TREE_AGE, TEST_SCULPT_TREE_FACES, MakeSolidStone(LT_Persistent, 1));
		pBefore = TestSculptTreeMesh(&s);
		s.AddRow("Displace");
		s.pPanel->SetParameter(0, 0.5);
		pMesh = TestSculptTreeMesh(&s);
		AssertInt(pBefore->NumFaces(), pMesh->NumFaces());
		memset(aiMoved, 0, sizeof(aiMoved));
		for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
		{
			iSlot = pMesh->mcMaterials.mcFaces.GetValue(iFace);
			AssertInt(pBefore->mcMaterials.mcFaces.GetValue(iFace), iSlot);
			sMoved = *pMesh->GetPosition(pMesh->GetFaceCorners(iFace)[0]) - *pBefore->GetPosition(pBefore->GetFaceCorners(iFace)[0]);
			aiMoved[iSlot] += (sMoved.Magnitude() > 0.0001) ? 1 : 0;
		}
		AssertTrue(aiMoved[PSL_Stem] > TestSculptTreeFaces(&pMesh, PSL_Stem, true) / 2);
		AssertTrue(aiMoved[TEST_SCULPT_TREE_TWIGS] > TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_TWIGS, true) / 2);
		AssertInt(0, aiMoved[TEST_SCULPT_TREE_LEAVES]);
		pBefore = NULL;

		pTree = TestSculptTreeAdd(&s, 4, TEST_SCULPT_TREE_FACES / 4, MakeSolidStone(LT_Persistent, 1));
		s.AddRow("Unwrap");
		pMesh = TestSculptTreeMesh(&s);
		AssertTrue(TestSculptTreeTwoSided(&pMesh));
		AssertSize(TEST_SCULPT_TREE_ALL, pMesh->mcMaterials.mapMaterials.NumElements());
		AssertInt(pMesh->NumFaces(), TestSculptTreeFaces(&pMesh, PSL_Stem, true) + TestSculptTreeFaces(&pMesh, PSL_Leaf, true));

		s.Run("Edit.CollapseAll");
		AssertInt(TEST_SCULPT_TREE_ALL, pTree->mpObject->mpBase->NumMeshSlots());
		pMesh = TestSculptTreeMesh(&s);
		AssertSize(TEST_SCULPT_TREE_ALL, pMesh->mcMaterials.mapMaterials.NumElements());
		AssertTrue(TestSculptTreeTwoSided(&pMesh));
		AssertInt(pMesh->NumFaces(), TestSculptTreeFaces(&pMesh, PSL_Stem, true) + TestSculptTreeFaces(&pMesh, PSL_Leaf, true));

		pMesh = NULL;
		pTree = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//A hash of one mesh slot's image.
static uint64 TestSculptTreeImageHash(CMesh* pcMesh, int32 iSlot)
{
	Ptr<CImage>	pImage;

	pImage = TestSculptTreeImage(pcMesh, iSlot, MI_Diffuse);
	return TestSculptBaselineImageHash(&pImage);
}


//////////////////////////////////////////////////////////////////////////
//
// Collapsed, a tree is a plain mesh whose twigs and leaves share the images
// they did, the same to the byte.  So it is saved and opened, and
// with a modifier on it and collapsed again, which its stack follows.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTreeCollapsed(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptTreeCollapsed";
	char		szFile[] = "Output" _FS_ "SculptTreeCollapsed" _FS_ "Tree.sculpt";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CMesh>				pMesh;
		uint64					uiTwigs;
		uint64					uiLeaves;
		int32					iTwigs;
		int32					iLeaves;
		int						iFaces;
		int32					i;
		float32					fWas;

		s.Init();
		pTree = TestSculptTreeAdd(&s, TEST_SCULPT_TREE_AGE, TEST_SCULPT_TREE_FACES, MakeSolidStone(LT_Persistent, 1));
		pMesh = TestSculptTreeMesh(&s);
		iFaces = pMesh->NumFaces();
		iTwigs = TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_TWIGS, true);
		iLeaves = TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_LEAVES, true);
		uiTwigs = TestSculptTreeImageHash(&pMesh, TEST_SCULPT_TREE_TWIGS);
		uiLeaves = TestSculptTreeImageHash(&pMesh, TEST_SCULPT_TREE_LEAVES);

		for (i = 0; i < 3; i++)  //As it's collapsed; opened; and with a modifier, collapsed again.
		{
			if (i == 1)
			{
				AssertTrue(s.pPage->Save(szFile));
				pMesh = NULL;
				pTree = NULL;
				AssertTrue(s.pPage->Open(szFile));
				SculptTestSelectFirst(s.pPage);
				pTree = s.pPage->GetCurrent();
			}
			else
			{
				s.AddRow("XForm");
				s.Run("Edit.CollapseAll");
			}
			AssertTrue(s.Mesh(pTree).IsNotNull());
			AssertInt(PSL_NumSlots, pTree->mpObject->NumSlots());
			AssertInt(TEST_SCULPT_TREE_ALL, pTree->mpObject->mpBase->NumMeshSlots());
			AssertInt(PSL_Leaf, pTree->mpObject->mpBase->GetMeshSlot(TEST_SCULPT_TREE_LEAVES));
			AssertString("Leaf", pTree->mpObject->mpBase->GetSlotName(PSL_Leaf));
			pMesh = TestSculptTreeMesh(&s);
			AssertInt(iFaces, pMesh->NumFaces());
			AssertTrue(TestSculptTreeTwoSided(&pMesh));
			AssertInt(iTwigs, TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_TWIGS, true));
			AssertInt(iLeaves, TestSculptTreeFaces(&pMesh, TEST_SCULPT_TREE_LEAVES, true));
			AssertInt(iFaces - iTwigs - iLeaves, TestSculptTreeFaces(&pMesh, PSL_Stem, true));
			AssertTrue(uiTwigs == TestSculptTreeImageHash(&pMesh, TEST_SCULPT_TREE_TWIGS));
			AssertTrue(uiLeaves == TestSculptTreeImageHash(&pMesh, TEST_SCULPT_TREE_LEAVES));
		}

		//Collapsed once more under a modifier that moves it, its stack makes the mesh it was collapsed to, moved.
		fWas = pMesh->GetPosition(0)->x;
		s.AddRow("XForm");
		s.pPanel->SetParameter(0, 2.0);
		s.Run("Edit.CollapseAll");
		pMesh = TestSculptTreeMesh(&s);
		AssertFloat(fWas + 2.0f, s.Mesh(pTree)->GetPosition(0)->x, 4);
		AssertFloat(fWas + 2.0f, pMesh->GetPosition(0)->x, 4);

		pMesh = NULL;
		pTree = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// Exported as an OBJ, the twigs' material has the bark's name and a number
// after it, and an image of its own.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTreeExported(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptTree";
	char		szFile[] = "Output" _FS_ "SculptTree" _FS_ "Tree.obj";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack	s;
		CTextFile			cText;
		Ptr<CMesh>			pMade;
		Ptr<CMesh>			pMesh;

		s.Init();
		TestSculptTreeAdd(&s, TEST_SCULPT_TREE_AGE, TEST_SCULPT_TREE_FACES, MakeSolidWood(LT_Persistent, 1));
		pMade = TestSculptTreeMesh(&s);
		s.pPage->RenameMaterial(s.pPage->GetMaterial(), "Bark");
		AssertTrue(s.pPage->Export(szFile, false, SSH_Baked));
		AssertTrue(s.pPage->WasExportWritten());
		pMesh = OTMalloc<CMesh>();
		AssertTrue(LoadOBJ(OTMalloc<CMeshEditor>(pMesh), szFile));
		AssertInt(pMade->NumFaces(), pMesh->NumFaces());
		cText.Init();
		AssertTrue(cText.Read(szFile));
		AssertInt(2, (int32)cText.mcText.Occurrences("usemtl Bark"));
		cText.Kill();
		AssertTrue(cFileUtil.Exists("Output" _FS_ "SculptTree" _FS_ "Tree_Bark.png"));

		pMesh = NULL;
		pMade = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// Seconds to make trees of several ages with a material, and collapsed:
// SCULPT_TREE_REPORT.  A picture of the last: SCULPT_TREE_PICTURE=file,
// nearer by SCULPT_TREE_ZOOM times.  SCULPT_TREE_SPECIES=n has them of the
// n'th species, with its bark and leaf.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a report of times, for a person to read
void TestSculptTreeReport(void)
{
	if ((getenv("SCULPT_TREE_REPORT") == NULL) && (getenv("SCULPT_TREE_PICTURE") == NULL))
	{
		return;
	}
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTree;
		Ptr<CMesh>				pMesh;
		SFloat32Vec3			sPosition;
		CTimer					cTimer;
		float64					fMade;
		int32					iAge;
		CArray<CSculptObject>	apTree;

		s.Init();
		cTimer.Init();
		printf("\nAge     Faces    Made  Collapsed\n");
		for (iAge = 8; iAge <= 20; iAge += 6)
		{
			pTree = TestSculptTreeAdd(&s, iAge, 50000, MakeSolidWood(LT_Persistent, 1));
			sPosition.Init((iAge - 14) * 0.7f, 0, 0);
			s.pPage->PlaceObject(pTree, &sPosition, NULL, NULL);
			if (getenv("SCULPT_TREE_SPECIES") != NULL)
			{
				sPosition.Init((iAge - 14) * 1.0f, 0, 0);
				s.pPage->PlaceObject(pTree, &sPosition, NULL, NULL);
				apTree.Init();
				apTree.Add(pTree->mpObject);
				s.pPage->UsePreset(&apTree, pTree->mpObject->mpBase->GetKind(), atoi(getenv("SCULPT_TREE_SPECIES")));
				apTree.Kill();
			}
			s.pPage->SetTexelsPerUnit(64.0f);
			cTimer.Update();
			pMesh = TestSculptTreeMesh(&s);
			cTimer.Update();
			fMade = cTimer.GetUpdateTimeInSeconds();
			printf("%3d %9d %7.2f", iAge, pMesh->NumFaces(), fMade);
			if (getenv("SCULPT_TREE_REPORT") != NULL)
			{
				s.AddRow("XForm");
				cTimer.Update();
				s.Run("Edit.CollapseAll");
				pMesh = TestSculptTreeMesh(&s);
				cTimer.Update();
				printf(" %10.2f", cTimer.GetUpdateTimeInSeconds());
				AssertTrue(s.pPage->Undo());
				AssertTrue(s.pPage->Undo());
			}
			printf("\n");
		}
		if (getenv("SCULPT_TREE_PICTURE") != NULL)
		{
			s.pPage->GetBaker()->BakeFine();
			s.pPage->GetView()->GetDraw()->ZoomExtents();
			if (getenv("SCULPT_TREE_ZOOM") != NULL)
			{
				s.pPage->GetView()->GetDraw()->Zoom((float32)atof(getenv("SCULPT_TREE_ZOOM")));
			}
			s.pWindow->Show();
			SavePNG(s.pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_TREE_PICTURE"));
		}
		cTimer.Kill();
		pMesh = NULL;
		pTree = NULL;
		s.Kill();
	}
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTree(void)
{
	BeginTests();

	TestSculptTreeSheet();
	TestSculptTreeStack();
	TestSculptTreeCollapsed();
	TestSculptTreeExported();
	TestSculptTreeReport();

	TestStatistics();
}
