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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGReader.h"
#include "ProceduralLib/MeshTile.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/SolidColour.h"
#include "ProceduralLib/SolidCombine.h"
#include "ProceduralLib/SolidNoise.h"
#include "ProceduralLib/SolidValue.h"
#include "SculptLib/SculptMaps.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "SculptTestJobs.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_MAPS_FOLDER	"Output" _FS_ "TestSculptMaps"
#define TEST_SCULPT_MAPS_SIZE	64


static void TestSculptMapsFile(const char* szName, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(TEST_SCULPT_MAPS_FOLDER);
	cFileUtil.AppendToPath(pszDest, szName);
}


static void TestSculptMapsEmptyFolder(void)
{
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.MakeDirs(true, TEST_SCULPT_MAPS_FOLDER, NULL));
}


static bool TestSculptMapsExists(const char* szName)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	bool		bExists;

	TestSculptMapsFile(szName, &szFile);
	bExists = cFileUtil.Exists(szFile.Text());
	szFile.Kill();
	return bExists;
}


//The current object's, written at once: the page's queue has no threads.
static void TestSculptMapsTo(STestSculptStack* psStack, const char* szName, SSculptMapsOptions* psOptions)
{
	CChars	szFile;

	TestSculptMapsFile(szName, &szFile);
	AssertTrue(psStack->pPage->CanExportMaps());
	AssertTrue(psStack->pPage->ExportMaps(szFile.Text(), psOptions));
	AssertFalse(psStack->pPage->IsExporting());
	AssertTrue(psStack->pPage->WasExportWritten());
	szFile.Kill();
}


static Ptr<CImage> TestSculptMapsRead(const char* szName)
{
	Ptr<CImage>	pImage;
	CChars		szFile;

	TestSculptMapsFile(szName, &szFile);
	pImage = LoadPNG(LT_Transient, szFile.Text());
	AssertTrue(pImage.IsNotNull());
	szFile.Kill();
	return pImage;
}


//Whether every texel's channel uiChannel, of uiChannels of 8 bits, is iValue.
static bool TestSculptMapsAll(Ptr<CImage> pImage, size uiChannel, size uiChannels, int32 iValue)
{
	uint8*	puiData;
	size	uiTexels;
	size	i;

	uiTexels = (size)pImage->GetWidth() * (size)pImage->GetHeight();
	AssertSize(uiTexels * uiChannels, (size)pImage->GetByteSize());
	puiData = (uint8*)pImage->GetData();
	for (i = 0; i < uiTexels; i++)
	{
		if (puiData[i * uiChannels + uiChannel] != iValue)
		{
			return false;
		}
	}
	return true;
}


//How far apart the numbers at an 8 bit image's left and right edges, or its top and bottom, are at most.
static int32 TestSculptMapsSeam(Ptr<CImage> pImage, bool bAcross)
{
	uint8*	puiData;
	size	uiWidth;
	size	uiHeight;
	size	uiChannels;
	size	uiOther;
	size	uiAt;
	size	i;
	size	k;
	int32	iSeam;
	int32	iApart;

	puiData = (uint8*)pImage->GetData();
	uiWidth = (size)pImage->GetWidth();
	uiHeight = (size)pImage->GetHeight();
	uiChannels = (size)pImage->GetByteSize() / (uiWidth * uiHeight);
	iSeam = 0;
	for (i = 0; i < (bAcross ? uiHeight : uiWidth); i++)
	{
		uiAt = bAcross ? (i * uiWidth) : i;
		uiOther = bAcross ? (uiAt + uiWidth - 1) : (uiAt + (uiHeight - 1) * uiWidth);
		for (k = 0; k < uiChannels; k++)
		{
			iApart = (int32)puiData[uiAt * uiChannels + k] - (int32)puiData[uiOther * uiChannels + k];
			iApart = (iApart < 0) ? -iApart : iApart;
			iSeam = (iApart > iSeam) ? iApart : iSeam;
		}
	}
	return iSeam;
}


