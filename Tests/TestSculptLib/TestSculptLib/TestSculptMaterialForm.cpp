/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "ProceduralLib/SolidFlat.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ProceduralLib/SolidMerge.h"
#include "ProceduralLib/SolidNoise.h"
#include "ProceduralLib/SolidRamp.h"
#include "ProceduralLib/SolidWarp.h"
#include "SculptLib/SculptMaterialForm.h"
#include "SculptTestShape.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


//A material of the page's.
static Ptr<CSculptMaterial> TestSculptMaterialFormAdd(CSculptPage* pcPage, const char* szName, Ptr<CSolidTexture> pSurface)
{
	Ptr<CSculptMaterial>	pMaterial;

	pMaterial = pcPage->AddMaterial(szName, OPMalloc<CSculptGraph>(pSurface));
	pMaterial->mfTexelsPerUnit = TEST_SCULPT_STACK_TEXELS;
	return pMaterial;
}


//The row of a texture's field, NULL if none of the rows is; the last with bLast, if there are several.
static Ptr<CSculptField> TestSculptMaterialFormField(Ptr<CSculptNodeRows> pRows, CSolidTexture* pcTexture, const char* szField, bool bLast = false)
{
	Ptr<CSculptField>	pFound;
	size	i;

	for (i = 0; i < pRows->NumFields(); i++)
	{
		if ((&pRows->GetField(i)->GetTexture() == pcTexture) && (StringCompare(pRows->GetField(i)->GetFieldName(), szField) == 0))
		{
			pFound = pRows->GetField(i);
			if (!bLast)
			{
				break;
			}
		}
	}
	return pFound;
}


//As dragging it does.
static void TestSculptMaterialFormSet(Ptr<CNumberField> pNumber, float64 fValue)
{
	pNumber->SetValue(fValue);
	pNumber->GetChangeEvent()->Call(&pNumber);
}


static void TestSculptMaterialFormClick(Ptr<CSculptMaterialForm> pForm, const char* szPath)
{
	Ptr<CSculptMaterialSection>	pSection;

	pSection = pForm->FindSection(szPath);
	AssertTrue(pSection.IsNotNull());
	pSection->mpForm->GetSectionButton(pSection->miRow)->Click();
}


