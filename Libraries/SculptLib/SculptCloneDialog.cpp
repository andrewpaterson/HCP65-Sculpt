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
#include <stdlib.h>
#include "StandardLib/ClassDefines.h"
#include "SculptCloneDialog.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSculptCloneOptions::Init(void)
{
	bInstance = false;
	bCanInstance = true;
	iCopies = 1;
	szName.Init();
}


void SSculptCloneOptions::Kill(void) { szName.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// It shows psOptions, and changes them only when it's asked (Get).
//
//////////////////////////////////////////////////////////////////////////
void CSculptCloneDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptCloneOptions* psOptions, bool bCopies, bool bName)
{
	CChars				szCopies;
	static const char*	aszKinds[] = { "Copy", "Instance" };

	PreInit();
	OTMallocHeld<CDialog>(mpDialog, pOwner, psLook, "Clone Options");
	mpDialog->SetApprover(this, &CSculptCloneDialog::Approve);
	if (psOptions->bCanInstance)
	{
		mpKind = mpDialog->AddComboBox("Object:", aszKinds, 2, psOptions->bInstance ? 1 : 0);
	}
	if (bCopies)
	{
		szCopies.Init();
		szCopies.Append(psOptions->iCopies);
		mpCopies = mpDialog->AddTextField("Number of Copies:", szCopies.Text());
		szCopies.Kill();
	}
	if (bName)
	{
		mpName = mpDialog->AddTextField("Name:", psOptions->szName.Text());
	}
	mpDialog->GetForm()->AddText(psOptions->bCanInstance ? "An instance shares its original's shape, modifiers and material." :
		"A compound and its operands are only ever copied.", true);
	PostInit();
}


void CSculptCloneDialog::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpDialog);
	M_Pointer(mpKind);
	M_Pointer(mpCopies);
	M_Pointer(mpName);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it takes
// itself off the dialog, if that's still here.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCloneDialog::Free(void)
{
	if (mpDialog.IsNotNull())
	{
		mpDialog->ClearApprover();
	}
}


bool CSculptCloneDialog::Show(void) { return mpDialog->Show(); }
Ptr<CDialog> CSculptCloneDialog::GetDialog(void) const { return mpDialog; }
Ptr<CComboBox> CSculptCloneDialog::GetKindBox(void) const { return mpKind; }
Ptr<CTextField> CSculptCloneDialog::GetCopiesField(void) const { return mpCopies; }
Ptr<CTextField> CSculptCloneDialog::GetNameField(void) const { return mpName; }


//////////////////////////////////////////////////////////////////////////
//
// OK closes it only with a number of copies there can be.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptCloneDialog::Approve(void)
{
	int		iCopies;

	if (mpCopies.IsNull())
	{
		return true;
	}
	iCopies = atoi(mpCopies->GetText());
	return (iCopies >= 1) && (iCopies <= SCULPT_CLONES_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// A name with nothing typed leaves the one there was.
//
//////////////////////////////////////////////////////////////////////////
void CSculptCloneDialog::Get(SSculptCloneOptions* psOptions)
{
	if (mpKind.IsNotNull())
	{
		psOptions->bInstance = (mpKind->GetSelected() == 1);
	}
	if (mpCopies.IsNotNull())
	{
		psOptions->iCopies = atoi(mpCopies->GetText());
	}
	if (mpName.IsNotNull() && (mpName->GetText()[0] != '\0'))
	{
		psOptions->szName.Set(mpName->GetText());
	}
}

