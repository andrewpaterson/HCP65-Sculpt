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
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SolidShow.h"
#include "SculptNodeRows.h"
#include "SculptField.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Init(Ptr<CSolidTexture> pTexture, CUnmanagedField* pcField, size uiElement, CSculptNodeRows* pcRows)
{
	PreInit();

	mpTexture = pTexture;
	mpcField = pcField;
	muiElement = uiElement;
	mpcRows = pcRows;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpTexture);
	U_Pointer(mpcField);
	U_Size(muiElement);
	M_Pointer(mpNumber);
	M_Pointer(mpTick);
	M_Pointer(mpChoice);
	M_Pointer(mpColour);
	U_Pointer(mpcRows);
}


//////////////////////////////////////////////////////////////////////////
//
// The components may outlive this (what they're in holds them): they're no
// longer listened to.
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Free(void)
{
	if (mpNumber.IsNotNull())
	{
		mpNumber->GetChangeEvent()->Remove(this);
	}
	if (mpTick.IsNotNull())
	{
		mpTick->GetChangeEvent()->Remove(this);
	}
	if (mpChoice.IsNotNull())
	{
		mpChoice->GetSelectionEvent()->Remove(this);
	}
	if (mpColour.IsNotNull())
	{
		mpColour->GetChangeEvent()->Remove(this);
	}
}


char* CSculptField::GetFieldName(void) const { return mpcField->GetName(); }
Ptr<CSolidTexture> CSculptField::GetTexture(void) const { return mpTexture; }
Ptr<CNumberField> CSculptField::GetNumber(void) const { return mpNumber; }


