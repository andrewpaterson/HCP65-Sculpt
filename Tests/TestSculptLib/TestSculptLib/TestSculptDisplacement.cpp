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
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/FloatHelper.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshDisplace.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshTessellate.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/ShapeDisplaced.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_DISPLACEMENT_DIRECTORY	"Output" _FS_ "TestSculptDisplacement"
#define TEST_SCULPT_DISPLACEMENT_TEXELS		8.0f	//To a unit: the meshes are what's looked at.


//////////////////////////////////////////////////////////////////////////
//
// The pages' windows here aren't shown, so they don't tick.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptDisplacementNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The shape the page's stack meshes.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CShape> TestSculptDisplacementMeshed(Ptr<CSculptPage> pPage)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;

	pShapeEditor = pPage->GetMeshEditor()->mcModifiers.GetModifier(0);
	return pShapeEditor->mpShape;
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node's Displacement: a field in its box, 0 to start, which
// meshes the shape as it was.  Set, the shape meshed is the panel's moved
// by the material's height, a mesh of other faces.  It's a step of the
// history (a drag one step, as any setting's), undone and redone with
// the rest; a material given (New) starts with none.  A material with no
// height (marble) leaves the shape as it is.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptDisplacementUndo(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CNumberField>			pField;
		Ptr<CShape>					pShape;
		SDialogLook					sLook;
		int							iPlainFaces;
		SFloat32Bounds				sPlain;
		SFloat32Bounds				sDisplaced;
		SFloat32Vec3				sPlainSize;
		SFloat32Vec3				sDisplacedSize;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptDisplacementNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pPage->SetMaterial(MakeSolidBricks(LT_Persistent, 1));
		SculptTestSetShape(pPage, STS_Box);  //A step (EditorPlan.txt E53).

		//None: the box itself.
		AssertFloat(0.0f, pNodes->GetDisplacement(), 6);
		pField = pNodes->GetDisplacementField();
		AssertTrue(pField.IsNotNull());
		AssertDouble(0.0, pField->GetValue(), 6);
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) == NULL);
		pShape->GetBounds(&sPlain);
		iPlainFaces = pPage->GetMeshEditor()->GetOutput()->NumFaces();

		//Set by its field: the box moved by the bricks' height.
		pField->SetValue(20.0);
		pNodes->DisplacementChanged(&pField);
		AssertFloat(20.0f, pNodes->GetDisplacement(), 6);
		AssertSize(2, pPage->GetHistory()->NumDone());
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) != NULL);
		pShape->GetBounds(&sDisplaced);
		sDisplaced.GetSize(&sDisplacedSize);
		sPlain.GetSize(&sPlainSize);
		AssertTrue(sDisplacedSize.y > sPlainSize.y);
		AssertTrue(pPage->GetMeshEditor()->GetOutput()->NumFaces() != iPlainFaces);

		//Undone and redone, the field and the mesh with it.
		AssertTrue(pPage->Undo());
		AssertFloat(0.0f, pNodes->GetDisplacement(), 6);
		AssertDouble(0.0, pNodes->GetDisplacementField()->GetValue(), 6);
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) == NULL);
		AssertInt(iPlainFaces, pPage->GetMeshEditor()->GetOutput()->NumFaces());
		AssertTrue(pPage->Redo());
		AssertFloat(20.0f, pNodes->GetDisplacement(), 6);
		AssertDouble(20.0, pNodes->GetDisplacementField()->GetValue(), 6);
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) != NULL);

		//It's the graph's: a field of its Output node, carried by a copy of the graph, as each step of the history is.
		AssertFloat(20.0f, pNodes->GetGraph()->GetOutput()->mfDisplacement, 6);
		AssertFloat(20.0f, pNodes->GetGraph()->Copy(LT_Transient)->GetOutput()->mfDisplacement, 6);
		AssertFloat(0.0f, pNodes->GetGraph()->GetNode(1)->mfDisplacement, 6);

		//Set again: undone back to it.
		pNodes->SetDisplacement(10.0f);
		AssertSize(3, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertFloat(20.0f, pNodes->GetDisplacement(), 6);

		//A graph given with its own Displacement shows it, and starts the history again.
		pPage->SetMaterial(MakeSolidBricks(LT_Persistent, 1), 7.5f);
		AssertFloat(7.5f, pNodes->GetDisplacement(), 6);
		AssertDouble(7.5, pNodes->GetDisplacementField()->GetValue(), 6);
		AssertFalse(pPage->GetHistory()->CanUndo());

		//A new material has none.
		pPage->SetMaterial(MakeSolidStone(LT_Persistent, 1));
		AssertFloat(0.0f, pNodes->GetDisplacement(), 6);
		AssertFalse(pPage->GetHistory()->CanUndo());
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) == NULL);

		//Marble has no height: displaced, it's the box still.
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		pNodes->SetDisplacement(20.0f);
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) == NULL);
		AssertInt(iPlainFaces, pPage->GetMeshEditor()->GetOutput()->NumFaces());

		pShape = NULL;
		pField = NULL;
		pNodes = NULL;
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
// The Sculpt file and the material exported keep the displacement: the
// file opened, or the material opened, it's the Output node's again and
// meshed, and the history starts with it.  Saved with none, it opens
// with none.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptDisplacementFile(void)
{
	char		szFile[] = TEST_SCULPT_DISPLACEMENT_DIRECTORY _FS_ "Displaced";
	char		szMaterial[] = TEST_SCULPT_DISPLACEMENT_DIRECTORY _FS_ "DisplacedMaterial";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_DISPLACEMENT_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_DISPLACEMENT_DIRECTORY));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CShape>					pShape;
		SDialogLook					sLook;
		float32						fDisplacement;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptDisplacementNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pPage->SetMaterial(MakeSolidTiles(LT_Persistent, 1));
		pNodes->SetDisplacement(12.5f);
		AssertTrue(pPage->Save(szFile));
		AssertTrue(pPage->ExportMaterial(szMaterial));

		//The material as another program reads it.
		AssertTrue(ReadSolidMaterial(szMaterial, NULL, &fDisplacement).IsNotNull());
		AssertFloat(12.5f, fDisplacement, 6);

		//Something else, then each opened.
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		AssertFloat(12.5f, pNodes->GetDisplacement(), 6);
		AssertDouble(12.5, pNodes->GetDisplacementField()->GetValue(), 6);
		AssertFalse(pPage->GetHistory()->CanUndo());
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) != NULL);

		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertTrue(pPage->ImportMaterial(szMaterial));
		AssertTrue(pPage->AssignMaterial(pPage->GetMaterial(), pPage->GetSelection()));
		AssertFloat(12.5f, pNodes->GetDisplacement(), 6);
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) != NULL);

		//Back to none, saved and opened: none.
		pNodes->SetDisplacement(0.0f);
		AssertTrue(pPage->Save(szFile));
		pNodes->SetDisplacement(5.0f);
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		AssertFloat(0.0f, pNodes->GetDisplacement(), 6);
		pShape = TestSculptDisplacementMeshed(pPage);
		AssertTrue(dynamic_cast<CShapeDisplaced*>(&pShape) == NULL);

		pShape = NULL;
		pNodes = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_SCULPT_DISPLACEMENT_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// An object of a primitive, a plane 2 by 2 or a box of 1, with a
