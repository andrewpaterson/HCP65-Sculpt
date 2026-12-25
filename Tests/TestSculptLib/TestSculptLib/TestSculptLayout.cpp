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
#include "BaseLib/FileUtil.h"
#include "SculptLib/SculptLayout.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestStack.h"
#include "WindowLib/DockFloatingWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_LAYOUT_FOLDER	"Output" _FS_ "TestSculptLayout"
#define TEST_SCULPT_LAYOUT_FILE		TEST_SCULPT_LAYOUT_FOLDER _FS_ "User" _FS_ "Layout.xml"


//////////////////////////////////////////////////////////////////////////
//
// Where a panel is in the window.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptLayoutBounds(STestSculptStack* ps, ESculptPane ePane, CInt32Rect* pcDest)
{
	ps->pWindow->Layout();
	ps->pPage->GetLayout()->GetPane(ePane)->GetGroup()->GetActualBounds(pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The panels start about the views: the Scene Explorer over the materials at
// the left and the command panel at the right, as tall as the window, and the
// node editor under the views and as wide.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptLayoutPlaces(STestSculptStack* ps)
{
	CInt32Rect	acBounds[SPN_Count];
	CInt32Rect	cViews;
	int32		iSash;
	size		i;

	for (i = 0; i < SPN_Count; i++)
	{
		AssertTrue(ps->pPage->GetLayout()->IsShown((ESculptPane)i));
		AssertInt(DPS_Docked, ps->pPage->GetLayout()->GetPane((ESculptPane)i)->GetState());
		TestSculptLayoutBounds(ps, (ESculptPane)i, &acBounds[i]);
	}
	ps->pPage->GetViews()->GetActualBounds(&cViews);
	iSash = ps->pTheme->GetMetric(TM_DockSashSize);
	AssertInt(SCULPT_EXPLORER_WIDTH, acBounds[SPN_Explorer].GetWidth());
	AssertInt(SCULPT_EXPLORER_WIDTH, acBounds[SPN_Materials].GetWidth());
	AssertInt(SCULPT_MATERIALS_HEIGHT, acBounds[SPN_Materials].GetHeight());
	AssertInt(SCULPT_PANEL_WIDTH, acBounds[SPN_Command].GetWidth());
	AssertInt(SCULPT_NODES_HEIGHT, acBounds[SPN_Nodes].GetHeight());
	AssertInt(acBounds[SPN_Explorer].GetTop() + acBounds[SPN_Explorer].GetHeight() + iSash, acBounds[SPN_Materials].GetTop());
	AssertInt(acBounds[SPN_Materials].GetTop() + acBounds[SPN_Materials].GetHeight(), acBounds[SPN_Command].GetTop() + acBounds[SPN_Command].GetHeight());
	AssertInt(acBounds[SPN_Explorer].GetTop(), acBounds[SPN_Command].GetTop());

	//The views are the whole of the middle: there's no tab over them.
	AssertInt(acBounds[SPN_Explorer].GetTop(), cViews.GetTop());
	AssertInt(acBounds[SPN_Explorer].GetLeft() + SCULPT_EXPLORER_WIDTH + iSash, cViews.GetLeft());
	AssertInt(acBounds[SPN_Command].GetLeft() - iSash, cViews.GetLeft() + cViews.GetWidth());
	AssertInt(cViews.GetTop() + cViews.GetHeight() + iSash, acBounds[SPN_Nodes].GetTop());
	AssertInt(cViews.GetLeft(), acBounds[SPN_Nodes].GetLeft());
	AssertInt(cViews.GetWidth(), acBounds[SPN_Nodes].GetWidth());
}


//////////////////////////////////////////////////////////////////////////
//
// Each panel's command hides it and shows it where it was, and Reset Layout
// puts them all back.  The views can't be closed.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptLayoutPanels(void)
{
	const char*			aszCommands[SPN_Count] = { "View.SceneExplorer", "View.Materials", "View.CommandPanel", "View.NodeEditor" };
	STestSculptStack	s;
	Ptr<CSculptLayout>	pLayout;
	CInt32Rect			cBefore;
	CInt32Rect			cAfter;
	int32				iViews;
	size				i;

	ObjectsInit();
	s.Init();
	pLayout = s.pPage->GetLayout();
	TestSculptLayoutPlaces(&s);
	for (i = 0; i < SPN_Count; i++)
	{
		TestSculptLayoutBounds(&s, (ESculptPane)i, &cBefore);
		iViews = s.pPage->GetViews()->GetActualSize().x * s.pPage->GetViews()->GetActualSize().y;
		AssertTrue(s.pCommands->Find(aszCommands[i])->IsChecked());
		AssertTrue(s.pCommands->Run(aszCommands[i]));
		AssertFalse(pLayout->IsShown((ESculptPane)i));
		AssertFalse(s.pCommands->Find(aszCommands[i])->IsChecked());
		s.pWindow->Layout();
		AssertBool((ESculptPane)i == SPN_Command || (ESculptPane)i == SPN_Nodes, s.pPage->GetViews()->GetActualSize().x * s.pPage->GetViews()->GetActualSize().y > iViews);
		AssertTrue(s.pCommands->Run(aszCommands[i]));
		TestSculptLayoutBounds(&s, (ESculptPane)i, &cAfter);
		AssertInt(cBefore.GetLeft(), cAfter.GetLeft());
		AssertInt(cBefore.GetTop(), cAfter.GetTop());
		AssertInt(cBefore.GetWidth(), cAfter.GetWidth());
		AssertInt(cBefore.GetHeight(), cAfter.GetHeight());
	}

	pLayout->GetDock()->Float(pLayout->GetPane(SPN_Nodes));
	pLayout->GetDock()->AutoHide(pLayout->GetPane(SPN_Command));
	pLayout->Show(SPN_Explorer, false);
	AssertTrue(pLayout->IsShown(SPN_Nodes));
	AssertTrue(pLayout->IsShown(SPN_Command));
	AssertTrue(s.pCommands->Run("View.ResetLayout"));
	TestSculptLayoutPlaces(&s);

	pLayout->GetDock()->CloseActiveDocument();
	AssertFalse(pLayout->GetDock()->Close(pLayout->GetDock()->GetPane("Views")));
	TestSculptLayoutPlaces(&s);

	pLayout = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The layout file: made with its folder, read back, and one that isn't there
// or isn't a layout leaves the panels as they are.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptLayoutFile(void)
{
	STestSculptStack	s;
	Ptr<CSculptLayout>	pLayout;
	CFileUtil			cFileUtil;
	CInt32Rect			cRectangle;
	CInt32Rect			cViews;
	FILE*				pFile;

	cFileUtil.RemoveDir(TEST_SCULPT_LAYOUT_FOLDER);
	ObjectsInit();
	s.Init();
	pLayout = s.pPage->GetLayout();
	AssertFalse(pLayout->Load(TEST_SCULPT_LAYOUT_FILE));
	pLayout->Show(SPN_Materials, false);
	cRectangle.Init(40, 60, 440, 560);
	pLayout->GetDock()->Float(pLayout->GetPane(SPN_Command), &cRectangle);
	AssertTrue(pLayout->Save(TEST_SCULPT_LAYOUT_FILE));

	pLayout->Reset();
	TestSculptLayoutPlaces(&s);
	AssertTrue(pLayout->Load(TEST_SCULPT_LAYOUT_FILE));
	AssertFalse(pLayout->IsShown(SPN_Materials));
	AssertTrue(pLayout->IsShown(SPN_Explorer));
	AssertInt(DPS_Docked, pLayout->GetPane(SPN_Nodes)->GetState());
	AssertInt(DPS_Floating, pLayout->GetPane(SPN_Command)->GetState());
	AssertSize(1, pLayout->GetDock()->NumFloating());
	pLayout->GetDock()->GetFloating(0)->GetRectangle(&cRectangle);
	AssertInt(40, cRectangle.GetLeft());
	AssertInt(400, cRectangle.GetWidth());

	//The views' group is another now, with no tab either.
	TestSculptLayoutBounds(&s, SPN_Explorer, &cRectangle);
	s.pPage->GetViews()->GetActualBounds(&cViews);
	AssertInt(cRectangle.GetTop(), cViews.GetTop());

	pFile = fopen(TEST_SCULPT_LAYOUT_FILE, "wb");
	fputs("not XML at all", pFile);
	fclose(pFile);
	AssertFalse(pLayout->Load(TEST_SCULPT_LAYOUT_FILE));
	AssertInt(DPS_Floating, pLayout->GetPane(SPN_Command)->GetState());
	AssertFalse(pLayout->IsShown(SPN_Materials));

	pLayout = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_LAYOUT_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
// Floated, a panel goes on as it did: what is made for it, or put in it,
// is in its window, and the materials' rows follow the scene.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptLayoutFloated(void)
{
	STestSculptStack		s;
	Ptr<CSculptLayout>		pLayout;
	Ptr<CWindow>			pCommand;
	Ptr<CWindow>			pNodes;
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptInstance>	pBox;
	Ptr<CNodeEditor>		pEditor;
	size					i;

	ObjectsInit();
	s.Init();
	pLayout = s.pPage->GetLayout();
	pLayout->GetDock()->Float(pLayout->GetPane(SPN_Command));
	pLayout->GetDock()->Float(pLayout->GetPane(SPN_Nodes));
	pLayout->GetDock()->Float(pLayout->GetPane(SPN_Materials));
	pCommand = s.pPage->GetTabs()->GetWindow();
	pEditor = s.pPage->GetNodes()->GetEditor();
	pNodes = pEditor->GetWindow();
	AssertTrue(pCommand != s.pWindow);
	AssertTrue(pNodes != s.pWindow);
	AssertTrue(pNodes != pCommand);

	//Two that share: Make Unique's row is put in the Modify tab.
	pMaterial = s.pPage->NewMaterial((size)0);
	pBox = s.Add(SP_Box, pMaterial);
	AssertFalse(s.pPage->GetModifyPanel()->IsUniqueShown());
	s.pPage->AddObject("Second", pBox->mpObject, Ptr<CSculptInstance>());
	s.pPage->SetCurrent(pBox);
	AssertTrue(s.pPage->GetModifyPanel()->IsUniqueShown());
	AssertTrue(s.pPage->GetModifyPanel()->GetUniqueButton()->GetWindow() == pCommand);
	AssertTrue(s.pPage->GetModifyPanel()->GetStack()->GetWindow() == pCommand);

	//The material's nodes, made since.
	AssertTrue(pEditor->NumNodes() > 1);
	for (i = 0; i < pEditor->NumNodes(); i++)
	{
		AssertTrue(pEditor->GetNode(i)->GetWindow() == pNodes);
		AssertTrue((pEditor->GetNode(i)->NumComponents() == 0) || (pEditor->GetNode(i)->GetComponent(0)->GetWindow() == pNodes));
	}
	s.pPage->GetMaterialList()->GetWindow()->RunPosted();
	AssertInt(1, s.pPage->GetMaterialList()->GetTree()->NumNodes());

	AssertTrue(s.pPage->Undo());
	pLayout->Reset();
	TestSculptLayoutPlaces(&s);
	AssertTrue(s.pPage->GetTabs()->GetWindow() == s.pWindow);
	AssertTrue(pEditor->GetNode(0)->GetWindow() == s.pWindow);

	pEditor = NULL;
	pNodes = NULL;
	pCommand = NULL;
	pBox = NULL;
	pMaterial = NULL;
	pLayout = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptLayout(void)
{
	BeginTests();
	TestSculptLayoutPanels();
	TestSculptLayoutFile();
	TestSculptLayoutFloated();
	TestStatistics();
}

