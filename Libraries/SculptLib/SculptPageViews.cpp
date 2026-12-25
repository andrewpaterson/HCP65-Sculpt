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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "RenderLib/CookedMesh.h"
#include "SculptPage.h"

//CSculptPage's functions for its views: what of the materials they show, the colours of the objects' edges, and keeping how each
//of them is in the scene.


#define SCULPT_SELECTED_EDGES	0xFFFFFFFF	//0xAARRGGBB.


//Showing one thing of the materials, a command of the views' menus.
struct SSculptShowCommand
{
	const char*	szName;
	const char*	szCaption;
	ESculptShow	eShow;
	bool		(CSculptPage::*fIsShown)(void);
};


static SSculptShowCommand	gasSculptShowCommands[] =
{
	{ "Show.Baked",		"Baked",		SSH_Baked,		&CSculptPage::IsShow<SSH_Baked> },
	{ "Show.Colour",	"Colour",		SSH_Colour,		&CSculptPage::IsShow<SSH_Colour> },
	{ "Show.Height",	"Height",		SSH_Height,		&CSculptPage::IsShow<SSH_Height> },
	{ "Show.Shine",		"Shine",		SSH_Shine,		&CSculptPage::IsShow<SSH_Shine> },
	{ "Show.Gloss",		"Gloss",		SSH_Gloss,		&CSculptPage::IsShow<SSH_Gloss> },
	{ "Show.Glow",		"Glow",			SSH_Glow,		&CSculptPage::IsShow<SSH_Glow> },
	{ "Show.LitBumps",	"Lit Bumps",	SSH_LitBumps,	&CSculptPage::IsShow<SSH_LitBumps> },
	{ "Show.Normals",	"Normals",		SSH_Normals,	&CSculptPage::IsShow<SSH_Normals> },
};


//////////////////////////////////////////////////////////////////////////
//
// The page's views are as the scene has them, with bPlace where it has
// them too.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowViews(bool bPlace)
{
	Ptr<CSculptView>	pView;
	size				i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pView = mpScene->mpViews->Get(i);
		mpViews->GetView(i)->GetDraw()->SetGridShown(pView->mbGrid);
		mpViews->GetView(i)->GetDraw()->SetShading((ERenderShading)pView->miShading);
		mpViews->GetView(i)->GetDraw()->SetEdgesShown(pView->mbEdges);
		if (bPlace)
		{
			mpViews->GetView(i)->GetDraw()->SetView(&pView->msView);
		}
	}
	mpViews->SetActive((size)mpScene->miActiveView);
	mpViews->SetOne(mpScene->mbOneView);
}


//////////////////////////////////////////////////////////////////////////
//
// The scene's views are as the page has them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepViews(void)
{
	Ptr<CSculptView>	pView;
	size				i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pView = mpScene->mpViews->Get(i);
		pView->msView = mpViews->GetView(i)->GetDraw()->GetView();
		pView->mbGrid = mpViews->GetView(i)->GetDraw()->IsGridShown();
		pView->miShading = mpViews->GetView(i)->GetDraw()->GetShading();
		pView->mbEdges = mpViews->GetView(i)->GetDraw()->AreEdgesShown();
	}
	mpScene->miActiveView = (int32)mpViews->GetActiveIndex();
	mpScene->mbOneView = mpViews->IsOne();
}


//////////////////////////////////////////////////////////////////////////
//
// The commands that choose what of the materials is shown, in no context as
// they have no keys, and the views' captions' menus with them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddShowCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>		pCommand;
	Ptr<CMenuContainer>	pMenu;
	size				i;

	for (i = 0; i < SSH_NumShows; i++)
	{
		pCommand = pCommands->Add(gasSculptShowCommands[i].szName, gasSculptShowCommands[i].szCaption, NULL, Ptr<CImageCel>(), this, &CSculptPage::ShowCommand);
		pCommand->SetCheckedCheck(this, gasSculptShowCommands[i].fIsShown);
	}
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pMenu = mpViews->GetCaption(i)->GetContextMenu();
		if (pMenu.IsNotNull())
		{
			pMenu->AddSeparator();
			AddShows(pMenu, pCommands);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A Show menu of the commands, in pMenu.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddShows(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands)
{
	Ptr<CMenuContainer>	pShows;
	size				i;

	pShows = pMenu->AddSubMenu("Show");
	for (i = 0; i < SSH_NumShows; i++)
	{
		pShows->AddItem(pCommands->Find(gasSculptShowCommands[i].szName));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a right click in a view opens: 3ds Max's quad menu, as one plain menu.
// Every view has one, as a menu belongs to the component it opens over.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddViewMenus(Ptr<CCommandSet> pCommands)
{
	Ptr<CMenuContainer>	pMenu;
	size				i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pMenu = mpViews->GetView(i)->CreateContextMenu(mpsLook->pcTheme);
		pMenu->AddItem(pCommands->Find("Edit.SelectObject"));
		pMenu->AddItem(pCommands->Find("Edit.Move"));
		pMenu->AddItem(pCommands->Find("Edit.Rotate"));
		pMenu->AddItem(pCommands->Find("Edit.Scale"));
		pMenu->AddSeparator();
		pMenu->AddItem(pCommands->Find("Edit.Isolate"));
		pMenu->AddItem(pCommands->Find("Edit.Hide"));
		pMenu->AddItem(pCommands->Find("Edit.UnhideAll"));
		pMenu->AddItem(pCommands->Find("Edit.Freeze"));
		pMenu->AddItem(pCommands->Find("Edit.UnfreezeAll"));
		pMenu->AddSeparator();
		pMenu->AddItem(pCommands->Find("Edit.Clone"));
		pMenu->AddItem(pCommands->Find("Edit.ObjectProperties"));
		pMenu->AddSeparator();
		CSceneViews::AddShadings(pMenu, pCommands);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowCommand(CCommand* pcCommand)
{
	size	i;

	for (i = 0; i < SSH_NumShows; i++)
	{
		if (StringCompare(pcCommand->GetName(), gasSculptShowCommands[i].szName) == 0)
		{
			SetShow(gasSculptShowCommands[i].eShow);
		}
	}
}


ESculptShow CSculptPage::GetShow(void) const { return meShow; }


//////////////////////////////////////////////////////////////////////////
//
// Every object is made again with its material's images as this has them.
// No step to be undone, as a view's change is none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetShow(ESculptShow eShow)
{
	if (meShow != eShow)
	{
		meShow = eShow;
		Rebake(true, SRB_All);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What colour a mesh's edges are, for the views (RenderEdgeColourFunc): a
// scatter's copies' are the scatter's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CSculptPage::EdgeColour(CInstanceMesh* pcInstanceMesh, void* pvPage)
{
	CSculptPage*			pcPage;
	Ptr<CSculptInstance>	pObject;

	pcPage = (CSculptPage*)pvPage;
	pObject = pcPage->mpBuilder->FindObject(pcInstanceMesh);
	if (pObject.IsNull())
	{
		return RENDER_EDGE_COLOUR;
	}
	return pcPage->mpSelection->Has(pObject) ? SCULPT_SELECTED_EDGES : CookedVertexColour(pObject->muiColour);
}

