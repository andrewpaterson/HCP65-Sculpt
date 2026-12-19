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
#include "SupportLib/MeshModifierList.h"
#include "ProceduralLib/MeshShapeNormals.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptBake.h"
#include "SculptLib/SculptDocument.h"
#include "SculptLib/SculptModifiers.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptUpgrade.h"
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
// A stack CSculptBake::MakeEditor makes with the user's modifiers: an
// edge collapse, and a quantise turned off.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestSculptModifiersEditor(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshModifier>	pModifier;
	int32				iIndex;

	pEditor = CSculptBake::MakeEditor();
	iIndex = CSculptBake::UserModifierIndex(0);
	pModifier = MakeListedMeshModifier(SculptTestListed("Edge collapse"), 1);
	pModifier->SetParameterValue(0, 0.05);
	pEditor->mcModifiers.InsertModifier(iIndex, pModifier);
	pModifier = MakeListedMeshModifier(SculptTestListed("Quantise"), 1);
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
// a file with descriptions they're the same.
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
		iIndex = CSculptBake::UserModifierIndex(0);
		pModifiers = OMalloc<CSculptModifiers>(&pEditor);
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

		pNone = OMalloc<CSculptModifiers>();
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
		pModifiers = OMalloc<CSculptModifiers>(&pEditor);
		AssertDouble(0.03, pModifiers->GetBaseParameter(0), 6);

		//Given to a stack, its own between Sculpt's: new modifiers, the same.
		pOther = CSculptBake::MakeEditor();
		pOther->mcModifiers.InsertModifier(iIndex, MakeListedMeshModifier(SculptTestListed("Smooth faces"), 1));
		pModifiers->Give(&pOther);
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS + 2, pOther->mcModifiers.NumModifiers());
		AssertTrue(pModifiers->Same(&pOther));
		AssertTrue(&pOther->mcModifiers.GetModifier(iIndex) != &pEditor->mcModifiers.GetModifier(iIndex));
		AssertTrue(pOther->mcModifiers.IsEnabled(iIndex));
		AssertFalse(pOther->mcModifiers.IsEnabled(iIndex + 1));
		AssertString("CMeshUnwrap", pOther->mcModifiers.GetModifier(iIndex + 2)->ClassName());
		AssertString("CMeshBake", pOther->mcModifiers.GetModifier(iIndex + 3)->ClassName());
		AssertFloat(0.03f, CSculptBake::GetShapeEditor(&pOther)->mfSmallest, 6);
		AssertFalse(CSculptBake::IsDefaultMeshing(&pOther));

		//None, as a file written before they were kept: MakeEditor's meshing.
		pNone->Give(&pOther);
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pOther->mcModifiers.NumModifiers());
		AssertTrue(CSculptBake::IsDefaultMeshing(&pOther));
		AssertTrue(pNone->Same(&pOther));
		AssertFalse(pNone->Same(&pEditor));

		//Read back from a file.
		pModifiers = gcObjects.Malloc<CSculptModifiers>("Modifiers");
		pModifiers->Init(&pEditor);
		AssertTrue(WriteNamedObjectFile(&pModifiers, szFile, true));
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
		pEditor->mcModifiers.InsertModifier(iIndex, OMalloc<CMeshShapeNormals>(Ptr<CShape>()));
		pModifiers = OMalloc<CSculptModifiers>(&pEditor);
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
		pPage = OMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();
		iIndex = CSculptBake::UserModifierIndex(0);
		AssertFalse(pNodes->CanUndo());

		//Added: a step.
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Edge collapse")));
		AssertSize(1, pNodes->GetHistoryIndex());
		AssertTrue(pNodes->Undo());
		AssertInt(0, pModifiers->NumModifiers());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pEditor->mcModifiers.NumModifiers());
		AssertTrue(pPage->IsCoarse());
		AssertTrue(pNodes->Redo());
		AssertInt(1, pModifiers->NumModifiers());
		AssertInt(0, pModifiers->GetSelected());
		AssertString("CMeshEdgeCollapse", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertTrue(&pEditor->mcModifiers.GetModifier(iIndex) == &pModifiers->GetModifier(0));

		//A parameter dragged: one step.
		pModifiers->SetParameter(0, 0.03);
		pModifiers->SetParameter(0, 0.04);
		pModifiers->SetParameter(0, 0.05);
		AssertSize(2, pNodes->GetHistoryIndex());
		AssertTrue(pNodes->Undo());
		AssertDouble(0.01, pModifiers->GetModifier(0)->GetParameterValue(0), 6);
		AssertTrue(pNodes->Redo());
		AssertDouble(0.05, pModifiers->GetModifier(0)->GetParameterValue(0), 6);

		//Show end result isn't a step; turned off is.
		pModifiers->SetShowEndResult(false);
		pModifiers->SetShowEndResult(true);
		AssertSize(2, pNodes->GetHistoryIndex());
		pModifiers->SetModifierEnabled(0, false);
		AssertSize(3, pNodes->GetHistoryIndex());
		AssertTrue(pNodes->Undo());
		AssertTrue(pModifiers->IsModifierEnabled(0));
		AssertTrue(pEditor->mcModifiers.IsEnabled(iIndex));
		AssertTrue(pNodes->Redo());
		AssertFalse(pModifiers->IsModifierEnabled(0));
		pModifiers->SetModifierEnabled(0, true);

		//Settings isn't a step; moved and removed are.
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->PanelChanged();
		AssertSize(4, pNodes->GetHistoryIndex());
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Smooth faces")));
		AssertInt(1, pModifiers->GetSelected());
		AssertTrue(pModifiers->MoveSelected(false));
		AssertString("CMeshSmoothFaces", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertTrue(pNodes->Undo());
		AssertString("CMeshEdgeCollapse", pEditor->mcModifiers.GetModifier(iIndex)->ClassName());
		AssertString("CMeshSmoothFaces", pEditor->mcModifiers.GetModifier(iIndex + 1)->ClassName());
		AssertInt(2, pModifiers->NumModifiers());
		AssertTrue(pNodes->Redo());
		AssertTrue(pModifiers->RemoveSelected());
		AssertInt(1, pModifiers->NumModifiers());
		AssertTrue(pNodes->Undo());
		AssertInt(2, pModifiers->NumModifiers());
		AssertTrue(pNodes->Undo());
		AssertTrue(pNodes->Undo());
		AssertInt(1, pModifiers->NumModifiers());
		AssertDouble(0.05, pModifiers->GetModifier(0)->GetParameterValue(0), 6);
		AssertTrue(pModifiers->IsModifierEnabled(0));

		//Undone past the first: none, and the baked mesh as before any.
		while (pNodes->CanUndo())
		{
			AssertTrue(pNodes->Undo());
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
// starts with them.  A file with no modifiers in it opens with none, as
// does one written before they were kept, which SculptUpgrade brought
// over (a CSculptViewDocument).
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifyFile(void)
{
	char		szFile[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "Mine";
	char		szNone[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "None";
	char		szOlder[] = TEST_SCULPT_MODIFIERS_DIRECTORY _FS_ "OlderSculpt.DRG";
	CFileUtil	cFileUtil;
	CChars		szMessage;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_MODIFIERS_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_MODIFIERS_DIRECTORY));
	AssertTrue(cFileUtil.Copy("Input" _FS_ "OlderSculpt.DRG", szOlder));
	szMessage.Init();
	ObjectsInit();
	AssertInt(SU_Upgraded, SculptUpgradeFile(szOlder, &szMessage));
	ObjectsKill();
	szMessage.Kill();

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>		pFactory;
		Ptr<CWindow>					pWindow;
		Ptr<CFontColours>				pFontColours;
		Ptr<CWindowTheme>				pTheme;
		Ptr<CSculptPage>				pPage;
		Ptr<CModifierStackPanel>		pModifiers;
		Ptr<CMeshEditor>				pEditor;
		Ptr<CSculptDescribedDocument>	pDocument;
		SDialogLook					sLook;
		int32						iIndex;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptModifiersNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();
		iIndex = CSculptBake::UserModifierIndex(0);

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
		AssertFalse(pPage->GetNodes()->CanUndo());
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
		AssertTrue(pPage->GetNodes()->Undo());
		AssertFalse(pModifiers->IsModifierEnabled(1));

		//A file whose document has no modifiers opens with none.
		pDocument = Ptr<CSculptDescribedDocument>(dynamic_cast<CSculptDescribedDocument*>(ReadNamedObjectFile(szFile, SCULPT_DOCUMENT_NAME)));
		AssertTrue(pDocument.IsNotNull());
		AssertTrue(pDocument->mpModifiers.IsNotNull());
		pDocument->mpModifiers = NULL;
		AssertTrue(WriteNamedObjectFile(&pDocument, szNone, true));
		pDocument = NULL;
		AssertTrue(pPage->Open(szNone));
		AssertInt(0, pModifiers->NumModifiers());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pEditor->mcModifiers.NumModifiers());

		//So does one SculptUpgrade brought over.
		AssertTrue(pPage->Open(szFile));
		AssertInt(2, pModifiers->NumModifiers());
		AssertTrue(pPage->Open(szOlder));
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
		pPage = OMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();
		pShapeEditor = CSculptBake::GetShapeEditor(&pEditor);
		pPage->GetPanel()->SetShape(SS_Both);
		pPage->PanelChanged();
		iFaces = pEditor->GetOutput()->NumFaces();
		AssertTrue(CSculptBake::IsDefaultMeshing(&pEditor));

		//The base row shows the four.
		pModifiers->Select(-1);
		AssertInt(-1, pModifiers->GetSelected());
		AssertTrue(pModifiers->GetParameterField(3).IsNotNull());
		AssertTrue(pModifiers->GetParameterField(4).IsNull());

		//A smaller smallest cell: more faces, a step.
		pModifiers->SetParameter(0, 0.025);
		AssertFloat(0.025f, pShapeEditor->mfSmallest, 6);
		AssertSize(1, pNodes->GetHistoryIndex());
		iFiner = pEditor->GetOutput()->NumFaces();
		AssertTrue(iFiner > iFaces);

		//Dragged with it: one step.
		pModifiers->SetParameter(3, 0.004);
		pModifiers->SetParameter(3, 0.003);
		AssertSize(2, pNodes->GetHistoryIndex());
		AssertFloat(0.003f, pShapeEditor->mfCentreTolerance, 6);

		//Undone, then redone.
		AssertTrue(pNodes->Undo());
		AssertTrue(pNodes->Undo());
		pShapeEditor = CSculptBake::GetShapeEditor(&pEditor);
		AssertTrue(CSculptBake::IsDefaultMeshing(&pEditor));
		AssertInt(iFaces, pEditor->GetOutput()->NumFaces());
		AssertDouble(SCULPT_SMALLEST_CELL, pShapeEditor->GetParameterValue(0), 6);
		AssertTrue(pNodes->Redo());
		AssertFloat(0.025f, CSculptBake::GetShapeEditor(&pEditor)->mfSmallest, 6);
		AssertInt(iFiner, pEditor->GetOutput()->NumFaces());

		//Saved, put back and opened.
		AssertTrue(pPage->Save(szFile));
		CSculptBake::DefaultMeshing(&pEditor);
		AssertTrue(pPage->Open(szFile));
		AssertFloat(0.025f, CSculptBake::GetShapeEditor(&pEditor)->mfSmallest, 6);
		AssertFalse(pNodes->CanUndo());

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
//
//////////////////////////////////////////////////////////////////////////
void TestSculptModifiers(void)
{
	BeginTests();

	TestSculptModifiersValues();
	TestSculptPageModifyUndo();
	TestSculptPageModifyFile();
	TestSculptPageModifyMeshing();

	TestStatistics();
}
