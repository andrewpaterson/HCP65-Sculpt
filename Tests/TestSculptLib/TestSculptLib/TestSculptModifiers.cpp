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
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshModifierList.h"
#include "ProceduralLib/MeshShapeNormals.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptJob.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptModifiers.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_MODIFIERS_DIRECTORY	"Output" _FS_ "TestSculptModifiers"


//////////////////////////////////////////////////////////////////////////
//
// The pages' windows here aren't shown, so they don't tick.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptModifiersNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A stack CSculptJob::MakeEditor makes with the user's modifiers: an
// edge collapse, and a quantise turned off.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestSculptModifiersEditor(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshModifier>	pModifier;
	int32				iIndex;

	pEditor = CSculptJob::MakeEditor();
	iIndex = CSculptJob::UserModifierIndex(0);
	pModifier = MakeListedMeshModifier(LT_Persistent, SculptTestListed("Edge collapse"), 1);
	pModifier->SetParameterValue(0, 0.05);
	pEditor->mcModifiers.InsertModifier(iIndex, pModifier);
	pModifier = MakeListedMeshModifier(LT_Persistent, SculptTestListed("Quantise"), 1);
	pModifier->SetParameterValue(2, 1);
	pEditor->mcModifiers.InsertModifier(iIndex + 1, pModifier);
	pEditor->mcModifiers.SetEnabled(iIndex + 1, false);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's modifiers as values: their classes, flags and parameters,
