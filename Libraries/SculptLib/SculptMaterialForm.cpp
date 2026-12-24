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
#include "WindowLib/Window.h"
#include "SculptNodes.h"
#include "SculptPage.h"
#include "SculptScene.h"
#include "SolidShow.h"
#include "SculptMaterialForm.h"


#define SCULPT_MATERIAL_SURFACE	"0."		//The path of the output's one input,
#define SCULPT_MATERIAL_OUTPUT	"Output"	//and what stands for a path for the output's own settings.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialSection::Init(Ptr<CForm> pForm, int32 iRow, Ptr<CForm> pInside, Ptr<CSculptNode> pNode, const char* szPath)
{
	PreInit();
	mpForm = pForm;
	miRow = iRow;
	mpInside = pInside;
	mpNode = pNode;
	mszPath.Init(szPath);
	mbFilled = false;
	PostInit();
}


void CSculptMaterialSection::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpForm);
	U_Int32(miRow);
	M_Pointer(mpInside);
	M_Pointer(mpNode);
	U_String(mszPath);
	U_Bool(mbFilled);
}


void CSculptMaterialSection::Free(void) { mszPath.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage, Ptr<CSculptNodes> pNodes)
{
	Ptr<CGridContainer>	pContent;
	Ptr<CScrollPane>	pPane;
	int32				iGap;

	PreInit();
	CGridContainer::Init(pWindow);
	mpsLook = psLook;
	mpNodes = pNodes;
	mapSections.Init();
	maszOpen.Init();
	iGap = psLook->pcTheme->GetMetric(TM_DialogRowGap);
	mpRows = OTMalloc<CSculptNodeRows>(pWindow, psLook->pcTheme);
	mpRows->GetChangeEvent()->Add(this, &CSculptMaterialForm::RowChanged);

	mpName = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), "");
	mpName->SetShortens(true);
	mpName->SetDesiredSize(0, -1);  //As wide as there's room for.
	mpName->SetAlignment(CSH_Stretch, CSV_Center);
	mpSlots = OTMalloc<CSculptSlotList>(pWindow, psLook, pcPage);
	mpSlots->SetInsets(0, 0, iGap, 0);
	mpForm = OTMalloc<CForm>(pWindow, psLook);
	mpForm->GetSectionEvent()->Add(this, &CSculptMaterialForm::SectionClicked);
	pContent = OTMalloc<CGridContainer>(pWindow);
	pContent->SetSizedByContent(true);  //What it scrolls over.
	pContent->AddComponent(mpForm, 0, 0, 1, 1, 1, 0);
	pContent->AddComponent(OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), ""), 0, 1, 1, 1, 1, 1);  //What room is left is under the rows.
	pContent->SetAlignment(CSH_Stretch, CSV_Stretch);
	pPane = OTMalloc<CScrollPane>(pWindow, psLook->pcTheme);
	pPane->SetContent(pContent);
	pPane->SetPolicy(SBO_Horizontal, SPP_Never);
	pPane->SetBesideBar(true);
	pPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	AddComponent(mpName, 0, 0, 1, 1, 1, 0);
	AddGap(0, 1, 1, iGap);
	AddComponent(pPane, 0, 3, 1, 1, 1, 1);  //Under the slots, when they're there.
	SetInsets(4, 6, 4, 6);
	SetAlignment(CSH_Stretch, CSV_Stretch);

	mpNodes->GetGraphShownEvent()->Add(this, &CSculptMaterialForm::GraphShown);
	mpNodes->GetValuesShownEvent()->Add(this, &CSculptMaterialForm::ValuesShown);
	ShowName(NULL);
	CloseAll();
	GraphShown();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::Class(void)
{
	CGridContainer::Class();
	U_Pointer(mpsLook);
	M_Pointer(mpNodes);
	M_Pointer(mpName);
	M_Pointer(mpSlots);
	M_Pointer(mpForm);
	M_Pointer(mpRows);
	M_Embedded(mapSections);
	U_Unknown(CArrayChars, maszOpen);
	M_Pointer(mpDisplacement);
	M_Pointer(mpTexelsPerUnit);
	M_Pointer(mpLargestImage);
	M_Pointer(mpTwoSided);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::Free(void)
{
	if (mpNodes.IsNotNull())
	{
		mpNodes->GetGraphShownEvent()->Remove(this);
		mpNodes->GetValuesShownEvent()->Remove(this);
	}
	if (mpRows.IsNotNull())
	{
		mpRows->GetChangeEvent()->Remove(this);
	}
	maszOpen.Kill();
	CGridContainer::Free();
}


Ptr<CLabel> CSculptMaterialForm::GetNameLabel(void) const { return mpName; }
Ptr<CSculptSlotList> CSculptMaterialForm::GetSlots(void) const { return mpSlots; }
Ptr<CSculptNodeRows> CSculptMaterialForm::GetRows(void) const { return mpRows; }
size CSculptMaterialForm::NumSections(void) { return mapSections.NumElements(); }
Ptr<CSculptMaterialSection> CSculptMaterialForm::GetSection(size uiIndex) { return mapSections.Get(uiIndex); }
Ptr<CNumberField> CSculptMaterialForm::GetDisplacementField(void) const { return mpDisplacement; }
Ptr<CNumberField> CSculptMaterialForm::GetTexelsPerUnitField(void) const { return mpTexelsPerUnit; }
Ptr<CNumberField> CSculptMaterialForm::GetLargestImageField(void) const { return mpLargestImage; }
Ptr<CCheckBox> CSculptMaterialForm::GetTwoSidedBox(void) const { return mpTwoSided; }
void CSculptMaterialForm::RowChanged(void) { mpNodes->FieldChanged(); }  //Which has ValuesShown called.
void CSculptMaterialForm::DisplacementChanged(CNumberField* pcField) { mpNodes->SetDisplacement((float32)pcField->GetValue()); }
void CSculptMaterialForm::ImageSizeChanged(CNumberField* pcField) { mpNodes->SetImageSize((float32)mpTexelsPerUnit->GetValue(), (int32)mpLargestImage->GetValue()); }
void CSculptMaterialForm::TwoSidedTicked(CCheckBox* pcBox) { mpNodes->SetTwoSided(pcBox->IsTicked()); }


//////////////////////////////////////////////////////////////////////////
//
// The section of a path: NULL if there's none, or what it's in hasn't been
// opened.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterialSection> CSculptMaterialForm::FindSection(const char* szPath)
{
	size	i;

	for (i = 0; i < mapSections.NumElements(); i++)
	{
		if (mapSections.Get(i)->mszPath.Equals(szPath))
		{
			return mapSections.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptMaterialForm::GetSectionTitle(const char* szPath)
{
	Ptr<CSculptMaterialSection>	pSection;

	pSection = FindSection(szPath);
	return pSection.IsNull() ? NULL : pSection->mpForm->GetSectionButton(pSection->miRow)->GetCaptionLabel()->GetText();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptMaterialForm::IsSectionOpen(const char* szPath)
{
	Ptr<CSculptMaterialSection>	pSection;

	pSection = FindSection(szPath);
	return pSection.IsNotNull() && pSection->mpForm->IsSectionOpen(pSection->miRow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::ShowName(Ptr<CSculptMaterial> pMaterial)
{
	mpName->SetText(pMaterial.IsNull() ? "No material" : pMaterial->mszName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::ShowSlots(Ptr<CSculptInstance> pObject, int32 iSlot)
{
	bool	bShown;

	bShown = mpSlots->Show(pObject, iSlot);
	if (bShown == mpSlots->GetParent().IsNotNull())
	{
		return;
	}
	if (bShown)
	{
		AddComponent(mpSlots, 0, 2, 1, 1, 1, 0);
	}
	else
	{
		RemoveComponent(mpSlots);
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The sections of the graph shown next are as they are to begin with: the
// Surface and the output's open, and what the Surface is made from closed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::CloseAll(void)
{
	maszOpen.ReInit();
	maszOpen.Add(SCULPT_MATERIAL_SURFACE);
	maszOpen.Add(SCULPT_MATERIAL_OUTPUT);
}


//////////////////////////////////////////////////////////////////////////
//
// The rows gone, with what listens to them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::RemoveRows(void)
{
	size	i;

	for (i = 0; i < mapSections.NumElements(); i++)
	{
		mapSections.Get(i)->mpInside->GetSectionEvent()->Remove(this);
	}
	mpForm->RemoveAllRows();
	mapSections.RemoveAll();
	mpRows->Forget();
	mpDisplacement = NULL;
	mpTexelsPerUnit = NULL;
	mpLargestImage = NULL;
	mpTwoSided = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes' graph is another, or is linked otherwise: its rows are made
// again, the sections that were open still so.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::GraphShown(void)
{
	Ptr<CSculptGraph>	pGraph;

	RemoveRows();
	pGraph = mpNodes->GetGraph();
	if (pGraph.IsNotNull())
	{
		AddInput(mpForm, pGraph->GetOutput(), 0, "");
		AddSection(mpForm, "Material Output", pGraph->GetOutput(), SCULPT_MATERIAL_OUTPUT);
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A setting was changed, here or in the node editor, or by an undo.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::ValuesShown(void)
{
	mpRows->ShowValues();
	if (mpDisplacement.IsNotNull())
	{
		mpDisplacement->SetValue(mpNodes->GetDisplacement());
		mpTexelsPerUnit->SetValue(mpNodes->GetTexelsPerUnit());
		mpLargestImage->SetValue(mpNodes->GetLargestImage());
		mpTwoSided->SetTicked(mpNodes->IsTwoSided());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pNode's uiInput'th input in pForm: its own value, or a section for the
// node that feeds it.  szPath is pNode's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::AddInput(Ptr<CForm> pForm, Ptr<CSculptNode> pNode, size uiInput, const char* szPath)
{
	Ptr<CSculptGraph>	pGraph;
	Ptr<CSculptNode>	pFrom;
	CChars				szTitle;
	CChars				szInput;

	pGraph = mpNodes->GetGraph();
	pFrom = pGraph->GetLinked(&pNode, uiInput);
	szTitle.Init();
	pGraph->GetInputLabel(&szTitle, &pNode, uiInput);
	if (pFrom.IsNull())
	{
		pForm->AddRow(NULL, mpRows->MakeValue(pGraph, pNode, uiInput, szTitle.Text()));
	}
	else
	{
		szTitle.Append(": ");
		SolidNodeTitle(&szTitle, &pFrom->mpTexture);
		szInput.Init(szPath);
		szInput.Append((int32)uiInput);
		szInput.Append('.');
		AddSection(pForm, szTitle.Text(), pFrom, szInput.Text());
		szInput.Kill();
	}
	szTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::AddSection(Ptr<CForm> pForm, const char* szTitle, Ptr<CSculptNode> pNode, const char* szPath)
{
	Ptr<CSculptMaterialSection>	pSection;
	Ptr<CForm>					pInside;
	int32						iRow;

	pInside = OTMalloc<CForm>(mpWindow, mpsLook);
	pInside->SetInsets(0, 0, 0, SCULPT_MATERIAL_INDENT);
	pInside->SetAlignment(CSH_Stretch, CSV_Center);
	pInside->GetSectionEvent()->Add(this, &CSculptMaterialForm::SectionClicked);
	iRow = pForm->AddSection(szTitle, maszOpen.Contains(szPath));
	pForm->AddRow(NULL, pInside);
	pForm->EndSection();
	pSection = OTMalloc<CSculptMaterialSection>(pForm, iRow, pInside, pNode, szPath);
	mapSections.Add(pSection);
	if (pForm->IsSectionOpen(iRow))
	{
		FillSection(pSection);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The section's rows: its node's settings, then its inputs.  Only once,
// when it's first open: a node that feeds several would otherwise have all
// it's made from made again under each.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::FillSection(Ptr<CSculptMaterialSection> pSection)
{
	CArray<CComponent>	apRows;
	size				i;

	pSection->mbFilled = true;
	if (pSection->mpNode->IsOutput())
	{
		AddOutput(pSection->mpInside);
		return;
	}
	apRows.Init();
	mpRows->MakeSettings(pSection->mpNode->mpTexture, &apRows);
	for (i = 0; i < apRows.NumElements(); i++)
	{
		pSection->mpInside->AddRow(NULL, apRows.Get(i));
	}
	apRows.Kill();
	for (i = 0; i < mpNodes->GetGraph()->NumInputs(&pSection->mpNode); i++)
	{
		AddInput(pSection->mpInside, pSection->mpNode, i, pSection->mszPath.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The output's own settings, as its box has them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::AddOutput(Ptr<CForm> pForm)
{
	Ptr<CLabel>	pNote;

	mpDisplacement = AddNumber(pForm, "Displacement", mpNodes->GetDisplacement(), 0.0, SCULPT_DISPLACEMENT_MAX);
	mpDisplacement->GetChangeEvent()->Add(this, &CSculptMaterialForm::DisplacementChanged);
	if (mpNodes->GetNote()[0] != '\0')
	{
		pNote = pForm->AddText(mpNodes->GetNote(), true);
		pNote->SetMultiLine(true);
	}
	mpTexelsPerUnit = AddNumber(pForm, "Texels per Unit", mpNodes->GetTexelsPerUnit(), SCULPT_DENSITY_LEAST, SCULPT_DENSITY_MOST);
	mpTexelsPerUnit->GetChangeEvent()->Add(this, &CSculptMaterialForm::ImageSizeChanged);
	mpLargestImage = AddNumber(pForm, "Largest Image", mpNodes->GetLargestImage(), SCULPT_IMAGE_LEAST, SCULPT_IMAGE_MOST);
	mpLargestImage->SetWhole(true);
	mpLargestImage->GetChangeEvent()->Add(this, &CSculptMaterialForm::ImageSizeChanged);
	mpTwoSided = pForm->AddCheckBox("2-Sided", mpNodes->IsTwoSided());
	mpTwoSided->GetChangeEvent()->Add(this, &CSculptMaterialForm::TwoSidedTicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNumberField> CSculptMaterialForm::AddNumber(Ptr<CForm> pForm, const char* szLabel, float64 fValue, float64 fLeast, float64 fMost)
{
	Ptr<CNumberField>	pNumber;

	pNumber = OTMalloc<CNumberField>(mpWindow, mpsLook->pcTheme, szLabel, fValue);
	pNumber->SetRange(fLeast, fMost);
	pForm->AddRow(NULL, pNumber);
	return pNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// A title in pcForm was clicked: which section it is is found by what's
// changed.  A section opened the first time is given its rows.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialForm::SectionClicked(CForm* pcForm)
{
	Ptr<CSculptMaterialSection>	pSection;
	const char*					szPath;
	size						uiNumSections;
	size						i;

	uiNumSections = mapSections.NumElements();
	for (i = 0; i < uiNumSections; i++)
	{
		pSection = mapSections.Get(i);
		szPath = pSection->mszPath.Text();
		if ((&pSection->mpForm != pcForm) || (pcForm->IsSectionOpen(pSection->miRow) == maszOpen.Contains(szPath)))
		{
			continue;
		}
		if (!pcForm->IsSectionOpen(pSection->miRow))
		{
			maszOpen.Remove(szPath);
			continue;
		}
		maszOpen.Add(szPath);
		if (!pSection->mbFilled)
		{
			FillSection(pSection);
			LayoutChanged();
		}
	}
}