//////////////////////////////////////////////////////////////////////////
//
// Marble: its ramp's rows under the Surface, and its warp's when that's
// opened, and so on.  What's opened stays so through an undo, and is
// closed for another material.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialFormFollowed(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptMaterial>		pMarble;
		Ptr<CSculptMaterial>		pWood;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSculptMaterialForm>	pForm;
		Ptr<CSculptGraph>			pGraph;
		CSolidWarp*					pcWarp;
		size						uiFields;

		s.Init();
		pForm = s.pPage->GetMaterialForm();
		AssertString("No material", pForm->GetNameLabel()->GetText());
		AssertSize(0, pForm->NumSections());
		AssertTrue(pForm->GetDisplacementField().IsNull());

		pMarble = TestSculptMaterialFormAdd(&s.pPage, "Marble", MakeSolidMarble(LT_Persistent, 3));
		pWood = TestSculptMaterialFormAdd(&s.pPage, "Wood", MakeSolidWood(LT_Persistent, 3));
		pObject = s.Add(SP_Box, pMarble);
		AssertString("Marble", pForm->GetNameLabel()->GetText());
		pGraph = s.pPage->GetNodes()->GetGraph();
		AssertString("Surface: Color Ramp", pForm->GetSectionTitle("0."));
		AssertTrue(pForm->IsSectionOpen("0."));
		AssertString("Material Output", pForm->GetSectionTitle("Output"));
		AssertTrue(pForm->IsSectionOpen("Output"));
		AssertTrue(pForm->GetRows()->FindRamp(&pGraph->GetSurface()).IsNotNull());

		//What feeds the ramp isn't there until it's opened.
		pcWarp = dynamic_cast<CSolidWarp*>(&pGraph->GetNode(2)->mpTexture);
		AssertNotNull(pcWarp);
		AssertSize(3, pForm->NumSections());
		AssertFalse(pForm->IsSectionOpen("0.0."));
		AssertTrue(TestSculptMaterialFormField(pForm->GetRows(), pcWarp, "mfAmount").IsNull());
		TestSculptMaterialFormClick(pForm, "0.0.");
		AssertTrue(pForm->IsSectionOpen("0.0."));
		AssertTrue(TestSculptMaterialFormField(pForm->GetRows(), pcWarp, "mfAmount").IsNotNull());
		AssertSize(5, pForm->NumSections());  //The warp's two inputs.
		AssertNotNull(pForm->GetSectionTitle("0.0.0."));
		AssertNotNull(pForm->GetSectionTitle("0.0.1."));
		TestSculptMaterialFormClick(pForm, "0.0.1.");
		AssertTrue(pForm->IsSectionOpen("0.0.1."));
		AssertSize(5, pForm->NumSections());  //A noise has none.

		//Closed and opened again: the same rows, and what was open in it still is.
		uiFields = pForm->GetRows()->NumFields();
		TestSculptMaterialFormClick(pForm, "0.0.");
		AssertFalse(pForm->IsSectionOpen("0.0."));
		TestSculptMaterialFormClick(pForm, "0.0.");
		AssertTrue(pForm->IsSectionOpen("0.0."));
		AssertTrue(pForm->IsSectionOpen("0.0.1."));
		AssertSize(uiFields, pForm->GetRows()->NumFields());

		//Another graph from the history: the same sections open.
		s.pPage->GetNodes()->SetDisplacement(0.5f);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->GetNodes()->GetGraph() != pGraph);
		AssertTrue(pForm->IsSectionOpen("0.0."));
		AssertTrue(pForm->IsSectionOpen("0.0.1."));
		AssertFalse(pForm->IsSectionOpen("0.0.0."));
		AssertSize(uiFields, pForm->GetRows()->NumFields());

		//Another material: only what's open to begin with.
		AssertTrue(s.pPage->AssignMaterial(pWood, s.pPage->GetSelection()));
		AssertString("Wood", pForm->GetNameLabel()->GetText());
		AssertString("Surface: Mix", pForm->GetSectionTitle("0."));
		AssertFalse(pForm->IsSectionOpen("0.0."));
		s.pPage->RenameMaterial(pWood, "Oak");
		AssertString("Oak", pForm->GetNameLabel()->GetText());
		AssertTrue(s.pPage->Undo());
		AssertString("Wood", pForm->GetNameLabel()->GetText());

		//None.
		s.pPage->TakeMaterialOffCommand();
		AssertString("No material", pForm->GetNameLabel()->GetText());
		AssertSize(0, pForm->NumSections());
		AssertSize(0, pForm->GetRows()->NumFields());

		pGraph = NULL;
		pForm = NULL;
		pObject = NULL;
		pWood = NULL;
		pMarble = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A setting changed in the tab is the node's, shown in its box, baked and