// the same as the stack's until one changes, only a parameter differing
// being the same kinds.  Given to another stack they're made again
// between its own, of the same classes with the same values, and a
// class that isn't listed is passed over.  The base row's parameters
// (the shape's meshing) are kept and given too, a change to them the
// same kinds, and none gives MakeEditor's.  Saved and read back through
// a file they're the same.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptModifiersValues(void)
{
	char		szFile[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "Modifiers";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_MODIFIERS_DIRECTORY));

	ObjectsInit();
	AddSculptConstructors();
	{
		Ptr<CMeshEditor>		pEditor;
		Ptr<CMeshEditor>		pOther;
		Ptr<CSculptModifiers>	pModifiers;
		Ptr<CSculptModifiers>	pNone;
		Ptr<CSculptModifiers>	pRead;
		Ptr<CMeshModifier>		pModifier;
		bool					bSameKinds;
		int32					iIndex;

		pEditor = TestSculptModifiersEditor();
		iIndex = CSculptJob::UserModifierIndex(0);
		pModifiers = OPMalloc<CSculptModifiers>(&pEditor);
		AssertInt(2, pModifiers->NumModifiers());
		AssertString("CMeshEdgeCollapse", pModifiers->GetModifierClass(0));
		AssertString("CMeshQuantise", pModifiers->GetModifierClass(1));
		AssertDouble(0.05, pModifiers->GetParameter(0, 0), 6);
		AssertDouble(1.0, pModifiers->GetParameter(1, 2), 6);
		AssertTrue(pModifiers->Same(&pEditor, &bSameKinds));
		AssertTrue(bSameKinds);
		AssertInt(4, pModifiers->NumBaseParameters());
		AssertDouble(SCULPT_SMALLEST_CELL, pModifiers->GetBaseParameter(0), 6);
		AssertDouble(SCULPT_LARGEST_CELL, pModifiers->GetBaseParameter(1), 6);
		AssertDouble(30.0, pModifiers->GetBaseParameter(2), 3);
		AssertDouble(SCULPT_SMALLEST_CELL * 0.1, pModifiers->GetBaseParameter(3), 6);

		pNone = OPMalloc<CSculptModifiers>();
		AssertInt(0, pNone->NumModifiers());
		AssertFalse(pNone->Same(&pEditor, &bSameKinds));
		AssertFalse(bSameKinds);

		//A parameter changed is the same kinds; one turned on, or one taken away, isn't.
		pEditor->mcModifiers.GetModifier(iIndex)->SetParameterValue(0, 0.06);
		AssertFalse(pModifiers->Same(&pEditor, &bSameKinds));
		AssertTrue(bSameKinds);
		pEditor->mcModifiers.GetModifier(iIndex)->SetParameterValue(0, 0.05);
		AssertTrue(pModifiers->Same(&pEditor));
		pEditor->mcModifiers.SetEnabled(iIndex + 1, true);
		AssertFalse(pModifiers->Same(&pEditor, &bSameKinds));
		AssertFalse(bSameKinds);
		pEditor->mcModifiers.SetEnabled(iIndex + 1, false);
		pModifier = pEditor->mcModifiers.GetModifier(iIndex + 1);
		AssertTrue(pEditor->mcModifiers.RemoveModifier(iIndex + 1));
		AssertFalse(pModifiers->Same(&pEditor, &bSameKinds));
		AssertFalse(bSameKinds);
		AssertTrue(pEditor->mcModifiers.InsertModifier(iIndex + 1, pModifier));
		pEditor->mcModifiers.SetEnabled(iIndex + 1, false);
		AssertTrue(pModifiers->Same(&pEditor));

		//So is the base row's meshing changed.
		pEditor->mcModifiers.GetModifier(0)->SetParameterValue(0, 0.03);
		AssertFalse(pModifiers->Same(&pEditor, &bSameKinds));
		AssertTrue(bSameKinds);
		pModifiers = OPMalloc<CSculptModifiers>(&pEditor);
		AssertDouble(0.03, pModifiers->GetBaseParameter(0), 6);

		//Given to a stack, its own between Sculpt's: new modifiers, the same.
		pOther = CSculptJob::MakeEditor();
		pOther->mcModifiers.InsertModifier(iIndex, MakeListedMeshModifier(LT_Persistent, SculptTestListed("Smooth faces"), 1));
		pModifiers->Give(&pOther);
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS + 2, pOther->mcModifiers.NumModifiers());
		AssertTrue(pModifiers->Same(&pOther));
		AssertTrue(&pOther->mcModifiers.GetModifier(iIndex) != &pEditor->mcModifiers.GetModifier(iIndex));
		AssertTrue(pOther->mcModifiers.IsEnabled(iIndex));
		AssertFalse(pOther->mcModifiers.IsEnabled(iIndex + 1));
		AssertString("CMeshUnwrap", pOther->mcModifiers.GetModifier(iIndex + 2)->ClassName());
		AssertString("CMeshBake", pOther->mcModifiers.GetModifier(iIndex + 3)->ClassName());
		AssertFloat(0.03f, CSculptJob::GetShapeEditor(&pOther)->mfSmallest, 6);
		AssertFalse(CSculptJob::IsDefaultMeshing(&pOther));

		//None, as a file written before they were kept: MakeEditor's meshing.
		pNone->Give(&pOther);
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pOther->mcModifiers.NumModifiers());
		AssertTrue(CSculptJob::IsDefaultMeshing(&pOther));
		AssertTrue(pNone->Same(&pOther));
		AssertFalse(pNone->Same(&pEditor));

		//Read back from a file.
		pModifiers = gcObjects.Malloc<CSculptModifiers>(LT_Persistent, "Modifiers");
		pModifiers->Init(&pEditor);
		AssertTrue(WriteNamedObjectFile(&pModifiers, szFile));
		pModifiers = NULL;
		pRead = Ptr<CSculptModifiers>(dynamic_cast<CSculptModifiers*>(ReadNamedObjectFile(szFile, "Modifiers")));
		AssertTrue(pRead.IsNotNull());
		AssertInt(2, pRead->NumModifiers());
		AssertInt(4, pRead->NumBaseParameters());
		AssertDouble(0.03, pRead->GetBaseParameter(0), 6);
		AssertTrue(pRead->Same(&pEditor));
		pRead->Give(&pOther);
		AssertTrue(pRead->Same(&pOther));

		//A class that isn't in the Modifier list is kept, but not given.
		pEditor->mcModifiers.InsertModifier(iIndex, OPMalloc<CMeshShapeNormals>(Ptr<CShape>()));
		pModifiers = OPMalloc<CSculptModifiers>(&pEditor);
		AssertInt(3, pModifiers->NumModifiers());
		AssertString("CMeshShapeNormals", pModifiers->GetModifierClass(0));
		pModifiers->Give(&pOther);
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS + 2, pOther->mcModifiers.NumModifiers());
		AssertString("CMeshEdgeCollapse", pOther->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertFalse(pModifiers->Same(&pOther));

		pEditor = NULL;
		pOther = NULL;
		pModifiers = NULL;
		pNone = NULL;
		pRead = NULL;
		pModifier = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Each change in the Modify tab is a step of the page's one history: a
// modifier added, a parameter changed (dragged, one step), one turned
// off, moved and removed are each undone and redone, the tab showing the
// stack as it was; "Show end result" isn't a step, nor is a change in
// the Settings tab.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifyUndo(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CModifierStackPanel>	pModifiers;
		Ptr<CMeshEditor>			pEditor;
		SDialogLook					sLook;
		int32						iIndex;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptModifiersNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();
		iIndex = CSculptJob::UserModifierIndex(0);
		AssertFalse(pPage->GetHistory()->CanUndo());

		//Added: a step.
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Edge collapse")));
		AssertSize(1, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertInt(0, pModifiers->NumModifiers());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pEditor->mcModifiers.NumModifiers());
		AssertTrue(pPage->IsCoarse());
		AssertTrue(pPage->Redo());
		AssertInt(1, pModifiers->NumModifiers());
		AssertInt(0, pModifiers->GetSelected());
		AssertString("CMeshEdgeCollapse", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertTrue(&pEditor->mcModifiers.GetModifier(iIndex) == &pModifiers->GetModifier(0));

		//A parameter dragged: one step.
		pModifiers->SetParameter(0, 0.03);
		pModifiers->SetParameter(0, 0.04);
		pModifiers->SetParameter(0, 0.05);
		AssertSize(2, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertDouble(0.01, pModifiers->GetModifier(0)->GetParameterValue(0), 6);
		AssertTrue(pPage->Redo());
		AssertDouble(0.05, pModifiers->GetModifier(0)->GetParameterValue(0), 6);

		//Show end result isn't a step; turned off is.
		pModifiers->SetShowEndResult(false);
		pModifiers->SetShowEndResult(true);
		AssertSize(2, pPage->GetHistory()->NumDone());
		pModifiers->SetModifierEnabled(0, false);
		AssertSize(3, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertTrue(pModifiers->IsModifierEnabled(0));
		AssertTrue(pEditor->mcModifiers.IsEnabled(iIndex));
		AssertTrue(pPage->Redo());
		AssertFalse(pModifiers->IsModifierEnabled(0));
		pModifiers->SetModifierEnabled(0, true);

		//The Shape is a step, as it makes the object another base (EditorPlan.txt E53); moved and removed are.
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->PanelChanged();
		AssertSize(5, pPage->GetHistory()->NumDone());
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Smooth faces")));
		AssertInt(1, pModifiers->GetSelected());
		AssertTrue(pModifiers->MoveSelected(false));
		AssertString("CMeshSmoothFaces", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertTrue(pPage->Undo());
		AssertString("CMeshEdgeCollapse", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertString("CMeshSmoothFaces", pEditor->mcModifiers.GetModifier(iIndex + 1)->ClassName());
		AssertInt(2, pModifiers->NumModifiers());
		AssertTrue(pPage->Redo());
		AssertTrue(pModifiers->RemoveSelected());
		AssertInt(1, pModifiers->NumModifiers());
		AssertTrue(pPage->Undo());
		AssertInt(2, pModifiers->NumModifiers());
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		AssertInt(1, pModifiers->NumModifiers());
		AssertDouble(0.05, pModifiers->GetModifier(0)->GetParameterValue(0), 6);
		AssertTrue(pModifiers->IsModifierEnabled(0));

		//Undone past the first: none, and the baked mesh as before any.
		while (pPage->GetHistory()->CanUndo())
		{
			AssertTrue(pPage->Undo());
		}
		AssertInt(0, pModifiers->NumModifiers());
		AssertInt(-1, pModifiers->GetSelected());

		pNodes = NULL;
		pModifiers = NULL;
		pEditor = NULL;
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
// The Sculpt file keeps the user's modifiers, their parameters and which
// are off; opened, they're the stack's and the tab's, and the history
// starts with them.  A file with no modifiers in it opens with none.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifyFile(void)
{
	char		szFile[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "Mine";
	char		szNone[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "None";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_MODIFIERS_DIRECTORY));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>		pFactory;
		Ptr<CWindow>					pWindow;
		Ptr<CFontColours>				pFontColours;
		Ptr<CWindowTheme>				pTheme;
		Ptr<CSculptPage>				pPage;
		Ptr<CModifierStackPanel>		pModifiers;
		Ptr<CMeshEditor>				pEditor;
		Ptr<CSculptScene>				pScene;
		SDialogLook					sLook;
		int32						iIndex;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptModifiersNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();
		iIndex = CSculptJob::UserModifierIndex(0);

		AssertTrue(pModifiers->AddModifier(SculptTestListed("Edge collapse")));
		pModifiers->SetParameter(0, 0.05);
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Smooth faces")));
		pModifiers->SetModifierEnabled(1, false);
		AssertTrue(pPage->Save(szFile));

		//Taken away, then opened.
		AssertTrue(pModifiers->RemoveSelected());
		AssertTrue(pModifiers->RemoveSelected());
		AssertInt(0, pModifiers->NumModifiers());
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		pEditor = pPage->GetMeshEditor();  //The read object's.
		AssertFalse(pPage->GetHistory()->CanUndo());
		AssertInt(2, pModifiers->NumModifiers());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS + 2, pEditor->mcModifiers.NumModifiers());
		AssertString("CMeshEdgeCollapse", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertString("CMeshSmoothFaces", pEditor->mcModifiers.GetModifier(iIndex + 1)->ClassName());
		AssertDouble(0.05, pModifiers->GetModifier(0)->GetParameterValue(0), 6);
		AssertTrue(pModifiers->IsModifierEnabled(0));
		AssertFalse(pModifiers->IsModifierEnabled(1));
		AssertTrue(pEditor->mcModifiers.IsAlwaysShown(iIndex + 2));  //Sculpt's unwrap, still.

		//A change after opening is a step back to the file's.
		pModifiers->SetModifierEnabled(1, true);
		AssertTrue(pPage->Undo());
		AssertFalse(pModifiers->IsModifierEnabled(1));

		//A file whose object has no modifiers opens with none.
		pScene = Ptr<CSculptScene>(dynamic_cast<CSculptScene*>(ReadNamedObjectFile(szFile, SCULPT_SCENE_NAME)));
		AssertTrue(pScene.IsNotNull());
		AssertTrue(pScene->GetObjectAt(0)->mpObject->mpModifiers.IsNotNull());
		pScene->GetObjectAt(0)->mpObject->mpModifiers = NULL;
		AssertTrue(WriteNamedObjectFile(&pScene, szNone));
		pScene = NULL;
		AssertTrue(pPage->Open(szNone));
		SculptTestSelectFirst(pPage);
		pEditor = pPage->GetMeshEditor();
		AssertInt(0, pModifiers->NumModifiers());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pEditor->mcModifiers.NumModifiers());

		pModifiers = NULL;
		pEditor = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab's base row is the shape's meshing (SculptPlan.txt M5):
// its four parameters, the shape editor's.  A smaller smallest cell
// meshes the sphere and box met with more faces; the change is a step,
// a drag one step, undone and redone; the Sculpt file keeps it.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifyMeshing(void)
{
	char		szFile[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "Meshing";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_MODIFIERS_DIRECTORY));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CModifierStackPanel>	pModifiers;
		Ptr<CMeshEditor>			pEditor;
		Ptr<CMeshShapeEditor>		pShapeEditor;
		SDialogLook					sLook;
		int							iFaces;
		int							iFiner;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptModifiersNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();
		pShapeEditor = CSculptJob::GetShapeEditor(&pEditor);
		pPage->GetPanel()->SetShape(SS_Both);
		pPage->PanelChanged();  //A step (EditorPlan.txt E53).
		iFaces = pEditor->GetOutput()->NumFaces();
		AssertTrue(CSculptJob::IsDefaultMeshing(&pEditor));

		//The base row shows the four.
		pModifiers->Select(-1);
		AssertInt(-1, pModifiers->GetSelected());
		AssertTrue(pModifiers->GetParameterField(3).IsNotNull());
		AssertTrue(pModifiers->GetParameterField(4).IsNull());

		//A smaller smallest cell: more faces, a step.
		pModifiers->SetParameter(0, 0.025);
		AssertFloat(0.025f, pShapeEditor->mfSmallest, 6);
		AssertSize(2, pPage->GetHistory()->NumDone());
		iFiner = pEditor->GetOutput()->NumFaces();
		AssertTrue(iFiner > iFaces);

		//Dragged a while later (the history makes settings changed closer together one step): one step.
		ThreadSleep(SCULPT_UNDO_PAUSE + 50);
		pModifiers->SetParameter(3, 0.004);
		pModifiers->SetParameter(3, 0.003);
		AssertSize(3, pPage->GetHistory()->NumDone());
		AssertFloat(0.003f, pShapeEditor->mfCentreTolerance, 6);

		//Undone, then redone.
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		pShapeEditor = CSculptJob::GetShapeEditor(&pEditor);
		AssertTrue(CSculptJob::IsDefaultMeshing(&pEditor));
		AssertInt(iFaces, pEditor->GetOutput()->NumFaces());
		AssertDouble(SCULPT_SMALLEST_CELL, pShapeEditor->GetParameterValue(0), 6);
		AssertTrue(pPage->Redo());
		AssertFloat(0.025f, CSculptJob::GetShapeEditor(&pEditor)->mfSmallest, 6);
		AssertInt(iFiner, pEditor->GetOutput()->NumFaces());

		//Saved, put back and opened.
		AssertTrue(pPage->Save(szFile));
		CSculptJob::DefaultMeshing(&pEditor);
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		pEditor = pPage->GetMeshEditor();  //The read object's.
		AssertFloat(0.025f, CSculptJob::GetShapeEditor(&pEditor)->mfSmallest, 6);
		AssertFalse(pPage->GetHistory()->CanUndo());

		pShapeEditor = NULL;
		pModifiers = NULL;
		pEditor = NULL;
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

	cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// An object of a primitive as wide as given, added to the page's scene.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptModifySeveralAdd(Ptr<CSculptPage> pPage, ESculptPrimitive ePrimitive, float64 fFirst)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSculptPrimitive(ePrimitive)->fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fFirst);
	return pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(ePrimitive, &pSettings), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
}


//////////////////////////////////////////////////////////////////////////
//
// An object selected as well as what is, the last of it, or no longer.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptModifySeveralSelect(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject, bool bSelected)
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OLMalloc<CSculptSelection>(LT_Transient, pPage->GetSelection());
	if (bSelected)
	{
		pSelection->Add(pObject);
	}
	else
	{
		pSelection->Remove(pObject);
	}
	AssertTrue(pPage->Select(pSelection));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 TestSculptModifySeveralField(Ptr<CModifierStackPanel> pPanel)
{
	Ptr<CNumberField>	pField;

	pField = pPanel->GetParameterField(0);
	return pField->GetValue();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object's primitive has the first setting given, and the mesh
// drawn is that of a base with it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptModifySeveralIs(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject, float64 fFirst)
{
	Ptr<CSculptPrimitiveBase>	pBase;
	Ptr<CSculptBuilt>			pBuilt;
	SFloat32Bounds				sBounds;

	pBase = Ptr<CSculptPrimitiveBase>(dynamic_cast<CSculptPrimitiveBase*>(&pObject->mpObject->mpBase));
	AssertDouble(fFirst, pBase->GetValue(0), 6);
	pBuilt = pPage->GetBuilder()->FindBuilt(pObject->mpObject);
	AssertFalse(pBuilt->mbApplied);
	AssertDouble(fFirst, pBuilt->mpEditor->mcModifiers.GetModifier(0)->GetParameterValue(0), 6);
	pBase->MakeShape()->GetBounds(&sBounds);
	AssertFloat(sBounds.sMinimum.x, pBuilt->msMinimum.x, 5);
	AssertFloat(sBounds.sMaximum.z, pBuilt->msMaximum.z, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// With several objects selected the Modify tab changes them all: what
// they have in common, as one step, undone together.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifySeveral(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CModifierStackPanel>	pPanel;
		Ptr<CSculptInstance>		pNarrow;
		Ptr<CSculptInstance>		pWide;
		Ptr<CSculptInstance>		pAgain;
		Ptr<CSculptInstance>		pBall;
		SDialogLook					sLook;
		size						uiSteps;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptModifiersNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPanel = pPage->GetModifierPanel();
		pNarrow = TestSculptModifySeveralAdd(pPage, SP_Box, 1);
		pWide = TestSculptModifySeveralAdd(pPage, SP_Box, 6);
		pAgain = pPage->AddObject(NULL, pWide->mpObject, Ptr<CSculptInstance>());
		pBall = TestSculptModifySeveralAdd(pPage, SP_Sphere, 2);

		//Two boxes, one of them placed twice: the last one selected is what's shown.
		pPage->SetCurrent(pNarrow);
		TestSculptModifySeveralSelect(pPage, pAgain, true);
		TestSculptModifySeveralSelect(pPage, pWide, true);
		AssertSize(3, pPage->GetSelection()->NumObjects());
		AssertString("Box", pPanel->GetBaseName());
		AssertDouble(6, TestSculptModifySeveralField(pPanel), 6);

		//A length dragged is one step, each object going back to its own.
		uiSteps = pPage->GetHistory()->NumDone();
		pPanel->SetParameter(0, 3);
		pPanel->SetParameter(0, 4);
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		TestSculptModifySeveralIs(pPage, pNarrow, 4);
		TestSculptModifySeveralIs(pPage, pWide, 4);
		TestSculptModifySeveralIs(pPage, pBall, 2);
		AssertTrue(pPage->Undo());
		TestSculptModifySeveralIs(pPage, pNarrow, 1);
		TestSculptModifySeveralIs(pPage, pWide, 6);
		AssertDouble(6, TestSculptModifySeveralField(pPanel), 6);
		AssertTrue(pPage->Redo());
		TestSculptModifySeveralIs(pPage, pNarrow, 4);
		TestSculptModifySeveralIs(pPage, pWide, 4);

		//A modifier is added to both, each its own; its setting changed is one step too.
		uiSteps = pPage->GetHistory()->NumDone();
		AssertTrue(pPanel->AddModifier(SculptTestListed("Edge collapse")));
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		AssertInt(1, pNarrow->mpObject->mpModifiers->NumModifiers());
		AssertInt(1, pWide->mpObject->mpModifiers->NumModifiers());
		AssertInt(0, pBall->mpObject->mpModifiers->NumModifiers());
		pPanel->SetParameter(0, 0.25);
		pPanel->SetParameter(0, 0.5);
		AssertSize(uiSteps + 2, pPage->GetHistory()->NumDone());
		AssertDouble(0.5, pNarrow->mpObject->mpModifiers->GetParameter(0, 0), 6);
		AssertDouble(0.5, pWide->mpObject->mpModifiers->GetParameter(0, 0), 6);
		AssertTrue(pPage->Undo());
		AssertTrue(pNarrow->mpObject->mpModifiers->GetParameter(0, 0) != 0.5);
		AssertInt(1, pPanel->NumModifiers());
		AssertInt(0, pPanel->GetSelected());
		AssertTrue(pPage->Undo());
		AssertInt(0, pPanel->NumModifiers());
		AssertInt(0, pNarrow->mpObject->mpModifiers->NumModifiers());
		AssertInt(0, pWide->mpObject->mpModifiers->NumModifiers());
		AssertTrue(pPage->Redo());
		AssertInt(1, pPanel->NumModifiers());

		//A ball with them has no modifier of theirs, and its base's settings aren't theirs.
		uiSteps = pPage->GetHistory()->NumDone();
		TestSculptModifySeveralSelect(pPage, pBall, true);
		AssertString("4 objects", pPanel->GetBaseName());
		AssertInt(0, pPanel->NumModifiers());
		AssertTrue(pPanel->GetParameterField(0).IsNull());
		AssertTrue(pPanel->AddModifier(SculptTestListed("Smooth faces")));
		AssertInt(2, pNarrow->mpObject->mpModifiers->NumModifiers());
		AssertInt(1, pBall->mpObject->mpModifiers->NumModifiers());
		AssertSize(uiSteps + 2, pPage->GetHistory()->NumDone());  //With the selecting.

		//Without the last, it's the others' again, the one selected last still the current one.
		TestSculptModifySeveralSelect(pPage, pBall, false);
		AssertString("Box", pPanel->GetBaseName());
		AssertInt(2, pPanel->NumModifiers());
		TestSculptModifySeveralSelect(pPage, pNarrow, false);
		AssertTrue(pPage->GetCurrent() == pWide);
		pPanel->SetModifierEnabled(0, false);
		AssertTrue(pPage->GetBuilder()->FindBuilt(pNarrow->mpObject)->mpEditor->mcModifiers.IsEnabled(CSculptJob::UserModifierIndex(0)));
		AssertFalse(pPage->GetMeshEditor()->mcModifiers.IsEnabled(CSculptJob::UserModifierIndex(0)));

		//Shown up to a modifier, and whole again once the selection's another.
		TestSculptModifySeveralSelect(pPage, pNarrow, true);
		pPanel->Select(0);
		pPanel->SetShowEndResult(false);
		AssertTrue(pPage->GetBuilder()->FindBuilt(pWide->mpObject)->mpEditor->mcModifiers.GetShown() != MESH_MODIFIER_STACK_ALL);
		TestSculptModifySeveralSelect(pPage, pWide, false);
		AssertInt(MESH_MODIFIER_STACK_ALL, pPage->GetBuilder()->FindBuilt(pWide->mpObject)->mpEditor->mcModifiers.GetShown());
		AssertInt(MESH_MODIFIER_STACK_ALL, pPage->GetMeshEditor()->mcModifiers.GetShown());

		pNarrow = NULL;
		pWide = NULL;
		pAgain = NULL;
		pBall = NULL;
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
// 1,000 boxes, each its own: selected, a length changed in all of them and
// undone.  SCULPT_MODIFY_REPORT prints how long each takes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifyMany(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		CTimer						cTimer;
		float64						fSelected;
		float64						fChanged;
		float64						fUndone;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptModifiersNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		for (i = 0; i < 1000; i++)
		{
			TestSculptModifySeveralAdd(pPage, SP_Box, 1 + i);
		}
		cTimer.Init();
		pPage->SelectAll();
		cTimer.Update();
		fSelected = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		pPage->GetModifierPanel()->SetParameter(0, 2.5);
		cTimer.Update();
		fChanged = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		TestSculptModifySeveralIs(pPage, pPage->GetScene()->GetObjectAt(500), 2.5);
		cTimer.Update();
		AssertTrue(pPage->Undo());
		cTimer.Update();
		fUndone = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		TestSculptModifySeveralIs(pPage, pPage->GetScene()->GetObjectAt(500), 501);
		if (getenv("SCULPT_MODIFY_REPORT") != NULL)
		{
			printf("1000 objects: selected %.1f ms, changed %.1f ms, undone %.1f ms\n", fSelected, fChanged, fUndone);
		}
		cTimer.Kill();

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
void TestSculptModifiers(void)
{
	BeginTests();

	TestSculptModifiersValues();
	TestSculptPageModifyUndo();
	TestSculptPageModifyFile();
	TestSculptPageModifyMeshing();
	TestSculptPageModifySeveral();
	TestSculptPageModifyMany();

	TestStatistics();
}
