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
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


static bool TestSculptPrimitiveNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An object of a primitive with the first two of its settings given.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptObject> TestSculptPrimitiveObject(ESculptPrimitive ePrimitive, float64 fFirst, float64 fSecond)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSculptPrimitive(ePrimitive)->sKind.fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fFirst);
	pSettings->SetParameterValue(1, fSecond);
	return OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(ePrimitive, &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two meshes have the same faces in the same places, however their
// corners are numbered.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPrimitiveSameMesh(CMesh* pcFirst, CMesh* pcSecond)
{
	int	i;
	int	j;

	if ((pcFirst->NumCorners() != pcSecond->NumCorners()) || (pcFirst->NumFaces() != pcSecond->NumFaces()))
	{
		return false;
	}
	for (i = 0; i < pcFirst->NumFaces(); i++)
	{
		for (j = 0; j < 3; j++)
		{
			if (memcmp(pcFirst->GetPosition(pcFirst->GetFaceCorners(i)[j]), pcSecond->GetPosition(pcSecond->GetFaceCorners(i)[j]), sizeof(SFloat32Vec3)) != 0)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a mesh's faces don't have their corners on a shape's
// surface or don't face out of it.
//
//////////////////////////////////////////////////////////////////////////
static int TestSculptPrimitiveNotOn(CMesh* pcMesh, CShape* pcShape)
{
	SFloat32Vec3*	apsCorners[3];
	SFloat32Vec3	sMiddle;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sOut;
	bool			bOn;
	int				iNotOn;
	int				i;
	int				j;

	iNotOn = 0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		bOn = true;
		sMiddle.Init(0, 0, 0);
		for (j = 0; j < 3; j++)
		{
			apsCorners[j] = pcMesh->GetPosition(pcMesh->GetFaceCorners(i)[j]);
			bOn &= fabsf(pcShape->Distance(apsCorners[j])) < 0.0001f;
			sMiddle.Add(apsCorners[j]);
		}
		Float32Vec3Scale(&sMiddle, &sMiddle, 1.0f / 3.0f);
		Float32Vec3Subtract(&sAlong, apsCorners[1], apsCorners[0]);
		Float32Vec3Subtract(&sAcross, apsCorners[2], apsCorners[0]);
		Float32Vec3Cross(&sNormal, &sAlong, &sAcross);
		pcShape->Gradient(&sOut, &sMiddle);
		bOn &= Float32Vec3Dot(&sNormal, &sOut) > 0.0f;
		iNotOn += bOn ? 0 : 1;
	}
	return iNotOn;
}


//////////////////////////////////////////////////////////////////////////
//
// Each primitive's mesh, made by a job, is the one its modifier makes, on
// the surface of its shape and facing out of it, with normals, and with
// one plain material and no image.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPrimitiveMade(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptInstance>		pInstance;
		Ptr<CMesh>					pMesh;
		Ptr<CMesh>					pExpected;
		Ptr<CShape>					pShape;
		Ptr<CMaterial>				pMaterial;
		SFloat32Bounds				sBounds;
		size						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptPrimitiveNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		for (i = 0; i < SP_NumPrimitives; i++)
		{
			pObject = TestSculptPrimitiveObject((ESculptPrimitive)i, 3, ((i == SP_Torus) || (i == SP_Tube)) ? 2 : 5);
			AssertString(GetSculptPrimitive((int32)i)->sKind.szName, pObject->mpBase->GetKindName());
			pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
			AssertFalse(pPage->GetBuilder()->FindBuilt(pObject)->mbCoarseAsked);  //Whole at once.
			pMesh = pPage->GetBuilder()->FindBuilt(pObject)->mpEditor->GetOutput();
			pExpected = pObject->mpBase->MakeSource(LT_Transient)->Modify(LT_Transient, OTMalloc<CMesh>());
			AssertTrue(TestSculptPrimitiveSameMesh(&pExpected, &pMesh));
			pShape = pObject->mpBase->MakeShape();
			AssertInt(0, TestSculptPrimitiveNotOn(&pMesh, &pShape));
			AssertTrue(pMesh->mcNormals.InUse());
			AssertFalse(pMesh->mcUVs.InUse());
			AssertSize(1, pMesh->mcMaterials.mapMaterials.NumElements());
			pMaterial = pMesh->mcMaterials.mapMaterials.Get(0);
			AssertTrue(pMaterial->GetImage(MI_Diffuse)->mpImage.IsNull());
			AssertInt(0, pMesh->mcMaterials.mcFaces.GetValue(0));
		}

		//A box is on its base: its length is z, its width x and its height y.
		pObject = TestSculptPrimitiveObject(SP_Box, 3, 5);
		pObject->mpBase->MakeShape()->GetBounds(&sBounds);
		AssertFloat3(SFloat32Vec3(-2.5f, 0, -1.5f), &sBounds.sMinimum, 4);
		AssertFloat3(SFloat32Vec3(2.5f, 1, 1.5f), &sBounds.sMaximum, 4);
		AssertDouble(1, Ptr<CSculptPrimitiveBase>(pObject->mpBase)->GetValue(5), 6);
		AssertDouble(0, Ptr<CSculptPrimitiveBase>(pObject->mpBase)->GetValue(7), 6);

		pMaterial = NULL;
		pShape = NULL;
		pExpected = NULL;
		pMesh = NULL;
		pInstance = NULL;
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
// A primitive's settings in the Modify tab's base row are its base's: one
// dragged there is one step, undone and redone, the mesh following and
// the field being dragged kept.  They're written and read, a material put
// on it is baked onto its own mesh, and one that displaces it meshes its
// shape instead.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPrimitiveChanged(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptPrimitive";
	char		szFile[] = "Output" _FS_ "SculptPrimitive" _FS_ "Box.DRG";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptInstance>		pInstance;
		Ptr<CModifierStackPanel>	pPanel;
		Ptr<CNumberField>			pField;
		Ptr<CSculptPrimitiveBase>	pBase;
		Ptr<CMesh>					pMesh;
		size						uiSteps;
		int							iFaces;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptPrimitiveNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPanel = pPage->GetModifyPanel()->GetStack();
		pInstance = pPage->AddObject(NULL, TestSculptPrimitiveObject(SP_Box, 2, 4), Ptr<CSculptInstance>());
		AssertString("Box01", pInstance->mszName.Text());
		pPage->SetCurrent(pInstance);
		AssertString("Box", pPanel->GetBaseName());
		AssertInt(0, pPanel->NumModifiers());
		AssertTrue(pPanel->GetParameterField(5).IsNotNull());
		AssertTrue(pPanel->GetParameterField(6).IsNull());
		pField = pPanel->GetParameterField(1);
		AssertDouble(4, pField->GetValue(), 6);

		//The width dragged, further than the box's size: one step.
		uiSteps = pPage->GetHistory()->NumDone();
		pField->ActivateComponent(0, 5);
		for (i = 10; i <= 100; i += 10)
		{
			pField->ContDragSelect(i, 5);
			AssertPointer(&pField, &pPanel->GetParameterField(1));
		}
		pField->StopDragSelect(100, 5);
		AssertDouble(8, pPage->GetPrimitiveBase()->GetValue(1), 6);
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		pMesh = pPage->GetMeshEditor()->GetOutput();
		AssertFloat(4, pMesh->GetPosition(1)->x * ((pMesh->GetPosition(1)->x < 0) ? -1 : 1), 4);
		AssertTrue(pPage->Undo());
		AssertDouble(4, pPage->GetPrimitiveBase()->GetValue(1), 6);
		pField = pPanel->GetParameterField(1);
		AssertDouble(4, pField->GetValue(), 6);
		AssertTrue(pPage->Redo());
		pField = pPanel->GetParameterField(1);
		AssertDouble(8, pField->GetValue(), 6);
		AssertFalse(pPage->GetBuilder()->IsMaking());

		//A modifier on it is a step of its own, and the box under it still changes.
		AssertTrue(pPanel->AddModifier(SculptTestListed("Edge collapse")));
		pPanel->Select(-1);
		pPanel->SetParameter(3, 4);
		AssertInt(1, pPage->GetCurrentObject()->mpModifiers->NumModifiers());
		AssertInt(4, pPage->GetCurrentObject()->mpModifiers->NumBaseParameters());  //How it's meshed if its material displaces it.
		AssertDouble(SCULPT_SMALLEST_CELL, pPage->GetCurrentObject()->mpModifiers->GetBaseParameter(0), 6);
		AssertDouble(4, pPage->GetPrimitiveBase()->GetValue(3), 6);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertInt(0, pPanel->NumModifiers());
		AssertDouble(1, pPage->GetPrimitiveBase()->GetValue(3), 6);

		//Written and read.
		pPage->SetCurrent(Ptr<CSculptInstance>());
		AssertTrue(pPage->Save(szFile));
		pField = NULL;
		pMesh = NULL;
		pInstance = NULL;
		AssertTrue(pPage->Open(szFile));
		pPage->SetCurrent(pPage->GetScene()->GetObjectAt(1));
		pBase = pPage->GetPrimitiveBase();
		AssertInt(SP_Box, pBase->GetPrimitive());
		AssertDouble(2, pBase->GetValue(0), 6);
		AssertDouble(8, pBase->GetValue(1), 6);
		AssertTrue(pPage->GetCurrentMaterial().IsNull());
		pBase = NULL;

		//Given a material it's baked, and its mesh is still its own; displaced, its shape is meshed.
		iFaces = pPage->GetMeshEditor()->GetOutput()->NumFaces();
		pPage->SetTexelsPerUnit(4.0f);
		pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4));
		pPage->GetBaker()->BakeFine();
		pMesh = pPage->GetMeshEditor()->GetOutput();
		AssertInt(iFaces, pMesh->NumFaces());
		AssertTrue(pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage.IsNotNull());
		pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4), 1.0f);
		pPage->GetBaker()->BakeFine();
		pMesh = pPage->GetMeshEditor()->GetOutput();
		AssertTrue(pMesh->NumFaces() > 20 * iFaces);
		pField = pPanel->GetParameterField(1);
		AssertDouble(8, pField->GetValue(), 6);  //Its settings are still what's shown.
		pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4));
		pPage->GetBaker()->BakeFine();
		AssertInt(iFaces, pPage->GetMeshEditor()->GetOutput()->NumFaces());

		pMesh = NULL;
		pField = NULL;
		pPanel = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel drawn is uiColour, darker or lighter: its channels are to each
