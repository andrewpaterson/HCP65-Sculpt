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
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshXForm.h"
#include "SupportLib/ShapeTransform.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptBuilder.h"
#include "SculptLib/SculptCompound.h"
#include "SculptLib/SculptMeshBase.h"
#include "SculptLib/SculptPlacedTexture.h"
#include "SculptTestJobs.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_TOOLS_DIRECTORY	"Output" _FS_ "TestSculptTools"


//////////////////////////////////////////////////////////////////////////
//
// A texture that keeps the box round where it's sampled.  Its red is how
// far along x that is, and its height is 1.
//
//////////////////////////////////////////////////////////////////////////
class CTestSculptWhere : public CSolidTexture
{
CONSTRUCTABLE(CTestSculptWhere);
DESTRUCTABLE(CTestSculptWhere);
public:
	SFloat32Bounds	msSampled;
	SFloat32Vec3	msNormal;  //The last.
	float32			mfWidth;

	void Init(void)
	{
		PreInit();
		CSolidTexture::Init();
		msSampled.Init();
		msNormal.Init(0.0f, 0.0f, 0.0f);
		mfWidth = 0.0f;
		PostInit();
	}

	void Class(void) override
	{
		CSolidTexture::Class();
		U_Unknown(SFloat32Bounds, msSampled);
		U_3Float32(msNormal);
		U_Float32(mfWidth);
	}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		msSampled.Add(psPosition);
		msNormal = *psNormal;
		mfWidth = fWidth;
		psSample->sColour.x = psPosition->x;
		psSample->fHeight = 1.0f;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The mesh shown of pObject, each corner of each face where it is in the
// world.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptToolsWorld(STestSculptStack* psStack, Ptr<CSculptInstance> pObject, CArrayFloat32Vec3* pasDest)
{
	Ptr<CMesh>		pMesh;
	SFloat4x4		sWorld;
	SFloat32Vec3	sMoved;
	int				i;
	int				k;

	psStack->pPage->SetCurrent(pObject);
	psStack->pPage->BakeFine();
	pMesh = psStack->pPage->GetMeshEditor()->GetOutput();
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


//////////////////////////////////////////////////////////////////////////
//
// pObject's corners are where they were, each face's the other way round
// if bReversed.  psWas is done with.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptToolsStayed(STestSculptStack* psStack, Ptr<CSculptInstance> pObject, CArrayFloat32Vec3* pasWas, bool bReversed)
{
	CArrayFloat32Vec3	asNow;
	SFloat32Vec3		sApart;
	float32				fFurthest;
	size				i;
	size				uiWas;

	TestSculptToolsWorld(psStack, pObject, &asNow);
	AssertSize(pasWas->NumElements(), asNow.NumElements());
	fFurthest = 0.0f;
	for (i = 0; (i < asNow.NumElements()) && (i < pasWas->NumElements()); i++)
	{
		uiWas = (bReversed && (i % NUM_FACE_CORNERS != 0)) ? (i - i % NUM_FACE_CORNERS) + NUM_FACE_CORNERS - i % NUM_FACE_CORNERS : i;
		sApart = *asNow.Get(i) - *pasWas->Get(uiWas);
		fFurthest = fmaxf(fFurthest, (float32)sApart.Magnitude());
	}
	AssertTrue(fFurthest < 0.0001f);
	asNow.Kill();
	pasWas->Kill();
}


//pObject is neither turned nor scaled.
static void TestSculptToolsPlain(Ptr<CSculptInstance> pObject)
{
	SFloat32Vec3	sNone;
	SFloat32Vec3	sOne;

	sNone.Init(0.0f, 0.0f, 0.0f);
	sOne.Init(1.0f, 1.0f, 1.0f);
	AssertTrue(pObject->msRotation == sNone);
	AssertTrue(pObject->msScale == sOne);
}


//////////////////////////////////////////////////////////////////////////
//
// A texture on a surface that's been moved is sampled where the surface
// was, of its normal there and as fine, and raises it as much more as the
// surface is scaled along its normal.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolsPlacedTexture(void)
{
	ObjectsInit();
	{
		Ptr<CTestSculptWhere>	pWhere;
		Ptr<CSolidTexture>		pPlaced;
		SFloat4x4				sMatrix;
		SFloat32Vec3			sPosition;
		SFloat32Vec3			sNormal;
		SFloat32Vec3			sExpected;
		SSolidSample			sSample;

		pWhere = OTMalloc<CTestSculptWhere>();
		sMatrix.Identity();
		AssertTrue(CSculptPlacedTexture::Place(LT_Transient, pWhere, &sMatrix) == pWhere);
		AssertTrue(CSculptPlacedTexture::Place(LT_Transient, NULL, &sMatrix).IsNull());
		sMatrix.x.x = 0.0f;
		AssertTrue(CSculptPlacedTexture::Place(LT_Transient, pWhere, &sMatrix) == pWhere);

		//Mirrored in x, twice the size in y and four times in z: a slope's normal is steeper, and it's raised less than either.
		sMatrix.Identity();
		sMatrix.x.x = -1.0f;
		sMatrix.y.y = 2.0f;
		sMatrix.z.z = 4.0f;
		sMatrix.pos.x = 5.0f;
		pPlaced = CSculptPlacedTexture::Place(LT_Transient, pWhere, &sMatrix);
		AssertFalse(pPlaced == pWhere);
		sPosition.Init(4.5f, 6.0f, 8.0f);
		sNormal.Init(0.0f, 1.0f, 0.0f);
		pPlaced->Sample(&sPosition, &sNormal, 1.0f, &sSample);
		AssertFloat(0.5f, sSample.sColour.x, 5);
		AssertFloat(2.0f, sSample.fHeight, 5);
		AssertFloat(0.5f, pWhere->mfWidth, 5);  //As large as twice each way, all told.
		sExpected.Init(0.5f, 3.0f, 2.0f);
		AssertFloat3(sExpected, &pWhere->msSampled.sMinimum, 5);

		sNormal.Init(0.8f, 0.6f, 0.0f);
		pPlaced->Sample(&sPosition, &sNormal, 1.0f, &sSample);
		AssertFloat(sqrtf(0.64f + 1.44f), sSample.fHeight, 5);
		sExpected.Init(-0.8f, 1.2f, 0.0f);
		sExpected.Normalize();
		AssertFloat3(sExpected, &pWhere->msNormal, 5);
		pPlaced = NULL;
		pWhere = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh above an XForm is baked with the texture as it is under it, and
// its bounds before it's made are the XForm's.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolsBake(void)
{
	ObjectsInit();
	{
		Ptr<CTestSculptWhere>	pWhere;
		Ptr<CSculptJob>			pJob;
		Ptr<CMeshXForm>			pXForm;
		SFloat32Bounds			sMesh;
		int						i;

		pWhere = OPMalloc<CTestSculptWhere>();
		pJob = TestSculptJobDescribed(pWhere, 4.0f);
		pXForm = OPMalloc<CMeshXForm>();
		pXForm->SetParameterValue(0, 100.0);
		pXForm->SetParameterValue(6, 6.0);
		pXForm->SetParameterValue(7, 3.0);
		pJob->mapModifiers.Add(pXForm);
		AssertTrue(pJob->Make(NULL));
		sMesh.Init();
		for (i = 0; i < pJob->mpMesh->NumCorners(); i++)
		{
			sMesh.Add(pJob->mpMesh->GetPosition(i));
		}
		AssertFloat(94.0f, sMesh.sMinimum.x, 1);
		AssertFloat(3.0f, sMesh.sMaximum.y, 1);
		AssertTrue((pWhere->msSampled.sMinimum.x < -0.95f) && (pWhere->msSampled.sMinimum.x > -1.1f));
		AssertTrue((pWhere->msSampled.sMaximum.x > 0.95f) && (pWhere->msSampled.sMaximum.x < 1.1f));
		pXForm = NULL;
		pJob = NULL;
		pWhere = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A torus turned and scaled, its pivot out of the middle, is where it was
// to a ten thousandth after, and so is its pivot.  One step, undone and
// redone, and kept in a file.  Reset again there's nothing to do; mirrored
// and reset again it's a second XForm.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolsReset(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_SCULPT_TOOLS_DIRECTORY);
	AssertTrue(cFileUtil.MakeDir(TEST_SCULPT_TOOLS_DIRECTORY));
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pTorus;
		CArrayFloat32Vec3		asWas;
		SFloat4x4				sWorld;
		SFloat32Vec3			sPivot;
		SFloat32Vec3			sNow;
		SFloat32Vec3			sPosition;
		SFloat32Vec3			sScale;
		const char*				szFile;
		size					uiSteps;

		szFile = TEST_SCULPT_TOOLS_DIRECTORY _FS_ "Reset.sculpt";
		s.Init();
		pTorus = s.Add(SP_Torus, s.pPage->AddMaterial("Bricks", OPMalloc<CSculptGraph>(MakeSolidBricks(LT_Persistent, 1))));
		AssertFalse(s.CanRun("Edit.ResetXForm"));
		AssertFalse(s.pPage->ResetXForm());
		sPosition.Init(1.0f, 2.0f, 3.0f);
		pTorus->msPosition = sPosition;
		pTorus->msRotation.Init(0.4f, -0.9f, 1.7f + 2.0f * (float32)N_PI);
		pTorus->msScale.Init(2.0f, 0.5f, 1.25f);
		pTorus->msPivotPosition.Init(0.5f, -0.25f, 1.0f);
		pTorus->msPivotRotation.Init(0.0f, 0.3f, 0.0f);
		CSculptBuilder::WorldMatrix(&pTorus, &sWorld);
		Float32Vec3TransformCoord(&sPivot, &pTorus->msPivotPosition, &sWorld);
		s.AddRow("Tessellate");
		TestSculptToolsWorld(&s, pTorus, &asWas);

		uiSteps = s.pPage->GetHistory()->NumDone();
		AssertTrue(s.CanRun("Edit.ResetXForm"));
		s.pPage->GetResetXFormButton()->GetClickEvent()->Call(&s.pPage->GetResetXFormButton());
		s.pWindow->RunPosted();
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertInt(0, s.pPage->miAsked);
		TestSculptToolsPlain(pTorus);
		AssertFloat3(sPosition, &pTorus->msPosition, 6);
		CSculptBuilder::WorldMatrix(&pTorus, &sWorld);
		Float32Vec3TransformCoord(&sNow, &pTorus->msPivotPosition, &sWorld);
		AssertFloat3(sPivot, &sNow, 4);
		AssertFloat(0.0f, pTorus->msPivotRotation.y, 6);
		AssertInt(2, s.pPanel->NumModifiers());
		AssertString("CMeshXForm", pTorus->mpObject->mpModifiers->GetModifierClass(1));
		TestSculptToolsStayed(&s, pTorus, &asWas, false);
		AssertFalse(s.CanRun("Edit.ResetXForm"));

		//Its bounds have the scale in them.
		AssertTrue(s.pPage->GetBuilder()->FindBuilt(pTorus->mpObject)->msMaximum.y > 2.0f);

		AssertTrue(s.pPage->Undo());
		AssertInt(1, s.pPanel->NumModifiers());
		sScale.Init(2.0f, 0.5f, 1.25f);
		AssertFloat3(sScale, &pTorus->msScale, 6);
		AssertFloat(0.3f, pTorus->msPivotRotation.y, 6);
		AssertTrue(s.pPage->Redo());
		AssertInt(2, s.pPanel->NumModifiers());
		TestSculptToolsPlain(pTorus);

		TestSculptToolsWorld(&s, pTorus, &asWas);
		AssertTrue(s.pPage->Save(szFile));
		pTorus = NULL;
		AssertTrue(s.pPage->Open(szFile));
		pTorus = s.pPage->GetScene()->GetObjectAt(0);
		TestSculptToolsStayed(&s, pTorus, &asWas, false);

		//Mirrored.
		pTorus->msScale.x = -1.0f;
		pTorus->msRotation.y = 0.5f;
		TestSculptToolsWorld(&s, pTorus, &asWas);
		s.Run("Edit.ResetXForm");
		AssertInt(3, s.pPanel->NumModifiers());
		TestSculptToolsPlain(pTorus);
		TestSculptToolsStayed(&s, pTorus, &asWas, true);
		pTorus = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	cFileUtil.RemoveDir(TEST_SCULPT_TOOLS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The object under one that's reset stays where it is, turned and scaled
// now itself.  Both selected, whichever first, both end plain.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolsResetUnder(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pTorus;
		CArrayFloat32Vec3		asBox;
		CArrayFloat32Vec3		asTorus;

		s.Init();
		pBox = s.Add(SP_Box);
		pTorus = s.Add(SP_Torus);
		pTorus->mpParent = pBox;
		pBox->msPosition.Init(3.0f, 0.0f, 1.0f);
		pBox->msRotation.Init(0.0f, 1.0f, 0.5f);
		pBox->msScale.Init(2.0f, 2.0f, 2.0f);
		pTorus->msPosition.Init(0.0f, 2.0f, 0.0f);

		TestSculptToolsWorld(&s, pBox, &asBox);
		TestSculptToolsWorld(&s, pTorus, &asTorus);
		s.Select(pBox);
		s.Run("Edit.ResetXForm");
		TestSculptToolsPlain(pBox);
		AssertInt(0, pTorus->mpObject->mpModifiers->NumModifiers());
		AssertFloat(2.0f, pTorus->msScale.x, 4);
		TestSculptToolsStayed(&s, pBox, &asBox, false);
		TestSculptToolsStayed(&s, pTorus, &asTorus, false);
		AssertTrue(s.pPage->Undo());
		AssertFloat(1.0f, pTorus->msScale.x, 6);
		AssertFloat(2.0f, pTorus->msPosition.y, 6);

		TestSculptToolsWorld(&s, pBox, &asBox);
		TestSculptToolsWorld(&s, pTorus, &asTorus);
		s.Select(pTorus, pBox);
		s.Run("Edit.ResetXForm");
		TestSculptToolsPlain(pBox);
		TestSculptToolsPlain(pTorus);
		AssertInt(1, pTorus->mpObject->mpModifiers->NumModifiers());
		TestSculptToolsStayed(&s, pBox, &asBox, false);
		TestSculptToolsStayed(&s, pTorus, &asTorus, false);
		pTorus = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An instance is asked about, and becomes a copy or nothing's done.  The
// other keeps its modifiers.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolsResetInstance(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pAgain;
		Ptr<CSculptObject>		pShared;
		size					uiSteps;

		s.Init();
		pBox = s.Add(SP_Box);
		pShared = pBox->mpObject;
		pAgain = s.pPage->AddObject(NULL, pShared, Ptr<CSculptInstance>());
		pAgain->msScale.Init(1.0f, 3.0f, 1.0f);
		s.Select(pBox, pAgain);
		uiSteps = s.pPage->GetHistory()->NumDone();
		s.Run("Edit.ResetXForm");
		AssertInt(1, s.pPage->miAsked);
		AssertSize(uiSteps, s.pPage->GetHistory()->NumDone());
		AssertFloat(3.0f, pAgain->msScale.y, 6);

		s.pPage->mbResetCopies = true;
		s.Run("Edit.ResetXForm");
		AssertInt(2, s.pPage->miAsked);
		AssertSize(uiSteps + 1, s.pPage->GetHistory()->NumDone());
		AssertTrue(pBox->mpObject == pShared);
		AssertFalse(pAgain->mpObject == pShared);
		AssertInt(0, pShared->mpModifiers->NumModifiers());
		AssertInt(1, pAgain->mpObject->mpModifiers->NumModifiers());
		AssertDouble(3.0, pAgain->mpObject->mpModifiers->GetParameter(0, 7), 6);
		TestSculptToolsPlain(pAgain);
		AssertTrue(s.pPage->Undo());
		AssertTrue(pAgain->mpObject == pShared);
		AssertFloat(3.0f, pAgain->msScale.y, 6);
		pShared = NULL;
		pAgain = NULL;
		pBox = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A compound can be reset, its operands staying where they are in it, and
// an operand can't.  Collapsed after, its shape is where the mesh is.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptToolsResetCompound(void)
{
	ObjectsInit();
	{
		STestSculptStack		s;
		Ptr<CSculptInstance>	pBox;
		Ptr<CSculptInstance>	pCompound;
		Ptr<CSculptPlaceEdit>	pPlace;
		SSculptPlace			sWas;
		SSculptPlace			sTurned;
		CArrayFloat32Vec3		asWas;
		SFloat32Bounds			sShape;
		SFloat32Bounds			sMesh;

		s.Init();
		pBox = s.Add(SP_Box);
		AssertTrue(s.pPage->MakeCompound() == NULL);
		pCompound = pBox->mpParent;
		AssertTrue(pCompound.IsNotNull());
		sWas.Get(&pBox);
		sTurned = sWas;
		sTurned.sRotation.y = 0.7f;
		pPlace = OTMalloc<CSculptPlaceEdit>();
		pPlace->Add(pBox, &sWas, &sTurned);
		s.pPage->PlaceObjects(pPlace, "Turn");
		s.pPage->SetCurrent(pBox);
		AssertFalse(s.CanRun("Edit.ResetXForm"));
		s.pPage->SetCurrent(pCompound);
		pCompound->msScale.Init(1.0f, 4.0f, 1.0f);
		pCompound->msRotation.z = 0.25f;
		TestSculptToolsWorld(&s, pCompound, &asWas);
		s.Run("Edit.ResetXForm");
		TestSculptToolsPlain(pCompound);
		AssertFloat(0.7f, pBox->msRotation.y, 6);
		TestSculptToolsStayed(&s, pCompound, &asWas, false);

		TestSculptToolsWorld(&s, pCompound, &asWas);
		s.Run("Edit.CollapseAll");
		TestSculptToolsStayed(&s, pCompound, &asWas, false);
		AssertTrue(pCompound->mpObject->mpBase->GetMesh().IsNotNull());
		AssertString("CShapeTransform", pCompound->mpObject->mpBase->MakeShape()->ClassName());
		pCompound->mpObject->mpBase->MakeShape()->GetBounds(&sShape);
		AssertTrue(pCompound->mpObject->mpBase->GetBounds(NULL, &sMesh));
		AssertTrue(sShape.sMaximum.y >= sMesh.sMaximum.y - 0.01f);
		AssertTrue(sMesh.sMaximum.y > 3.0f * sMesh.sMaximum.z);
		pCompound = NULL;
		pBox = NULL;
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
void TestSculptTools(void)
{
	BeginTests();

	TestSculptToolsPlacedTexture();
	TestSculptToolsBake();
	TestSculptToolsReset();
	TestSculptToolsResetUnder();
	TestSculptToolsResetInstance();
	TestSculptToolsResetCompound();

	TestStatistics();
}
