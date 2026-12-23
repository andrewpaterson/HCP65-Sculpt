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
#include "SupportLib/ColourARGB32.h"
#include "SculptNameRow.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNameRow::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	PreInit();
	CForm::Init(pWindow, psLook);
	SetAlignment(CSH_Stretch, CSV_Center);
	mbShowing = false;
	mcNamed.Init();
	mcColoured.Init();
	mpName = OTMalloc<CTextField>(pWindow, psLook->pcTheme, "");
	mpName->SetAlignment(CSH_Stretch, CSV_Center);
	mpName->GetChangeEvent()->Add(this, &CSculptNameRow::NameEdited);
	mpColour = OTMalloc<CColourField>(pWindow, psLook->pcTheme, "", 0.0f, 0.0f, 0.0f);
	mpColour->SetAlignment(CSH_Right, CSV_Center);
	mpColour->GetChangeEvent()->Add(this, &CSculptNameRow::ColourEdited);
	AddPair(AddRow(NULL, mpName), NULL, mpColour);
	HideRow(0);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNameRow::Class(void)
{
	CForm::Class();
	M_Pointer(mpName);
	M_Pointer(mpColour);
	U_Bool(mbShowing);
	U_Unknown(CComponentEvent<CSculptNameRow>, mcNamed);
	U_Unknown(CComponentEvent<CSculptNameRow>, mcColoured);
}


void CSculptNameRow::Free(void)
{
	if (mpName.IsNotNull())
	{
		mpName->GetChangeEvent()->Remove(this);
	}
	if (mpColour.IsNotNull())
	{
		mpColour->GetChangeEvent()->Remove(this);
	}
	mcColoured.Kill();
	mcNamed.Kill();
	CForm::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A name that's shown already isn't set again, so its caret stays where
// it is while it's typed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNameRow::Show(Ptr<CSculptInstance> pObject)
{
	if (pObject.IsNull())
	{
		HideRow(0);
		return;
	}
	ShowRow(0);
	mbShowing = true;
	if (!pObject->mszName.Equals(mpName->GetText()))
	{
		mpName->SetText(pObject->mszName.Text());
		mpName->ClearUndo();  //Of another object, or put back by the page's history.
	}
	if ((pObject->muiColour & 0xffffff) != (GetColour() & 0xffffff))
	{
		ShowColour(mpColour, pObject->muiColour);
	}
	mbShowing = false;
}


ARGB32 CSculptNameRow::GetColour(void) { return ColourOf(mpColour); }


//A colour field's colour as an object's.
ARGB32 CSculptNameRow::ColourOf(Ptr<CColourField> pField)
{
	float32*	pfColour;

	pfColour = pField->GetColour();
	return Set32BitColour((uint8)(pfColour[0] * 255.0f + 0.5f), (uint8)(pfColour[1] * 255.0f + 0.5f), (uint8)(pfColour[2] * 255.0f + 0.5f));
}


void CSculptNameRow::ShowColour(Ptr<CColourField> pField, ARGB32 uiColour)
{
	pField->SetColour((uiColour & 0xff) / 255.0f, ((uiColour >> 8) & 0xff) / 255.0f, ((uiColour >> 16) & 0xff) / 255.0f);
}


Ptr<CTextField> CSculptNameRow::GetNameField(void) const { return mpName; }
Ptr<CColourField> CSculptNameRow::GetColourField(void) const { return mpColour; }
CComponentEvent<CSculptNameRow>* CSculptNameRow::GetNameEvent(void) { return &mcNamed; }
CComponentEvent<CSculptNameRow>* CSculptNameRow::GetColourEvent(void) { return &mcColoured; }


void CSculptNameRow::NameEdited(void)
{
	if (!mbShowing)
	{
		mcNamed.Call(this);
	}
}


void CSculptNameRow::ColourEdited(void)
{
	if (!mbShowing)
	{
		mcColoured.Call(this);
	}
}