// one step to undo; one changed in a box is shown in the tab.  So are the
// output's.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialFormChanged(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptMaterial>		pMarble;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSculptMaterialForm>	pForm;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CSculptField>			pHere;
		Ptr<CSculptField>			pThere;
		Ptr<CSculptRamp>			pRamp;
		CSolidWarp*					pcWarp;
		CSolidRamp*					pcRamp;
		size						uiSteps;
		size						i;

		s.Init();
		pForm = s.pPage->GetMaterialForm();
		pNodes = s.pPage->GetNodes();
		pMarble = TestSculptMaterialFormAdd(&s.pPage, "Marble", MakeSolidMarble(LT_Persistent, 3));
		pObject = s.Add(SP_Box, pMarble);
		TestSculptMaterialFormClick(pForm, "0.0.");
		pcWarp = dynamic_cast<CSolidWarp*>(&pNodes->GetGraph()->GetNode(2)->mpTexture);
		uiSteps = s.pPage->GetHistory()->NumDone();

		//Here, twice in a moment: one step.
		pHere = TestSculptMaterialFormField(pForm->GetRows(), pcWarp, "mfAmount");
		for (i = 0; (i < pNodes->NumFields()) && pThere.IsNull(); i++)
		{
			if ((&pNodes->GetField(i)->GetTexture() == pcWarp) && (StringCompare(pNodes->GetField(i)->GetFieldName(), "mfAmount") == 0))
			{
				pThere = pNodes->GetField(i);
			}
		}
		AssertTrue(pThere.IsNotNull());
		TestSculptMaterialFormSet(pHere->GetNumber(), 0.5);
		TestSculptMaterialFormSet(pHere->GetNumber(), 0.25);
		AssertFloat(0.25f, pcWarp->mfAmount, 6);
		AssertDouble(0.25, pThere->GetNumber()->GetValue(), 6);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertString("Setting", s.pPage->GetHistory()->GetUndoName());
		AssertTrue(pMarble->mpGraph == pNodes->GetGraph());

		//There.
		TestSculptMaterialFormSet(pThere->GetNumber(), 0.75);
		AssertFloat(0.75f, pcWarp->mfAmount, 6);
		AssertDouble(0.75, pHere->GetNumber()->GetValue(), 6);

		//Undone: the tab's rows are the graph's that's shown now.
		AssertTrue(s.pPage->Undo());
		pcWarp = dynamic_cast<CSolidWarp*>(&pNodes->GetGraph()->GetNode(2)->mpTexture);
		AssertFloat(0.9f, pcWarp->mfAmount, 6);
		pHere = TestSculptMaterialFormField(pForm->GetRows(), pcWarp, "mfAmount");
		AssertDouble(0.9f, pHere->GetNumber()->GetValue(), 6);
		AssertTrue(s.pPage->Redo());
		pcWarp = dynamic_cast<CSolidWarp*>(&pNodes->GetGraph()->GetNode(2)->mpTexture);
		pHere = TestSculptMaterialFormField(pForm->GetRows(), pcWarp, "mfAmount");
		AssertDouble(0.75, pHere->GetNumber()->GetValue(), 6);

		//A ramp's key, here, is in the box's bar.
		pcRamp = dynamic_cast<CSolidRamp*>(&pNodes->GetGraph()->GetSurface());
		pRamp = pForm->GetRows()->FindRamp(pcRamp);
		AssertSize(5, pRamp->GetBar()->NumStops());
		pNodes->FindRamp(pcRamp)->GetBar()->Choose(2);
		pRamp->GetBar()->GetStop(2)->fPlace = 0.7f;
		pRamp->BarChanged(&pRamp->GetBar());
		AssertFloat(0.7f, pcRamp->masKeys.Get(2)->fValue, 6);
		AssertFloat(0.7f, pNodes->FindRamp(pcRamp)->GetBar()->GetStop(2)->fPlace, 6);
		AssertInt(2, pNodes->FindRamp(pcRamp)->GetBar()->GetChosen());
		AssertInt(0, pRamp->GetBar()->GetChosen());

		//The output's.
		TestSculptMaterialFormSet(pForm->GetDisplacementField(), 0.5);
		AssertFloat(0.5f, pNodes->GetDisplacement(), 6);
		AssertDouble(0.5, pNodes->GetDisplacementField()->GetValue(), 6);
		AssertString("Displacement", s.pPage->GetHistory()->GetUndoName());
		pNodes->SetDisplacement(0.25f);
		AssertDouble(0.25, pForm->GetDisplacementField()->GetValue(), 6);
		TestSculptMaterialFormSet(pForm->GetLargestImageField(), 256.0);
		AssertInt(256, pMarble->miLargestImage);
		AssertDouble(256.0, pNodes->GetLargestImageField()->GetValue(), 6);
		AssertString("Largest Image", s.pPage->GetHistory()->GetUndoName());
		pForm->GetTwoSidedBox()->Toggle();
		AssertTrue(pMarble->mbTwoSided);
		AssertTrue(pNodes->GetTwoSidedBox()->IsTicked());
		AssertString("2-Sided", s.pPage->GetHistory()->GetUndoName());
		AssertTrue(s.pPage->Undo());
		AssertFalse(pForm->GetTwoSidedBox()->IsTicked());
		TestSculptMaterialFormSet(pForm->GetTexelsPerUnitField(), 8.0);
		AssertFloat(8.0f, pMarble->mfTexelsPerUnit, 6);
		AssertTrue(s.pPage->Undo());
		AssertFloat(TEST_SCULPT_STACK_TEXELS, pMarble->mfTexelsPerUnit, 6);
		AssertDouble(TEST_SCULPT_STACK_TEXELS, pForm->GetTexelsPerUnitField()->GetValue(), 6);

		pRamp = NULL;
		pThere = NULL;
		pHere = NULL;
		pNodes = NULL;
		pForm = NULL;
		pObject = NULL;
		pMarble = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// One noise feeding both of a mix's inputs has a row in each, which stay
