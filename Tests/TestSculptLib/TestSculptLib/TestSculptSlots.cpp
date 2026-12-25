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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/OBJReader.h"
#include "SupportLib/Scene.h"
#include "ProceduralLib/SolidFlat.h"
#include "SculptLib/SculptMeshBase.h"
#include "SculptLib/SculptSlotList.h"
#include "SculptTestJobs.h"
#include "SculptTestShape.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_SLOTS_FOLDER	"Output" _FS_ "TestSculptSlots"


//A material of one colour and height, in the page's scene.
static Ptr<CSculptMaterial> TestSculptSlotsMaterial(CSculptPage* pcPage, const char* szName, uint8 uiRed, uint8 uiGreen, float32 fHeight = 0.0f)
{
	Ptr<CSculptMaterial>	pMaterial;
	SSolidSample			sSample;

	sSample.Init(Set32BitColour(uiRed, uiGreen, (uint8)0));
	sSample.fHeight = fHeight;
	pMaterial = pcPage->AddMaterial(szName, OPMalloc<CSculptGraph>(OPMalloc<CSolidFlat>(&sSample)));
	pMaterial->mfTexelsPerUnit = TEST_SCULPT_STACK_TEXELS;
	return pMaterial;
}


//A new object of iNumSlots boxes and no material, selected.
static Ptr<CSculptInstance> TestSculptSlotsAdd(CSculptPage* pcPage, int32 iNumSlots)
{
	Ptr<CSculptInstance>	pObject;

	pObject = pcPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CTestSculptSlotsBase>(iNumSlots), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
	pcPage->SetCurrent(pObject);
	return pObject;
}


//What's drawn of an object's slot, 0xBBGGRR and 0 alpha: its image's middle texel, or its own plain material's colour if the object
//has one over the mesh's.  Every face of the slot has UVs, inside the image, if there is one.
static uint32 TestSculptSlotsColour(STestSculptStack* ps, Ptr<CSculptInstance> pObject, int32 iSlot)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CInstanceMesh>	pDrawn;
	Ptr<CMaterial>		pMaterial;
	Ptr<CMesh>			pMesh;
	Ptr<CImage>			pImage;
	SFloat32Vec2*		psUV;
	CMeshUVLayer*		pcLayer;
	uint8*				puiTexel;
	int32				iInside;
	int32				iFaces;
	int					iFace;
	int					iUV;
	int					i;

	ps->pPage->BakeFine();
	pPlaced = ps->pPage->GetBuilder()->FindPlaced(pObject);
	pDrawn = pPlaced->mpDrawn->mapMeshes.Get(0);
	pMesh = pPlaced->mpBuilt->mpEditor->GetOutput();
	AssertSize((size)pObject->mpObject->NumSlots(), pMesh->mcMaterials.mapMaterials.NumElements());
	if (((size)iSlot < pDrawn->mapMaterials.NumElements()) && pDrawn->mapMaterials.Get(iSlot).IsNotNull())
	{
		pMaterial = pDrawn->mapMaterials.Get(iSlot);
		AssertTrue(pMaterial->GetImage(MI_Diffuse)->mpImage.IsNull());
		return (uint32)(pMaterial->msProperties.mcDiffuseColour.mfRed * 255.0f + 0.5f) | ((uint32)(pMaterial->msProperties.mcDiffuseColour.mfGreen * 255.0f + 0.5f) << 8) |
			((uint32)(pMaterial->msProperties.mcDiffuseColour.mfBlue * 255.0f + 0.5f) << 16);
	}

	pImage = pMesh->mcMaterials.mapMaterials.Get(iSlot)->GetImage(MI_Diffuse)->mpImage;
	AssertTrue(pImage.IsNotNull());
	pcLayer = pMesh->mcUVs.mcLayers.Get(0);
	AssertInt(0, pcLayer->miLayoutWidth);
	iInside = 0;
	iFaces = 0;
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		if (pMesh->mcMaterials.mcFaces.GetValue(iFace) != iSlot)
		{
			continue;
		}
		iFaces++;
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			iUV = pcLayer->mcFaces.Get(iFace)->aiUVs[i];
			psUV = (iUV >= 0) ? pcLayer->mcUVs.Get(iUV) : NULL;
			iInside += ((psUV != NULL) && (psUV->x >= 0.0f) && (psUV->x <= 1.0f) && (psUV->y >= 0.0f) && (psUV->y <= 1.0f)) ? 1 : 0;
		}
	}
	AssertTrue(iFaces > 0);
	AssertInt(iFaces * NUM_FACE_CORNERS, iInside);
	puiTexel = (uint8*)pImage->GetData() + ((size)(pImage->GetHeight() / 2) * pImage->GetWidth() + pImage->GetWidth() / 2) * pImage->GetPixelByteStride();
	return (uint32)puiTexel[0] | ((uint32)puiTexel[1] << 8) | ((uint32)puiTexel[2] << 16);
}