//////////////////////////////////////////////////////////////////////////
//
// Each map of a box is its material's own number, whatever the page shows:
// the colour, shine, gloss and glow given it.  A flat height is black, and
// the text says how high.  Only the maps asked for are written, a name
// that's a map's is taken as what it was made from, and none is a step.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMapsNumbers(void)
{
	CTextFile	cHeights;
	CChars		szFile;

	TestSculptMapsEmptyFolder();
	ObjectsInit();
	{
		STestSculptStack		s;
		SSculptMapsOptions		sOptions;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSolidTexture>		pSurface;
		Ptr<CImage>				pImage;
		size					uiSteps;
		size					i;
		bool					bFlat;

		s.Init();
		sOptions.Init();
		AssertInt(1024, sOptions.iSize);
		AssertTrue(sOptions.HasAny());
		sOptions.iSize = TEST_SCULPT_MAPS_SIZE;
		AssertFalse(s.pPage->CanExportMaps());
		pBox = s.Add(SP_Box);
		s.pPage->SetCurrent(pBox);
		AssertFalse(s.pPage->CanExportMaps());
		pSurface = OPMalloc<CSolidCombine>(OPMalloc<CSolidColour>(200.0f / 255.0f, 100.0f / 255.0f, 50.0f / 255.0f), OPMalloc<CSolidValue>(0.25f), OPMalloc<CSolidValue>(0.2f), OPMalloc<CSolidValue>(0.4f), OPMalloc<CSolidValue>(0.6f));
		s.pPage->SetMaterial(pSurface);
		s.pPage->SetShow(SSH_Height);
		s.pPage->PanelChanged();
		s.pPage->GetBaker()->BakeFine();
		uiSteps = s.pPage->GetHistory()->NumDone();

		TestSculptMapsTo(&s, "Box.png", &sOptions);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		AssertInt(SSH_Height, s.pPage->GetShow());
		pImage = TestSculptMapsRead("Box_Colour.png");
		AssertTrue((pImage->GetWidth() == TEST_SCULPT_MAPS_SIZE) || (pImage->GetHeight() == TEST_SCULPT_MAPS_SIZE));
		AssertTrue((pImage->GetWidth() <= TEST_SCULPT_MAPS_SIZE) && (pImage->GetHeight() <= TEST_SCULPT_MAPS_SIZE));
		AssertTrue(TestSculptMapsAll(pImage, 0, 3, 200));
		AssertTrue(TestSculptMapsAll(pImage, 1, 3, 100));
		AssertTrue(TestSculptMapsAll(pImage, 2, 3, 50));
		AssertTrue(TestSculptMapsAll(TestSculptMapsRead("Box_Shine.png"), 0, 1, 51));
		AssertTrue(TestSculptMapsAll(TestSculptMapsRead("Box_Gloss.png"), 0, 1, 102));
		AssertTrue(TestSculptMapsAll(TestSculptMapsRead("Box_Glow.png"), 0, 1, 153));

		pImage = TestSculptMapsRead("Box_Height.png");
		AssertSize((size)pImage->GetWidth() * (size)pImage->GetHeight() * sizeof(uint16), (size)pImage->GetByteSize());
		bFlat = true;
		for (i = 0; i < (size)pImage->GetByteSize(); i++)
		{
			bFlat = bFlat && (((uint8*)pImage->GetData())[i] == 0);
		}
		AssertTrue(bFlat);
		TestSculptMapsFile("Box_Height.txt", &szFile);
		cHeights.Init();
		AssertTrue(cHeights.Read(szFile.Text()));
		AssertString("In each image 0 is the lowest and 65535 the highest, in the material's units.\nBox_Height.png: lowest 0.250000, highest 0.250000\n", cHeights.mcText.Text());
		cHeights.Kill();
		szFile.Kill();

		//The box's faces face six ways.
		pImage = TestSculptMapsRead("Box_Normals.png");
		AssertFalse(TestSculptMapsAll(pImage, 0, 3, ((uint8*)pImage->GetData())[0]));

		sOptions.abMaps[SMP_Colour] = false;
		sOptions.abMaps[SMP_Height] = false;
		sOptions.abMaps[SMP_Normals] = false;
		sOptions.abMaps[SMP_Glow] = false;
		TestSculptMapsTo(&s, "Again_Glow.png", &sOptions);
		AssertTrue(TestSculptMapsExists("Again_Shine.png"));
		AssertTrue(TestSculptMapsExists("Again_Gloss.png"));
		AssertFalse(TestSculptMapsExists("Again_Colour.png"));
		AssertFalse(TestSculptMapsExists("Again_Height.png"));
		AssertFalse(TestSculptMapsExists("Again_Height.txt"));
		AssertFalse(TestSculptMapsExists("Again_Normals.png"));
		AssertFalse(TestSculptMapsExists("Again_Glow.png"));
		AssertFalse(TestSculptMapsExists("Again_Glow_Shine.png"));
		sOptions.abMaps[SMP_Shine] = false;
		sOptions.abMaps[SMP_Gloss] = false;
		AssertFalse(sOptions.HasAny());
		AssertFalse(s.pPage->ExportMaps(TEST_SCULPT_MAPS_FOLDER _FS_ "None", &sOptions));

		pImage = NULL;
		pSurface = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// At the size of the images a box is drawn with, its colour and normals are
// those Lit Bumps draws.  Stone's heights cover all of the 16 bits, and
// aren't 8 bits widened.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMapsDrawn(void)
{
	TestSculptMapsEmptyFolder();
	ObjectsInit();
	{
		STestSculptStack	s;
		SSculptMapsOptions	sOptions;
		Ptr<CImage>			pDrawn;
		Ptr<CImage>			pImage;
		uint16*				puiHeights;
		size				uiTexels;
		size				uiBlack;
		size				uiWhite;
		size				uiFine;
		size				i;

		s.Init();
		s.Add(SP_Box, s.pPage->NewMaterial(4));
		s.pPage->SetShow(SSH_LitBumps);
		s.pPage->PanelChanged();
		s.pPage->GetBaker()->BakeFine();
		pDrawn = s.pPage->GetMeshEditor()->GetOutput()->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage;
		sOptions.Init();
		sOptions.iSize = (pDrawn->GetWidth() > pDrawn->GetHeight()) ? (int32)pDrawn->GetWidth() : (int32)pDrawn->GetHeight();
		TestSculptMapsTo(&s, "Bricks", &sOptions);
		pImage = TestSculptMapsRead("Bricks_Colour.png");
		AssertInt((int32)pDrawn->GetWidth(), (int32)pImage->GetWidth());
		AssertInt((int32)pDrawn->GetHeight(), (int32)pImage->GetHeight());
		AssertTrue(TestSculptJobSameImage(pDrawn, pImage));
		pDrawn = s.pPage->GetMeshEditor()->GetOutput()->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Bump)->mpImage;
		AssertTrue(TestSculptJobSameImage(pDrawn, TestSculptMapsRead("Bricks_Normals.png")));

		s.pPage->SetMaterial(MakeStartingMaterial(LT_Persistent, 2, SCULPT_MATERIAL_SEED));
		TestSculptMapsTo(&s, "Stone", &sOptions);
		pImage = TestSculptMapsRead("Stone_Height.png");
		puiHeights = (uint16*)pImage->GetData();
		uiTexels = (size)pImage->GetWidth() * (size)pImage->GetHeight();
		uiBlack = 0;
		uiWhite = 0;
		uiFine = 0;
		for (i = 0; i < uiTexels; i++)
		{
			uiBlack += (puiHeights[i] == 0) ? 1 : 0;
			uiWhite += (puiHeights[i] == 65535) ? 1 : 0;
			uiFine += ((puiHeights[i] >> 8) != (puiHeights[i] & 0xff)) ? 1 : 0;
		}
		AssertTrue(uiBlack > 0);
		AssertTrue(uiWhite > 0);
		AssertTrue(uiFine > uiTexels / 4);

		pImage = NULL;
		pDrawn = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree's bark is an image of its own, and its leaves are in their
// sheets': each is named for its slot, and a slot with no material or no
// faces has none.  FindFiles names those that are there.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMapsSlots(void)
{
	CChars	szFile;

	TestSculptMapsEmptyFolder();
	TestSculptMapsFile("Oak.png", &szFile);
	ObjectsInit();
	{
		STestSculptStack		s;
		SSculptMapsOptions		sOptions;
		Ptr<CSculptInstance>	pTree;
		Ptr<CMeshModifier>		pSettings;
		Ptr<CImage>				pImage;
		CArrayChars				aszFiles;
		CChars					szMap;
		CSculptBase*			pcBase;
		size					uiBark;

		s.Init();
		sOptions.Init();
		sOptions.iSize = TEST_SCULPT_MAPS_SIZE;
		pSettings = OTMalloc<CMeshTree>();
		pSettings->SetParameterValue(MTS_Age, 8);
		pSettings->SetParameterValue(MTS_LeafFaces, 2000);
		pTree = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree), &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		s.pPage->SetCurrent(pTree);
		AssertFalse(s.pPage->CanExportMaps());
		s.pPage->SetTexelsPerUnit(TEST_SCULPT_STACK_TEXELS);
		s.pPage->SetMaterial(OPMalloc<CSolidColour>(1.0f, 0.0f, 0.0f));
		pcBase = &pTree->mpObject->mpBase;

		TestSculptMapsTo(&s, "Oak.png", &sOptions);
		aszFiles.Init();
		CSculptMapsExport::FindFiles(&aszFiles, szFile.Text(), pcBase, &sOptions);
		uiBark = aszFiles.NumElements();
		aszFiles.Kill();
		AssertTrue(uiBark >= SMP_NumMaps + 1);  //Its heights' text too.
		pImage = TestSculptMapsRead("Oak_Bark_Colour.png");
		AssertTrue(TestSculptMapsAll(pImage, 0, 3, 255));
		AssertTrue(TestSculptMapsAll(pImage, 1, 3, 0));
		AssertFalse(TestSculptMapsExists("Oak_Leaf_Colour.png"));
		AssertFalse(TestSculptMapsExists("Oak_LeafSheet_Colour.png"));
		AssertFalse(TestSculptMapsExists("Oak_Petal_Colour.png"));
		AssertFalse(TestSculptMapsExists("Oak_Colour.png"));

		s.pPage->ChooseSlot(PSL_Leaf);
		s.pPage->SetMaterial(OPMalloc<CSolidColour>(0.0f, 1.0f, 0.0f));
		TestSculptMapsTo(&s, "Oak.png", &sOptions);
		aszFiles.Init();
		CSculptMapsExport::FindFiles(&aszFiles, szFile.Text(), pcBase, &sOptions);
		AssertTrue(aszFiles.NumElements() > uiBark);
		aszFiles.Kill();
		pImage = TestSculptMapsRead("Oak_LeafSheet_Colour.png");
		AssertTrue(TestSculptMapsAll(pImage, 0, 3, 0));
		AssertTrue(TestSculptMapsAll(pImage, 1, 3, 255));

		//A map written before chosen again: the others are named as it was, not after it.
		CSculptMapsExport::GetMapFilename(&szMap, "Oak_LeafSheet_Colour.png", pcBase, 0, SMP_Shine);
		AssertString("Oak_Bark_Shine.png", szMap.Text());
		szMap.Kill();
		CSculptMapsExport::GetMapFilename(&szMap, "Oak_LeafSheet.png", pcBase, 0, SMP_Shine);  //No map's name.
		AssertString("Oak_LeafSheet_Bark_Shine.png", szMap.Text());
		szMap.Kill();
		CSculptMapsExport::GetHeightsFilename(&szMap, "Oak_Bark_Height.png", pcBase);
		AssertString("Oak_Height.txt", szMap.Text());
		szMap.Kill();

		pImage = NULL;
		pSettings = NULL;
		pTree = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szFile.Kill();
}


static void TestSculptMapsBlend(STestSculptStack* psStack, float64 fBlend)
{
	psStack->pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(MTL_Blend, fBlend);
	psStack->pPage->GetMeshEditor()->mcModifiers.Touch();
	psStack->pPage->ModifiersChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A tile's maps cover their image, whose opposite edges are beside each
// other once it's laid side by side: nearly the same for noise that
// repeats and for noise that's blended, and not with neither.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMapsTile(void)
{
	TestSculptMapsEmptyFolder();
	ObjectsInit();
	{
		STestSculptStack		s;
		SSculptMapsOptions		sOptions;
		Ptr<CSculptInstance>	pTile;
		Ptr<CSculptMaterial>	pMaterial;
		Ptr<CSolidNoise>		pNoise;
		Ptr<CImage>				pImage;

		s.Init();
		sOptions.Init();
		sOptions.iSize = 256;
		pNoise = OPMalloc<CSolidNoise>(FN_Sum, 2, 5);
		pNoise->mfScale = 0.5f;
		pMaterial = s.pPage->AddMaterial("Clouds", OPMalloc<CSculptGraph>(pNoise));
		pTile = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tile)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		s.pPage->SetCurrent(pTile);
		AssertTrue(s.pPage->AssignMaterial(pMaterial, s.pPage->GetSelection()));
		TestSculptMapsBlend(&s, 0.0);
		TestSculptMapsTo(&s, "Tile", &sOptions);
		pImage = TestSculptMapsRead("Tile_Colour.png");
		AssertInt(256, (int32)pImage->GetWidth());
		AssertInt(256, (int32)pImage->GetHeight());
		AssertFalse(TestSculptMapsAll(pImage, 0, 3, ((uint8*)pImage->GetData())[0]));
		AssertTrue(TestSculptMapsSeam(pImage, true) <= 6);
		AssertTrue(TestSculptMapsSeam(pImage, false) <= 6);
		pImage = TestSculptMapsRead("Tile_Normals.png");
		AssertTrue(((uint8*)pImage->GetData())[2] > 160);  //Out of the image.

		pNoise->mfScale = 0.35f;
		s.pPage->MaterialChanged();
		TestSculptMapsTo(&s, "Seam", &sOptions);
		AssertTrue(TestSculptMapsSeam(TestSculptMapsRead("Seam_Colour.png"), true) > 20);
		TestSculptMapsBlend(&s, 0.2);
		TestSculptMapsTo(&s, "Blended", &sOptions);
		pImage = TestSculptMapsRead("Blended_Colour.png");
		AssertTrue(TestSculptMapsSeam(pImage, true) <= 8);
		AssertTrue(TestSculptMapsSeam(pImage, false) <= 8);

		pImage = NULL;
		pNoise = NULL;
		pMaterial = NULL;
		pTile = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//Everything asked for is made and shown, and the export with it.
static void TestSculptMapsFinish(STestSculptStack* psStack, Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptJob>	pJob;

	pJob = psStack->pPage->GetBuilder()->FindBuilt(pInstance->mpObject)->mpAsked;
	AssertTrue(pJob.IsNotNull());
	AssertTrue(TestSculptJobWait(pJob));
	AssertTrue(psStack->pPage->GetBuilder()->ShowMade(true));
	psStack->pPage->FinishExport();
}


//////////////////////////////////////////////////////////////////////////
//
// It waits for what's being made, as Export does, and can be cancelled,
// leaving nothing.  The object deleted meanwhile, it says it couldn't, as
// it does for a folder that isn't there.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMapsWaits(void)
{
	CChars	szFile;
	CChars	szNowhere;

	TestSculptMapsEmptyFolder();
	TestSculptMapsFile("Waits", &szFile);
	TestSculptMapsFile("Nowhere" _FS_ "Waits", &szNowhere);
	ObjectsInit();
	{
		STestSculptStack		s;
		SSculptMapsOptions		sOptions;
		Ptr<CSculptQueue>		pQueue;
		Ptr<CSculptInstance>	pBox;

		s.Init();
		sOptions.Init();
		sOptions.iSize = TEST_SCULPT_MAPS_SIZE;
		pBox = s.Add(SP_Box, s.pPage->NewMaterial(0));
		s.pPage->SetCurrent(pBox);
		s.pPage->GetBaker()->BakeFine();
		AssertTrue(s.pPage->ExportMaps(szNowhere.Text(), &sOptions));
		AssertFalse(s.pPage->IsExporting());
		AssertFalse(s.pPage->WasExportWritten());

		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start(1));
		s.pPage->GetBaker()->SetQueue(pQueue);
		AssertTrue(s.pPage->ExportMaps(szFile.Text(), &sOptions));
		AssertTrue(s.pPage->IsExporting());
		AssertFalse(s.pPage->CanExportMaps());
		s.pPage->GetStatusBar()->CancelClicked();
		AssertFalse(s.pPage->IsExporting());
		TestSculptMapsFinish(&s, pBox);
		AssertFalse(TestSculptMapsExists("Waits_Colour.png"));

		s.pPage->GetBaker()->SetQueue(pQueue);
		AssertTrue(s.pPage->ExportMaps(szFile.Text(), &sOptions));
		TestSculptMapsFinish(&s, pBox);
		AssertFalse(s.pPage->IsExporting());
		AssertTrue(s.pPage->WasExportWritten());
		AssertTrue(TestSculptMapsExists("Waits_Colour.png"));

		TestSculptMapsEmptyFolder();
		s.pPage->GetBaker()->SetQueue(pQueue);
		AssertTrue(s.pPage->ExportMaps(szFile.Text(), &sOptions));
		AssertTrue(s.pPage->IsExporting());
		s.pPage->DeleteCommand();
		s.pPage->FinishExport();
		AssertFalse(s.pPage->IsExporting());
		AssertFalse(s.pPage->WasExportWritten());
		AssertFalse(TestSculptMapsExists("Waits_Colour.png"));

		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szNowhere.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaps(void)
{
	BeginTests();

	TestSculptMapsNumbers();
	TestSculptMapsDrawn();
	TestSculptMapsSlots();
	TestSculptMapsTile();
	TestSculptMapsWaits();

	TestStatistics();
}