//////////////////////////////////////////////////////////////////////////
//
// A field that's an array (but for a vector, which is one of three
// floats) is nothing a node shows.
//
//////////////////////////////////////////////////////////////////////////
ESculptFieldKind CSculptField::Kind(CUnmanagedField* pcField)
{
	if (pcField->GetLength() != 1)
	{
		return SFK_None;
	}
	switch (pcField->GetType())
	{
	case PT_float32:
	case PT_float64:
		return SFK_Number;
	case PT_int8:
	case PT_int16:
	case PT_int32:
	case PT_int64:
	case PT_uint8:
	case PT_uint16:
	case PT_uint32:
	case PT_uint64:
		return SFK_Whole;
	case PT_bool:
		return SFK_Tick;
	case PT_Enum:
		return SFK_Enum;
	case PT_M3float32:
		return SFK_Vector;
	default:
		return SFK_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The field's number: a float, a vector's float, or an integer of
// whatever size it is (a bool is 0 or 1, an enum its number).
//
//////////////////////////////////////////////////////////////////////////
float64 CSculptField::Get(void)
{
	void*			pvData;
	EPrimitiveType	eType;
	float32			fFloat;
	float64			fDouble;
	int64			iValue;
	uint64			uiValue;
	size			uiSize;

	pvData = mpcField->GetData(&mpTexture);
	eType = mpcField->GetType();
	if ((eType == PT_float32) || (eType == PT_M3float32))
	{
		memcpy(&fFloat, (float32*)pvData + muiElement, sizeof(float32));
		return fFloat;
	}
	if (eType == PT_float64)
	{
		memcpy(&fDouble, pvData, sizeof(float64));
		return fDouble;
	}
	if (eType == PT_bool)
	{
		return *(bool*)pvData ? 1.0 : 0.0;
	}

	//The low bytes of an integer are its first: both hosts are little-endian.
	uiSize = mpcField->GetSizeOf();
	uiValue = 0;
	memcpy(&uiValue, pvData, (uiSize < sizeof(uint64)) ? uiSize : sizeof(uint64));
	if ((eType == PT_int8) || (eType == PT_int16) || (eType == PT_int32) || (eType == PT_int64) || (eType == PT_Enum))
	{
		iValue = (int64)(uiValue << (64 - 8 * uiSize)) >> (64 - 8 * uiSize);  //Its sign carried up.
		return (float64)iValue;
	}
	return (float64)uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// The number put in the field, as its type holds it, and the texture
// told its fields have changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Set(float64 fValue)
{
	void*			pvData;
	EPrimitiveType	eType;
	float32			fFloat;
	int64			iValue;
	size			uiSize;

	pvData = mpcField->GetData(&mpTexture);
	eType = mpcField->GetType();
	if ((eType == PT_float32) || (eType == PT_M3float32))
	{
		fFloat = (float32)fValue;
		memcpy((float32*)pvData + muiElement, &fFloat, sizeof(float32));
	}
	else if (eType == PT_float64)
	{
		memcpy(pvData, &fValue, sizeof(float64));
	}
	else if (eType == PT_bool)
	{
		*(bool*)pvData = (fValue != 0.0);
	}
	else
	{
		uiSize = mpcField->GetSizeOf();
		iValue = (int64)fValue;
		memcpy(pvData, &iValue, (uiSize < sizeof(int64)) ? uiSize : sizeof(int64));
	}
	mpTexture->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// A number field of the field's number: whole for an integer, and kept
// to the range said of it (SolidShow.h), if one is.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNumberField> CSculptField::MakeNumber(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szLabel)
{
	SSolidFieldShow*	psShow;

	mpNumber = OTMalloc<CNumberField>(pWindow, pTheme, szLabel, Get());
	mpNumber->SetWhole(Kind(mpcField) == SFK_Whole);
	psShow = FindSolidFieldShow(&mpTexture, mpcField->GetName());
	if ((psShow != NULL) && (psShow->eShow == SFS_Range))
	{
		mpNumber->SetRange(psShow->fMinimum, psShow->fMaximum);
	}
	mpNumber->GetChangeEvent()->Add(this, &CSculptField::NumberChanged);
	return mpNumber;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCheckBox> CSculptField::MakeTick(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szLabel)
{
	mpTick = OTMalloc<CCheckBox>(pWindow, pTheme, szLabel, Get() != 0.0);
	mpTick->GetChangeEvent()->Add(this, &CSculptField::Ticked);
	return mpTick;
}


//////////////////////////////////////////////////////////////////////////
//
// A combo box of the enum's names (SolidShow.h), in the enum's order,
// the field's chosen: NULL if nothing says what they are.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComboBox> CSculptField::MakeChoice(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	SSolidFieldShow*	psShow;
	CChars				szName;
	const char*			szNames;

	psShow = FindSolidFieldShow(&mpTexture, mpcField->GetName());
	if ((psShow == NULL) || (psShow->eShow != SFS_Enum))
	{
		return NULL;
	}

	mpChoice = OTMalloc<CComboBox>(pWindow, pTheme);
	szName.Init();
	for (szNames = psShow->szNames; ; szNames++)
	{
		if ((*szNames == '|') || (*szNames == '\0'))
		{
			mpChoice->AddItem(szName.Text());
			szName.Clear();
			if (*szNames == '\0')
			{
				break;
			}
		}
		else
		{
			szName.Append(*szNames);
		}
	}
	szName.Kill();
	mpChoice->Select((int32)Get());
	mpChoice->GetSelectionEvent()->Add(this, &CSculptField::Chosen);
	return mpChoice;
}


//////////////////////////////////////////////////////////////////////////
//
// A colour field of the vector's three floats, red, green and blue.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CColourField> CSculptField::MakeColour(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szLabel)
{
	float32	afColour[3];

	memcpy(afColour, mpcField->GetData(&mpTexture), sizeof(afColour));
	mpColour = OTMalloc<CColourField>(pWindow, pTheme, szLabel, afColour[0], afColour[1], afColour[2]);
	mpColour->GetChangeEvent()->Add(this, &CSculptField::ColourChanged);
	return mpColour;
}


//////////////////////////////////////////////////////////////////////////
//
// Its component shows what the texture has now, touched only if that's
// something else: every row is asked at each step of a drag.
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Show(void)
{
	float32	afColour[3];

	if (mpNumber.IsNotNull() && (mpNumber->GetValue() != Get()))
	{
		mpNumber->SetValue(Get());
	}
	if (mpTick.IsNotNull())
	{
		mpTick->SetTicked(Get() != 0.0);
	}
	if (mpChoice.IsNotNull() && (mpChoice->GetSelected() != (int32)Get()))
	{
		mpChoice->Select((int32)Get());
	}
	if (mpColour.IsNotNull())
	{
		memcpy(afColour, mpcField->GetData(&mpTexture), sizeof(afColour));
		if (memcmp(afColour, mpColour->GetColour(), sizeof(afColour)) != 0)
		{
			mpColour->SetColour(afColour[0], afColour[1], afColour[2]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::NumberChanged(CNumberField* pcNumber)
{
	Set(pcNumber->GetValue());
	mpcRows->RowChanged(this);
}


//////////////////////////////////////////////////////////////////////////
//
// All three floats of the vector.
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::ColourChanged(CColourField* pcColour)
{
	memcpy(mpcField->GetData(&mpTexture), pcColour->GetColour(), sizeof(float32) * 3);
	mpTexture->Changed();
	mpcRows->RowChanged(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Ticked(CCheckBox* pcTick)
{
	Set(pcTick->IsTicked() ? 1.0 : 0.0);
	mpcRows->RowChanged(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptField::Chosen(CComboBox* pcChoice)
{
	Set((float64)pcChoice->GetSelected());
	mpcRows->RowChanged(this);
}

