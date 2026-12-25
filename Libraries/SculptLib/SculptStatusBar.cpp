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
#include "SculptPage.h"
#include "SculptStatusBar.h"


#define SCULPT_STATUS_NUMBER_WIDTH	92	//Pixels.
#define SCULPT_STATUS_GRID_WIDTH	90
#define SCULPT_STATUS_COLUMNS		8	//The status, the grid's spacing, and a gap and a number three times.
#define SCULPT_STATUS_AGAIN			100	//Milliseconds till a number that was being changed is looked at again.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStatusBar::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, CSculptPage* pcPage)
{
	static const char*	aszAxes[] = { "X", "Y", "Z" };
	Ptr<CNumberField>	pNumber;
	int32				iGap;
	int32				i;

	PreInit();
	CGridContainer::Init(pWindow);
	mpcPage = pcPage;
	mapNumbers.Init();
	msGone.Init(0.0f, 0.0f, 0.0f);
	iGap = psLook->pcTheme->GetMetric(TM_DialogRowGap);

	mpStatus = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Text)), "");
	mpStatus->SetAlignment(CSH_Left, CSV_Center);
	mpHelp = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Icon)), "");
	mpHelp->SetAlignment(CSH_Stretch, CSV_Center);
	mpHelp->SetDesiredSize(1, -1);  //Its row's width, so that the window isn't laid out again at each step of a tool.
	mpGrid = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Icon)), "");
	mpGrid->SetAlignment(CSH_Right, CSV_Center);
	mpGrid->SetDesiredSize(SCULPT_STATUS_GRID_WIDTH, -1);
	mpGrid->SetToolTip("How far apart the grid's lines are in the active view, in units");
	AddComponent(mpStatus, 0, 0, 1, 1, 1, 0);
	AddComponent(mpGrid, 1, 0, 1, 1, 0, 0);
	for (i = 0; i < 3; i++)
	{
		pNumber = OTMalloc<CNumberField>(pWindow, psLook->pcTheme, aszAxes[i], 0.0);
		pNumber->SetDesiredSize(SCULPT_STATUS_NUMBER_WIDTH, -1);
		pNumber->SetAlignment(CSH_Right, CSV_Center);
		pNumber->GetChangeEvent()->Add(this, &CSculptStatusBar::NumberChanged);
		mapNumbers.Add(pNumber);
		AddGap(2 + i * 2, 0, iGap, 1);
		AddComponent(pNumber, 3 + i * 2, 0, 1, 1, 0, 0);
	}
	mpCancel = OTMalloc<CButton>(pWindow, psLook->pcTheme, "Cancel");
	mpCancel->SetToolTip("Export nothing");
	mpCancel->SetAlignment(CSH_Right, CSV_Center);
	mpCancel->GetClickEvent()->Add(this, &CSculptStatusBar::CancelClicked);
	AddComponent(mpHelp, 0, 1, SCULPT_STATUS_COLUMNS, 1, 1, 0);
	SetInsets(4, 2, 4, 2);
	SetAlignment(CSH_Stretch, CSV_Center);
	PostInit();
}


void CSculptStatusBar::Class(void)
{
	CGridContainer::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpStatus);
	M_Pointer(mpHelp);
	M_Pointer(mpGrid);
	M_Embedded(mapNumbers);
	U_3Float32(msGone);
	M_Pointer(mpCancel);
}


void CSculptStatusBar::Free(void)
{
	size	i;

	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	for (i = 0; i < mapNumbers.NumElements(); i++)
	{
		mapNumbers.Get(i)->GetChangeEvent()->Remove(this);
	}
	if (mpCancel.IsNotNull())
	{
		mpCancel->GetClickEvent()->Remove(this);
	}
	CGridContainer::Free();
}


Ptr<CLabel> CSculptStatusBar::GetStatus(void) const { return mpStatus; }
Ptr<CLabel> CSculptStatusBar::GetHelp(void) const { return mpHelp; }
Ptr<CLabel> CSculptStatusBar::GetGrid(void) const { return mpGrid; }
Ptr<CNumberField> CSculptStatusBar::GetNumber(int32 iAxis) { return mapNumbers.Get(iAxis); }
Ptr<CButton> CSculptStatusBar::GetCancel(void) const { return mpCancel; }
bool CSculptStatusBar::IsCancelShown(void) { return mpCancel->GetParent().IsNotNull(); }
void CSculptStatusBar::CancelClicked(void) { mpcPage->CancelExport(); }


//////////////////////////////////////////////////////////////////////////
//
// The line of help has its row to itself but for Cancel.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStatusBar::SetExporting(bool bExporting)
{
	if (bExporting == IsCancelShown())
	{
		return;
	}
	RemoveComponent(mpHelp);
	if (bExporting)
	{
		AddComponent(mpHelp, 0, 1, SCULPT_STATUS_COLUMNS - 1, 1, 1, 0);
		AddComponent(mpCancel, SCULPT_STATUS_COLUMNS - 1, 1, 1, 1, 0, 0);
	}
	else
	{
		RemoveComponent(mpCancel);
		AddComponent(mpHelp, 0, 1, SCULPT_STATUS_COLUMNS, 1, 1, 0);
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStatusBar::Changed(void)
{
	mpWindow->Post(this, &CSculptStatusBar::Refresh);
}


void CSculptStatusBar::Refresh(void)
{
	Ptr<CNumberField>	pNumber;
	SFloat32Vec3		sNumbers;
	char				szGrid[64];
	int32				i;
	bool				bAgain;

	snprintf(szGrid, sizeof(szGrid), "Grid %g", mpcPage->GetView()->GetDraw()->GetGridShown());
	mpGrid->SetText(szGrid);
	mpcPage->ShowPrompt();

	bAgain = false;
	mpcPage->GetTransformNumbers(&sNumbers);
	for (i = 0; i < 3; i++)
	{
		pNumber = mapNumbers.Get(i);
		if (pNumber->IsPressed() || pNumber->IsEditing())
		{
			bAgain = true;
		}
		else
		{
			pNumber->SetValue((&sNumbers.x)[i]);
			(&msGone.x)[i] = 0.0f;
		}
	}
	if (bAgain)
	{
		mpWindow->PostAfter(SCULPT_STATUS_AGAIN, this, &CSculptStatusBar::Refresh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along an object's own axes a number dragged is how far it has gone since
// it was taken hold of, so what's new of it is what it's more than before.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStatusBar::NumberChanged(CNumberField* pcField)
{
	float32		fNumber;
	float32*	pfGone;
	int32		i;

	for (i = 0; i < 3; i++)
	{
		if (&mapNumbers.Get(i) == pcField)
		{
			fNumber = (float32)pcField->GetValue();
			pfGone = &msGone.x + i;
			mpcPage->SetTransformNumber(i, mpcPage->AreNumbersFurther() ? fNumber - *pfGone : fNumber);
			*pfGone = fNumber;
			Changed();
		}
	}
}

