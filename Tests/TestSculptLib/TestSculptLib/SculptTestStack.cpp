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
#include "StandardLib/Objects.h"
#include "WindowLib/Command.h"
#include "SculptTestStack.h"


void TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest);


//The pages' windows here aren't shown, so they don't tick.
static bool TestSculptStackNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestSculptStack::Init(void)
{
	pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptStackNoTick, NULL);
	AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
	pPage = OTMalloc<CTestSculptAnswersPage>(pWindow, &sLook, pFontColours);
	pPanel = pPage->GetModifyPanel()->GetStack();
	pCommands = OTMalloc<CCommandSet>();
	pCommands->SetPostWindow(pWindow);
	pPage->AddCommands(pCommands);
	pWindow->SetContainer(pPage);
	SculptTestShowScene(pPage, true);
	pWindow->Layout();
}


void STestSculptStack::Kill(void)
{
	pCommands = NULL;
	pPanel = NULL;
	pPage = NULL;
	sLook.Kill();
	pTheme = NULL;
	pFontColours = NULL;
	SculptTestWindowDone(pWindow, pFactory);
}


//An object of a primitive as it's made, which is selected.
Ptr<CSculptInstance> STestSculptStack::Add(ESculptPrimitive ePrimitive, Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptInstance>	pObject;

	pObject = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(ePrimitive), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
	pPage->SetCurrent(pObject);
	if (pMaterial.IsNotNull())
	{
		pPage->SetTexelsPerUnit(TEST_SCULPT_STACK_TEXELS);
	}
	return pObject;
}


void STestSculptStack::AddRow(const char* szListed) { AssertTrue(pPanel->AddModifier(SculptTestListed(szListed))); }


void STestSculptStack::Select(Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond)
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OTMalloc<CSculptSelection>();
	pSelection->AddNew(pFirst);
	if (pSecond.IsNotNull())
	{
		pSelection->AddNew(pSecond);
	}
	pPage->Select(pSelection);
}


bool STestSculptStack::CanRun(const char* szCommand) { return pCommands->Find(szCommand)->IsEnabled(); }


void STestSculptStack::Run(const char* szCommand)
{
	AssertTrue(pCommands->Run(szCommand));
	pWindow->RunPosted();
	pPage->GetBaker()->BakeFine();
}


//What's made of pInstance, unwrapped and baked, hashed.  It has a material.
void STestSculptStack::Made(Ptr<CSculptInstance> pInstance, CChars* pszDest)
{
	pPage->SetCurrent(pInstance);
	pPage->GetBaker()->BakeFine();
	pszDest->Init();
	TestSculptBaselineLine(pPage, "Made", pszDest);
}


void STestSculptStack::MadeIs(Ptr<CSculptInstance> pInstance, CChars* pszExpected)
{
	CChars	szMade;

	Made(pInstance, &szMade);
	AssertString(pszExpected->Text(), szMade.Text());
	szMade.Kill();
}


//The mesh pInstance's base keeps, NULL if it doesn't.
Ptr<CMesh> STestSculptStack::Mesh(Ptr<CSculptInstance> pInstance) { return pInstance->mpObject->mpBase->GetMesh(); }


//////////////////////////////////////////////////////////////////////////
//
// The mesh shown of pObject, each corner of each face where it is in the
// world.
//
//////////////////////////////////////////////////////////////////////////
void STestSculptStack::World(Ptr<CSculptInstance> pObject, CArrayFloat32Vec3* pasDest)
{
	Ptr<CMesh>		pMesh;
	SFloat4x4		sWorld;
	SFloat32Vec3	sMoved;
	int				i;
	int				k;

	pPage->SetCurrent(pObject);
	pPage->GetBaker()->BakeFine();
	pMesh = pPage->GetMeshEditor()->GetOutput();
	CSculptBuilder::WorldMatrix(&pObject, &sWorld);
	pasDest->Init();
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			Float32Vec3TransformCoord(&sMoved, pMesh->GetPosition(pMesh->GetFaceCorners(i)[k]), &sWorld);
			pasDest->Add(&sMoved);
		}
	}
}

