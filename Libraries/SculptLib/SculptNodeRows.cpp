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
#include "WindowLib/Label.h"
#include "WindowLib/Window.h"
#include "SolidShow.h"
#include "SculptNodeRows.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodeRows::Init(CComponent* pcIn, Ptr<CWindowTheme> pTheme)
{
	PreInit();

	mpcIn = pcIn;
	mpTheme = pTheme;
	mapFields.Init();
	mapValues.Init();
	mapRamps.Init();
	mpcChanging = NULL;
	mcChanged.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodeRows::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Pointer(mpcIn);
	M_Pointer(mpTheme);
	M_Embedded(mapFields);
	M_Embedded(mapValues);
	M_Embedded(mapRamps);
	U_Pointer(mpcChanging);
	U_Unknown(CComponentEvent<CSculptNodeRows>, mcChanged);
}


void CSculptNodeRows::Free(void) { mcChanged.Kill(); }
CComponentEvent<CSculptNodeRows>* CSculptNodeRows::GetChangeEvent(void) { return &mcChanged; }
size CSculptNodeRows::NumFields(void) { return mapFields.NumElements(); }
Ptr<CSculptField> CSculptNodeRows::GetField(size uiIndex) { return mapFields.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The rows made are no longer held: their components are their holder's to
// take away first.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodeRows::Forget(void)
{
	mapFields.RemoveAll();
	mapValues.RemoveAll();
	mapRamps.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Added to papRows, a component for each of pTexture's fields that a node
// can show and that isn't hidden, in the order its Class() names them: a
// number, a tick, a vector's three numbers under its label, or an enum's
// names to choose from (an enum with no names said of it isn't shown).
// A ramp's keys are after them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodeRows::MakeSettings(Ptr<CSolidTexture> pTexture, CArray<CComponent>* papRows)
{
	static const char*	aszAxes[3] = { "X", "Y", "Z" };
	Ptr<CSculptField>	pField;
	Ptr<CComboBox>		pChoice;
	Ptr<CSolidRamp>		pRampTexture;
	Ptr<CSculptRamp>	pRamp;
	CArrayVoidPtr*		papcFields;
	CUnmanagedField*	pcField;
	SSolidFieldShow*	psShow;
	ESculptFieldKind	eKind;
	CChars				szLabel;
	size				i;
	size				j;

	szLabel.Init();
	papcFields = pTexture->GetClass()->GetUnmanagedFields();
	for (i = 0; i < papcFields->NumElements(); i++)
	{
		pcField = (CUnmanagedField*)papcFields->GetPtr(i);
		psShow = FindSolidFieldShow(&pTexture, pcField->GetName());
		eKind = CSculptField::Kind(pcField);
		if ((psShow != NULL) && (psShow->eShow == SFS_Hidden))
		{
			continue;
		}

		szLabel.Clear();
		SolidFieldLabel(&szLabel, &pTexture, pcField->GetName());
		if ((eKind == SFK_Number) || (eKind == SFK_Whole))
		{
			papRows->Add(AddField(pTexture, pcField, 0)->MakeNumber(mpcIn->GetWindow(), mpTheme, szLabel.Text()));
		}
		else if (eKind == SFK_Tick)
		{
			papRows->Add(AddField(pTexture, pcField, 0)->MakeTick(mpcIn->GetWindow(), mpTheme, szLabel.Text()));
		}
		else if (eKind == SFK_Enum)
		{
			pField = AddField(pTexture, pcField, 0);
			pChoice = pField->MakeChoice(mpcIn->GetWindow(), mpTheme);
			if (pChoice.IsNotNull())
			{
				pChoice->SetAlignment(CSH_Stretch, CSV_Center);
				papRows->Add(pChoice);
			}
			else
			{
				mapFields.Remove(pField);
			}
		}
		else if ((eKind == SFK_Vector) && (psShow != NULL) && (psShow->eShow == SFS_Colour))
		{
			papRows->Add(AddField(pTexture, pcField, 0)->MakeColour(mpcIn->GetWindow(), mpTheme, szLabel.Text()));
		}
		else if (eKind == SFK_Vector)
		{
			papRows->Add(OTMalloc<CLabel>(mpcIn->GetWindow(), mpTheme->GetFont(), szLabel.Text()));
			for (j = 0; j < 3; j++)
			{
				papRows->Add(AddField(pTexture, pcField, j)->MakeNumber(mpcIn->GetWindow(), mpTheme, aszAxes[j]));
			}
		}
	}
	szLabel.Kill();

	//A ramp's keys aren't a field a node can show: they have a bar.
	pRampTexture = Ptr<CSolidRamp>(dynamic_cast<CSolidRamp*>(&pTexture));
	if (pRampTexture.IsNotNull())
	{
		pRamp = OTMalloc<CSculptRamp>(pRampTexture, this);
		mapRamps.Add(pRamp);
		pRamp->MakeRows(papRows, mpcIn->GetWindow(), mpTheme);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A setting of pTexture's, held here.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptField> CSculptNodeRows::AddField(Ptr<CSolidTexture> pTexture, CUnmanagedField* pcField, size uiElement)
{
	Ptr<CSculptField>	pField;

	pField = OTMalloc<CSculptField>(pTexture, pcField, uiElement, this);
	mapFields.Add(pField);
	return pField;
}


//////////////////////////////////////////////////////////////////////////
//
// The component that shows pNode's uiInput'th input's own value, labelled
// szLabel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CSculptNodeRows::MakeValue(Ptr<CSculptGraph> pGraph, Ptr<CSculptNode> pNode, size uiInput, const char* szLabel)
{
	Ptr<CSculptValue>	pValue;

	pValue = OTMalloc<CSculptValue>(pGraph, pNode, uiInput, this);
	mapValues.Add(pValue);
	return pValue->Make(mpcIn->GetWindow(), mpTheme, szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// The keys of the ramp pcTexture: NULL if no row shows it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptRamp> CSculptNodeRows::FindRamp(CSolidTexture* pcTexture)
{
	Ptr<CSculptRamp>	pRamp;
	size				i;

	for (i = 0; i < mapRamps.NumElements(); i++)
	{
		pRamp = mapRamps.Get(i);
		if (&pRamp->GetRamp() == pcTexture)
		{
			return pRamp;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of pcNode's uiInput'th input: NULL if no row shows it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptValue> CSculptNodeRows::FindValue(CSculptNode* pcNode, size uiInput)
{
	Ptr<CSculptValue>	pValue;
	size				i;

	for (i = 0; i < mapValues.NumElements(); i++)
	{
		pValue = mapValues.Get(i);
		if ((&pValue->GetNode() == pcNode) && (pValue->GetInput() == uiInput))
		{
			return pValue;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every row shows what its texture has now, but for one that's changing
// it: the user has hold of that.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodeRows::ShowValues(void)
{
	size	i;

	for (i = 0; i < mapFields.NumElements(); i++)
	{
		if (&mapFields.Get(i) != mpcChanging)
		{
			mapFields.Get(i)->Show();
		}
	}
	for (i = 0; i < mapValues.NumElements(); i++)
	{
		if (&mapValues.Get(i) != mpcChanging)
		{
			mapValues.Get(i)->Show();
		}
	}
	for (i = 0; i < mapRamps.NumElements(); i++)
	{
		if (&mapRamps.Get(i) != mpcChanging)
		{
			mapRamps.Get(i)->Show();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcRow, one of the rows held, has changed its texture.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodeRows::RowChanged(CObject* pcRow)
{
	mpcChanging = pcRow;
	mcChanged.Call(this);
	mpcChanging = NULL;
}