// material of its own, and the current object.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptDisplacementAdd(Ptr<CSculptPage> pPage, ESculptPrimitive ePrimitive, Ptr<CSolidTexture> pSurface)
{
	Ptr<CSculptMaterial>		pMaterial;
	Ptr<CSculptPrimitiveBase>	pBase;
	Ptr<CMeshModifier>			pSettings;
	Ptr<CSculptInstance>		pObject;

	pMaterial = pPage->AddMaterial(NULL, OPMalloc<CSculptGraph>(pSurface));
	pBase = OPMalloc<CSculptPrimitiveBase>(ePrimitive);
	pSettings = pBase->MakeSource(LT_Transient);
	pSettings->SetParameterValue(0, (ePrimitive == SP_Plane) ? 2.0 : 1.0);
	pSettings->SetParameterValue(1, (ePrimitive == SP_Plane) ? 2.0 : 1.0);
	pBase = OPMalloc<CSculptPrimitiveBase>(ePrimitive, &pSettings);
	pObject = pPage->AddObject(NULL, OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
	pPage->SetCurrent(pObject);
	pPage->SetTexelsPerUnit(TEST_SCULPT_DISPLACEMENT_TEXELS);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh made of pObject's CSculptObject, whole.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestSculptDisplacementMade(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject)
{
	pPage->BakeFine();
	return pPage->GetBuilder()->FindBuilt(pObject->mpObject)->mpMade->mpMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// The furthest a flat mesh's corners are from y = 0.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestSculptDisplacementHeight(Ptr<CMesh> pMesh)
{
	float32	fHeight;
	int		i;

	fHeight = 0.0f;
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		fHeight = maxf(fHeight, fabsf(pMesh->GetPosition(i)->y));
	}
	return fHeight;
}


//////////////////////////////////////////////////////////////////////////
//
// A plane has no distance shape: the Output node says so, and its
// Displacement leaves it flat.  A Displace modifier moves it by its own
// material's height, as fine as a Tessellate under it has made it.  With
// an amount of 0, or a material with no height, it's flat.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptDisplacementModifier(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CModifierStackPanel>	pPanel;
		Ptr<CSculptInstance>		pPlane;
		Ptr<CSculptInstance>		pMarble;
		Ptr<CSculptInstance>		pBox;
		Ptr<CMesh>					pFlat;
		Ptr<CMesh>					pMade;
		Ptr<CMesh>					pExpected;
		CMeshModifierStack			cStack;
		SDialogLook					sLook;
		int							i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptDisplacementNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPanel = pPage->GetModifierPanel();

		pBox = TestSculptDisplacementAdd(pPage, SP_Box, MakeSolidBricks(LT_Persistent, 1));
		AssertString("", pPage->GetNodes()->GetNote());
		pMarble = TestSculptDisplacementAdd(pPage, SP_Plane, MakeSolidMarble(LT_Persistent, 1));
		pPlane = TestSculptDisplacementAdd(pPage, SP_Plane, MakeSolidBricks(LT_Persistent, 1));
		AssertFalse(StrEmpty(pPage->GetNodes()->GetNote()));
		pPage->ChooseMaterial(pBox->mpObject->mpMaterial);
		AssertString("", pPage->GetNodes()->GetNote());  //Not the plane's material.
		pPage->ChooseMaterial(NULL);
		AssertFalse(StrEmpty(pPage->GetNodes()->GetNote()));

		pPage->GetNodes()->SetDisplacement(20.0f);
		pFlat = TestSculptDisplacementMade(pPage, pPlane);
		AssertFloat(0.0f, TestSculptDisplacementHeight(pFlat), 6);
		AssertString("", pPanel->GetBaseNote());

		AssertTrue(pPanel->AddModifier(SculptTestListed("Tessellate")));
		pPanel->SetParameter(0, 3);
		AssertTrue(pPanel->AddModifier(SculptTestListed("Displace")));
		AssertDouble(1.0, pPanel->GetModifier(1)->GetParameterValue(0), 6);
		pPanel->SetParameter(0, 20);
		pMade = TestSculptDisplacementMade(pPage, pPlane);
		AssertInt(pFlat->NumFaces() * 64, pMade->NumFaces());
		AssertTrue(TestSculptDisplacementHeight(pMade) > 0.005f);

		//The same as SupportLib's two on the flat mesh, by the material's surface.
		cStack.Init(pFlat);
		cStack.AddModifier<CMeshTessellate>((int32)3);
		cStack.AddModifier<CMeshDisplace>(pPlane->mpObject->mpMaterial->mpGraph->GetSurface(), 20.0f);
		pExpected = cStack.GetOutput();
		AssertInt(pExpected->NumCorners(), pMade->NumCorners());
		for (i = 0; i < pExpected->NumCorners(); i++)
		{
			AssertFloat3(*pExpected->GetPosition(i), pMade->GetPosition(i), 5);
		}
		cStack.Kill();

		//Off, it's flat, and undone it's as it was.
		pPanel->SetModifierEnabled(1, false);
		pMade = TestSculptDisplacementMade(pPage, pPlane);
		AssertFloat(0.0f, TestSculptDisplacementHeight(pMade), 6);
		AssertTrue(pPage->Undo());
		pMade = TestSculptDisplacementMade(pPage, pPlane);
		AssertTrue(TestSculptDisplacementHeight(pMade) > 0.005f);
		pPanel->Select(1);
		pPanel->SetParameter(0, 0);
		pMade = TestSculptDisplacementMade(pPage, pPlane);
		AssertFloat(0.0f, TestSculptDisplacementHeight(pMade), 6);

		pPage->SetCurrent(pMarble);
		AssertTrue(pPanel->AddModifier(SculptTestListed("Displace")));
		pPanel->SetParameter(0, 20);
		pMade = TestSculptDisplacementMade(pPage, pMarble);
		AssertFloat(0.0f, TestSculptDisplacementHeight(pMade), 6);

		pPlane = NULL;
		pMarble = NULL;
		pBox = NULL;
		pFlat = NULL;
		pMade = NULL;
		pExpected = NULL;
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
}


//////////////////////////////////////////////////////////////////////////
//
// A box that its material displaces is meshed from its shape: the base
// row has the meshing's settings after the box's own, and says why.
// They're a step each, as any setting is, and are kept while the
// displacement is 0 and the box its own mesh, without them.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptDisplacementPrimitive(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CModifierStackPanel>	pPanel;
		Ptr<CSculptInstance>		pBox;
		Ptr<CMesh>					pMade;
		SDialogLook					sLook;
		int32						iOwn;
		int							iFine;
		size						uiSteps;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptDisplacementNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPanel = pPage->GetModifierPanel();

		pBox = TestSculptDisplacementAdd(pPage, SP_Box, MakeSolidBricks(LT_Persistent, 1));
		iOwn = pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->NumParameters();
		AssertTrue(pPanel->GetParameterField(iOwn - 1).IsNotNull());
		AssertTrue(pPanel->GetParameterField(iOwn).IsNull());
		AssertString("", pPanel->GetBaseNote());

		pPage->GetNodes()->SetDisplacement(20.0f);
		AssertTrue(pPanel->GetParameterField(iOwn).IsNotNull());
		AssertFalse(StrEmpty(pPanel->GetBaseNote()));
		AssertDouble(SCULPT_SMALLEST_CELL, pPage->GetMeshEditor()->mcModifiers.GetModifier(1)->GetParameterValue(0), 6);
		pMade = TestSculptDisplacementMade(pPage, pBox);
		iFine = pMade->NumFaces();
		AssertTrue(iFine > 12);

		//A coarser smallest cell: fewer faces, one step, the box's own settings as they were.
		uiSteps = pPage->GetHistory()->NumDone();
		pPanel->SetParameter(iOwn, 0.2);
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertDouble(0.2, pBox->mpObject->mpModifiers->GetBaseParameter(0), 6);
		AssertDouble(1.0, dynamic_cast<CSculptPrimitiveBase*>(&pBox->mpObject->mpBase)->GetValue(0), 6);
		pMade = TestSculptDisplacementMade(pPage, pBox);
		AssertTrue(pMade->NumFaces() < iFine);
		AssertTrue(pPage->Undo());
		pMade = TestSculptDisplacementMade(pPage, pBox);
		AssertInt(iFine, pMade->NumFaces());
		AssertTrue(pPage->Redo());

		//Its own mesh again.
		pPage->GetNodes()->SetDisplacement(0.0f);
		AssertTrue(pPanel->GetParameterField(iOwn).IsNull());
		AssertString("", pPanel->GetBaseNote());
		pMade = TestSculptDisplacementMade(pPage, pBox);
		AssertInt(12, pMade->NumFaces());

		//Displaced again, meshed as it was.
		pPage->GetNodes()->SetDisplacement(20.0f);
		AssertDouble(0.2, pPage->GetMeshEditor()->mcModifiers.GetModifier(1)->GetParameterValue(0), 6);
		pMade = TestSculptDisplacementMade(pPage, pBox);
		AssertTrue(pMade->NumFaces() > 12);
		AssertTrue(pMade->NumFaces() < iFine);

		pBox = NULL;
		pMade = NULL;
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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptDisplacement(void)
{
	BeginTests();

	TestSculptDisplacementUndo();
	TestSculptDisplacementFile();
	TestSculptDisplacementModifier();
	TestSculptDisplacementPrimitive();

	TestStatistics();
}
