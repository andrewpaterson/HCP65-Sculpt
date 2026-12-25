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
#include <math.h>
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshTile.h"
#include "ProceduralLib/SolidFlat.h"
#include "ProceduralLib/SolidGradient.h"
#include "ProceduralLib/SolidMerge.h"
#include "ProceduralLib/SolidNoise.h"
#include "ProceduralLib/SolidRepeated.h"
#include "ProceduralLib/SolidWarp.h"
#include "SculptLib/SculptRepeat.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


static Ptr<CSolidNoise> TestSculptTileNoise(float32 fScale, uint32 uiSeed)
{
	Ptr<CSolidNoise>	pNoise;

	pNoise = OPMalloc<CSolidNoise>(FN_Sum, 3, uiSeed);
	pNoise->mfScale = fScale;
	return pNoise;
}


//How far, at most, a texture is from itself a unit along x and along y.
static float32 TestSculptTileError(Ptr<CSolidTexture> pTexture)
{
	SSolidSample	sHere;
	SSolidSample	sThere;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sNormal;
	float32			fError;
	int32			i;

	fError = 0.0f;
	sNormal.Init(0.0f, 0.0f, 1.0f);
	for (i = 0; i < 32; i++)
	{
		sPoint.Init((float32)((i * 7) % 32) * 0.031f - 0.49f, (float32)((i * 5) % 32) * 0.031f - 0.49f, 0.05f);
		pTexture->Sample(&sPoint, &sNormal, 0.0f, &sHere);
		sPoint.x += 1.0f;
		pTexture->Sample(&sPoint, &sNormal, 0.0f, &sThere);
		fError = fmaxf(fError, fabsf(sHere.Value() - sThere.Value()));
		sPoint.x -= 1.0f;
		sPoint.y += 1.0f;
		pTexture->Sample(&sPoint, &sNormal, 0.0f, &sThere);
		fError = fmaxf(fError, fabsf(sHere.Value() - sThere.Value()));
	}
	return fError;
}


