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
// every object is made whole, now if they all are (CSculptSceneExport).  While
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
	StartExport(OTMalloc<CSculptSceneExport>(szFilename, bSelected ? mpSelection : Ptr<CSculptSelection>(), eShow));
	return true;
}


void CSculptPage::StartExport(Ptr<CSculptExport> pExport)
{
	mpExport = pExport;
	mpStatusBar->SetExporting(true);
	if (pExport->GetShow() != meShow)
	{
		mpBaker->BakeAll(false);
	}
	ShowStatus();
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
	StartExport(OTMalloc<CSculptMapsExport>(szFilename, mpCurrent, psOptions, meShow, mpBaker->GetQueue()->GetJobs()));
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
	return !IsExporting() && pObject.IsNotNull() && pObject->HasAnyMaterial() && !pObject->mpBase->MakesCopies() && !CSculptCompoundBase::IsOperand(&mpCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
// An operand is no object of the scene's list, so with operands alone
// selected there's nothing to write.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSculptListed(CSculptInstance* pcObject) { return !CSculptCompoundBase::IsOperand(pcObject); }
bool CSculptPage::CanExport(bool bSelected) { return !IsExporting() && (bSelected ? mpSelection->HasAny(IsSculptListed) : HasObjects()); }


bool CSculptPage::IsExporting(void) const { return mpExport.IsNotNull(); }
bool CSculptPage::WasExportWritten(void) const { return mbExportWritten; }
CComponentEvent<CSculptPage>* CSculptPage::GetExportEvent(void) { return &mcExported; }


//What of the materials is baked: what's exported, while it waits to be, and otherwise what the views show.
ESculptShow CSculptPage::GetBakedShow(void) { return IsExporting() ? mpExport->GetShow() : meShow; }


//////////////////////////////////////////////////////////////////////////
//
// Nothing waits to be exported, and everything is made with the images Show
// has: what waited isn't written.  What's being made is made all the same,
// as the views show it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CancelExport(void)
{
	if (EndExport())
	{
		mpBaker->BakeAll(false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing waits to be exported.  True if everything is to be made again,
// as it was made with images Show doesn't have.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::EndExport(void)
{
	bool	bOther;

	if (!IsExporting())
	{
		return false;
	}
	bOther = (mpExport->GetShow() != meShow);
	mpExport = NULL;
	mpStatusBar->SetExporting(false);
	ShowStatus();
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

	if (!IsExporting() || mpBuilder->IsMaking())
	{
		return;
	}
	if (mpBuilder->IsCoarse())
	{
		mpBaker->BakeFine();
		if (mpBuilder->IsMaking() || mpBuilder->IsCoarse())
		{
			return;
		}
	}
	pExport = mpExport;
	mbExportWritten = pExport->Write(&mpBuilder, &mpScene);
	CancelExport();  //It no longer waits.
	mcExported.Call(this);
}