static uint32 TestSculptSlotsPlain(Ptr<CSculptInstance> pObject) { return pObject->muiColour & 0xffffff; }


//////////////////////////////////////////////////////////////////////////
//
// The object of two slots starts plain.  Each slot is given a material of
// its own, chosen in the Modify tab's list, and has it back undone and
// redone; what's taken off one leaves the other.  A material deleted goes
// from every slot that has it, in one step.  An object of one slot has no
// list, and its one slot is what's assigned to while the second is chosen.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSlotsAssigned(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pObject;
		Ptr<CSculptInstance>	pCopy;
		Ptr<CSculptInstance>	pSphere;
		Ptr<CSculptMaterial>	pRed;
		Ptr<CSculptMaterial>	pGreen;
		Ptr<CSculptSlotList>	pList;
		size					uiSteps;

		s.Init();
		pRed = TestSculptSlotsMaterial(&s.pPage, "Red", 200, 0);
		pGreen = TestSculptSlotsMaterial(&s.pPage, "Green", 0, 200);
		pList = s.pPage->GetSlotList();
		AssertFalse(pList->GetParent().IsNotNull());
		pObject = TestSculptSlotsAdd(&s.pPage, 2);
		AssertInt(2, pObject->mpObject->NumSlots());
		AssertFalse(pObject->mpObject->mpBase->CanBeDisplaced());
		AssertFalse(pObject->mpObject->mpBase->CanBeOperand());
		AssertTrue(pList->GetParent().IsNotNull());
		AssertInt(2, pList->GetTree()->NumNodes());
		AssertString("First", pList->GetTable()->GetCellText(0, 0));
		AssertString("Second", pList->GetTable()->GetCellText(1, 0));
		AssertString("None", pList->GetTable()->GetCellText(1, 1));
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 0));
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 1));

		//The second, by its row.
		uiSteps = s.pPage->GetHistory()->NumDone();
		pList->GetTree()->SelectNode(1);
		AssertInt(1, s.pPage->GetSlotOf(pObject->mpObject));
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.pPage->GetMaterial().IsNull());
		AssertTrue(s.pPage->AssignMaterial(pGreen, s.pPage->GetSelection()));
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(pObject->mpObject->GetMaterial(0).IsNull());
		AssertTrue(pObject->mpObject->GetMaterial(1) == pGreen);
		AssertTrue(s.pPage->GetMaterial() == pGreen);
		AssertString("None", pList->GetTable()->GetCellText(0, 1));
		AssertString("Green", pList->GetTable()->GetCellText(1, 1));
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 0));
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));

		//The first, which leaves the second.
		s.pPage->ChooseSlot(0);
		AssertTrue(s.pPage->GetMaterial().IsNull());
		AssertInt(0, pList->GetTree()->GetSelectedNode());
		AssertTrue(s.pPage->AssignMaterial(pRed, s.pPage->GetSelection()));
		AssertTrue(s.pPage->GetMaterial() == pRed);
		AssertInt(200, TestSculptSlotsColour(&s, pObject, 0));
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));
		AssertTrue(s.pPage->Undo());
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 0));
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));
		AssertTrue(s.pPage->Undo());
		AssertFalse(pObject->mpObject->HasAnyMaterial());
		AssertSize(0, pObject->mpObject->mpMaterials->NumElements());
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 1));
		AssertTrue(s.pPage->Redo());
		AssertTrue(s.pPage->Redo());
		AssertInt(200, TestSculptSlotsColour(&s, pObject, 0));
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));

		//A material's own name in the list, and its graph changed is its slot's alone.
		s.pPage->RenameMaterial(pRed, "Blood");
		AssertString("Blood", pList->GetTable()->GetCellText(0, 1));
		AssertTrue(s.pPage->Undo());
		AssertString("Red", pList->GetTable()->GetCellText(0, 1));

		//A copy has a list of its own.
		pCopy = s.pPage->AddObject("Copy", pObject->mpObject->Copy(), Ptr<CSculptInstance>());
		AssertTrue(pCopy->mpObject->GetMaterial(1) == pGreen);
		s.pPage->SetCurrent(pCopy);
		s.pPage->ChooseSlot(1);
		s.pPage->TakeMaterialOffCommand();
		AssertTrue(pCopy->mpObject->GetMaterial(1).IsNull());
		AssertTrue(pCopy->mpObject->GetMaterial(0) == pRed);
		AssertTrue(pObject->mpObject->GetMaterial(1) == pGreen);
		AssertInt(200, TestSculptSlotsColour(&s, pCopy, 0));
		AssertInt(TestSculptSlotsPlain(pCopy), TestSculptSlotsColour(&s, pCopy, 1));

		//Red on both of the copy's, then deleted.
		AssertTrue(s.pPage->AssignMaterial(pRed, s.pPage->GetSelection()));
		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.pPage->DeleteMaterial(pRed));
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertFalse(pCopy->mpObject->HasAnyMaterial());
		AssertTrue(pObject->mpObject->GetMaterial(0).IsNull());
		AssertTrue(pObject->mpObject->GetMaterial(1) == pGreen);
		AssertTrue(s.pPage->Undo());
		AssertTrue(pCopy->mpObject->GetMaterial(0) == pRed);
		AssertTrue(pCopy->mpObject->GetMaterial(1) == pRed);
		AssertTrue(pObject->mpObject->GetMaterial(0) == pRed);

		//One slot, with the second still chosen.
		pSphere = s.Add(SP_Sphere);
		AssertFalse(pList->GetParent().IsNotNull());
		AssertInt(0, s.pPage->GetSlotOf(pSphere->mpObject));
		AssertTrue(s.pPage->AssignMaterial(pGreen, s.pPage->GetSelection()));
		AssertTrue(pSphere->mpObject->GetMaterial(0) == pGreen);
		s.pPage->SetCurrent(pObject);
		AssertTrue(pList->GetParent().IsNotNull());
		AssertInt(1, pList->GetTree()->GetSelectedNode());
		AssertTrue(s.pPage->GetMaterial() == pGreen);

		pList = NULL;
		pRed = NULL;
		pGreen = NULL;
		pObject = NULL;
		pCopy = NULL;
		pSphere = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//How far along x and y the faces of a slot reach.