// the same.  A link taken off in the node editor leaves the input's own
// value here, and one made a section again.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialFormLinked(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSolidNoise>			pNoise;
		Ptr<CSculptMaterial>		pMix;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSculptMaterialForm>	pForm;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CNodeBox>				pMixBox;
		Ptr<CNodeBox>				pNoiseBox;
		Ptr<CSculptValue>			pValue;
		Ptr<CSculptField>			pFirst;
		Ptr<CSculptField>			pSecond;
		CSculptNode*				pcMix;
		size						uiFields;

		s.Init();
		pForm = s.pPage->GetMaterialForm();
		pNodes = s.pPage->GetNodes();
		pNoise = OPMalloc<CSolidNoise>(FN_Sum, 2, 5);
		pMix = TestSculptMaterialFormAdd(&s.pPage, "Mix", OPMalloc<CSolidMerge>(SM_Multiply, pNoise, pNoise));
		pObject = s.Add(SP_Box, pMix);
		uiFields = pForm->GetRows()->NumFields();
		TestSculptMaterialFormClick(pForm, "0.0.");
		TestSculptMaterialFormClick(pForm, "0.1.");
		AssertTrue(pForm->GetRows()->NumFields() > uiFields);
		AssertTrue(pForm->FindSection("0.0.")->mpNode == pForm->FindSection("0.1.")->mpNode);
		pcMix = &pNodes->GetGraph()->GetNode(1);
		AssertTrue(pForm->GetRows()->FindValue(pcMix, 1).IsNull());

		//Its scale changed in the second's rows is the first's too.
		pFirst = TestSculptMaterialFormField(pForm->GetRows(), &pNoise, "mfScale");
		pSecond = TestSculptMaterialFormField(pForm->GetRows(), &pNoise, "mfScale", true);
		AssertTrue(pFirst.IsNotNull());
		AssertTrue(pFirst != pSecond);
		TestSculptMaterialFormSet(pSecond->GetNumber(), 2.0);
		AssertDouble(2.0, pFirst->GetNumber()->GetValue(), 6);

		//Taken off, as the node editor does it.
		pMixBox = pNodes->FindBox(pcMix);
		pNoiseBox = pNodes->FindBox(&pNodes->GetGraph()->GetNode(2));
		pNodes->Unlinked(&pNoiseBox, 0, &pMixBox, 1);
		AssertNull(pForm->GetSectionTitle("0.1."));
		AssertTrue(pForm->IsSectionOpen("0.0."));
		pValue = pForm->GetRows()->FindValue(pcMix, 1);
		AssertTrue(pValue.IsNotNull());
		pValue->GetColour()->SetColour(0.5f, 0.25f, 1.0f);
		pValue->GetColour()->GetChangeEvent()->Call(&pValue->GetColour());
		AssertFloat(0.25f, pValue->GetFlat()->msSample.sColour.y, 6);
		AssertFloat(0.25f, pNodes->FindValue(pcMix, 1)->GetColour()->GetColour()[1], 6);
		pNodes->Linked(&pNoiseBox, 0, &pMixBox, 1);
		AssertTrue(pForm->IsSectionOpen("0.1."));
		AssertTrue(pForm->GetRows()->FindValue(pcMix, 1).IsNull());

		pSecond = NULL;
		pFirst = NULL;
		pValue = NULL;
		pNoiseBox = NULL;
		pMixBox = NULL;
		pNodes = NULL;
		pForm = NULL;
		pObject = NULL;
		pMix = NULL;
		pNoise = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An object of two slots: the tab has the list of them, and a slot chosen
