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
#include "StandardLib/Objects.h"
#include "SculptLib/SculptToolbar.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


//The toolbar's buttons, in their order.
enum ETestSculptToolbar
{
	TST_Undo,
	TST_Redo,
	TST_Select,
	TST_Move,
	TST_Rotate,
	TST_Scale,

	TST_Count,
};


//////////////////////////////////////////////////////////////////////////
//
// The tool in hand's button is on, and only it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptToolbarTool(Ptr<CSculptToolbar> pToolbar, int32 iButton)
{
	int32	i;

	pToolbar->ShowState();
	for (i = TST_Select; i < TST_Count; i++)
	{
		AssertBool(i == iButton, pToolbar->GetCommandButton(i)->IsHighlighted());
		AssertFalse(pToolbar->IsShownDisabled(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each button runs its command, shows when it's on, and is greyed when it
// can't be used.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptToolbarButtons(void)
{
	STestSculptStack		s;
	Ptr<CSculptToolbar>		pToolbar;
	int32					i;

	ObjectsInit();
	s.Init();
	pToolbar = OTMalloc<CSculptToolbar>(s.pWindow, &s.sLook, s.pCommands, &s.pPage);
	AssertSize(TST_Count, pToolbar->NumCommandButtons());
	for (i = 0; i < TST_Count; i++)
	{
		AssertTrue(pToolbar->GetCommandButton(i)->GetCommand()->GetIcon().IsNotNull());
	}

	TestSculptToolbarTool(pToolbar, TST_Select);
	for (i = TST_Scale; i >= TST_Select; i--)
	{
		pToolbar->GetCommandButton(i)->Click();
		TestSculptToolbarTool(pToolbar, i);
	}
	s.pPage->RotateCommand();
	TestSculptToolbarTool(pToolbar, TST_Rotate);

	AssertTrue(pToolbar->IsShownDisabled(TST_Undo));
	AssertTrue(pToolbar->IsShownDisabled(TST_Redo));
	s.Add(SP_Box, Ptr<CSculptMaterial>());
	AssertSize(1, s.pPage->GetScene()->NumObjects());
	pToolbar->ShowState();
	AssertFalse(pToolbar->IsShownDisabled(TST_Undo));
	AssertTrue(pToolbar->IsShownDisabled(TST_Redo));
	pToolbar->GetCommandButton(TST_Undo)->Click();
	AssertSize(0, s.pPage->GetScene()->NumObjects());
	pToolbar->ShowState();
	AssertTrue(pToolbar->IsShownDisabled(TST_Undo));
	AssertFalse(pToolbar->IsShownDisabled(TST_Redo));
	pToolbar->GetCommandButton(TST_Redo)->Click();
	AssertSize(1, s.pPage->GetScene()->NumObjects());

	pToolbar = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The axes are one for all; the centre is one's for one object and another's
// for several.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptToolbarLists(void)
{
	STestSculptStack		s;
	Ptr<CSculptToolbar>		pToolbar;
	Ptr<CSculptInstance>	pFirst;

	ObjectsInit();
	s.Init();
	pToolbar = OTMalloc<CSculptToolbar>(s.pWindow, &s.sLook, s.pCommands, &s.pPage);
	pFirst = s.Add(SP_Box, Ptr<CSculptMaterial>());
	s.Add(SP_Box, Ptr<CSculptMaterial>());
	pToolbar->ShowState();
	AssertInt(SA_World, pToolbar->GetAxes()->GetSelected());
	AssertInt(SC_Pivot, pToolbar->GetCentre()->GetSelected());

	s.pPage->SelectAll();
	pToolbar->ShowState();
	AssertInt(SC_Selection, pToolbar->GetCentre()->GetSelected());
	pToolbar->GetCentre()->Select(SC_Pivot);
	pToolbar->CentreChosen();
	AssertInt(SC_Pivot, s.pPage->GetTransformCentre());

	s.pPage->SetCurrent(pFirst);
	pToolbar->GetCentre()->Select(SC_Selection);
	pToolbar->CentreChosen();
	AssertInt(SC_Selection, s.pPage->GetTransformCentre());
	s.pPage->SelectAll();
	AssertInt(SC_Pivot, s.pPage->GetTransformCentre());

	pToolbar->GetAxes()->Select(SA_Local);
	pToolbar->AxesChosen();
	AssertInt(SA_Local, s.pPage->GetTransformAxes());
	s.pPage->SetTransformAxes(SA_World);
	pToolbar->ShowState();
	AssertInt(SA_World, pToolbar->GetAxes()->GetSelected());

	pFirst = NULL;
	pToolbar = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolbar(void)
{
	BeginTests();
	TestSculptToolbarButtons();
	TestSculptToolbarLists();
	TestStatistics();
}