// other as uiColour's are.  uiColour's red is its low byte, a pixel's its
// third.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptPrimitiveTint(ARGB32 uiColour, uint32 uiPixel)
{
	float32	fRed;

	fRed = (float32)((uiPixel >> 16) & 0xFF) / (float32)(uiColour & 0xFF);
	AssertTrue(fRed > 0.3f);
	AssertFloat(fRed, (float32)((uiPixel >> 8) & 0xFF) / (float32)((uiColour >> 8) & 0xFF), 1);
	AssertFloat(fRed, (float32)(uiPixel & 0xFF) / (float32)((uiColour >> 16) & 0xFF), 1);
}


struct STestSculptPrimitiveColours
{
	CSculptPage*			pcPage;  //Held by the test.
	Ptr<CSculptProperties>	pBlue;
	Ptr<CSculptInstance>	pThird;
	uint32					auiSeen[10];  //The two objects' middles, before the second's colour is changed and after; with a third added; and with the other renderer.
	int32					iTick;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPrimitiveColoursTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptPrimitiveColours*	psTest;
	Ptr<CSceneView>					pView;
	SFloat32Vec3					sPosition;
	SInt32Vec2						sWhere;
	size							i;

	psTest = (STestSculptPrimitiveColours*)pvData;
	psTest->iTick = iTick;
	pView = psTest->pcPage->GetView();
	pView->GetDraw()->SceneChanged(NULL);
	if ((iTick != 4) && (iTick != 8) && (iTick != 12) && (iTick != 16))
	{
		return iTick < 16;
	}
	for (i = 0; i < ((iTick >= 12) ? 3 : 2); i++)
	{
		sPosition = psTest->pcPage->GetScene()->GetObjectAt(i + 1)->msPosition;
		sWhere = SculptTestWhere(psTest->pcPage, &sPosition);
		psTest->auiSeen[((iTick == 16) ? 7 : (iTick / 4 - 1) * 2) + i] = SculptTestViewPixel(pView->GetDraw()->GetImage(), sWhere.x, sWhere.y);
	}
	if (iTick == 4)
	{
		psTest->pcPage->ApplyProperties(psTest->pcPage->GetScene()->GetObjectAt(2), psTest->pBlue);
	}
	if (iTick == 8)
	{
		psTest->pThird = psTest->pcPage->AddObject(NULL, psTest->pcPage->GetScene()->GetObjectAt(1)->mpObject, Ptr<CSculptInstance>());
		sPosition.Init(0, 1.5f, 0);
		psTest->pcPage->PlaceObject(psTest->pThird, &sPosition, NULL, NULL);
	}
	if (iTick == 12)
	{
		pView->GetDraw()->SwitchRenderer();
	}
	return iTick < 16;
}


