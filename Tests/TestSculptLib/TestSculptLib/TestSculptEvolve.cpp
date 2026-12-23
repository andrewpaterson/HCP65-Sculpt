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
#include <math.h>
#include <stdlib.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "BaseLib/TransientSequence.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/SolidCavity.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptJob.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptEvolve.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_EVOLVE_DIRECTORY	"Output" _FS_ "TestSculptEvolve"


//The base an object had until major version 6, as it was then: the evolver has one of its name, which can't be saved.
namespace SculptFive
{

class CSculptShapeBase : public CSculptBase
{
CONSTRUCTABLE(CSculptShapeBase);
DESTRUCTABLE(CSculptShapeBase);
public:
	int32		miShape;
	Ptr<CShape>	mpSculpted;
	int32		miSpheres;

	void	Init(void) { Init(0, NULL, 0); }
	void	Init(int32 iShape, Ptr<CShape> pSculpted, int32 iSpheres) { PreInit(); CSculptBase::Init(); miShape = iShape; mpSculpted = pSculpted; miSpheres = iSpheres; PostInit(); }
	void	Class(void) override { CSculptBase::Class(); U_Int32(miShape); M_Pointer(mpSculpted); U_Int32(miSpheres); }
	void	Free(void) override {}
};

}


#define TEST_SCULPT_EVOLVE_OBJECTS	8


//An object of the old file: its name, its base's shape as the file has it, the one before it whose CSculptObject it's of (-1 for its
//own), and which is its parent (-1 for the world).
struct STestSculptEvolveObject
{
	const char*	szName;
	int32		iShape;
	int32		iInstanceOf;
	int32		iParent;
};


static const STestSculptEvolveObject gasTestSculptEvolveObjects[TEST_SCULPT_EVOLVE_OBJECTS] =
{
	{ "Box01",			1,	-1,	-1 },
	{ "Sphere01",		0,	-1,	0 },
	{ "Box02",			1,	0,	1 },
	{ "Both01",			2,	-1,	0 },
	{ "Both02",			2,	3,	-1 },
	{ "Sculpted01",		3,	-1,	-1 },
	{ "Sculpted02",		3,	-1,	-1 },  //With nothing dropped.
	{ "Unknown01",		9,	-1,	-1 },  //A shape Sculpt never had was shown as a sphere.
};