static void TestSculptSlotsBounds(CMesh* pcMesh, int32 iSlot, SFloat32Bounds* psDest)
{
	int		iFace;
	int		i;

	psDest->Init();
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (i = 0; (i < NUM_FACE_CORNERS) && (pcMesh->mcMaterials.mcFaces.GetValue(iFace) == iSlot); i++)
		{
			psDest->Add(pcMesh->GetPosition(pcMesh->GetFaceCorners(iFace)[i]));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A Displace modifier moves each slot's faces by its own material's
// height, and those of a slot with none not at all.  Its materials don't
// displace it by themselves, which the node editor says.  Collapsed, it's
// made as it was, of as many slots of the same names, white under what
// they're baked with.  A file has it all, a slot with no material too.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSlotsStack(void)
{
	CFileUtil	cFileUtil;
	const char*	szFile;

	szFile = TEST_SCULPT_SLOTS_FOLDER _FS_ "Slots.DRG";
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_SLOTS_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_SLOTS_FOLDER));
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pObject;
		Ptr<CSculptMaterial>	pGreen;
		Ptr<CMesh>				pMesh;
		SFloat32Bounds			asFlat[3];
		SFloat32Bounds			sBounds;
		uint64					uiHash;
		int32					i;

		s.Init();
		pGreen = TestSculptSlotsMaterial(&s.pPage, "Green", 0, 200, 0.5f);
		pObject = TestSculptSlotsAdd(&s.pPage, 3);
		pMesh = NULL;
		s.pPage->ChooseSlot(1);
		AssertTrue(s.pPage->AssignMaterial(pGreen, s.pPage->GetSelection()));
		s.pPage->GetNodes()->SetDisplacement(20.0f);
		AssertFalse(StrEmpty(s.pPage->GetNodes()->GetNote()));
		s.pPage->BakeFine();
		pMesh = s.pPage->GetMeshEditor()->GetOutput();
		for (i = 0; i < 3; i++)
		{
			TestSculptSlotsBounds(&pMesh, i, &asFlat[i]);
			AssertFloat(1.0f, asFlat[i].sMaximum.y - asFlat[i].sMinimum.y, 5);
		}

		s.AddRow("Displace");
		s.pPanel->SetParameter(0, 1.0);
		s.pPage->BakeFine();
		pMesh = s.pPage->GetMeshEditor()->GetOutput();
		for (i = 0; i < 3; i++)
		{
			TestSculptSlotsBounds(&pMesh, i, &sBounds);
			if (i == 1)
			{
				AssertTrue(sBounds.sMaximum.y > asFlat[i].sMaximum.y + 0.2f);
				AssertTrue(sBounds.sMinimum.y < asFlat[i].sMinimum.y - 0.2f);
			}
			else
			{
				AssertFloat3(asFlat[i].sMinimum, &sBounds.sMinimum, 5);
				AssertFloat3(asFlat[i].sMaximum, &sBounds.sMaximum, 5);
			}
		}
		uiHash = TestSculptBaselineMeshHash(&pMesh);
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));

		s.Run("Edit.CollapseAll");
		AssertTrue(s.Mesh(pObject).IsNotNull());
		AssertInt(3, pObject->mpObject->NumSlots());
		AssertString("First", pObject->mpObject->mpBase->GetSlotName(0));
		AssertString("Third", pObject->mpObject->mpBase->GetSlotName(2));
		AssertTrue(uiHash == TestSculptBaselineMeshHash(&s.pPage->GetMeshEditor()->GetOutput()));
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 2));

		pMesh = NULL;
		pGreen = NULL;
		pObject = NULL;
		AssertTrue(s.pPage->Save(szFile));
		AssertTrue(s.pPage->Open(szFile));
		pObject = s.pPage->GetScene()->GetObjectAt(0);
		s.pPage->SetCurrent(pObject);
		AssertInt(3, pObject->mpObject->NumSlots());
		AssertString("Second", s.pPage->GetSlotList()->GetTable()->GetCellText(1, 0));
		AssertSize(2, pObject->mpObject->mpMaterials->NumElements());
		AssertTrue(pObject->mpObject->GetMaterial(0).IsNull());
		AssertTrue(pObject->mpObject->GetMaterial(1) == s.pPage->GetScene()->GetMaterialAt(0));
		AssertInt(200 << 8, TestSculptSlotsColour(&s, pObject, 1));
		AssertInt(TestSculptSlotsPlain(pObject), TestSculptSlotsColour(&s, pObject, 0));
		AssertTrue(uiHash == TestSculptBaselineMeshHash(&s.pPage->GetMeshEditor()->GetOutput()));

		//A base of its settings in the file too.
		s.pPage->NewScene();
		pObject = TestSculptSlotsAdd(&s.pPage, 2);
		AssertTrue(s.pPage->Save(szFile));
		pObject = NULL;
		AssertTrue(s.pPage->Open(szFile));
		pObject = s.pPage->GetScene()->GetObjectAt(0);
		AssertInt(2, pObject->mpObject->NumSlots());
		AssertFalse(pObject->mpObject->HasAnyMaterial());

		pObject = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_SLOTS_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
