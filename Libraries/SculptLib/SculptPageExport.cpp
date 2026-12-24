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
#include "SculptExport.h"
#include "SculptMaps.h"
#include "SculptPage.h"

//CSculptPage's functions for File's Export, Export Selected and Export Maps.


//////////////////////////////////////////////////////////////////////////
//
// The scene, or what's selected, is written to szFilename as soon as
// every object is made whole, now if they all are (CSculptExport).  While
// it waits the status bar says so and has a Cancel (CancelExport), and the
// scene may be worked on: what's written is as it is then.  The images are
// those of eShow: everything is made with them first, and drawn with them
// meanwhile, if the panel's Show is another, and again after.  The event is
// called once it's written or couldn't be (WasExportWritten).  Another
// scene, opened or new, cancels it.  False if there's nothing to write or
// one is going on.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Export(const char* szFilename, bool bSelected, ESculptShow eShow)
{
	if (!CanExport(bSelected))
	{
		return false;
	}
	StartExport(OTMalloc<CSculptExport>(szFilename, bSelected ? mpSelection : Ptr<CSculptSelection>(), eShow));
	return true;
}


void CSculptPage::StartExport(Ptr<CSculptExport> pExport)
{
	mpExport = pExport;
	mpStatusBar->SetExporting(true);
	if (pExport->GetShow() != mpPanel->GetShow())
	{
		Rebake(false, SRB_All);
	}
	ShowStatus(false);
	FinishExport();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's materials are written as images whose names start
// with szFilename (CSculptMapsExport), once everything is made, as Export
// writes the scene.  They're what the materials are, not what's shown of
// them, so nothing is made again for it.  False if there's nothing to
// write or an export is going on.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ExportMaps(const char* szFilename, SSculptMapsOptions* psOptions)
{
	if (!CanExportMaps() || !psOptions->HasAny())
	{
		return false;
	}
	StartExport(OTMalloc<CSculptMapsExport>(szFilename, mpCurrent, psOptions, mpPanel->GetShow(), mpQueue->GetJobs()));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An operand has no mesh of its own, nor has a scatter.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::CanExportMaps(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	return !IsExporting() && pObject.IsNotNull() && pObject->HasAnyMaterial() && !pObject->mpBase->MakesCopies() && !mpBuilder->FindPlaced(mpCurrent)->mbOperand;
}


//////////////////////////////////////////////////////////////////////////
//
// An operand is no object of the scene's list, so with operands alone
// selected there's nothing to write.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::CanExport(bool bSelected)
{
	size	i;

	if (IsExporting())
	{
		return false;
	}
	if (!bSelected)
	{
		return mpScene->NumObjects() > 0;
	}
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		if (!mpBuilder->FindPlaced(mpSelection->GetObjectAt(i))->mbOperand)
		{
			return true;
		}
	}
	return false;
}


bool CSculptPage::IsExporting(void) const { return mpExport.IsNotNull(); }
bool CSculptPage::WasExportWritten(void) const { return mbExportWritten; }
CComponentEvent<CSculptPage>* CSculptPage::GetExportEvent(void) { return &mcExported; }


//What of the materials is baked: what's exported, while it waits to be, and otherwise what the panel says.
ESculptShow CSculptPage::GetBakedShow(void) { return IsExporting() ? mpExport->GetShow() : mpPanel->GetShow(); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing has been written yet, so nothing is.  What's being made is
// made all the same: the view shows it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CancelExport(void)
{
	if (EndExport())
	{
		Rebake(false, SRB_All);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing waits to be exported.  True if everything is to be made again,
// as it was made with images the panel's Show doesn't have.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::EndExport(void)
{
	bool	bOther;

	if (!IsExporting())
	{
		return false;
	}
	bOther = (mpExport->GetShow() != mpPanel->GetShow());
	mpExport = NULL;
	mpStatusBar->SetExporting(false);
	ShowStatus(false);
	return bOther;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes what's being exported if everything is made, first asking for
// the whole of what has only been made coarsely.  From a tick or a posted
// command, as whoever has the event may show a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::FinishExport(void)
{
	Ptr<CSculptExport>	pExport;

	if (!IsExporting() || IsBaking())
	{
		return;
	}
	if (mbCoarse || mpBuilder->IsCoarse())
	{
		Rebake(false, SRB_Coarse);
		if (IsBaking() || mbCoarse || mpBuilder->IsCoarse())
		{
			return;
		}
	}
	pExport = mpExport;
	mbExportWritten = pExport->Write(&mpBuilder, &mpScene);
	CancelExport();
	mcExported.Call(this);
}

