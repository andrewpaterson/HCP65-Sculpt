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
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "SculptRepeat.h"
#include "SculptTileForm.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTileForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	PreInit();
	CGridContainer::Init(pWindow);
	mpHow = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), "");
	mpUnfit = OTMalloc<CLabel>(pWindow, psLook->pcDimFont, "");
	mpUnfit->SetShortens(true);
	mpUnfit->SetDesiredSize(0, -1);  //As wide as there's room for, however many there are.
	mpUnfit->SetAlignment(CSH_Stretch, CSV_Center);
	AddComponent(mpHow, 0, 0, 1, 1, 1, 0);
	AddComponent(mpUnfit, 0, 1, 1, 1, 1, 0);
	SetInsets(4, 0, 4, psLook->pcTheme->GetMetric(TM_DialogRowGap));
	SetAlignment(CSH_Stretch, CSV_Center);
	PostInit();
}


void CSculptTileForm::Class(void)
{
	CGridContainer::Class();
	M_Pointer(mpHow);
	M_Pointer(mpUnfit);
}


void CSculptTileForm::Free(void) { CGridContainer::Free(); }
Ptr<CLabel> CSculptTileForm::GetHowLabel(void) const { return mpHow; }
Ptr<CLabel> CSculptTileForm::GetUnfitLabel(void) const { return mpUnfit; }


static void SetLabel(Ptr<CLabel> pLabel, const char* szText)
{
	if (StringCompare(pLabel->GetText(), szText) != 0)
	{
		pLabel->SetText(szText);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptTileForm::Show(CSculptBase* pcBase, Ptr<CSolidTexture> pSurface)
{
	Ptr<CSculptRepeater>	pRepeater;
	SSolidPeriod			sPeriod;
	CChars					szNames;
	const char*				szHow;
	bool					bBlended;

	if (!pcBase->GetTilePeriod(&sPeriod, &bBlended))
	{
		return false;
	}
	pRepeater = OTMalloc<CSculptRepeater>(&sPeriod);
	pRepeater->Make(pSurface);
	szNames.Init();
	szHow = "Repeats with no seam";
	if (pRepeater->NumUnfit() > 0)
	{
		szHow = bBlended ? "Edges blended" : "Its seam shows";
		szNames.Set("Not repeating: ");
		pRepeater->GetUnfitNames(&szNames);
	}
	SetLabel(mpHow, szHow);
	SetLabel(mpUnfit, szNames.Text());
	szNames.Kill();
	return true;
}