// Exported and read back, as a scene file and as an OBJ, each slot has its
// own material by its name, and one with none its object's plain one.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSlotsExported(void)
{
	CFileUtil	cFileUtil;
	CTextFile	cText;
	const char*	szScene;
	const char*	szOBJ;

	szScene = TEST_SCULPT_SLOTS_FOLDER _FS_ "Slots.DRG";
	szOBJ = TEST_SCULPT_SLOTS_FOLDER _FS_ "Slots.obj";
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_SLOTS_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_SLOTS_FOLDER));
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pObject;
		Ptr<CScene>				pScene;
		Ptr<CInstanceMesh>		pRead;
		Ptr<CMesh>				pMesh;
		Ptr<CMesh>				pMade;
		Ptr<CMeshEditor>		pEditor;

		s.Init();
		pObject = TestSculptSlotsAdd(&s.pPage, 3);
		AssertTrue(s.pPage->AssignMaterial(TestSculptSlotsMaterial(&s.pPage, "Red", 200, 0), s.pPage->GetSelection()));
		s.pPage->ChooseSlot(2);
		AssertTrue(s.pPage->AssignMaterial(TestSculptSlotsMaterial(&s.pPage, "Green", 0, 200), s.pPage->GetSelection()));

		AssertTrue(s.pPage->Export(szScene, false, SSH_Baked));
		AssertTrue(s.pPage->WasExportWritten());
		pMade = s.pPage->GetMeshEditor()->GetOutput();
		pScene = OTMalloc<CScene>();
		AssertTrue(pScene->ReadFile(szScene));
		pRead = pScene->mapInstances.Get(0)->mapMeshes.Get(0);
		pMesh = pRead->mpEditor->mpMesh;
		AssertInt(pMade->NumFaces(), pMesh->NumFaces());
		AssertSize(3, pMesh->mcMaterials.mapMaterials.NumElements());
		AssertString("Red", pMesh->mcMaterials.mapMaterials.Get(0)->mszName.Text());
		AssertString("Green", pMesh->mcMaterials.mapMaterials.Get(2)->mszName.Text());
		AssertTrue(TestSculptJobSameImage(pMade->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage, pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage));
		AssertTrue(TestSculptJobSameImage(pMade->mcMaterials.mapMaterials.Get(2)->GetImage(MI_Diffuse)->mpImage, pMesh->mcMaterials.mapMaterials.Get(2)->GetImage(MI_Diffuse)->mpImage));
		AssertSize(2, pRead->mapMaterials.NumElements());
		AssertTrue(pRead->mapMaterials.Get(0).IsNull());
		AssertString(pObject->mszName.Text(), pRead->mapMaterials.Get(1)->mszName.Text());
		AssertInt(pMade->mcMaterials.mcFaces.GetValue(0), pMesh->mcMaterials.mcFaces.GetValue(0));
		AssertInt(2, pMesh->mcMaterials.mcFaces.GetValue(pMesh->NumFaces() - 1));

		AssertTrue(s.pPage->Export(szOBJ, false, SSH_Baked));
		AssertTrue(s.pPage->WasExportWritten());
		pMesh = OTMalloc<CMesh>();
		pEditor = OTMalloc<CMeshEditor>(pMesh);
		AssertTrue(LoadOBJ(pEditor, szOBJ));
		AssertInt(pMade->NumFaces(), pMesh->NumFaces());
		cText.Init();
		AssertTrue(cText.Read(szOBJ));
		AssertTrue(cText.mcText.Contains("usemtl Red"));
		AssertTrue(cText.mcText.Contains("usemtl Green"));
		AssertTrue(cText.mcText.Contains(pObject->mszName.Text()));
		cText.Kill();
		AssertTrue(cFileUtil.Exists(TEST_SCULPT_SLOTS_FOLDER _FS_ "Slots_Red.png"));
		AssertTrue(cFileUtil.Exists(TEST_SCULPT_SLOTS_FOLDER _FS_ "Slots_Green.png"));

		pEditor = NULL;
		pMesh = NULL;
		pMade = NULL;
		pRead = NULL;
		pScene = NULL;
		pObject = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_SLOTS_FOLDER));
}