// there shows its own material.  An object of one has no list.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialFormSlots(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptMaterial>		pMarble;
		Ptr<CSculptMaterial>		pWood;
		Ptr<CSculptInstance>		pObject;
		Ptr<CSculptMaterialForm>	pForm;

		s.Init();
		pForm = s.pPage->GetMaterialForm();
		pMarble = TestSculptMaterialFormAdd(&s.pPage, "Marble", MakeSolidMarble(LT_Persistent, 3));
		pWood = TestSculptMaterialFormAdd(&s.pPage, "Wood", MakeSolidWood(LT_Persistent, 3));
		AssertFalse(pForm->GetSlots()->GetParent().IsNotNull());
		pObject = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CTestSculptSlotsBase>(2), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		s.pPage->SetCurrent(pObject);
		AssertTrue(pForm->GetSlots()->GetParent().IsNotNull());
		AssertInt(2, pForm->GetSlots()->GetTree()->NumNodes());
		AssertTrue(s.pPage->AssignMaterial(pMarble, s.pPage->GetSelection()));
		AssertString("Marble", pForm->GetNameLabel()->GetText());

		//By the tab's list, which the Modify tab's follows.
		pForm->GetSlots()->GetTree()->SelectNode(1);
		AssertInt(1, s.pPage->GetSlotOf(pObject->mpObject));
		AssertInt(1, s.pPage->GetModifyPanel()->GetSlotList()->GetTree()->GetSelectedNode());
		AssertString("No material", pForm->GetNameLabel()->GetText());
		AssertSize(0, pForm->NumSections());
		AssertTrue(s.pPage->AssignMaterial(pWood, s.pPage->GetSelection()));
		AssertString("Surface: Mix", pForm->GetSectionTitle("0."));
		s.pPage->GetModifyPanel()->GetSlotList()->GetTree()->SelectNode(0);
		AssertInt(0, pForm->GetSlots()->GetTree()->GetSelectedNode());
		AssertString("Marble", pForm->GetNameLabel()->GetText());
		AssertString("Surface: Color Ramp", pForm->GetSectionTitle("0."));

		if (getenv("SCULPT_MATERIAL_TAB_PICTURE") != NULL)  //Saves the window there, to look at.
		{
			TestSculptMaterialFormClick(pForm, "0.0.");
			TestSculptMaterialFormClick(pForm, "0.0.1.");
			s.pPage->GetTabs()->Select((size)3);
			s.pWindow->RunPosted();
			s.pWindow->Show();
			SavePNG(s.pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_MATERIAL_TAB_PICTURE"));
		}

		s.Add(SP_Box, pWood);
		AssertFalse(pForm->GetSlots()->GetParent().IsNotNull());
		AssertString("Wood", pForm->GetNameLabel()->GetText());

		pForm = NULL;
		pObject = NULL;
		pWood = NULL;
		pMarble = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialForm(void)
{
	BeginTests();

	TestSculptMaterialFormFollowed();
	TestSculptMaterialFormChanged();
	TestSculptMaterialFormLinked();
	TestSculptMaterialFormSlots();

	TestStatistics();
}
