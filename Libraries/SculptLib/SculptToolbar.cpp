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
#include "SculptIcons.h"
#include "SculptPage.h"
#include "SculptToolbar.h"


#define SCULPT_TOOLBAR_LIST_WIDTH	140		//Pixels.
#define SCULPT_TOOLBAR_LIST_GAP		6


//A button's command and the icon it was added with (CSculptPage::AddCommands), a separator before it if it starts a group.
struct SSculptToolbarButton
{
	const char*	szCommand;
	ESculptIcon	eIcon;
	bool		bGroup;
};


static const SSculptToolbarButton	gasSculptToolbar[] =
{
	{ "Edit.Undo",			SIC_Undo,	false },
	{ "Edit.Redo",			SIC_Redo,	false },
	{ "Edit.SelectObject",	SIC_Select,	true },
	{ "Edit.Move",			SIC_Move,	false },
	{ "Edit.Rotate",		SIC_Rotate,	false },
	{ "Edit.Scale",			SIC_Scale,	false },
};


void CSculptToolbar::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CCommandSet> pCommands, CSculptPage* pcPage)
{
	const SSculptToolbarButton*	psButton;
	CColourFormatHelper			cFormat;
	Ptr<CCommand>				pCommand;
	size						i;

	PreInit();
	CToolbar::Init(pWindow, psLook->pcTheme, false);
	mpcPage = pcPage;
	pWindow->GetColourFormat(&cFormat);
	for (i = 0; i < sizeof(gasSculptToolbar) / sizeof(SSculptToolbarButton); i++)
	{
		psButton = &gasSculptToolbar[i];
		if (psButton->bGroup)
		{
			AddSeparator();
		}
		pCommand = pCommands->Find(psButton->szCommand);
		AddCommand(pCommand, CreateSculptIcon(psButton->eIcon, psLook->pcTheme->GetColour(TC_DimText), &cFormat));
	}
	AddSeparator();
	mpAxes = AddList(psLook, "World", "Local", "The axes the tools and the numbers are of");
	mpAxes->GetSelectionEvent()->Add(this, &CSculptToolbar::AxesChosen);
	AddGap(SCULPT_TOOLBAR_LIST_GAP);
	mpCentre = AddList(psLook, "Pivot", "Selection Centre", "What Rotate and Scale turn and scale about");
	mpCentre->GetSelectionEvent()->Add(this, &CSculptToolbar::CentreChosen);
	ShowState();
	PostInit();
}


void CSculptToolbar::Class(void)
{
	CToolbar::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpAxes);
	M_Pointer(mpCentre);
}


void CSculptToolbar::Free(void)
{
	if (mpAxes.IsNotNull())
	{
		mpAxes->GetSelectionEvent()->Remove(this);
	}
	if (mpCentre.IsNotNull())
	{
		mpCentre->GetSelectionEvent()->Remove(this);
	}
	CToolbar::Free();
}


Ptr<CComboBox> CSculptToolbar::AddList(SDialogLook* psLook, const char* szFirst, const char* szSecond, const char* szToolTip)
{
	Ptr<CComboBox>	pList;

	pList = OTMalloc<CComboBox>(mpWindow, psLook->pcTheme);
	pList->AddItem(szFirst);
	pList->AddItem(szSecond);
	pList->SetToolTip(szToolTip);
	pList->SetDesiredSize(SCULPT_TOOLBAR_LIST_WIDTH, -1);
	pList->SetAlignment(CSH_Left, CSV_Center);
	Append(pList);
	return pList;
}


Ptr<CComboBox> CSculptToolbar::GetAxes(void) const { return mpAxes; }
Ptr<CComboBox> CSculptToolbar::GetCentre(void) const { return mpCentre; }
void CSculptToolbar::AxesChosen(void) { mpcPage->SetTransformAxes((ESculptAxes)mpAxes->GetSelected()); }
void CSculptToolbar::CentreChosen(void) { mpcPage->SetTransformCentre((ESculptCentre)mpCentre->GetSelected()); }


//////////////////////////////////////////////////////////////////////////
//
// A list is laid out again when it's chosen from, so it isn't unless it has
// changed: this is called every tick.
//
//////////////////////////////////////////////////////////////////////////
void CSculptToolbar::ShowState(void)
{
	Refresh();
	if (mpAxes->GetSelected() != mpcPage->GetTransformAxes())
	{
		mpAxes->Select(mpcPage->GetTransformAxes());
	}
	if (mpCentre->GetSelected() != mpcPage->GetTransformCentre())
	{
		mpCentre->Select(mpcPage->GetTransformCentre());
	}
}

