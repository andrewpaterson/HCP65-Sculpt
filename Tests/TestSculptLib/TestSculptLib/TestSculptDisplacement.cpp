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
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/ShapeDisplaced.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_DISPLACEMENT_DIRECTORY	"Output" _FS_ "TestSculptDisplacement"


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
//
//////////////////////////////////////////////////////////////////////////
void TestSculptDisplacement(void)
{
	BeginTests();

	TestSculptDisplacementUndo();
	TestSculptDisplacementFile();

	TestStatistics();
}
