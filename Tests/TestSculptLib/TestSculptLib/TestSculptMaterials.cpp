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
#include "ProceduralLib/SolidMaterials.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_MATERIALS_DIRECTORY		"Output" _FS_ "TestSculptMaterials"
#define TEST_SCULPT_MATERIALS_TEXELS		16.0f	//A unit, of the weathered.


void TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest);


//////////////////////////////////////////////////////////////////////////
//
// The pages' windows here aren't shown, so they don't tick.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptMaterialsNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The longer side of the image pInstance's CSculptObject was baked at.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptMaterialsSide(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pInstance)
{
	Ptr<CMesh>	pMesh;
	int32		iWidth;
	int32		iHeight;

	pMesh = pPage->GetBuilder()->FindBuilt(pInstance->mpObject)->mpEditor->GetOutput();
	iWidth = pMesh->mcUVs.mcLayers.Get(0)->miLayoutWidth;
	iHeight = pMesh->mcUVs.mcLayers.Get(0)->miLayoutHeight;
	return (iWidth > iHeight) ? iWidth : iHeight;
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere of pMaterial added to the scene.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptInstance> TestSculptMaterialsSphere(Ptr<CSculptPage> pPage, const char* szName, float32 fRadius, Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CMeshSphereEditor>	pSettings;
	SFloat32Vec3			sAxis;
	SFloat32Vec3			sCentre;

	sAxis.Init(0, 1, 0);
	sCentre.Init(0, 0, 0);
	pSettings = OTMalloc<CMeshSphereEditor>(&sAxis, &sCentre, fRadius, 24, 16);
	return pPage->AddObject(szName, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere, &pSettings), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
}


//////////////////////////////////////////////////////////////////////////
//
// Set as a user does, by the Output node's fields, and baked fine.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptMaterialsSet(Ptr<CSculptPage> pPage, Ptr<CNumberField> pField, float64 fValue)
{
	pField->SetValue(fValue);
	pPage->GetNodes()->ImageSizeChanged(&pField);
	pPage->BakeFine();
}


//////////////////////////////////////////////////////////////////////////
//
// A material's Texels per Unit and Largest Image, set on its Output node:
// each is a step, everything of the material is baked by them and nothing
// else is, a small object isn't touched by a limit it's within and a
// large one is as large as fits, and a file keeps them.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialsImageSize(void)
{
	char		szFile[] = TEST_SCULPT_MATERIALS_DIRECTORY _FS_ "Sizes";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_MATERIALS_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_MATERIALS_DIRECTORY));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CSculptMaterial>		pMaterial;
		Ptr<CSculptMaterial>		pBricks;
		Ptr<CSculptInstance>		pSmall;
		Ptr<CSculptInstance>		pLarge;
		Ptr<CSculptInstance>		pOther;
		SDialogLook					sLook;
		size						uiDone;
		int32						iSmall;
		int32						iLarge;
		int32						iOther;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptMaterialsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();

		//The scene's sphere and a sphere four times as large of its material, and a sphere of another's.
		pSmall = pPage->GetCurrent();
		pMaterial = pPage->GetCurrentMaterial();
		AssertDouble(SCULPT_TEXELS_PER_UNIT, pNodes->GetTexelsPerUnitField()->GetValue(), 6);
		AssertDouble(SCULPT_LARGEST_IMAGE, pNodes->GetLargestImageField()->GetValue(), 6);
		pPage->SetTexelsPerUnit(32.0f);
		AssertDouble(32.0, pNodes->GetTexelsPerUnitField()->GetValue(), 6);
		pBricks = pPage->AddMaterial("Bricks", OPMalloc<CSculptGraph>(MakeSolidBricks(LT_Persistent, 1)));
		AssertFloat(32.0f, pBricks->mfTexelsPerUnit, 6);
		pLarge = TestSculptMaterialsSphere(pPage, "Large", 4.0f, pMaterial);
		pOther = TestSculptMaterialsSphere(pPage, "Other", 1.0f, pBricks);
		pPage->BakeFine();
		iSmall = TestSculptMaterialsSide(pPage, pSmall);
		iLarge = TestSculptMaterialsSide(pPage, pLarge);
		iOther = TestSculptMaterialsSide(pPage, pOther);
		AssertTrue(iLarge > iSmall * 2);
		AssertTrue(iLarge > 512);
		AssertTrue(iSmall < 512);

		//The limit: only the large one is over it.
		AssertTrue(pPage->GetCurrentMaterial() == pMaterial);
		uiDone = pPage->GetHistory()->NumDone();
		TestSculptMaterialsSet(pPage, pNodes->GetLargestImageField(), 512);
		AssertInt(512, pMaterial->miLargestImage);
		AssertSize(uiDone + 1, pPage->GetHistory()->NumDone());
		AssertInt(iSmall, TestSculptMaterialsSide(pPage, pSmall));
		AssertTrue(TestSculptMaterialsSide(pPage, pLarge) <= 512);
		AssertTrue(TestSculptMaterialsSide(pPage, pLarge) > 256);
		AssertInt(iOther, TestSculptMaterialsSide(pPage, pOther));

		//The density straight after is a step of its own; set twice, as a drag does, it's one; set to what it is, none.
		pNodes->GetTexelsPerUnitField()->SetValue(12.0);
		pNodes->ImageSizeChanged(&pNodes->GetTexelsPerUnitField());
		TestSculptMaterialsSet(pPage, pNodes->GetTexelsPerUnitField(), 8.0);
		TestSculptMaterialsSet(pPage, pNodes->GetTexelsPerUnitField(), 8.0);
		AssertFloat(8.0f, pMaterial->mfTexelsPerUnit, 6);
		AssertFloat(32.0f, pBricks->mfTexelsPerUnit, 6);
		AssertSize(uiDone + 2, pPage->GetHistory()->NumDone());
		AssertTrue(TestSculptMaterialsSide(pPage, pSmall) < iSmall);
		AssertInt(iOther, TestSculptMaterialsSide(pPage, pOther));

		//A file keeps both, and is baked by them.
		AssertTrue(pPage->Save(szFile));

		//Undone one at a time, the fields and what's baked with them, and redone.
		AssertTrue(pPage->Undo());
		pPage->BakeFine();
		AssertFloat(32.0f, pMaterial->mfTexelsPerUnit, 6);
		AssertInt(512, pMaterial->miLargestImage);
		AssertDouble(32.0, pNodes->GetTexelsPerUnitField()->GetValue(), 6);
		AssertInt(iSmall, TestSculptMaterialsSide(pPage, pSmall));
		AssertTrue(pPage->Undo());
		pPage->BakeFine();
		AssertInt(SCULPT_LARGEST_IMAGE, pMaterial->miLargestImage);
		AssertDouble(SCULPT_LARGEST_IMAGE, pNodes->GetLargestImageField()->GetValue(), 6);
		AssertInt(iLarge, TestSculptMaterialsSide(pPage, pLarge));
		AssertTrue(pPage->Redo());
		pPage->BakeFine();
		AssertDouble(512, pNodes->GetLargestImageField()->GetValue(), 6);
		AssertTrue(TestSculptMaterialsSide(pPage, pLarge) <= 512);

		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		pPage->BakeFine();
		AssertFloat(8.0f, pPage->GetCurrentMaterial()->mfTexelsPerUnit, 6);
		AssertInt(512, pPage->GetCurrentMaterial()->miLargestImage);
		AssertDouble(8.0, pNodes->GetTexelsPerUnitField()->GetValue(), 6);
		AssertDouble(512, pNodes->GetLargestImageField()->GetValue(), 6);
		AssertTrue(TestSculptMaterialsSide(pPage, pPage->GetCurrent()) < iSmall);

		pSmall = NULL;
		pLarge = NULL;
		pOther = NULL;
		pMaterial = NULL;
		pBricks = NULL;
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

	cFileUtil.RemoveDir(TEST_SCULPT_MATERIALS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// What's made of pInstance's CSculptObject, its mesh and its image, as
// the baseline's line of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptMaterialsMade(Ptr<CSculptPage> pPage, Ptr<CSculptInstance> pInstance, CChars* pszDest)
{
	pPage->SetCurrent(pInstance);
	pPage->BakeFine();
	pszDest->Init();
	TestSculptBaselineLine(pPage, "Made", pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Stone weathered on pShape and of no other, on an object of a base of
// eShape: what's made of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptMaterialsWeatheredOn(Ptr<CSculptPage> pPage, ESculptShape eShape, Ptr<CShape> pShape, CChars* pszDest)
{
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptInstance>	pInstance;

	pMaterial = pPage->AddMaterial(NULL, OPMalloc<CSculptGraph>(MakeSolidWeathered(LT_Persistent, MakeSolidStone(LT_Persistent, 1), pShape, SCULPT_MATERIAL_SEED)));
	pInstance = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(eShape, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
	TestSculptMaterialsMade(pPage, pInstance, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// One weathered material on a sphere, a box and a plane.  The sphere and
// the box are each weathered by their own shape, the same bytes as a
// material weathered on that shape alone, and follow it when it changes;
// the plane, which has no inside, is as with no shape.  The material's
// own cavity never has one.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialsWeathered(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptMaterial>		pMaterial;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptInstance>		pBox;
		Ptr<CSculptInstance>		pPlane;
		Ptr<CSculptShapeBase>		pBase;
		SDialogLook					sLook;
		CChars						szOnSphere;
		CChars						szOnBox;
		CChars						szBoxOfSphere;
		CChars						szMade;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptMaterialsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pPage->SetTexelsPerUnit(TEST_SCULPT_MATERIALS_TEXELS);

		//What each is weathered by its own shape, and the box by the sphere's.
		pBase = OPMalloc<CSculptShapeBase>(SS_Sphere, Ptr<CShape>(), 0);
		TestSculptMaterialsWeatheredOn(pPage, SS_Sphere, pBase->MakeShape(), &szOnSphere);
		TestSculptMaterialsWeatheredOn(pPage, SS_Box, pBase->MakeShape(), &szBoxOfSphere);
		pBase = OPMalloc<CSculptShapeBase>(SS_Box, Ptr<CShape>(), 0);
		TestSculptMaterialsWeatheredOn(pPage, SS_Box, pBase->MakeShape(), &szOnBox);
		AssertFalse(szOnBox.Equals(szBoxOfSphere));

		//One material, weathered as File's Weather does it, on all three.
		pMaterial = pPage->AddMaterial("Stone", OPMalloc<CSculptGraph>(MakeSolidStone(LT_Persistent, 1)));
		pSphere = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Sphere, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
		pBox = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Box, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
		pPlane = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Plane), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
		pPage->SetCurrent(pSphere);
		AssertFalse(pMaterial->mpGraph->NeedsShape());
		pPage->WeatherMaterial();
		AssertTrue(pMaterial->mpGraph->NeedsShape());
		TestSculptMaterialsMade(pPage, pSphere, &szMade);
		AssertString(szOnSphere.Text(), szMade.Text());
		szMade.Kill();
		TestSculptMaterialsMade(pPage, pBox, &szMade);
		AssertString(szOnBox.Text(), szMade.Text());
		szMade.Kill();
		TestSculptMaterialsMade(pPage, pPlane, &szMade);
		AssertFalse(szMade.Empty());
		szMade.Kill();

		//The sphere made a box is weathered as one, and undone as a sphere again.
		pPage->SetCurrent(pSphere);
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->PanelChanged();
		TestSculptMaterialsMade(pPage, pSphere, &szMade);
		AssertString(szOnBox.Text(), szMade.Text());
		szMade.Kill();
		while (pPage->GetShapeBase()->GetShape() != SS_Sphere)
		{
			AssertTrue(pPage->Undo());
			pPage->SetCurrent(pSphere);
		}
		TestSculptMaterialsMade(pPage, pSphere, &szMade);
		AssertString(szOnSphere.Text(), szMade.Text());
		szMade.Kill();
		AssertTrue(pMaterial->mpGraph->NeedsShape());

		szOnSphere.Kill();
		szOnBox.Kill();
		szBoxOfSphere.Kill();
		pBase = NULL;
		pSphere = NULL;
		pBox = NULL;
		pPlane = NULL;
		pMaterial = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A page whose question about instances is answered by the test.
//
//////////////////////////////////////////////////////////////////////////
class CTestSculptMaterialsPage : public CSculptPage
{
CONSTRUCTABLE(CTestSculptMaterialsPage);
DESTRUCTABLE(CTestSculptMaterialsPage);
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
	ESculptAssign AskInstances(void) override
	{
		miAsked++;
		return meAnswer;
	}
};


struct STestSculptMaterials
{
	Ptr<CWinRefWindowFactory>		pFactory;
	Ptr<CWindow>					pWindow;
	Ptr<CFontColours>				pFontColours;
	Ptr<CWindowTheme>				pTheme;
	SDialogLook						sLook;
	Ptr<CTestSculptMaterialsPage>	pPage;
	Ptr<CCommandSet>				pCommands;

	void Init(void);
	void Kill(void);
	void ListIs(const char* szExpected);
	Ptr<CSculptInstance> AddBox(const char* szName);
	bool IsBaked(Ptr<CSculptInstance> pInstance);
	void Select(Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond = Ptr<CSculptInstance>(), Ptr<CSculptInstance> pThird = Ptr<CSculptInstance>());
	void Run(const char* szCommand);
};


//////////////////////////////////////////////////////////////////////////
//
// A page of an empty scene, the list of materials shown.
//
//////////////////////////////////////////////////////////////////////////
void STestSculptMaterials::Init(void)
{
	pWindow = SculptTestWindow(pFactory, 1200, 700, TestSculptMaterialsNoTick, NULL);
	AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
	pPage = OTMalloc<CTestSculptMaterialsPage>(pWindow, &sLook, pFontColours);
	pPage->SetTexelsPerUnit(TEST_SCULPT_MATERIALS_TEXELS);
	pCommands = OTMalloc<CCommandSet>();
	pCommands->SetPostWindow(pWindow);
	pPage->AddCommands(pCommands);
	pWindow->SetContainer(pPage);
	pPage->SetExplorerShown(true);
	pWindow->Layout();
}


void STestSculptMaterials::Kill(void)
{
	pCommands = NULL;
	pPage = NULL;
	sLook.Kill();
	pTheme = NULL;
	pFontColours = NULL;
	SculptTestWindowDone(pWindow, pFactory);
}


//////////////////////////////////////////////////////////////////////////
//
// The list's rows, the one selected with a *, once what's posted has run.
//
//////////////////////////////////////////////////////////////////////////
void STestSculptMaterials::ListIs(const char* szExpected)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szList;
	int32				i;

	pWindow->RunPosted();
	pWindow->Layout();
	pTree = pPage->GetMaterialList()->GetTree();
	szList.Init();
	for (i = 0; i < pTree->NumNodes(); i++)
	{
		pTree->GetNodeText(i, &szList);
		szList.Append(pTree->IsNodeSelected(i) ? "* " : " ");
	}
	AssertString(szExpected, szList.Text());
	szList.Kill();
}


Ptr<CSculptInstance> STestSculptMaterials::AddBox(const char* szName)
{
	return pPage->AddObject(szName, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's drawn of pInstance is unwrapped, and not in its colour;
// it's asserted that it's one or the other.
//
//////////////////////////////////////////////////////////////////////////
bool STestSculptMaterials::IsBaked(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;
	bool				bUnwrapped;

	pPlaced = pPage->GetBuilder()->FindPlaced(pInstance);
	bUnwrapped = (pPlaced->mpBuilt->mpEditor->GetOutput()->mcUVs.mcLayers.NumElements() > 0);
	AssertSize(bUnwrapped ? 0 : 1, pPlaced->mpDrawn->mapMeshes.Get(0)->mapMaterials.NumElements());
	return bUnwrapped;
}


void STestSculptMaterials::Select(Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond, Ptr<CSculptInstance> pThird)
{
	Ptr<CSculptSelection>	pSelection;

	pSelection = OTMalloc<CSculptSelection>();
	pSelection->AddNew(pFirst);
	if (pSecond.IsNotNull())
	{
		pSelection->AddNew(pSecond);
	}
	if (pThird.IsNotNull())
	{
		pSelection->AddNew(pThird);
	}
	pPage->Select(pSelection);
}


void STestSculptMaterials::Run(const char* szCommand)
{
	AssertTrue(pCommands->Run(szCommand));
	pWindow->RunPosted();
	pPage->BakeFine();
}


//////////////////////////////////////////////////////////////////////////
//
// The materials' list: each of its commands is a step, undone and redone,
// and the node editor shows the object selected last's material or the
// one chosen in the list, whichever was last.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialsList(void)
{
	ObjectsInit();
	{
		STestSculptMaterials	sTest;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CMenuContainer>		pNew;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pOther;
		Ptr<CSculptMaterial>	pMarble;
		Ptr<CSculptMaterial>	pWood;
		Ptr<CTreeContainer>		pTree;
		size					uiDone;
		size					uiAsked;
		size					uiNodes;
		int32					iTop;
		int32					iHeight;

		sTest.Init();
		sTest.ListIs("");
		AssertTrue(sTest.pPage->GetMaterial().IsNull());
		AssertFalse(sTest.pCommands->Find("Material.Copy")->IsEnabled());
		AssertFalse(sTest.pCommands->Find("Material.Delete")->IsEnabled());
		AssertFalse(sTest.pCommands->Find("Material.Assign")->IsEnabled());
		AssertFalse(sTest.pCommands->Find("Material.TakeOff")->IsEnabled());

		//Made from the menu, each a step and shown.
		pMenu = OTMalloc<CMenuContainer>(sTest.pWindow, sTest.pTheme);
		sTest.pPage->GetMaterialList()->AddItems(pMenu, sTest.pCommands);
		pNew = pMenu->GetItem(0)->GetSubMenu();
		AssertSize(6, pNew->NumItems());
		pMenu->Open(SInt32Vec2(10, 10), &sTest.pPage, false);
		pMenu->OpenSubMenu(0, false);
		pMenu->GetOpenSubMenu()->Click(pNew->GetItem(0));
		sTest.ListIs("Marble01* ");
		pMarble = sTest.pPage->GetMaterial();
		AssertTrue(sTest.pPage->GetNodes()->GetGraph() == pMarble->mpGraph);
		AssertTrue(sTest.pPage->GetCurrentMaterial().IsNull());
		pWood = sTest.pPage->NewMaterial(1);
		sTest.ListIs("Marble01 Wood01* ");
		AssertString("New Material", sTest.pPage->GetHistory()->GetUndoName());
		AssertTrue(sTest.pPage->Undo());
		sTest.ListIs("Marble01 ");
		AssertTrue(sTest.pPage->GetNodes()->GetGraph().IsNull());
		AssertTrue(sTest.pPage->Redo());
		sTest.ListIs("Marble01 Wood01 ");
		pMenu = NULL;
		pNew = NULL;

		//A row clicked is shown, and is no step.
		uiDone = sTest.pPage->GetHistory()->NumDone();
		pTree = sTest.pPage->GetMaterialList()->GetTree();
		AssertTrue(pTree->GetRowBounds(0, &iTop, &iHeight));
		sTest.pWindow->PointerMoved(pTree->GetPosition().x + 60, iTop + iHeight + iHeight / 2);
		sTest.pWindow->InputCommand(CIC_ActivateComponent, true);
		sTest.pWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(sTest.pPage->GetMaterial() == pWood);
		sTest.ListIs("Marble01 Wood01* ");
		AssertSize(uiDone, sTest.pPage->GetHistory()->NumDone());

		//Named in place; an empty name is none.
		pTree->SelectNode(1);
		sTest.pPage->GetMaterialList()->GetTable()->BeginEdit(1, 0);
		sTest.pPage->GetMaterialList()->GetTable()->GetEditField()->SetText("Oak");
		sTest.pPage->GetMaterialList()->GetTable()->EndEdit(true);
		sTest.ListIs("Marble01 Oak* ");
		AssertString("Oak", pWood->mszName.Text());
		AssertTrue(sTest.pPage->Undo());
		sTest.ListIs("Marble01 Wood01* ");
		AssertTrue(sTest.pPage->Redo());
		sTest.ListIs("Marble01 Oak* ");

		//Assigned to two boxes, one step: both are baked, and undone both are in their colours.
		pBox = sTest.AddBox("Box");
		pOther = sTest.AddBox("Other");
		AssertFalse(sTest.IsBaked(pBox));
		sTest.Select(pBox, pOther);
		sTest.ListIs("Marble01 Oak ");  //What's selected has none.
		AssertFalse(sTest.pCommands->Find("Material.Assign")->IsEnabled());
		sTest.pPage->ChooseMaterial(pWood);
		AssertTrue(sTest.pCommands->Find("Material.Assign")->IsEnabled());
		uiDone = sTest.pPage->GetHistory()->NumDone();
		sTest.Run("Material.Assign");
		AssertSize(uiDone + 1, sTest.pPage->GetHistory()->NumDone());
		AssertTrue(pBox->mpObject->mpMaterial == pWood);
		AssertTrue(pOther->mpObject->mpMaterial == pWood);
		AssertTrue(sTest.IsBaked(pBox));
		AssertTrue(sTest.IsBaked(pOther));
		AssertFalse(sTest.pPage->AssignMaterial(pWood, sTest.pPage->GetSelection()));  //They have it.
		AssertTrue(sTest.pPage->Undo());
		sTest.pPage->BakeFine();
		AssertTrue(pBox->mpObject->mpMaterial.IsNull());
		AssertFalse(sTest.IsBaked(pBox));
		AssertFalse(sTest.IsBaked(pOther));
		AssertTrue(sTest.pPage->Redo());
		sTest.pPage->BakeFine();
		AssertTrue(sTest.IsBaked(pBox));
		AssertInt(0, sTest.pPage->miAsked);

		//Taken off one.
		sTest.Select(pBox);
		sTest.ListIs("Marble01 Oak* ");  //Its own, not the one chosen, which is the same.
		sTest.Run("Material.TakeOff");
		AssertFalse(sTest.IsBaked(pBox));
		AssertTrue(sTest.IsBaked(pOther));
		sTest.ListIs("Marble01 Oak ");
		AssertFalse(sTest.pCommands->Find("Material.TakeOff")->IsEnabled());
		AssertTrue(sTest.pPage->Undo());
		sTest.pPage->BakeFine();
		AssertTrue(sTest.IsBaked(pBox));
		sTest.ListIs("Marble01 Oak* ");

		//Chosen in the list, the marble is what's edited, and what has it, nothing, is what's baked.  With nothing
		//selected it's still what is shown, and an object selected has its own shown.
		sTest.pPage->ChooseMaterial(pMarble);
		sTest.ListIs("Marble01* Oak ");
		uiAsked = sTest.pPage->GetBuilder()->FindBuilt(pBox->mpObject)->muiAsked;
		uiNodes = pMarble->mpGraph->NumNodes();
		sTest.pPage->WeatherMaterial();
		AssertTrue(pMarble->mpGraph->NumNodes() > uiNodes);
		AssertFalse(pWood->mpGraph->NeedsShape());
		AssertSize(uiAsked, sTest.pPage->GetBuilder()->FindBuilt(pBox->mpObject)->muiAsked);
		AssertTrue(sTest.pPage->Undo());
		AssertSize(uiNodes, pMarble->mpGraph->NumNodes());
		AssertTrue(sTest.pPage->GetNodes()->GetGraph() == pMarble->mpGraph);
		sTest.pPage->SelectNone();
		sTest.ListIs("Marble01* Oak ");
		sTest.Select(pOther);
		sTest.ListIs("Marble01 Oak* ");
		sTest.pPage->SelectNone();
		sTest.ListIs("Marble01 Oak ");

		//Copied: named like it, with a graph and an image's size of its own.
		sTest.pPage->ChooseMaterial(pMarble);
		pMarble->miLargestImage = 512;
		sTest.Run("Material.Copy");
		sTest.ListIs("Marble01 Oak Marble02* ");
		AssertTrue(sTest.pPage->GetMaterial()->mpGraph != pMarble->mpGraph);
		AssertSize(uiNodes, sTest.pPage->GetMaterial()->mpGraph->NumNodes());
		AssertInt(512, sTest.pPage->GetMaterial()->miLargestImage);
		AssertTrue(sTest.pPage->Undo());
		sTest.ListIs("Marble01 Oak ");

		//Deleted from under the two, by the list's Delete: one step, and undone it's where it was in the list.
		sTest.Select(pBox);
		uiDone = sTest.pPage->GetHistory()->NumDone();
		sTest.pPage->GetMaterialList()->DeletePressed();
		sTest.pPage->BakeFine();
		sTest.ListIs("Marble01 ");
		AssertSize(uiDone + 1, sTest.pPage->GetHistory()->NumDone());
		AssertFalse(sTest.IsBaked(pBox));
		AssertFalse(sTest.IsBaked(pOther));
		sTest.pPage->GetMaterialList()->DeletePressed();  //Nothing's shown.
		sTest.ListIs("Marble01 ");
		AssertTrue(sTest.pPage->Undo());
		sTest.pPage->BakeFine();
		sTest.ListIs("Marble01 Oak* ");
		AssertTrue(sTest.IsBaked(pBox));
		AssertTrue(sTest.IsBaked(pOther));
		sTest.pPage->DeleteMaterial(pMarble);
		sTest.ListIs("Oak* ");
		AssertTrue(sTest.pPage->Undo());
		sTest.ListIs("Marble01 Oak* ");
		AssertFalse(sTest.pPage->DeleteMaterial(OPMalloc<CSculptMaterial>("Another", pWood->mpGraph)));

		//SCULPT_MATERIALS_PICTURE=file saves the window as it now is, to look at.
		if (getenv("SCULPT_MATERIALS_PICTURE") != NULL)
		{
			sTest.pWindow->Show();
			SavePNG(sTest.pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_MATERIALS_PICTURE"));
		}

		pTree = NULL;
		pBox = NULL;
		pOther = NULL;
		pMarble = NULL;
		pWood = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Some of an object's instances given a material: they're of a copy, and
// instances of each other still, or all of the object's have it, or
// nothing's done, as it's answered; and all of them given it, nothing is
// asked.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialsInstances(void)
{
	ObjectsInit();
	{
		STestSculptMaterials	sTest;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pSecond;
		Ptr<CSculptInstance>	pThird;
		Ptr<CSculptInstance>	pAlone;
		Ptr<CSculptMaterial>	pWood;
		size					uiDone;

		sTest.Init();
		pBox = sTest.AddBox("Box");
		pSecond = sTest.pPage->AddObject("Second", pBox->mpObject, Ptr<CSculptInstance>());
		pThird = sTest.pPage->AddObject("Third", pBox->mpObject, Ptr<CSculptInstance>());
		pAlone = sTest.AddBox("Alone");
		pWood = sTest.pPage->NewMaterial(1);
		sTest.pPage->BakeFine();

		//Cancelled.
		sTest.Select(pAlone, pBox, pSecond);
		sTest.pPage->ChooseMaterial(pWood);
		uiDone = sTest.pPage->GetHistory()->NumDone();
		sTest.Run("Material.Assign");
		AssertInt(1, sTest.pPage->miAsked);
		AssertSize(uiDone, sTest.pPage->GetHistory()->NumDone());
		AssertTrue(pAlone->mpObject->mpMaterial.IsNull());

		//Made a copy: the one that's alone isn't.
		sTest.pPage->meAnswer = SAS_Copy;
		sTest.Run("Material.Assign");
		AssertInt(2, sTest.pPage->miAsked);
		AssertSize(uiDone + 1, sTest.pPage->GetHistory()->NumDone());
		AssertTrue(pBox->mpObject == pSecond->mpObject);
		AssertTrue(pBox->mpObject != pThird->mpObject);
		AssertTrue(pBox->mpObject != pAlone->mpObject);
		AssertTrue(pBox->mpObject->mpMaterial == pWood);
		AssertTrue(pAlone->mpObject->mpMaterial == pWood);
		AssertTrue(pThird->mpObject->mpMaterial.IsNull());
		AssertTrue(sTest.IsBaked(pBox));
		AssertTrue(sTest.IsBaked(pSecond));
		AssertTrue(sTest.IsBaked(pAlone));
		AssertFalse(sTest.IsBaked(pThird));
		AssertTrue(sTest.pPage->Undo());
		sTest.pPage->BakeFine();
		AssertTrue(pBox->mpObject == pThird->mpObject);
		AssertTrue(pBox->mpObject == pSecond->mpObject);
		AssertFalse(sTest.IsBaked(pBox));
		AssertFalse(sTest.IsBaked(pAlone));
		AssertTrue(sTest.pPage->Redo());
		sTest.pPage->BakeFine();
		AssertTrue(sTest.IsBaked(pSecond));
		AssertFalse(sTest.IsBaked(pThird));
		AssertTrue(sTest.pPage->Undo());

		//All of them have it.
		sTest.pPage->meAnswer = SAS_All;
		sTest.Run("Material.Assign");
		AssertInt(3, sTest.pPage->miAsked);
		AssertTrue(pBox->mpObject == pThird->mpObject);
		AssertTrue(sTest.IsBaked(pThird));
		AssertTrue(sTest.pPage->Undo());

		//All selected: nothing is asked.
		sTest.Select(pBox, pSecond, pThird);
		sTest.pPage->ChooseMaterial(pWood);
		sTest.Run("Material.Assign");
		AssertInt(3, sTest.pPage->miAsked);
		AssertTrue(sTest.IsBaked(pThird));

		//Taken off some of them asks too.
		sTest.Select(pThird);
		sTest.pPage->meAnswer = SAS_Copy;
		sTest.Run("Material.TakeOff");
		AssertInt(4, sTest.pPage->miAsked);
		AssertFalse(sTest.IsBaked(pThird));
		AssertTrue(sTest.IsBaked(pBox));

		pBox = NULL;
		pSecond = NULL;
		pThird = NULL;
		pAlone = NULL;
		pWood = NULL;
		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Import Material adds the file's to the scene's, named for the file,
// with nothing selected and nothing given it; and a scene's file keeps
// the materials nothing has.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterialsImport(void)
{
	char		szMaterial[] = TEST_SCULPT_MATERIALS_DIRECTORY _FS_ "Old Oak.DRG";
	char		szScene[] = TEST_SCULPT_MATERIALS_DIRECTORY _FS_ "Scene.DRG";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_MATERIALS_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_MATERIALS_DIRECTORY));

	ObjectsInit();
	{
		STestSculptMaterials	sTest;
		Ptr<CSculptMaterial>	pWood;
		Ptr<CSculptInstance>	pBox;
		size					uiNodes;

		sTest.Init();
		AssertFalse(sTest.pPage->ExportMaterial(szMaterial));  //None.
		pWood = sTest.pPage->NewMaterial(1);
		sTest.pPage->GetNodes()->SetDisplacement(0.5f);
		uiNodes = pWood->mpGraph->NumNodes();
		AssertTrue(sTest.pPage->ExportMaterial(szMaterial));
		AssertTrue(sTest.pPage->ImportMaterial(szMaterial));
		sTest.ListIs("Wood01 Old Oak* ");
		AssertString("Import Material", sTest.pPage->GetHistory()->GetUndoName());
		AssertSize(uiNodes, sTest.pPage->GetMaterial()->mpGraph->NumNodes());
		AssertFloat(0.5f, sTest.pPage->GetNodes()->GetDisplacement(), 6);
		AssertTrue(sTest.pPage->ImportMaterial(szMaterial));  //The name's taken.
		sTest.ListIs("Wood01 Old Oak Old Oak01* ");
		AssertTrue(sTest.pPage->Undo());
		sTest.ListIs("Wood01 Old Oak ");

		pBox = sTest.AddBox("Box");
		sTest.Select(pBox);
		AssertTrue(sTest.pPage->AssignMaterial(pWood, sTest.pPage->GetSelection()));
		AssertTrue(sTest.pPage->Save(szScene));
		pBox = NULL;
		pWood = NULL;
		sTest.pPage->ChooseMaterial(sTest.pPage->GetScene()->GetMaterialAt(1));
		AssertTrue(sTest.pPage->Open(szScene));
		sTest.ListIs("Wood01 Old Oak ");
		SculptTestSelectFirst(sTest.pPage);
		sTest.ListIs("Wood01* Old Oak ");

		sTest.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_SCULPT_MATERIALS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterials(void)
{
	BeginTests();

	TestSculptMaterialsImageSize();
	TestSculptMaterialsWeathered();
	TestSculptMaterialsList();
	TestSculptMaterialsInstances();
	TestSculptMaterialsImport();

	TestStatistics();
}
