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
#include "SculptLib/SculptPrimitive.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_MATERIALS_DIRECTORY		"Output" _FS_ "TestSculptMaterials"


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
		TestSculptMaterialsSet(pPage, pNodes->GetTexelsPerUnitField(), 12.0);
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
//
//////////////////////////////////////////////////////////////////////////
void TestSculptMaterials(void)
{
	BeginTests();

	TestSculptMaterialsImageSize();

	TestStatistics();
}
