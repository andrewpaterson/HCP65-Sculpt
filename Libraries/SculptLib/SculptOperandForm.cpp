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
#include "WindowLib/MessageDialog.h"
#include "WindowLib/Window.h"
#include "SculptPage.h"
#include "SculptOperandForm.h"


//Its rows.
#define SCULPT_OPERAND_OPERATION_ROW	0
#define SCULPT_OPERAND_BLEND_ROW		1
#define SCULPT_OPERAND_EXTRACT_ROW		2
#define SCULPT_OPERAND_COMPOUND_ROW		3


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOperandForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	Ptr<CGridContainer>	pButtons;

	PreInit();
	CForm::Init(pWindow, psLook);
	SetAlignment(CSH_Stretch, CSV_Center);
	SetInsets(4, 0, 4, 0);
	mpcPage = pcPage;
	mbShowing = false;
	mszRefused = NULL;
	mszRefusedTitle = NULL;
	mpOperation = AddComboBox("Operation", gaszSculptOperations, SOO_NumOperations, SOO_Union);
	mpOperation->GetSelectionEvent()->Add(this, &CSculptOperandForm::OperationChosen);
	mpBlend = OTMalloc<CNumberField>(pWindow, psLook->pcTheme, "Blend Radius", SCULPT_OPERAND_BLEND);
	mpBlend->SetMinimum(0.0);
	mpBlend->SetAlignment(CSH_Stretch, CSV_Center);
	mpBlend->GetChangeEvent()->Add(this, &CSculptOperandForm::BlendChanged);
	AddRow(NULL, mpBlend);
	mpExtract = OTMalloc<CButton>(pWindow, psLook->pcTheme, "Extract Operand");
	mpExtract->SetAlignment(CSH_Stretch, CSV_Center);
	mpExtract->GetClickEvent()->Add(this, &CSculptOperandForm::ExtractClicked);
	AddRow(NULL, mpExtract);
	pButtons = OTMalloc<CGridContainer>(pWindow);
	pButtons->SetAlignment(CSH_Stretch, CSV_Center);
	mpAdd = OTMalloc<CButton>(pWindow, psLook->pcTheme, "Add Operand");
	mpAdd->SetDesiredSize(0, -1);  //So they're as wide as each other.
	mpAdd->SetAlignment(CSH_Stretch, CSV_Center);
	mpAdd->GetClickEvent()->Add(this, &CSculptOperandForm::AddClicked);
	mpHalfSpace = OTMalloc<CButton>(pWindow, psLook->pcTheme, "Half Space");
	mpHalfSpace->SetDesiredSize(0, -1);
	mpHalfSpace->SetAlignment(CSH_Stretch, CSV_Center);
	mpHalfSpace->GetClickEvent()->Add(this, &CSculptOperandForm::HalfSpaceClicked);
	pButtons->AddComponent(mpAdd, 0, 0, 1, 1, 1, 0);
	pButtons->AddGap(1, 0, psLook->pcTheme->GetMetric(TM_DialogRowGap), 1);
	pButtons->AddComponent(mpHalfSpace, 2, 0, 1, 1, 1, 0);
	AddRow(NULL, pButtons);
	Show(Ptr<CSculptInstance>());
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOperandForm::Class(void)
{
	CForm::Class();
	U_Pointer(mpcPage);
	M_Pointer(mpShown);
	M_Pointer(mpOperation);
	M_Pointer(mpBlend);
	M_Pointer(mpExtract);
	M_Pointer(mpAdd);
	M_Pointer(mpHalfSpace);
	U_Pointer(mszRefused);
	U_Pointer(mszRefusedTitle);
	U_Bool(mbShowing);
}