//////////////////////////////////////////////////////////////////////////
//
// Two instances of one sphere with no material are each drawn in their own
// colour, and one's changes alone; a third added once the mesh has been
// drawn is in its own.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPrimitiveColours(bool bVulkan)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		STestSculptPrimitiveColours	sTest;
		SFloat32Vec3				sPosition;

		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptPrimitiveColoursTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, bVulkan);
		SculptTestOneView(pPage);
		pWindow->SetContainer(pPage);
		SculptTestViewFront(pPage);
		pPage->SetTexelsPerUnit(4.0f);
		pPage->SetObjectFlags(pPage->GetCurrent(), true, false, true, true);
		pFirst = pPage->AddObject(NULL, TestSculptPrimitiveObject(SP_Sphere, 1, 32), Ptr<CSculptInstance>());
		pSecond = pPage->AddObject(NULL, pFirst->mpObject, Ptr<CSculptInstance>());
		AssertInt(SculptObjectColour(1), pFirst->muiColour);
		AssertInt(SculptObjectColour(2), pSecond->muiColour);
		sPosition.Init(-1.2f, 0, 0);
		pPage->PlaceObject(pFirst, &sPosition, NULL, NULL);
		sPosition.Init(1.2f, 0, 0);
		pPage->PlaceObject(pSecond, &sPosition, NULL, NULL);

		sTest.pBlue = OTMalloc<CSculptProperties>(pSecond);
		sTest.pBlue->muiColour = Set32BitColour((uint8)0, (uint8)0, (uint8)255);
		sTest.pcPage = &pPage;
		sTest.iTick = 0;
		memset(sTest.auiSeen, 0, sizeof(sTest.auiSeen));
		pWindow->Show();
		AssertInt(16, sTest.iTick);

		TestSculptPrimitiveTint(pFirst->muiColour, sTest.auiSeen[0]);
		TestSculptPrimitiveTint(SculptObjectColour(2), sTest.auiSeen[1]);
		AssertInt(sTest.auiSeen[0], sTest.auiSeen[2]);
		AssertTrue((sTest.auiSeen[3] & 0xFF) > 60);
		AssertInt(0, (sTest.auiSeen[3] >> 8) & 0xFFFF);
		AssertInt(sTest.auiSeen[0], sTest.auiSeen[4]);
		AssertInt(sTest.auiSeen[3], sTest.auiSeen[5]);
		AssertTrue(sTest.auiSeen[6] != 0);
		TestSculptPrimitiveTint(sTest.pThird->muiColour, sTest.auiSeen[6]);
		TestSculptPrimitiveTint(pFirst->muiColour, sTest.auiSeen[7]);
		TestSculptPrimitiveTint(sTest.pThird->muiColour, sTest.auiSeen[9]);

		sTest.pThird = NULL;
		sTest.pBlue = NULL;
		pFirst = NULL;
		pSecond = NULL;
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
void TestSculptPrimitive(void)
{
	BeginTests();

	TestSculptPrimitiveMade();
	TestSculptPrimitiveChanged();
	TestSculptPrimitiveColours(false);
	TestSculptPrimitiveColours(true);

	TestStatistics();
}

