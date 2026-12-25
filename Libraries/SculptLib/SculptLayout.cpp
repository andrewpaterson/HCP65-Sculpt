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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "SculptExplorer.h"
#include "SculptPanel.h"
#include "SculptLayout.h"


#define SCULPT_VIEWS_PANE		"Views"
#define SCULPT_RESET_LAYOUT		"View.ResetLayout"


//A panel, as the layout file names it, and its command.
struct SSculptPane
{
	const char*	szID;
	const char*	szTitle;
	const char*	szCommand;
	bool		(CSculptLayout::*fIsShown)(void);
};


//By ESculptPane.
static SSculptPane	gasSculptPanes[SPN_Count] =
{
	{ "SceneExplorer",	"Scene Explorer",	"View.SceneExplorer",	&CSculptLayout::IsPaneShown<SPN_Explorer> },
	{ "Materials",		"Materials",		"View.Materials",		&CSculptLayout::IsPaneShown<SPN_Materials> },
	{ "CommandPanel",	"Command Panel",	"View.CommandPanel",	&CSculptLayout::IsPaneShown<SPN_Command> },
	{ "NodeEditor",		"Node Editor",		"View.NodeEditor",		&CSculptLayout::IsPaneShown<SPN_Nodes> },
};


//////////////////////////////////////////////////////////////////////////
//
// The panels at the sides are added before the node editor's, so that they
// are as tall as the window and it is as wide as the views.  pTurnedFont is
// for the tabs of what is hidden at a side; NULL leaves them upright.
//
//////////////////////////////////////////////////////////////////////////
void CSculptLayout::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CComponent> pViews, Ptr<CComponent> pExplorer, Ptr<CComponent> pMaterials, Ptr<CComponent> pCommand, Ptr<CComponent> pNodes, Ptr<CFont> pTurnedFont)
{
	SDockPlace	sPlace;
	size		i;

	PreInit();

	for (i = 0; i < SPN_Count; i++)
	{
		mabShown[i] = false;
	}
	mcShown.Init();
	mpDock = OTMalloc<CDockManager>(pWindow, pTheme, pTurnedFont);
	sPlace.InWell();
	mpViews = mpDock->AddPane(SCULPT_VIEWS_PANE, "Views", Ptr<CImageCel>(), pViews, DPK_Document, &sPlace);
	sPlace.BesideWell(DS_Left, SCULPT_EXPLORER_WIDTH);
	AddPane(SPN_Explorer, pExplorer, &sPlace);
	sPlace.BesidePane(gasSculptPanes[SPN_Explorer].szID, DS_Bottom, SCULPT_MATERIALS_HEIGHT);
	AddPane(SPN_Materials, pMaterials, &sPlace);
	sPlace.BesideWell(DS_Right, SCULPT_PANEL_WIDTH);
	AddPane(SPN_Command, pCommand, &sPlace);
	sPlace.BesideWell(DS_Bottom, SCULPT_NODES_HEIGHT);
	AddPane(SPN_Nodes, pNodes, &sPlace);
	mpDock->SetListener(this);
	LayoutChanged();

	PostInit();
}


void CSculptLayout::Class(void)
{
	size	i;

	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpDock);
	M_Pointer(mpViews);
	for (i = 0; i < SPN_Count; i++)
	{
		M_Pointer(mapPanes[i]);
		U_Bool(mabShown[i]);
	}
	U_Unknown(CComponentEvent<CSculptLayout>, mcShown);
}


void CSculptLayout::Free(void)
{
	if (mpDock.IsNotNull())
	{
		mpDock->SetListener(NULL);
	}
	mcShown.Kill();
}


void CSculptLayout::AddPane(ESculptPane ePane, Ptr<CComponent> pContent, SDockPlace* psPlace)
{
	mapPanes[ePane] = mpDock->AddPane(gasSculptPanes[ePane].szID, gasSculptPanes[ePane].szTitle, Ptr<CImageCel>(), pContent, DPK_Tool, psPlace);
}