//////////////////////////////////////////////////////////////////////////
//
// Two noises, one also warped by the other in a space half the size, are
// all made to repeat, and nothing they're made from is changed.  One read
// twice in one space is made once.  With one that can't, the rest still
// are, and it's named, once for two of a name.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTileRepeater(void)
{
	ObjectsInit();
	{
		Ptr<CSculptRepeater>	pRepeater;
		Ptr<CSolidNoise>		pNoise;
		Ptr<CSolidNoise>		pOther;
		Ptr<CSolidWarp>			pWarp;
		Ptr<CSolidMerge>		pMerge;
		Ptr<CSolidMerge>		pTop;
		Ptr<CSolidTexture>		pMade;
		Ptr<CSolidMerge>		pMadeTop;
		SSolidPeriod			sPeriod;
		CChars					szNames;

		sPeriod.Init(1.0f, 1.0f, 0.0f);
		pNoise = TestSculptTileNoise(0.25f, 3);
		pOther = TestSculptTileNoise(0.5f, 8);
		pWarp = OPMalloc<CSolidWarp>(pNoise, pOther, 0.2f);
		pWarp->mfScale = 0.5f;
		pMerge = OPMalloc<CSolidMerge>(SM_Add, pWarp, pNoise);
		pTop = OPMalloc<CSolidMerge>(SM_Add, pMerge, pNoise);
		AssertTrue(TestSculptTileError(pTop) > 0.05f);
		pRepeater = OTMalloc<CSculptRepeater>(&sPeriod);
		pMade = pRepeater->Make(pTop);
		AssertSize(0, pRepeater->NumUnfit());
		AssertTrue(pMade != pTop);
		AssertTrue(TestSculptTileError(pMade) < 2e-3f);
		AssertTrue(TestSculptTileError(pTop) > 0.05f);
		AssertTrue(pTop->mpFirst == pMerge);
		AssertTrue(pTop->mpSecond == pNoise);
		AssertTrue(pMerge->mpFirst == pWarp);
		AssertTrue(pWarp->mpInput == pNoise);
		pMadeTop = pMade;
		AssertTrue(dynamic_cast<CSolidRepeated*>(&pMadeTop->mpSecond) != NULL);
		AssertTrue(static_cast<CSolidMerge*>(&pMadeTop->mpFirst)->mpSecond == pMadeTop->mpSecond);

		//Nothing to change: it's what it was given.
		pMerge = OPMalloc<CSolidMerge>(SM_Add, OPMalloc<CSolidFlat>(Set32BitColour((uint8)9, (uint8)9, (uint8)9)), OPMalloc<CSolidFlat>(Set32BitColour((uint8)1, (uint8)1, (uint8)1)));
		pRepeater = OTMalloc<CSculptRepeater>(&sPeriod);
		AssertTrue(pRepeater->Make(pMerge) == pMerge);
		AssertSize(0, pRepeater->NumUnfit());

		//Two noises that don't go into it and a gradient round a point.
		pNoise->mfScale = 0.35f;
		pMerge = OPMalloc<CSolidMerge>(SM_Add, pNoise, TestSculptTileNoise(0.3f, 4));
		pMerge = OPMalloc<CSolidMerge>(SM_Add, pMerge, OPMalloc<CSolidGradient>(SG_Point, SR_Saw));
		pMerge = OPMalloc<CSolidMerge>(SM_Add, pMerge, pOther);
		pRepeater = OTMalloc<CSculptRepeater>(&sPeriod);
		pMade = pRepeater->Make(pMerge);
		AssertSize(3, pRepeater->NumUnfit());
		szNames.Init();
		pRepeater->GetUnfitNames(&szNames);
		AssertString("Noise Texture, Gradient Texture", szNames.Text());
		szNames.Kill();
		pMadeTop = pMade;
		AssertTrue(pMadeTop->mpFirst == pMerge->mpFirst);
		AssertTrue(TestSculptTileError(pMadeTop->mpSecond) < 1e-3f);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//The job's texture as its tile's image has it.
static Ptr<CSolidTexture> TestSculptTileImage(STestSculptStack* ps, Ptr<CSculptInstance> pTile)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CMeshTile>		pSource;

	ps->pPage->GetBaker()->BakeFine();
	pBuilt = ps->pPage->GetBuilder()->FindPlaced(pTile)->mpBuilt;
	pSource = pTile->mpObject->mpBase->MakeSource(LT_Transient);
	return pSource->MakeImageTexture(LT_Transient, pBuilt->mpMade->mpTexture);
}


//How far the tile's left edge is from its right, at most, on an image texture of a unit's tile.
static float32 TestSculptTileSeam(Ptr<CSolidTexture> pImage)
{
	SSolidSample	sLeft;
	SSolidSample	sRight;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sNormal;
	float32			fSeam;
	int32			i;

	fSeam = 0.0f;
	sNormal.Init(0.0f, 0.0f, 1.0f);
	for (i = 0; i <= 16; i++)
	{
		sPoint.Init(-0.5f, (float32)i / 16.0f - 0.5f, 0.0f);
		pImage->Sample(&sPoint, &sNormal, 0.0f, &sLeft);
		sPoint.x = 0.5f;
		pImage->Sample(&sPoint, &sNormal, 0.0f, &sRight);
		fSeam = fmaxf(fSeam, fabsf(sLeft.Value() - sRight.Value()));
	}
	return fSeam;
}


static void TestSculptTileSet(STestSculptStack* ps, int32 iSetting, float64 fValue)
{
	ps->pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(iSetting, fValue);
	ps->pPage->GetMeshEditor()->mcModifiers.Touch();
	ps->pPage->ModifiersChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A tile of a material that repeats says so, and has no seam with no
// blend.  The material changed so it doesn't, it says which and that its
// edges are blended, and there's still no seam; without the blend there is
// one, and it says that.  Undone, it says what it did.  The material's
// own graph is as it was throughout.  Neither a box nor a tile with no
// material says anything.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptTileSays(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTile;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptMaterial>	pMaterial;
		Ptr<CSolidNoise>		pNoise;
		Ptr<CSculptTileForm>	pForm;
		Ptr<CMesh>				pMesh;

		s.Init();
		pForm = s.pPage->GetModifyPanel()->GetTileForm();
		pNoise = TestSculptTileNoise(0.25f, 5);
		pMaterial = s.pPage->AddMaterial("Clouds", OPMalloc<CSculptGraph>(pNoise));
		pMaterial->mfTexelsPerUnit = TEST_SCULPT_STACK_TEXELS;
		pBox = s.Add(SP_Box, pMaterial);
		AssertTrue(pForm->GetParent().IsNull());
		pTile = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tile)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		s.pPage->SetCurrent(pTile);
		AssertTrue(pForm->GetParent().IsNull());
		AssertTrue(pTile->mpObject->mpBase->MakesMesh());
		AssertFalse(pTile->mpObject->mpBase->CanBeOperand());
		AssertFalse(pTile->mpObject->mpBase->CanBeDisplaced());

		AssertTrue(s.pPage->AssignMaterial(pMaterial, s.pPage->GetSelection()));
		AssertTrue(pForm->GetParent().IsNotNull());
		AssertString("Repeats with no seam", pForm->GetHowLabel()->GetText());
		AssertString("", pForm->GetUnfitLabel()->GetText());
		TestSculptTileSet(&s, MTL_Blend, 0.0);
		AssertString("Repeats with no seam", pForm->GetHowLabel()->GetText());
		AssertTrue(TestSculptTileSeam(TestSculptTileImage(&s, pTile)) < 1e-3f);
		AssertTrue(pMaterial->mpGraph->GetSurface() == pNoise);
		pMesh = s.pPage->GetBuilder()->FindPlaced(pTile)->mpBuilt->mpMade->mpMesh;
		AssertInt(2, pMesh->NumFaces());
		AssertTrue(pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage.IsNotNull());

		pNoise->mfScale = 0.35f;
		s.pPage->MaterialChanged();
		AssertString("Its seam shows", pForm->GetHowLabel()->GetText());
		AssertString("Not repeating: Noise Texture", pForm->GetUnfitLabel()->GetText());
		AssertTrue(TestSculptTileSeam(TestSculptTileImage(&s, pTile)) > 0.05f);
		TestSculptTileSet(&s, MTL_Blend, 0.2);
		AssertString("Edges blended", pForm->GetHowLabel()->GetText());
		AssertTrue(TestSculptTileSeam(TestSculptTileImage(&s, pTile)) < 1e-3f);
		TestSculptTileSet(&s, MTL_Size, 0.7);
		AssertString("Repeats with no seam", pForm->GetHowLabel()->GetText());
		AssertString("", pForm->GetUnfitLabel()->GetText());
		AssertTrue(s.pPage->Undo());
		AssertString("Edges blended", pForm->GetHowLabel()->GetText());

		s.Select(pBox);
		AssertTrue(pForm->GetParent().IsNull());
		s.Select(pTile);
		AssertTrue(pForm->GetParent().IsNotNull());
		s.pPage->TakeMaterialOffCommand();
		AssertTrue(pForm->GetParent().IsNull());

		pMesh = NULL;
		pForm = NULL;
		pNoise = NULL;
		pMaterial = NULL;
		pBox = NULL;
		pTile = NULL;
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
void TestSculptTile(void)
{
	BeginTests();

	TestSculptTileRepeater();
	TestSculptTileSays();

	TestStatistics();
}