struct STestSculptSlotsDrawn
{
	CSculptPage*	pcPage;  //Held by the test.
	uint32			auiSeen[3];
	int32			iTick;
};


//Once it's all made and drawn, the middle of each box as it's seen, from in front.
static bool TestSculptSlotsTick(Ptr<CWindow> pWindow, int32 iWindowTick, void* pvData)
{
	STestSculptSlotsDrawn*	psTest;
	SFloat32Vec3			sPosition;
	SInt32Vec2				sWhere;
	int32					i;

	psTest = (STestSculptSlotsDrawn*)pvData;
	psTest->iTick++;
	if (psTest->iTick == 2)
	{
		psTest->pcPage->BakeFine();
	}
	else if (psTest->iTick == 6)
	{
		for (i = 0; i < 3; i++)
		{
			sPosition.Init(TestSculptSlotsX(i, 3), 0.0f, 0.5f);
			sWhere = SculptTestWhere(Ptr<CSculptPage>(psTest->pcPage), &sPosition);
			psTest->auiSeen[i] = SculptTestViewPixel(psTest->pcPage->GetView()->GetDraw()->GetImage(), sWhere.x, sWhere.y);
		}
	}
	return psTest->iTick < 6;
}


//////////////////////////////////////////////////////////////////////////
//
// Three boxes of one object, red, plain and green, drawn as they are.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSlotsDrawn(bool bVulkan)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptInstance>		pObject;
		SDialogLook					sLook;
		STestSculptSlotsDrawn		sTest;
		uint32						uiRed;
		uint32						uiGreen;
		uint32						uiBlue;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptSlotsTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, bVulkan);
		SculptTestOneView(pPage);
		pObject = TestSculptSlotsAdd(&pPage, 3);
		pObject->muiColour = Set32BitColour((uint8)0, (uint8)0, (uint8)200);
		AssertTrue(pPage->AssignMaterial(TestSculptSlotsMaterial(&pPage, "Red", 200, 0), pPage->GetSelection()));
		pPage->ChooseSlot(2);
		AssertTrue(pPage->AssignMaterial(TestSculptSlotsMaterial(&pPage, "Green", 0, 200), pPage->GetSelection()));
		pPage->SelectNone();
		SculptTestViewFront(pPage);
		sTest.pcPage = &pPage;
		sTest.iTick = 0;
		memset(sTest.auiSeen, 0, sizeof(sTest.auiSeen));
		pWindow->SetContainer(pPage);
		pWindow->Show();

		for (i = 0; i < 3; i++)
		{
			uiRed = (sTest.auiSeen[i] >> 16) & 0xff;
			uiGreen = (sTest.auiSeen[i] >> 8) & 0xff;
			uiBlue = sTest.auiSeen[i] & 0xff;
			AssertTrue(((i == 0) ? uiRed : ((i == 1) ? uiBlue : uiGreen)) > 60);
			AssertTrue(uiRed + uiGreen + uiBlue < ((i == 0) ? uiRed : ((i == 1) ? uiBlue : uiGreen)) + 30);
		}

		pObject = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptSlots(void)
{
	BeginTests();

	TestSculptSlotsAssigned();
	TestSculptSlotsStack();
	TestSculptSlotsExported();
	TestSculptSlotsDrawn(false);
	TestSculptSlotsDrawn(true);

	TestStatistics();
}