Ptr<CDockArea> CSculptLayout::GetArea(void) { return mpDock->GetArea(); }
Ptr<CDockManager> CSculptLayout::GetDock(void) const { return mpDock; }
Ptr<CDockPane> CSculptLayout::GetPane(ESculptPane ePane) { return mapPanes[ePane]; }
CComponentEvent<CSculptLayout>* CSculptLayout::GetShownEvent(void) { return &mcShown; }


//////////////////////////////////////////////////////////////////////////
//
// A panel that is a tab behind another's, or at the window's edge, is shown.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptLayout::IsShown(ESculptPane ePane) { return mapPanes[ePane]->GetState() != DPS_Hidden; }


//////////////////////////////////////////////////////////////////////////
//
// Where it was when it was hidden, or not anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CSculptLayout::Show(ESculptPane ePane, bool bShown)
{
	if (bShown)
	{
		mpDock->Show(mapPanes[ePane]);
	}
	else if (IsShown(ePane))
	{
		mpDock->Hide(mapPanes[ePane]);
	}
}


void CSculptLayout::Reset(void) { mpDock->ResetLayout(); }


//////////////////////////////////////////////////////////////////////////
//
// Its folder is made if need be.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptLayout::Save(const char* szFile)
{
	CFileUtil	cFileUtil;

	cFileUtil.TouchDir(szFile, true);
	return mpDock->SaveLayout(szFile);
}


bool CSculptLayout::Load(const char* szFile)
{
	CFileUtil	cFileUtil;

	return cFileUtil.Exists(szFile) && mpDock->LoadLayout(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A command to show and hide each panel, and Reset Layout.  None has a key.
//
//////////////////////////////////////////////////////////////////////////
void CSculptLayout::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>	pCommand;
	size			i;

	for (i = 0; i < SPN_Count; i++)
	{
		pCommand = pCommands->Add(gasSculptPanes[i].szCommand, gasSculptPanes[i].szTitle, NULL, Ptr<CImageCel>(), this, &CSculptLayout::PaneCommand);
		pCommand->SetCheckedCheck(this, gasSculptPanes[i].fIsShown);
	}
	pCommands->Add(SCULPT_RESET_LAYOUT, "Reset Layout", NULL, Ptr<CImageCel>(), this, &CSculptLayout::Reset);
}


void CSculptLayout::AddItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands)
{
	size	i;

	for (i = 0; i < SPN_Count; i++)
	{
		pMenu->AddItem(pCommands->Find(gasSculptPanes[i].szCommand));
	}
	pMenu->AddItem(pCommands->Find(SCULPT_RESET_LAYOUT));
}


void CSculptLayout::PaneCommand(CCommand* pcCommand)
{
	size	i;

	for (i = 0; i < SPN_Count; i++)
	{
		if (StringCompare(pcCommand->GetName(), gasSculptPanes[i].szCommand) == 0)
		{
			Show((ESculptPane)i, !IsShown((ESculptPane)i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only the views' is a document, and they're always there.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptLayout::PaneClosing(CDockPane* pcPane) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// The group the views are in may be another now.  It has no tab, as they're
// the only document, and so nothing to drag them out by.
//
//////////////////////////////////////////////////////////////////////////
void CSculptLayout::LayoutChanged(void)
{
	bool	bShown;
	bool	bNew;
	size	i;

	if (mpViews->GetGroup().IsNotNull())
	{
		mpViews->GetGroup()->GetTabs()->SetHideSingleTab(true);
	}
	bNew = false;
	for (i = 0; i < SPN_Count; i++)
	{
		bShown = IsShown((ESculptPane)i);
		bNew |= bShown && !mabShown[i];
		mabShown[i] = bShown;
	}
	if (bNew)
	{
		mcShown.Call(this);
	}
}