void CSculptOperandForm::Free(void)
{
	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	CForm::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's rows.  A number being typed or dragged is left as it is.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptOperandForm::Show(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptCompoundBase>	pOf;
	Ptr<CSculptOperand>			pOperand;
	size						uiIndex;
	bool						bCompound;

	mpShown = pObject;
	pOf = pObject.IsNull() ? Ptr<CSculptCompoundBase>() : CSculptCompoundBase::Of(&pObject);
	bCompound = pObject.IsNotNull() && (dynamic_cast<CSculptCompoundBase*>(&pObject->mpObject->mpBase) != NULL);
	SetRowShown(SCULPT_OPERAND_OPERATION_ROW, pOf.IsNotNull());
	SetRowShown(SCULPT_OPERAND_COMPOUND_ROW, bCompound);
	if (pOf.IsNull())
	{
		SetRowShown(SCULPT_OPERAND_BLEND_ROW, false);
		SetRowShown(SCULPT_OPERAND_EXTRACT_ROW, false);
		return bCompound;
	}
	uiIndex = pOf->FindOperand(&pObject);
	pOperand = pOf->GetOperand(uiIndex);
	SetRowShown(SCULPT_OPERAND_BLEND_ROW, (uiIndex > 0) && (pOperand->GetOperation() == SOO_SmoothUnion));
	SetRowShown(SCULPT_OPERAND_EXTRACT_ROW, pObject->mpObject->mpBase->MakesMesh());
	mbShowing = true;
	mpOperation->SetEnabled(uiIndex > 0);
	mpOperation->Select(pOperand->GetOperation());
	if (!mpBlend->IsPressed() && !mpBlend->IsEditing())
	{
		mpBlend->SetValue(pOperand->mfBlend);
	}
	mbShowing = false;
	return true;
}


void CSculptOperandForm::SetRowShown(int32 iRow, bool bShown)
{
	if (bShown)
	{
		ShowRow(iRow);
	}
	else
	{
		HideRow(iRow);
	}
}


void CSculptOperandForm::SetAdding(bool bAdding) { mpAdd->SetHighlighted(bAdding); }
Ptr<CComboBox> CSculptOperandForm::GetOperationBox(void) const { return mpOperation; }
Ptr<CNumberField> CSculptOperandForm::GetBlendField(void) const { return mpBlend; }
Ptr<CButton> CSculptOperandForm::GetExtractButton(void) const { return mpExtract; }
Ptr<CButton> CSculptOperandForm::GetAddButton(void) const { return mpAdd; }
Ptr<CButton> CSculptOperandForm::GetHalfSpaceButton(void) const { return mpHalfSpace; }


void CSculptOperandForm::OperationChosen(void)
{
	if (!mbShowing && mpShown.IsNotNull())
	{
		mpcPage->SetOperation(mpShown, (ESculptOperation)mpOperation->GetSelected(), (float32)mpBlend->GetValue());
	}
}


void CSculptOperandForm::BlendChanged(void)
{
	if (!mbShowing && mpShown.IsNotNull())
	{
		mpcPage->SetOperation(mpShown, (ESculptOperation)mpOperation->GetSelected(), (float32)mpBlend->GetValue());
	}
}


void CSculptOperandForm::ExtractClicked(void) { mpcPage->ExtractCommand(); }
void CSculptOperandForm::AddClicked(void) { mpcPage->AddOperandClicked(); }
void CSculptOperandForm::HalfSpaceClicked(void) { mpcPage->AddHalfSpace(mpShown); }
const char* CSculptOperandForm::GetRefused(void) const { return mszRefused; }


void CSculptOperandForm::Refuse(const char* szWhyNot, const char* szTitle)
{
	mszRefused = szWhyNot;
	mszRefusedTitle = szTitle;
	mpWindow->Post(this, &CSculptOperandForm::ShowRefused);
}


void CSculptOperandForm::ShowRefused(void)
{
	Ptr<CMessageDialog>	pMessage;

	pMessage = OTMalloc<CMessageDialog>(mpWindow, GetLook(), mszRefusedTitle, mszRefused);
	pMessage->Show();
}

