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
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/SolidColour.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ProceduralLib/SolidMerge.h"
#include "ProceduralLib/SolidRamp.h"
#include "ProceduralLib/SolidValue.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SolidShow.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_INPUTS_DIRECTORY	"Output" _FS_ "TestSculptInputs"


//////////////////////////////////////////////////////////////////////////
//
// The pages' windows here aren't shown, so they don't tick.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptInputsNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pTexture's sample at a point.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptInputsColour(Ptr<CSolidTexture> pTexture, SSolidSample* psSample)
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;

	sPosition.Init(0.3f, -0.2f, 0.7f);
	sNormal.Init(0, 0, 1);
	psSample->Init();
	pTexture->Sample(&sPosition, &sNormal, 0.01f, psSample);
}


//////////////////////////////////////////////////////////////////////////
//
// The node of the graph whose texture is of szClass, NULL if none.  The
// output node has no texture.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptNode> TestSculptInputsNode(Ptr<CSculptGraph> pGraph, const char* szClass)
{
	size	i;

	for (i = 0; i < pGraph->NumNodes(); i++)
	{
		if (pGraph->GetNode(i)->mpTexture.IsNotNull() && (StringCompare(pGraph->GetNode(i)->mpTexture->ClassName(), szClass) == 0))
		{
			return pGraph->GetNode(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The node editor's field named szField, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptField> TestSculptInputsField(Ptr<CSculptNodes> pNodes, const char* szField)
{
	size	i;

	for (i = 0; i < pNodes->NumFields(); i++)
	{
		if (StringCompare(pNodes->GetField(i)->GetFieldName(), szField) == 0)
		{
			return pNodes->GetField(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A Value node is a number linked to inputs, as Blender's, of the Input
// kind.  One linked to two inputs drives both, and it's a node of the
// graph, not an input's own value, copied with it.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptInputsValue(void)
{
	ObjectsInit();
	{
		Ptr<CSolidValue>	pValue;
		Ptr<CSolidMerge>	pMerge;
		Ptr<CSculptGraph>	pGraph;
		Ptr<CSculptNode>	pNode;
		Ptr<CSolidTexture>	pCopy;
		SSolidSample		sSample;

		AssertString("Input", SolidNodeKindName(SNK_Input));
		pValue = OPMalloc<CSolidValue>(0.5f);
		AssertInt(SNK_Input, SolidNodeKind(&pValue));
		AssertFalse(CSculptGraph::IsValue(pValue));

		//Linked to both of a multiply's inputs: the square.
		pMerge = OPMalloc<CSolidMerge>(SM_Multiply, pValue, pValue);
		pGraph = OPMalloc<CSculptGraph>(pMerge);
		pNode = pGraph->FindNode(&pValue);
		AssertTrue(pNode.IsNotNull());
		AssertTrue(pGraph->GetLinked(&pGraph->FindNode(&pMerge), 0) == pNode);
		AssertTrue(pGraph->GetLinked(&pGraph->FindNode(&pMerge), 1) == pNode);
		TestSculptInputsColour(pGraph->GetSurface(), &sSample);
		AssertFloat(0.25f, sSample.sColour.x, 5);
		pValue->mfValue = 0.8f;
		pValue->Changed();
		TestSculptInputsColour(pGraph->GetSurface(), &sSample);
		AssertFloat(0.64f, sSample.sColour.x, 5);

		//Copied, it's still a node, and so is a copy of its own.
		pGraph = pGraph->Copy(LT_Persistent);
		pNode = TestSculptInputsNode(pGraph, "CSolidValue");
		AssertTrue(pNode.IsNotNull());
		AssertFloat(0.8f, ((CSolidValue*)&pNode->mpTexture)->mfValue, 6);
		pCopy = SolidCopy(LT_Persistent, &pNode->mpTexture);
		AssertTrue(pCopy.IsNotNull());
		AssertFloat(0.8f, ((CSolidValue*)&pCopy)->mfValue, 6);

		pCopy = NULL;
		pNode = NULL;
		pGraph = NULL;
		pMerge = NULL;
		pValue = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A material of a Value node on a ramp's factor, the ramp multiplied by
// an RGB node: on the page each is a node with its field, a number 0 to
// 1 and a colour, and changing either changes the material, a step.
// Saved in a Sculpt file and in a material's file, both come back as
// nodes.  The Add menu's Input menu, first as Blender's, has the two, and
// each added is a node of its class.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptInputsPage(void)
{
	char		szFile[] = TEST_SCULPT_INPUTS_DIRECTORY _FS_ "Inputs";
	char		szMaterial[] = TEST_SCULPT_INPUTS_DIRECTORY _FS_ "InputsMaterial";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.MakeDirs(true, TEST_SCULPT_INPUTS_DIRECTORY, NULL));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CSculptField>			pField;
		Ptr<CColourField>			pColourField;
		Ptr<CMenuContainer>			pMenu;
		Ptr<CMenuContainer>			pKindMenu;
		Ptr<CSolidValue>			pValue;
		Ptr<CSolidRamp>				pRamp;
		Ptr<CSolidColour>			pColour;
		Ptr<CSculptNode>			pNode;
		SDialogLook					sLook;
		SSolidSample				sSample;
		size						uiNodes;
		size						uiHistory;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptInputsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();

		pValue = OPMalloc<CSolidValue>(0.5f);
		pRamp = OPMalloc<CSolidRamp>(pValue);
		pRamp->AddKey(0.0f, Set32BitColour((uint8)0, (uint8)0, (uint8)0));
		pRamp->AddKey(1.0f, Set32BitColour((uint8)255, (uint8)255, (uint8)255));
		pColour = OPMalloc<CSolidColour>(0.8f, 0.4f, 0.2f);
		pPage->SetMaterial(OPMalloc<CSolidMerge>(SM_Multiply, pRamp, pColour));
		pWindow->Layout();
		AssertTrue(pNodes->GetGraph()->FindNode(&pValue).IsNotNull());
		AssertTrue(pNodes->GetGraph()->FindNode(&pColour).IsNotNull());
		TestSculptInputsColour(pNodes->GetGraph()->GetSurface(), &sSample);
		AssertFloat(0.4f, sSample.sColour.x, 2);
		AssertFloat(0.1f, sSample.sColour.z, 2);

		//The Value's field: the ramp's factor.
		pField = TestSculptInputsField(pNodes, "mfValue");
		AssertTrue(pField.IsNotNull());
		uiHistory = pPage->GetHistory()->NumDone();
		pField->Set(1.0);
		pNodes->FieldChanged();
		AssertSize(uiHistory + 1, pPage->GetHistory()->NumDone());
		TestSculptInputsColour(pNodes->GetGraph()->GetSurface(), &sSample);
		AssertFloat(0.8f, sSample.sColour.x, 2);

		//The RGB's field: one colour field of its three.
		pField = TestSculptInputsField(pNodes, "msColour");
		AssertTrue(pField.IsNotNull());
		pColourField = pField->MakeColour(pWindow, pTheme, "Color");
		AssertFloat(0.8f, pColourField->GetColour()[0], 6);
		AssertFloat(0.2f, pColourField->GetColour()[2], 6);
		pColourField->SetColour(0.1f, 0.6f, 0.9f);
		pField->ColourChanged(&pColourField);
		TestSculptInputsColour(pNodes->GetGraph()->GetSurface(), &sSample);
		AssertFloat(0.1f, sSample.sColour.x, 2);
		AssertFloat(0.9f, sSample.sColour.z, 2);
		pColourField = NULL;

		//Saved in both files, and opened: nodes, as they were.
		AssertTrue(pPage->Save(szFile));
		AssertTrue(pPage->ExportMaterial(szMaterial));
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertTrue(TestSculptInputsNode(pNodes->GetGraph(), "CSolidValue").IsNull());
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		pNode = TestSculptInputsNode(pNodes->GetGraph(), "CSolidValue");
		AssertTrue(pNode.IsNotNull());
		AssertFloat(1.0f, ((CSolidValue*)&pNode->mpTexture)->mfValue, 6);
		pNode = TestSculptInputsNode(pNodes->GetGraph(), "CSolidColour");
		AssertTrue(pNode.IsNotNull());
		AssertFloat(0.6f, ((CSolidColour*)&pNode->mpTexture)->msColour.y, 6);
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertTrue(pPage->ImportMaterial(szMaterial));
		AssertTrue(pPage->AssignMaterial(pPage->GetMaterial(), pPage->GetSelection()));
		AssertTrue(TestSculptInputsNode(pNodes->GetGraph(), "CSolidValue").IsNotNull());
		pNode = TestSculptInputsNode(pNodes->GetGraph(), "CSolidColour");
		AssertTrue(pNode.IsNotNull());
		AssertFloat(0.9f, ((CSolidColour*)&pNode->mpTexture)->msColour.z, 6);

		//The Add menu: Input first, with Value and RGB; each added is a node of its class.
		pMenu = pNodes->MakeAddMenu();
		AssertSize(SNK_Output, pMenu->NumItems());
		pMenu->Open(SInt32Vec2(10, 10), &pNodes->GetEditor(), false);
		pMenu->OpenSubMenu(pMenu->GetItemRow(pMenu->GetItem(SNK_Input)), false);
		pKindMenu = pMenu->GetOpenSubMenu();
		AssertTrue(pKindMenu.IsNotNull());
		AssertSize(2, pKindMenu->NumItems());
		uiNodes = pNodes->GetGraph()->NumNodes();
		pKindMenu->Click(pKindMenu->GetItem(1));
		AssertSize(uiNodes + 1, pNodes->GetGraph()->NumNodes());
		AssertString("CSolidColour", pNodes->GetGraph()->GetNode(uiNodes)->mpTexture->ClassName());
		pKindMenu->Click(pKindMenu->GetItem(0));
		AssertSize(uiNodes + 2, pNodes->GetGraph()->NumNodes());
		AssertString("CSolidValue", pNodes->GetGraph()->GetNode(uiNodes + 1)->mpTexture->ClassName());
		pKindMenu = NULL;
		pMenu = NULL;
		pWindow->CloseAllPopups();

		pNode = NULL;
		pField = NULL;
		pValue = NULL;
		pRamp = NULL;
		pColour = NULL;
		pNodes = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_SCULPT_INPUTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptInputs(void)
{
	BeginTests();

	TestSculptInputsValue();
	TestSculptInputsPage();

	TestStatistics();
}
