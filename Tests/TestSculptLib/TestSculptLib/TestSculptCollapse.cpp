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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/SolidMaterials.h"
#include "WindowLib/Command.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptMeshBase.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_COLLAPSE_DIRECTORY	"Output" _FS_ "TestSculptCollapse"
#define TEST_SCULPT_COLLAPSE_TEXELS		16.0f	//To a unit.


void TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest);


//The pages' windows here aren't shown, so they don't tick.
static bool TestSculptCollapseNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// A page whose question about instances is answered by the test.
//
//////////////////////////////////////////////////////////////////////////
class CTestSculptCollapsePage : public CSculptPage
{
CONSTRUCTABLE(CTestSculptCollapsePage);
DESTRUCTABLE(CTestSculptCollapsePage);
public:
	ESculptAssign	meAnswer;
	int32			miAsked;

	void Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours)
	{
		PreInit();
		meAnswer = SAS_Cancel;
		miAsked = 0;
		CSculptPage::Init(pWindow, psLook, pFontColours, false);
		PostInit();
	}

	void Class(void) override
	{
		CSculptPage::Class();
		U_Enum(meAnswer);
		U_Int32(miAsked);
	}

	void Free(void) override { CSculptPage::Free(); }

protected:
	ESculptAssign AskInstances(const char* szTitle, const char* szMessage) override
	{
		AssertString("Collapse", szTitle);
		miAsked++;
		return meAnswer;
	}
};


struct STestSculptCollapse
{
	Ptr<CWinRefWindowFactory>		pFactory;
	Ptr<CWindow>					pWindow;
	Ptr<CFontColours>				pFontColours;
	Ptr<CWindowTheme>				pTheme;
	SDialogLook						sLook;
	Ptr<CTestSculptCollapsePage>	pPage;
	Ptr<CModifierStackPanel>		pPanel;
	Ptr<CCommandSet>				pCommands;

	void					Init(void);
	void					Kill(void);
	Ptr<CSculptInstance>	Add(ESculptPrimitive ePrimitive, Ptr<CSculptMaterial> pMaterial = Ptr<CSculptMaterial>());
	void					AddRow(const char* szListed);
	void					Select(Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond = Ptr<CSculptInstance>());
	bool					CanRun(const char* szCommand);
	void					Run(const char* szCommand);
	void					Made(Ptr<CSculptInstance> pInstance, CChars* pszDest);
	void					MadeIs(Ptr<CSculptInstance> pInstance, CChars* pszExpected);
	Ptr<CMesh>				Mesh(Ptr<CSculptInstance> pInstance);
};


void STestSculptCollapse::Init(void)
{
	pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptCollapseNoTick, NULL);
	AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
	pPage = OTMalloc<CTestSculptCollapsePage>(pWindow, &sLook, pFontColours);
	pPanel = pPage->GetModifierPanel();
	pCommands = OTMalloc<CCommandSet>();
	pCommands->SetPostWindow(pWindow);
	pPage->AddCommands(pCommands);
	pWindow->SetContainer(pPage);
	pPage->SetExplorerShown(true);
	pWindow->Layout();
}


void STestSculptCollapse::Kill(void)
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
Ptr<CSculptInstance> STestSculptCollapse::Add(ESculptPrimitive ePrimitive, Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptInstance>	pObject;

	pObject = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(ePrimitive), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
	pPage->SetCurrent(pObject);
	if (pMaterial.IsNotNull())
	{
		pPage->SetTexelsPerUnit(TEST_SCULPT_COLLAPSE_TEXELS);
	}
	return pObject;
}


void STestSculptCollapse::AddRow(const char* szListed) { AssertTrue(pPanel->AddModifier(SculptTestListed(szListed))); }


void STestSculptCollapse::Select(Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond)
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


bool STestSculptCollapse::CanRun(const char* szCommand) { return pCommands->Find(szCommand)->IsEnabled(); }


void STestSculptCollapse::Run(const char* szCommand)
{
	AssertTrue(pCommands->Run(szCommand));
	pWindow->RunPosted();
	pPage->BakeFine();
}


