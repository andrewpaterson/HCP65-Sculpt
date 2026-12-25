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
#include <string.h>
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptExplorer.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


static bool TestSculptExplorerNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// A box of szName hung from pParent, x along.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptExplorerBox(Ptr<CSculptPage> pPage, const char* szName, Ptr<CSculptInstance> pParent, float32 x)
{
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	SFloat32Vec3			sPosition;

	pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
	pInstance = pPage->AddObject(szName, pObject, pParent);
	sPosition.Init(x, 0, 0);
	pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree as text, once what's posted has run and it's laid out: each
// node a level in for each it's deep, H if it's hidden, F if it's frozen
// and * if it's selected.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptExplorerIs(Ptr<CWindow> pWindow, Ptr<CSculptPage> pPage, const char* szExpected)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szTree;
	int32				i;
	int32				j;

	pWindow->RunPosted();
	pWindow->Layout();
	pTree = pPage->GetExplorer()->GetTree();
	szTree.Init();
	for (i = 0; i < pTree->NumNodes(); i++)
	{
		for (j = 0; j < pTree->GetNodeDepth(i); j++)
		{
			szTree.Append(">");
		}
		pTree->GetNodeText(i, &szTree);
		szTree.Append(pTree->IsCellChecked(i, SCULPT_EXPLORER_HIDE_COLUMN) ? "H" : "");
		szTree.Append(pTree->IsCellChecked(i, SCULPT_EXPLORER_FREEZE_COLUMN) ? "F" : "");
		szTree.Append(pTree->IsNodeSelected(i) ? "*" : "");
		szTree.Append(" ");
	}
	AssertString(szExpected, szTree.Text());
	szTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer at x across the row of pObject, or under the last row.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptExplorerPoint(Ptr<CWindow> pWindow, Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject, int32 x)
{
	Ptr<CTreeContainer>	pTree;
	int32				iRow;
	int32				iTop;
	int32				iHeight;

	pTree = pPage->GetExplorer()->GetTree();
	iRow = pObject.IsNull() ? pTree->NumRows() : pTree->FindNodeRow(pPage->GetExplorer()->FindNode(pObject));
	AssertTrue(pTree->GetRowBounds(0, &iTop, &iHeight));
	pWindow->PointerMoved(pTree->GetPosition().x + x, iTop + iRow * iHeight + iHeight / 2);
}


static void TestSculptExplorerClick(Ptr<CWindow> pWindow, Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pObject, int32 x)
{
	TestSculptExplorerPoint(pWindow, pPage, pObject, x);
	pWindow->InputCommand(CIC_ActivateComponent, true);
	pWindow->InputCommand(CIC_ExecuteComponent, true);
}


static void TestSculptExplorerDrag(Ptr<CWindow> pWindow, Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pFrom, Ptr<CSculptInstance> pTo)
{
	TestSculptExplorerPoint(pWindow, pPage, pFrom, 80);
	pWindow->InputCommand(CIC_ActivateComponent, true);
	TestSculptExplorerPoint(pWindow, pPage, pTo, 80);
	pWindow->InputCommand(CIC_ExecuteComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The tree is the scene's: three deep, a child before its parent there
// too, and each change of the scene's shown.  A row selected is the
// page's selection and the other way about.  Hidden it takes no room, and
// is as the scene is when it's shown again.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExplorerTree(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptExplorer>		pExplorer;
		Ptr<CTreeContainer>			pTree;
		SDialogLook					sLook;
		Ptr<CSculptInstance>		pTable;
		Ptr<CSculptInstance>		pLeg;
		Ptr<CSculptInstance>		pFoot;
		Ptr<CSculptInstance>		pLamp;
		int32						iWidth;

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptExplorerNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pExplorer = pPage->GetExplorer();
		pTree = pExplorer->GetTree();
		AssertFalse(pPage->GetLayout()->IsShown(SPN_Explorer));
		pWindow->Layout();
		iWidth = pPage->GetViews()->GetActualSize().x;
		SculptTestShowScene(pPage, true);
		pWindow->Layout();
		AssertTrue(pPage->GetLayout()->IsShown(SPN_Explorer));
		AssertInt(iWidth - SCULPT_EXPLORER_WIDTH - pTheme->GetMetric(TM_DockSashSize), pPage->GetViews()->GetActualSize().x);
		AssertTrue(pExplorer->GetPosition().x < pPage->GetViews()->GetPosition().x);
		AssertTrue(pExplorer->GetPosition().y > pPage->GetViews()->GetPosition().y);  //Under its panel's title.
		AssertTrue(pPage->GetStatusBar()->GetPosition().y >= pExplorer->GetPosition().y + pExplorer->GetActualSize().y);
		TestSculptExplorerIs(pWindow, pPage, "");

		pFoot = TestSculptExplorerBox(pPage, "Foot", Ptr<CSculptInstance>(), 0);
		pTable = TestSculptExplorerBox(pPage, "Table", Ptr<CSculptInstance>(), 1);
		pLeg = TestSculptExplorerBox(pPage, "Leg", pTable, 2);
		pLamp = TestSculptExplorerBox(pPage, "Lamp", Ptr<CSculptInstance>(), 3);
		AssertTrue(pPage->Link(pFoot, pLeg));
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp ");
		AssertTrue(pExplorer->GetObjectAt(2) == pFoot);
		AssertInt(3, pExplorer->FindNode(pLamp));

		//SCULPT_EXPLORER_PICTURE=file saves the window as it now is, to look at.
		if (getenv("SCULPT_EXPLORER_PICTURE") != NULL)
		{
			pPage->SetCurrent(pLeg);
			pPage->SetObjectFlags(pLamp, false, true, true, true);
			pWindow->RunPosted();
			pWindow->Show();
			SavePNG(pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_EXPLORER_PICTURE"));
			AssertTrue(pPage->Undo());
			pPage->SelectNone();
		}

		//From the view, and from the rows.
		pPage->SetCurrent(pFoot);
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot* Lamp ");
		TestSculptExplorerClick(pWindow, pPage, pLamp, 80);
		AssertSize(1, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->GetCurrent() == pLamp);
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp* ");
		pTree->ToggleRow(0);
		AssertSize(2, pPage->GetSelection()->NumObjects());
		AssertTrue(pPage->GetCurrent() == pTable);
		TestSculptExplorerIs(pWindow, pPage, "Table* >Leg >>Foot Lamp* ");
		AssertTrue(pPage->Undo(true));
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp* ");
		pPage->SelectAll();
		TestSculptExplorerIs(pWindow, pPage, "Table* >Leg* >>Foot* Lamp* ");

		//A node closed stays closed when the tree's made again, and what's in it stays selected.
		pTree->SetExpanded(1, false);
		AssertSize(4, pPage->GetSelection()->NumObjects());
		pPage->Rename(pLamp, "Light");
		TestSculptExplorerIs(pWindow, pPage, "Table* >Leg* >>Foot* Light* ");
		AssertTrue(pTree->IsExpanded(0));
		AssertFalse(pTree->IsExpanded(1));
		AssertInt(3, pTree->NumRows());
		pTree->SetExpanded(1, true);
		TestSculptExplorerIs(pWindow, pPage, "Table* >Leg* >>Foot* Light* ");

		//Not shown, it keeps up once it is.
		SculptTestShowScene(pPage, false);
		pWindow->Layout();
		AssertInt(iWidth, pPage->GetViews()->GetActualSize().x);
		pPage->SetCurrent(pLamp);
		pPage->DeleteCommand();
		pWindow->RunPosted();
		AssertInt(4, pTree->NumNodes());
		SculptTestShowScene(pPage, true);
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot ");

		//Deleted from here, the child to the world; and another scene.
		TestSculptExplorerClick(pWindow, pPage, pLeg, 80);
		pWindow->InputCommand(CIC_Delete, true);
		TestSculptExplorerIs(pWindow, pPage, "Foot Table ");
		pPage->NewScene();
		TestSculptExplorerIs(pWindow, pPage, "");

		pTable = NULL;
		pLeg = NULL;
		pFoot = NULL;
		pLamp = NULL;
		pTree = NULL;
		pExplorer = NULL;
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
// What's done in the tree is a step: a name typed, a tick, which is every
// selected one's if it's on one of them, and rows dragged, which keeps
// each where it is in the world and refuses a ring.  Each is undone.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExplorerSteps(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptExplorer>		pExplorer;
		Ptr<CTreeContainer>			pTree;
		SDialogLook					sLook;
		Ptr<CSculptInstance>		pTable;
		Ptr<CSculptInstance>		pLeg;
		Ptr<CSculptInstance>		pFoot;
		Ptr<CSculptInstance>		pLamp;
		Ptr<CTreeTable>				pTable2;
		size						uiSteps;

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptExplorerNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pExplorer = pPage->GetExplorer();
		pTree = pExplorer->GetTree();
		pTable2 = pExplorer->GetTable();
		SculptTestShowScene(pPage, true);
		pTable = TestSculptExplorerBox(pPage, "Table", Ptr<CSculptInstance>(), 1);
		pLeg = TestSculptExplorerBox(pPage, "Leg", pTable, 2);
		pFoot = TestSculptExplorerBox(pPage, "Foot", pLeg, 3);
		pLamp = TestSculptExplorerBox(pPage, "Lamp", Ptr<CSculptInstance>(), 4);
		pPage->SelectNone();
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp ");

		//A name.  One of no letters isn't taken.
		TestSculptExplorerClick(pWindow, pPage, pLamp, 80);
		uiSteps = pPage->GetHistory()->NumDone();
		pWindow->InputCommand(CIC_Enter, true);
		AssertTrue(pTable2->IsEditing());
		pTable2->GetEditField()->SetText("Light");
		AssertTrue(pTable2->EndEdit(true));
		AssertString("Light", pLamp->mszName.Text());
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Light* ");
		AssertTrue(pTable2->BeginEdit(3, 0));
		pTable2->GetEditField()->SetText("");
		AssertTrue(pTable2->EndEdit(true));
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Light* ");
		AssertTrue(pPage->Undo());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp* ");

		//A tick on one that isn't selected is its alone; one that is, all of theirs, and then they aren't selected.
		TestSculptExplorerClick(pWindow, pPage, pLeg, SCULPT_EXPLORER_NAME_WIDTH + 12);
		AssertString("Hide", pPage->GetHistory()->GetUndoName());
		AssertTrue(pLeg->mbHidden);
		TestSculptExplorerIs(pWindow, pPage, "Table >LegH >>Foot Lamp* ");
		TestSculptExplorerClick(pWindow, pPage, pLeg, 80);
		TestSculptExplorerIs(pWindow, pPage, "Table >LegH >>Foot Lamp ");  //A hidden one can't be selected.
		TestSculptExplorerClick(pWindow, pPage, pLeg, SCULPT_EXPLORER_NAME_WIDTH + 12);
		AssertString("Unhide", pPage->GetHistory()->GetUndoName());
		AssertFalse(pLeg->mbHidden);
		TestSculptExplorerClick(pWindow, pPage, pFoot, 80);
		pTree->ToggleRow(3);
		uiSteps = pPage->GetHistory()->NumDone();
		TestSculptExplorerClick(pWindow, pPage, pFoot, SCULPT_EXPLORER_NAME_WIDTH + SCULPT_EXPLORER_HIDE_WIDTH + 12);
		AssertString("Freeze", pPage->GetHistory()->GetUndoName());
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>FootF LampF ");
		AssertTrue(pPage->Undo());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot* Lamp* ");

		//The menu's commands.
		pPage->FreezeCommand();
		pPage->SetCurrent(pTable);
		pPage->HideCommand();
		TestSculptExplorerIs(pWindow, pPage, "TableH >Leg >>FootF LampF ");
		pPage->UnhideAllCommand();
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>FootF LampF ");
		pPage->UnfreezeAllCommand();
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp ");
		uiSteps = pPage->GetHistory()->NumDone();
		pPage->UnfreezeAllCommand();
		AssertSize(uiSteps, pPage->GetHistory()->NumDone());

		//Dragged onto another it's that one's, where it was in the world; under the last it's the world's.
		TestSculptExplorerDrag(pWindow, pPage, pLamp, pTable);
		AssertString("Link", pPage->GetHistory()->GetUndoName());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot >Lamp* ");
		AssertFloat(3, pLamp->msPosition.x, 4);
		TestSculptExplorerDrag(pWindow, pPage, pLeg, Ptr<CSculptInstance>());
		AssertString("Unlink", pPage->GetHistory()->GetUndoName());
		TestSculptExplorerIs(pWindow, pPage, "Table >Lamp Leg* >Foot ");
		AssertFloat(3, pLeg->msPosition.x, 4);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->Undo());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg >>Foot Lamp* ");
		AssertFloat(4, pLamp->msPosition.x, 4);

		//A ring's refused.
		pPage->SetCurrent(pTable);
		uiSteps = pPage->GetHistory()->NumDone();
		TestSculptExplorerDrag(pWindow, pPage, pTable, pFoot);
		AssertSize(uiSteps, pPage->GetHistory()->NumDone());
		TestSculptExplorerIs(pWindow, pPage, "Table* >Leg >>Foot Lamp ");

		//Several at once: the leg stays with its foot.
		TestSculptExplorerClick(pWindow, pPage, pLeg, 80);
		pTree->ToggleRow(2);
		uiSteps = pPage->GetHistory()->NumDone();
		TestSculptExplorerDrag(pWindow, pPage, pLeg, pLamp);
		AssertSize(uiSteps + 1, pPage->GetHistory()->NumDone());
		TestSculptExplorerIs(pWindow, pPage, "Table Lamp >Leg* >>Foot* ");
		AssertTrue(pPage->Undo());
		TestSculptExplorerIs(pWindow, pPage, "Table >Leg* >>Foot* Lamp ");

		pTable2 = NULL;
		pTable = NULL;
		pLeg = NULL;
		pFoot = NULL;
		pLamp = NULL;
		pTree = NULL;
		pExplorer = NULL;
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
// A thousand objects, ten to a parent: the tree has them all, and rows only
// for those in view.  SCULPT_EXPLORER_REPORT prints how long it takes to be
// made again, to show the selection of all of them, and to be laid out.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptExplorerMany(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptExplorer>		pExplorer;
		Ptr<CTreeContainer>			pTree;
		SDialogLook					sLook;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptInstance>		pParent;
		Ptr<CSculptInstance>		pInstance;
		CTimer						cTimer;
		float64						fMade;
		float64						fSelected;
		float64						fLaidOut;
		int32						i;

		pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptExplorerNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pExplorer = pPage->GetExplorer();
		pTree = pExplorer->GetTree();
		pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		for (i = 0; i < 1000; i++)
		{
			pInstance = pPage->AddObject(NULL, pObject, (i % 10 == 0) ? Ptr<CSculptInstance>() : pParent);
			if (i % 10 == 0)
			{
				pParent = pInstance;
			}
		}
		pPage->SelectNone();
		SculptTestShowScene(pPage, true);
		pWindow->CancelPosted(&pExplorer);
		pWindow->Layout();
		cTimer.Init();
		pExplorer->Refresh();
		cTimer.Update();
		fMade = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		pWindow->Layout();
		cTimer.Update();
		fLaidOut = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		pPage->SelectAll();
		pExplorer->Refresh();
		cTimer.Update();
		fSelected = cTimer.GetUpdateTimeInSeconds() * 1000.0;
		AssertInt(1000, pTree->NumNodes());
		AssertInt(1000, pTree->NumRows());
		AssertInt(1000, pTree->NumSelected());
		AssertTrue(pTree->NumRowComponents() < 60);
		AssertInt(100, pExplorer->FindNode(pPage->GetScene()->GetObjectAt(100)));
		if (getenv("SCULPT_EXPLORER_REPORT") != NULL)
		{
			printf("1000 objects: tree made %.2f ms, laid out %.2f ms, all selected %.2f ms\n", fMade, fLaidOut, fSelected);
		}
		cTimer.Kill();

		pObject = NULL;
		pParent = NULL;
		pInstance = NULL;
		pTree = NULL;
		pExplorer = NULL;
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
void TestSculptExplorer(void)
{
	BeginTests();

	TestSculptExplorerTree();
	TestSculptExplorerSteps();
	TestSculptExplorerMany();

	TestStatistics();
}