//////////////////////////////////////////////////////////////////////////
//
// Where object iObject of the old file is, each somewhere of its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptEvolvePlace(CSculptInstance* pcInstance, int32 iObject)
{
	pcInstance->msPosition.Init(1.0f + iObject, 2.0f, 3.0f - iObject);
	pcInstance->msRotation.Init(0.1f, 0.2f + iObject * 0.3f, 0.3f);
	pcInstance->msScale.Init(2.0f, 1.5f, 1.0f + iObject * 0.25f);
	pcInstance->msPivotPosition.Init(0.5f, iObject * 0.25f, 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// The spheres dropped on Sculpted01, joined as they were dropped.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CShape> TestSculptEvolveSpheres(void)
{
	Ptr<CShape>		pShape;
	SFloat32Vec3	sCentre;

	sCentre.Init(0.25f, 0.0f, 0.0f);
	pShape = OPMalloc<CSphere>(&sCentre, 1.0f);
	sCentre.Init(-1.0f, 0.5f, 0.0f);
	pShape = OPMalloc<CShapeSmoothUnion>(pShape, OPMalloc<CSphere>(&sCentre, 1.0f), 0.5f);
	sCentre.Init(0.0f, 1.25f, 0.5f);
	return OPMalloc<CShapeSmoothUnion>(pShape, OPMalloc<CSphere>(&sCentre, 1.0f), 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file as major version 5 wrote it, with its own object system
// and constructors, as the evolver has another class of the base's name:
// the objects above.  Box01's CSculptObject has a checker's graph, its
// output and node placed and its Displacement 12.5, an edge collapse and
// a sphere dropped that isn't shown; Box01 is hidden and doesn't cast.
// The others' material is marble weathered.  The panel's settings, and a
// view turned.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveWriteFive(const char* szFilename)
{
	CConstructors	cConstructors;
	CUnknowns		cUnknowns;
	bool			bWritten;

	cConstructors.Init();
	cUnknowns.Init("Five", &cConstructors);
	ObjectsInit(&cUnknowns, NULL, &gcTransientSequence);
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 5, 0);
	AddSculptConstructors();
	gcObjects.AddConstructor<SculptFive::CSculptShapeBase>();
	{
		Ptr<CSculptScene>				pScene;
		Ptr<CSculptMaterial>			pMaterial;
		Ptr<CSculptMaterial>			pWeathered;
		Ptr<CSculptInstance>			pInstance;
		Ptr<CSculptInstance>			pParent;
		Ptr<CSculptObject>				pObject;
		Ptr<CSolidChecker>				pChecker;
		Ptr<CMeshEditor>				pEditor;
		Ptr<CShape>						pSpheres;
		const STestSculptEvolveObject*	psObject;
		ARGB32							uiRed;
		ARGB32							uiBlue;
		int32							i;

		uiRed = Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)255);
		uiBlue = Set32BitColour((uint32)0, (uint32)0, (uint32)255, (uint32)255);
		pChecker = OPMalloc<CSolidChecker>(0.5f, uiRed, uiBlue);
		pMaterial = OPMalloc<CSculptMaterial>("Material01", OPMalloc<CSculptGraph>(pChecker));
		pMaterial->mpGraph->GetOutput()->Place(300, 40);
		pMaterial->mpGraph->GetNode(1)->Place(10, 20);
		pMaterial->mpGraph->GetOutput()->mfDisplacement = 12.5f;
		pWeathered = OPMalloc<CSculptMaterial>("Weathered", OPMalloc<CSculptGraph>(MakeSolidWeathered(LT_Persistent, MakeSolidMarble(LT_Persistent, 1), Ptr<CShape>(), 1)));
		pEditor = CSculptJob::MakeEditor();
		pEditor->mcModifiers.InsertModifier(CSculptJob::UserModifierIndex(0), OTMalloc<CMeshEdgeCollapse>(0.01f, 1.0f, 1.0f, 1.0f));

		pScene = OPNMalloc<CSculptScene>(SCULPT_SCENE_NAME);
		pScene->miShow = SSH_Height;
		pScene->miSamples = 2;
		pScene->mfRelief = 0.25f;
		pScene->msLight.Init(1, 0, 0);
		pScene->msView.fYaw = 0.7f;
		pScene->mpMaterials->Add(pMaterial);
		pScene->mpMaterials->Add(pWeathered);
		for (i = 0; i < TEST_SCULPT_EVOLVE_OBJECTS; i++)
		{
			psObject = &gasTestSculptEvolveObjects[i];
			pSpheres = ((i == 0) || (i == 5)) ? TestSculptEvolveSpheres() : Ptr<CShape>();
			if (psObject->iInstanceOf != -1)
			{
				pObject = pScene->GetObjectAt(psObject->iInstanceOf)->mpObject;
			}
			else if (i == 0)
			{
				pObject = OPMalloc<CSculptObject>(OPMalloc<SculptFive::CSculptShapeBase>(psObject->iShape, pSpheres, 3), OPMalloc<CSculptModifiers>(&pEditor), pMaterial);
			}
			else
			{
				pObject = OPMalloc<CSculptObject>(OPMalloc<SculptFive::CSculptShapeBase>(psObject->iShape, pSpheres, pSpheres.IsNull() ? 0 : 3), OPMalloc<CSculptModifiers>(), pWeathered);
			}
			pParent = (psObject->iParent == -1) ? Ptr<CSculptInstance>() : pScene->GetObjectAt(psObject->iParent);
			pInstance = OPMalloc<CSculptInstance>(psObject->szName, pObject, pParent);
			TestSculptEvolvePlace(&pInstance, i);
			pInstance->mbHidden = (i == 0);
			pInstance->mbCastShadows = (i != 0);
			pScene->mpObjects->Add(pInstance);
		}
		ORoot()->Add(pScene);

		bWritten = WriteNamedObjectFile(&pScene, szFilename);
		pEditor = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	cUnknowns.Kill();
	cConstructors.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// Every object's shape is where it was in the old file, and so are its
// pivot and its operands' colours: the old shape in the old places and
// the new one in the new are as far from points all about them.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptEvolveShapes(Ptr<CSculptScene> pScene)
{
	Ptr<CSculptScene>				pOld;
	Ptr<CSculptInstance>			pInstance;
	Ptr<CSculptInstance>			pWas;
	Ptr<CShape>						pShape;
	Ptr<CShape>						pShapeWas;
	const STestSculptEvolveObject*	psObject;
	SFloat4x4						sWorld;
	SFloat4x4						sWorldWas;
	SFloat4x4						sToWas;
	SFloat4x4						sMoved;
	SFloat32Vec3					sPoint;
	SFloat32Vec3					sPointWas;
	SFloat32Vec3					sPivot;
	SFloat32Vec3					sPivotWas;
	float32							fDeterminant;
	float32							fMost;
	size							i;
	int32							j;

	AssertSize(TEST_SCULPT_EVOLVE_OBJECTS, pScene->NumObjects());
	pOld = OTMalloc<CSculptScene>();
	for (i = 0; i < TEST_SCULPT_EVOLVE_OBJECTS; i++)
	{
		psObject = &gasTestSculptEvolveObjects[i];
		pInstance = pScene->GetObjectAt(i);
		AssertString(psObject->szName, pInstance->mszName.Text());
		AssertTrue(pInstance->mpParent == ((psObject->iParent == -1) ? Ptr<CSculptInstance>() : pScene->GetObjectAt(psObject->iParent)));

		pWas = OPMalloc<CSculptInstance>(psObject->szName, Ptr<CSculptObject>(), (psObject->iParent == -1) ? Ptr<CSculptInstance>() : pOld->GetObjectAt(psObject->iParent));
		TestSculptEvolvePlace(&pWas, (int32)i);
		pOld->mpObjects->Add(pWas);
		CSculptBuilder::WorldMatrix(&pInstance, &sWorld);
		CSculptBuilder::WorldMatrix(&pWas, &sWorldWas);
		Float32Vec3TransformCoord(&sPivot, &pInstance->msPivotPosition, &sWorld);
		Float32Vec3TransformCoord(&sPivotWas, &pWas->msPivotPosition, &sWorldWas);
		AssertFloat3(sPivotWas, &sPivot, 4);

		pShape = pInstance->mpObject->mpBase->MakeShape();
		if (i == 6)
		{
			AssertTrue(pShape.IsNull());
			continue;
		}
		if (i == 5)
		{
			pShapeWas = TestSculptEvolveSpheres();
		}
		else
		{
			pShapeWas = OTMalloc<CTestSculptShapeBase>((psObject->iShape == 9) ? STS_Sphere : (ESculptTestShape)psObject->iShape)->MakeShape();
		}
		AssertTrue(Float4x4Inverse(&sMoved, &fDeterminant, &sWorldWas));
		Float4x4Multiply(&sToWas, &sWorld, &sMoved);  //From its space now to what it was.
		fMost = 0.0f;
		srand(1);
		for (j = 0; j < 2000; j++)
		{
			sPoint.Init(rand() * 5.0f / RAND_MAX - 2.5f, rand() * 5.0f / RAND_MAX - 2.5f, rand() * 5.0f / RAND_MAX - 2.5f);
			Float32Vec3TransformCoord(&sPointWas, &sPoint, &sToWas);
			fMost = maxf(fMost, fabsf(pShape->Distance(&sPoint) - pShapeWas->Distance(&sPointWas)));
		}
		AssertTrue(fMost < 1e-5f);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiIndex's compound has its operands, named as the scene's new objects
// are, each its own: the operands' names, with a space between.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptEvolveOperands(Ptr<CSculptScene> pScene, size uiIndex, const char* szNames)
{
	Ptr<CSculptInstance>		pInstance;
	Ptr<CSculptCompoundBase>	pBase;
	Ptr<CSculptOperand>			pOperand;
	CChars						szHas;
	size						i;

	pInstance = pScene->GetObjectAt(uiIndex);
	pBase = Ptr<CSculptCompoundBase>(dynamic_cast<CSculptCompoundBase*>(&pInstance->mpObject->mpBase));
	AssertTrue(pBase.IsNotNull());
	szHas.Init();
	for (i = 0; i < pBase->NumOperands(); i++)
	{
		pOperand = pBase->GetOperand(i);
		if (i > 0)
		{
			szHas.Append(' ');
		}
		szHas.Append(pOperand->mpInstance->mszName.Text());
		AssertTrue(pOperand->mpInstance->mpParent == pInstance);
		AssertTrue(pOperand->mpInstance->mpObject->mpMaterial.IsNull());
		AssertInt(((uiIndex == 5) && (i > 0)) ? SOO_SmoothUnion : SOO_Union, pOperand->GetOperation());
		AssertFloat((uiIndex == 5) && (i > 0) ? 0.5f : SCULPT_OPERAND_BLEND, pOperand->mfBlend, 6);
	}
	AssertString(szNames, szHas.Text());
	szHas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many cavities pGraph has, each of which must have no shape and
// reach 0.15, as MakeSolidWeathered's does.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSculptEvolveCavities(Ptr<CSculptGraph> pGraph)
{
	CSolidCavity*	pcCavity;
	int32			iCavities;
	size			i;

	iCavities = 0;
	for (i = 1; i < pGraph->NumNodes(); i++)
	{
		pcCavity = dynamic_cast<CSolidCavity*>(&pGraph->GetNode(i)->mpTexture);
		if (pcCavity != NULL)
		{
			AssertTrue(pcCavity->mpShape.IsNull());
			AssertFloat(0.15f, pcCavity->mfReach, 6);
			iCavities++;
		}
	}
	return iCavities;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two files hold the same bytes.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveSame(const char* szFilename1, const char* szFilename2)
{
	CFileUtil	cFileUtil;

	return cFileUtil.Compare(szFilename1, szFilename2);
}


//////////////////////////////////////////////////////////////////////////
//
// The pages' windows here aren't shown, so they don't tick.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file of major version 5 doesn't open.  Evolved, it does: a
// sphere and a box are primitives, still shared, the two met and the
// spheres dropped are compounds, each its own, every one of them where it
// was, and everything else is as it was.  The file as it was is kept
// beside it, and refused as it was.  The evolved file, given again with
// the copy moved away, is refused and left as it is.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolveFile(void)
{
	char		szFile[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG";
	char		szSaved[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Evolved.DRG";
	char		szRestored[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Restored.DRG";
	CFileUtil	cFileUtil;
	CChars		szCopy;
	CChars		szMessage;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(TestSculptEvolveWriteFive(szFile));
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertString(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v5", szCopy.Text());

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	AssertString("Evolved to version 6; the file as it was is " TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v5.", szMessage.Text());
	szMessage.Kill();
	AssertTrue(cFileUtil.Exists(szCopy.Text()));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CSolidChecker>			pChecker;
		Ptr<CSculptScene>			pScene;
		Ptr<CSculptInstance>		pInstance;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptPrimitiveBase>	pBase;
		SDialogLook					sLook;
		SFloat32Vec3				sLight;
		ESculptOpen					eOpen;
		SLogConfig					sLogConfig;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptEvolveNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		//The copy is the file as major version 5 wrote it: put back as a DRG file, it doesn't open.
		AssertTrue(cFileUtil.Copy(szCopy.Text(), szRestored));
		eOpen = SOP_Opened;
		sLogConfig = gcLogger.SetSilent();
		AssertFalse(pPage->Open(szRestored, &eOpen));
		gcLogger.SetConfig(&sLogConfig);
		AssertInt(SOP_Old, eOpen);

		//The evolved file does, all of it as it was written, the one object's things in it.
		eOpen = SOP_None;
		AssertTrue(pPage->Open(szFile, &eOpen));
		SculptTestSelectFirst(pPage);
		AssertInt(SOP_Opened, eOpen);
		pGraph = pPage->GetNodes()->GetGraph();
		AssertSize(2, pGraph->NumNodes());
		AssertTrue(pGraph->GetOutput()->IsOutput());
		AssertFloat(12.5f, pGraph->GetOutput()->mfDisplacement, 6);
		AssertFloat(0.0f, pGraph->GetNode(1)->mfDisplacement, 6);
		AssertFloat(12.5f, pPage->GetNodes()->GetDisplacement(), 6);
		AssertDouble(12.5, pPage->GetNodes()->GetDisplacementField()->GetValue(), 6);
		AssertInt(300, pGraph->GetOutput()->msPosition.x);
		AssertInt(40, pGraph->GetOutput()->msPosition.y);
		AssertInt(10, pGraph->GetNode(1)->msPosition.x);
		AssertInt(20, pGraph->GetNode(1)->msPosition.y);
		pChecker = pGraph->GetNode(1)->mpTexture;
		AssertTrue(pChecker.IsNotNull());
		AssertFloat(0.5f, pChecker->mfSize, 6);
		AssertTrue(pGraph->GetSurface() == pChecker);
		AssertInt(SSH_Height, pPage->GetPanel()->GetShow());
		AssertInt(2, pPage->GetPanel()->GetSamples());
		AssertFloat(0.25f, pPage->GetPanel()->GetRelief(), 6);
		pPage->GetPanel()->GetLight(&sLight);
		AssertFloat(1.0f, sLight.x, 6);
		AssertFloat(0.7f, pPage->GetView()->GetDraw()->GetView().fYaw, 6);
		AssertInt(1, pPage->GetModifierPanel()->NumModifiers());
		AssertString("Box", pPage->GetModifierPanel()->GetBaseName());
		pScene = pPage->GetScene();
		AssertString(SCULPT_SCENE_NAME, pScene->GetName());
		AssertString("CSculptScene", pScene->ClassName());
		AssertSize(2, pScene->NumMaterials());
		TestSculptEvolveShapes(pScene);
		pInstance = pScene->GetObjectAt(0);
		AssertTrue(pPage->GetCurrent() == pInstance);
		AssertString("Box01", pInstance->mszName.Text());
		AssertTrue(pInstance->mbHidden);
		AssertFalse(pInstance->mbFrozen);
		AssertFalse(pInstance->mbCastShadows);
		AssertTrue(pInstance->mbReceiveShadows);
		pObject = pInstance->mpObject;
		AssertTrue(pObject->mpMaterial == pScene->GetMaterialAt(0));
		AssertString("Material01", pObject->mpMaterial->mszName.Text());
		AssertTrue(pObject->mpMaterial->mpGraph == pGraph);
		AssertFloat(128.0f, pObject->mpMaterial->mfTexelsPerUnit, 6);
		AssertInt(2048, pObject->mpMaterial->miLargestImage);
		AssertInt(1, pObject->mpModifiers->NumModifiers());
		AssertFalse(pScene->GetObjectAt(1)->mbHidden);

		//Primitives, of the sizes they were, two objects still of one CSculptObject.
		pBase = pObject->mpBase;
		AssertInt(SP_Box, pBase->GetPrimitive());
		AssertDouble(1.6, pBase->GetValue(0), 6);
		AssertDouble(1.6, pBase->GetValue(1), 6);
		AssertDouble(1.5, pBase->GetValue(2), 6);
		AssertTrue(pScene->GetObjectAt(2)->mpObject == pObject);
		pBase = pScene->GetObjectAt(1)->mpObject->mpBase;
		AssertInt(SP_Sphere, pBase->GetPrimitive());
		AssertDouble(1.0, pBase->GetValue(0), 6);
		pBase = pScene->GetObjectAt(7)->mpObject->mpBase;
		AssertInt(SP_Sphere, pBase->GetPrimitive());
		pBase = NULL;

		//Compounds, each with operands of its own, of the material and modifiers there were.
		TestSculptEvolveOperands(pScene, 3, "Sphere02 Box03");
		TestSculptEvolveOperands(pScene, 4, "Sphere03 Box04");
		TestSculptEvolveOperands(pScene, 5, "Sphere04 Sphere05 Sphere06");
		TestSculptEvolveOperands(pScene, 6, "");
		AssertTrue(pScene->GetObjectAt(3)->mpObject != pScene->GetObjectAt(4)->mpObject);
		AssertTrue(pScene->GetObjectAt(4)->mpObject->mpMaterial == pScene->GetMaterialAt(1));
		AssertTrue(pScene->GetObjectAt(4)->mpObject->mpModifiers.IsNotNull());
		AssertInt(1, TestSculptEvolveCavities(pScene->GetMaterialAt(1)->mpGraph));

		//Saved again, it opens again with it.
		AssertTrue(pPage->Save(szSaved));
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertFloat(0.0f, pPage->GetNodes()->GetDisplacement(), 6);
		AssertTrue(pPage->Open(szSaved));
		SculptTestSelectFirst(pPage);
		AssertFloat(12.5f, pPage->GetNodes()->GetDisplacement(), 6);

		pGraph = NULL;
		pChecker = NULL;
		pScene = NULL;
		pInstance = NULL;
		pObject = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	//The file, of version 6 now, isn't evolved again, while its copy is there or once it's moved away; it's left as it
	//was and no copy is made.
	AssertTrue(cFileUtil.Copy(szFile, szSaved));
	AssertFalse(EvolveSculptFile(szFile, &szMessage));
	AssertTrue(szMessage.Contains("is there already"));
	szMessage.Kill();
	AssertTrue(cFileUtil.Delete(szCopy.Text()));
	AssertFalse(EvolveSculptFile(szFile, &szMessage));
	AssertTrue(szMessage.StartsWith("Not evolved: "));
	AssertFalse(szMessage.Contains("is there already"));
	szMessage.Kill();
	AssertFalse(cFileUtil.Exists(szCopy.Text()));
	AssertTrue(TestSculptEvolveSame(szFile, szSaved));

	szCopy.Kill();
	cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A material's file Sculpt exported at major version 5 is refused.
// Evolved, it reads with its Displacement, as it was.  One of major
// version 4 is two behind, and isn't evolved.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolveMaterial(void)
{
	char			szFile[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Rust.DRG";
	char			szFirst[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "First Rust.DRG";
	CFileUtil		cFileUtil;
	CChars			szMessage;
	float32			fDisplacement;
	bool			bOld;
	SLogConfig		sLogConfig;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_EVOLVE_DIRECTORY));

	ObjectsInit();
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 5, 0);
	AddSculptConstructors();
	AssertTrue(WriteSolidMaterial(MakeSolidWeathered(LT_Persistent, MakeSolidRust(LT_Persistent, 4), Ptr<CShape>(), 1), szFile, 3.0f));
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 4, 0);
	AssertTrue(WriteSolidMaterial(MakeSolidRust(LT_Persistent, 4), szFirst, 3.0f));
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(EvolveSculptFile(szFirst, &szMessage));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(szMessage.StartsWith("Not evolved: "));
	szMessage.Kill();

	ObjectsInit();
	SetSculptSchemaIdentity();
	AddSculptConstructors();
	bOld = false;
	sLogConfig = gcLogger.SetSilent();
	AssertNull(ReadSolidMaterial(szFile, &bOld).BaseObject());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bOld);
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	szMessage.Kill();

	ObjectsInit();
	SetSculptSchemaIdentity();
	AddSculptConstructors();
	{
		Ptr<CSolidTexture>	pSurface;

		bOld = true;
		fDisplacement = 0.0f;
		pSurface = ReadSolidMaterial(szFile, &bOld, &fDisplacement);
		AssertTrue(pSurface.IsNotNull());
		AssertFalse(bOld);
		AssertFloat(3.0f, fDisplacement, 6);
		AssertInt(1, TestSculptEvolveCavities(OPMalloc<CSculptGraph>(pSurface)));
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't a file of objects, and what isn't there, aren't evolved, and
// nothing is made.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolveNotObjects(void)
{
	char		szFile[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Text.DRG";
	CFileUtil	cFileUtil;
	CTextFile	cText;
	CChars		szMessage;
	CChars		szCopy;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	cText.Init("Not a file of objects.\n");
	AssertTrue(cText.Write(szFile));
	cText.Kill();

	AssertFalse(EvolveSculptFile(szFile, &szMessage));
	AssertString("Not evolved: it isn't a file of objects.", szMessage.Text());
	szMessage.Kill();
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertFalse(cFileUtil.Exists(szCopy.Text()));
	szCopy.Kill();

	AssertFalse(EvolveSculptFile(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Nothing.DRG", &szMessage));
	AssertString("There's no such file.", szMessage.Text());
	szMessage.Kill();

	cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolve(void)
{
	BeginTests();

	TestSculptEvolveFile();
	TestSculptEvolveMaterial();
	TestSculptEvolveNotObjects();

	TestStatistics();
}