//What's made of pInstance, unwrapped and baked, hashed.  It has a material.
void STestSculptCollapse::Made(Ptr<CSculptInstance> pInstance, CChars* pszDest)
{
	pPage->SetCurrent(pInstance);
	pPage->BakeFine();
	pszDest->Init();
	TestSculptBaselineLine(pPage, "Made", pszDest);
}


void STestSculptCollapse::MadeIs(Ptr<CSculptInstance> pInstance, CChars* pszExpected)
{
	CChars	szMade;

	Made(pInstance, &szMade);
	AssertString(pszExpected->Text(), szMade.Text());
	szMade.Kill();
}


//The mesh pInstance's base keeps, NULL if it doesn't.
Ptr<CMesh> STestSculptCollapse::Mesh(Ptr<CSculptInstance> pInstance) { return pInstance->mpObject->mpBase->GetMesh(); }


//////////////////////////////////////////////////////////////////////////
//
// A sphere its material displaces, collapsed, is made the same to the
// byte, mesh and image.  It's a plain mesh in a file too.  Displaced no
// more by its material, it's as it was whatever the Displacement is.  One
// step, undone and redone.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCollapseDisplaced(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_SCULPT_COLLAPSE_DIRECTORY);
	AssertTrue(cFileUtil.MakeDir(TEST_SCULPT_COLLAPSE_DIRECTORY));
	ObjectsInit();
	{
		STestSculptCollapse		s;
		Ptr<CSculptInstance>	pBall;
		Ptr<CSculptBase>		pBefore;
		SFloat32Bounds			sBall;
		SFloat32Bounds			sMesh;
		CChars					szBefore;
		CChars					szFlat;
		const char*				szFile;
		size					uiSteps;

		szFile = TEST_SCULPT_COLLAPSE_DIRECTORY _FS_ "Collapsed.sculpt";
		s.Init();
		AssertFalse(s.CanRun("Edit.CollapseAll"));
		pBall = s.Add(SP_Sphere, s.pPage->AddMaterial("Bricks", OPMalloc<CSculptGraph>(MakeSolidBricks(LT_Persistent, 1))));
		s.Made(pBall, &szFlat);
		s.pPage->GetNodes()->SetDisplacement(20.0f);
		s.Made(pBall, &szBefore);
		AssertFalse(szBefore.Equals(szFlat));
		pBefore = pBall->mpObject->mpBase;

		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.CanRun("Edit.CollapseAll"));
		AssertTrue(s.CanRun("Edit.CollapseTo"));
		s.Run("Edit.CollapseAll");
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.Mesh(pBall).IsNotNull());
		AssertFalse(s.Mesh(pBall)->mcUVs.InUse());
		AssertFalse(s.Mesh(pBall)->mcMaterials.InUse());
		s.MadeIs(pBall, &szBefore);
		AssertInt(0, s.pPage->miAsked);

		//The panel says what it is, and it has no settings and nothing to collapse.
		AssertString("Mesh", s.pPanel->GetBaseName());
		AssertFalse(StrEmpty(s.pPanel->GetBaseNote()));
		AssertTrue(s.pPanel->GetParameterField(0).IsNull());
		AssertFalse(StrEmpty(s.pPage->GetNodes()->GetNote()));
		AssertFalse(s.CanRun("Edit.CollapseAll"));
		AssertFalse(s.CanRun("Edit.CollapseTo"));
		AssertFalse(s.pPage->Collapse(true));

		//Its bounds are the mesh's, with the bricks' height in them.
		AssertTrue(pBefore->GetBounds(&pBefore->MakeShape(), &sBall));
		AssertTrue(pBall->mpObject->mpBase->GetBounds(NULL, &sMesh));
		AssertFloat3(sMesh.sMinimum, &s.pPage->GetBuilder()->FindBuilt(pBall->mpObject)->msMinimum, 6);
		AssertFloat3(sMesh.sMaximum, &s.pPage->GetBuilder()->FindBuilt(pBall->mpObject)->msMaximum, 6);
		AssertTrue(sMesh.sMinimum.x != sBall.sMinimum.x);

		s.pPage->GetNodes()->SetDisplacement(0.0f);
		s.MadeIs(pBall, &szBefore);
		s.pPage->GetNodes()->SetDisplacement(35.0f);
		s.MadeIs(pBall, &szBefore);

		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertTrue(pBall->mpObject->mpBase == pBefore);
		s.MadeIs(pBall, &szBefore);
		AssertString("Sphere", s.pPanel->GetBaseName());
		AssertTrue(s.pPage->Redo());
		s.MadeIs(pBall, &szBefore);
		AssertTrue(s.Mesh(pBall).IsNotNull());

		//Saved and opened, without its shape's mesh being made.
		AssertTrue(s.pPage->Save(szFile));
		pBall = NULL;
		pBefore = NULL;
		AssertTrue(s.pPage->Open(szFile));
		SculptTestSelectFirst(s.pPage);
		pBall = s.pPage->GetCurrent();
		AssertTrue(s.Mesh(pBall).IsNotNull());
		s.MadeIs(pBall, &szBefore);

		szBefore.Kill();
		szFlat.Kill();
		pBall = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	cFileUtil.RemoveDir(TEST_SCULPT_COLLAPSE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Collapse To takes the selected modifier and those under it, and one
// that's off goes, having done nothing.  What's above stays as it was.
// From the base row only the base is collapsed.  Whether the end result is
// shown makes no difference.  The panel's right button menu has both.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCollapseTo(void)
{
	ObjectsInit();
	{
		STestSculptCollapse		s;
		Ptr<CSculptInstance>	pPlane;
		Ptr<CSculptModifiers>	pLeft;
		CChars					szBefore;
		int						iFaces;
		int						iPlaneFaces;

		s.Init();
		pPlane = s.Add(SP_Plane, s.pPage->AddMaterial("Bricks", OPMalloc<CSculptGraph>(MakeSolidBricks(LT_Persistent, 1))));
		iPlaneFaces = s.pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->Modify(LT_Transient, OTMalloc<CMesh>())->NumFaces();
		s.AddRow("Tessellate");
		s.pPanel->SetParameter(0, 2);
		s.AddRow("Tessellate");
		s.pPanel->SetParameter(0, 3);
		s.pPanel->SetModifierEnabled(1, false);
		s.AddRow("Displace");
		s.pPanel->SetParameter(0, 20);
		s.Made(pPlane, &szBefore);

		//To the one that's off, while only the stack up to it is shown.
		s.pPanel->Select(1);
		s.pPanel->SetShowEndResult(false);
		AssertInt(1 + SCULPT_SHAPE_MODIFIERS, s.pPanel->GetSelectedIn(0));
		s.Run("Edit.CollapseTo");
		s.pPanel->SetShowEndResult(true);
		iFaces = s.Mesh(pPlane)->NumFaces();
		AssertInt(iPlaneFaces * 16, iFaces);
		AssertInt(1, s.pPanel->NumModifiers());
		pLeft = pPlane->mpObject->mpModifiers;
		AssertInt(1, pLeft->NumModifiers());
		AssertString("CMeshDisplace", pLeft->GetModifierClass(0));
		AssertDouble(20.0, pLeft->GetParameter(0, 0), 6);
		s.MadeIs(pPlane, &szBefore);

		//The rest, from the mesh: it's flat no more.
		s.pPanel->Select(-1);
		AssertInt(-1, s.pPanel->GetSelectedIn(0));
		AssertFalse(s.CanRun("Edit.CollapseTo"));
		AssertTrue(s.CanRun("Edit.CollapseAll"));
		s.Run("Edit.CollapseAll");
		AssertInt(0, s.pPanel->NumModifiers());
		AssertInt(iFaces, s.Mesh(pPlane)->NumFaces());
		s.MadeIs(pPlane, &szBefore);
		AssertTrue(s.pPage->Undo());
		AssertTrue(s.pPage->Undo());
		AssertInt(3, s.pPanel->NumModifiers());
		AssertFalse(s.pPanel->IsModifierEnabled(1));
		AssertTrue(s.Mesh(pPlane).IsNull());
		s.MadeIs(pPlane, &szBefore);

		//The base alone.
		s.pPanel->Select(-1);
		s.Run("Edit.CollapseTo");
		AssertInt(iPlaneFaces, s.Mesh(pPlane)->NumFaces());
		AssertInt(3, s.pPanel->NumModifiers());
		s.MadeIs(pPlane, &szBefore);

		//A plain mesh is no operand.
		AssertFalse(pPlane->mpObject->mpBase->CanBeOperand());
		AssertTrue(s.pPage->MakeCompound() != NULL);

		szBefore.Kill();
		pLeft = NULL;
		pPlane = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box of weathered stone, collapsed, has the same dirt and wear, saved
// and opened too: it keeps the box's shape for them.  A plane has none.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCollapseWeathered(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_SCULPT_COLLAPSE_DIRECTORY);
	AssertTrue(cFileUtil.MakeDir(TEST_SCULPT_COLLAPSE_DIRECTORY));
	ObjectsInit();
	{
		STestSculptCollapse		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pTorus;
		Ptr<CSculptInstance>	pPlane;
		Ptr<CSculptMaterial>	pStone;
		CChars					szStone;
		CChars					szBox;
		CChars					szTorus;
		const char*				szFile;

		szFile = TEST_SCULPT_COLLAPSE_DIRECTORY _FS_ "Weathered.sculpt";
		s.Init();
		pStone = s.pPage->AddMaterial("Stone", OPMalloc<CSculptGraph>(MakeSolidStone(LT_Persistent, 1)));
		pTorus = s.Add(SP_Torus, pStone);
		pPlane = s.Add(SP_Plane, pStone);
		pBox = s.Add(SP_Box, pStone);
		s.Made(pBox, &szStone);
		s.pPage->WeatherMaterial();
		s.Made(pBox, &szBox);
		AssertFalse(szStone.Equals(szBox));
		s.Made(pTorus, &szTorus);

		s.Select(pTorus, pBox);
		s.Run("Edit.CollapseAll");
		AssertTrue(pBox->mpObject->mpBase->HasInside());
		AssertFalse(pBox->mpObject->mpBase->CanBeDisplaced());
		s.MadeIs(pBox, &szBox);
		s.MadeIs(pTorus, &szTorus);

		//Collapsed again under a modifier that's off, it keeps the box's.
		s.pPage->SetCurrent(pBox);
		s.AddRow("Tessellate");
		s.pPanel->SetModifierEnabled(0, false);
		s.Run("Edit.CollapseAll");
		s.MadeIs(pBox, &szBox);

		s.pPage->SetCurrent(pPlane);
		s.Run("Edit.CollapseAll");
		AssertFalse(pPlane->mpObject->mpBase->HasInside());

		AssertTrue(s.pPage->Save(szFile));
		pTorus = NULL;
		pPlane = NULL;
		pBox = NULL;
		pStone = NULL;
		AssertTrue(s.pPage->Open(szFile));
		pTorus = s.pPage->GetScene()->GetObjectAt(0);
		pBox = s.pPage->GetScene()->GetObjectAt(2);
		AssertTrue(s.Mesh(pBox).IsNotNull());
		s.MadeIs(pBox, &szBox);
		s.MadeIs(pTorus, &szTorus);

		szStone.Kill();
		szBox.Kill();
		szTorus.Kill();
		pTorus = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	cFileUtil.RemoveDir(TEST_SCULPT_COLLAPSE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// An instance of one that isn't selected is asked about: nothing's done,
// it's a copy that is collapsed, or all of them are.  With them all
// selected nothing is asked.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCollapseInstances(void)
{
	ObjectsInit();
	{
		STestSculptCollapse		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pAgain;
		Ptr<CSculptObject>		pShared;
		size					uiSteps;

		s.Init();
		pBox = s.Add(SP_Box);
		s.AddRow("Tessellate");
		pShared = pBox->mpObject;
		pAgain = s.pPage->AddObject(NULL, pShared, Ptr<CSculptInstance>());
		s.pPage->SetCurrent(pBox);
		s.pPage->BakeFine();

		uiSteps = s.pPage->GetHistory()->NumDone();
		s.Run("Edit.CollapseAll");
		AssertInt(1, s.pPage->miAsked);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		AssertTrue(s.Mesh(pBox).IsNull());

		s.pPage->meAnswer = SAS_Copy;
		s.Run("Edit.CollapseAll");
		AssertInt(2, s.pPage->miAsked);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(pAgain->mpObject == pShared);
		AssertTrue(pBox->mpObject != pShared);
		AssertInt(48, s.Mesh(pBox)->NumFaces());
		AssertTrue(s.Mesh(pAgain).IsNull());
		AssertInt(1, pShared->mpModifiers->NumModifiers());
		AssertInt(0, pBox->mpObject->mpModifiers->NumModifiers());
		AssertInt(0, s.pPanel->NumModifiers());
		AssertTrue(s.pPage->Undo());
		AssertTrue(pBox->mpObject == pShared);
		AssertInt(1, s.pPanel->NumModifiers());

		s.pPage->meAnswer = SAS_All;
		s.Run("Edit.CollapseAll");
		AssertInt(3, s.pPage->miAsked);
		AssertTrue(pBox->mpObject == pShared);
		AssertInt(48, s.Mesh(pAgain)->NumFaces());
		AssertTrue(s.pPage->Undo());

		s.Select(pAgain, pBox);
		s.Run("Edit.CollapseAll");
		AssertInt(3, s.pPage->miAsked);
		AssertInt(48, s.Mesh(pBox)->NumFaces());
		AssertTrue(pAgain->mpObject == pBox->mpObject);

		pShared = NULL;
		pBox = NULL;
		pAgain = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A compound collapsed is a mesh, its operands gone from the scene
// explorer and from what's selected; undone, they're its operands again.
// An operand alone can't be collapsed.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptCollapseCompound(void)
{
	ObjectsInit();
	{
		STestSculptCollapse		s;
		Ptr<CSculptInstance>	pBall;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pCompound;
		int						iFaces;

		s.Init();
		pBall = s.Add(SP_Sphere);
		pBox = s.Add(SP_Box);
		s.Select(pBall, pBox);
		AssertTrue(s.pPage->MakeCompound() == NULL);
		pCompound = s.pPage->GetCurrent();
		s.pPage->BakeFine();
		iFaces = s.pPage->GetMeshEditor()->GetOutput()->NumFaces();
		s.pWindow->RunPosted();
		AssertTrue(s.pPage->GetExplorer()->FindNode(pBall) != TREE_NO_NODE);

		s.Select(pBall);
		AssertFalse(s.CanRun("Edit.CollapseAll"));
		s.Select(pCompound, pBall);
		s.Run("Edit.CollapseAll");
		AssertInt(iFaces, s.Mesh(pCompound)->NumFaces());
		AssertSize(1, s.pPage->GetScene()->NumObjects());
		AssertSize(1, s.pPage->GetSelection()->NumObjects());
		AssertTrue(s.pPage->GetCurrent() == pCompound);
		AssertTrue(s.pPage->GetBuilder()->FindPlaced(pBall).IsNull());
		s.pWindow->RunPosted();
		AssertTrue(s.pPage->GetExplorer()->FindNode(pBall) == TREE_NO_NODE);

		AssertTrue(s.pPage->Undo());
		s.pWindow->RunPosted();
		AssertSize(2, s.pPage->GetSelection()->NumObjects());
		AssertTrue(CSculptCompoundBase::Of(&pBall).IsNotNull());
		AssertTrue(s.pPage->GetExplorer()->FindNode(pBall) != TREE_NO_NODE);
		s.pPage->SetCurrent(pCompound);
		s.pPage->BakeFine();
		AssertInt(iFaces, s.pPage->GetMeshEditor()->GetOutput()->NumFaces());

		pBall = NULL;
		pBox = NULL;
		pCompound = NULL;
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
void TestSculptCollapse(void)
{
	BeginTests();

	TestSculptCollapseDisplaced();
	TestSculptCollapseTo();
	TestSculptCollapseWeathered();
	TestSculptCollapseInstances();
	TestSculptCollapseCompound();

	TestStatistics();
}

