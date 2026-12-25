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
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "BaseLib/TransientSequence.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/SolidChecker.h"
#include "ProceduralLib/SolidCavity.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptGenerator.h"
#include "SculptLib/SculptJob.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptEvolve.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_EVOLVE_DIRECTORY	"Output" _FS_ "TestSculptEvolve"
#define TEST_SCULPT_EVOLVE_OBJECTS		4


//Classes as they were until major version 9, of the names of ones Sculpt has now, which no program has both of.
namespace SculptEight
{

struct STurntable
{
	SFloat32Vec3	sTarget;
	float32			fYaw;
	float32			fPitch;
	float32			fRoll;
	float32			fDistance;
	float32			fFOV;
};

}


DATA_OF_FIXED_WIDTH(SculptEight::STurntable, 32);


namespace SculptEight
{

class CSculptScene : public CObject
{
CONSTRUCTABLE(CSculptScene);
DESTRUCTABLE(CSculptScene);
public:
	Ptr<CArray<CSculptInstance>>	mpObjects;
	Ptr<CArray<CSculptMaterial>>	mpMaterials;
	int32							miShow;
	int32							miSamples;
	float32							mfRelief;
	SFloat32Vec3					msLight;
	STurntable						msView;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override {}
};


void CSculptScene::Init(void)
{
	PreInit();
	mpObjects = OPMalloc<CArray<CSculptInstance>>();
	mpMaterials = OPMalloc<CArray<CSculptMaterial>>();
	miShow = SSH_Height;
	miSamples = 2;
	mfRelief = 0.25f;
	msLight.Init(1, 0, 0);
	msView.sTarget.Init(1, 2, 3);
	msView.fYaw = 0.7f;
	msView.fPitch = 0.3f;
	msView.fRoll = 0.1f;
	msView.fDistance = 6.0f;
	msView.fFOV = 0.9f;
	PostInit();
}


void CSculptScene::Class(void)
{
	M_Pointer(mpObjects);
	M_Pointer(mpMaterials);
	U_Int32(miShow);
	U_Int32(miSamples);
	U_Float32(mfRelief);
	U_3Float32(msLight);
	U_Data(STurntable, msView);
}

}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file as major version 8 wrote it, with its own object system
// and constructors, as its scene is another class of that name: Box01, a
// box of a checker's graph, its output and node placed and its
// Displacement 12.5, with an edge collapse, hidden and casting nothing;
// Sphere01, linked to it, with no material; Box02, of Box01's object; and
// a tree.  The panel's settings, and a view turned.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveWriteEight(const char* szFilename)
{
	CConstructors	cConstructors;
	CUnknowns		cUnknowns;
	bool			bWritten;

	cConstructors.Init();
	cUnknowns.Init("Eight", &cConstructors);
	ObjectsInit(&cUnknowns, NULL, &gcTransientSequence);
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 8, 0);
	gcObjects.AddConstructor<SculptEight::CSculptScene>();  //First, as one there already isn't replaced.
	AddSculptConstructors();
	{
		Ptr<SculptEight::CSculptScene>	pScene;
		Ptr<CSculptMaterial>			pMaterial;
		Ptr<CSculptGraph>				pGraph;
		Ptr<CSculptInstance>			pInstance;
		Ptr<CSculptObject>				apObjects[TEST_SCULPT_EVOLVE_OBJECTS];
		Ptr<CMeshEditor>				pEditor;
		const char*						aszNames[TEST_SCULPT_EVOLVE_OBJECTS] = { "Box01", "Sphere01", "Box02", "Tree01" };
		int32							i;

		pGraph = OPMalloc<CSculptGraph>(OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)255), Set32BitColour((uint32)0, (uint32)0, (uint32)255, (uint32)255)));
		pGraph->GetOutput()->Place(300, 40);
		pGraph->GetNode(1)->Place(10, 20);
		pGraph->GetOutput()->mfDisplacement = 12.5f;
		pMaterial = OPMalloc<CSculptMaterial>("Material01", pGraph);
		pMaterial->mbTwoSided = true;
		pEditor = CSculptJob::MakeEditor();
		pEditor->mcModifiers.InsertModifier(CSculptJob::UserModifierIndex(0), OTMalloc<CMeshEdgeCollapse>(0.01f, 1.0f, 1.0f, 1.0f));

		apObjects[0] = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(&pEditor), pMaterial);
		apObjects[1] = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		apObjects[2] = apObjects[0];
		apObjects[3] = OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());

		pScene = OPNMalloc<SculptEight::CSculptScene>(SCULPT_SCENE_NAME);
		pScene->mpMaterials->Add(pMaterial);
		for (i = 0; i < TEST_SCULPT_EVOLVE_OBJECTS; i++)
		{
			pInstance = OPMalloc<CSculptInstance>(aszNames[i], apObjects[i], (i == 1) ? pScene->mpObjects->Get(0) : Ptr<CSculptInstance>());
			pInstance->msPosition.Init(1.0f + i, 2.0f, 3.0f);
			pInstance->mbHidden = (i != 1);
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
// The scene has Max's four views: the Perspective is as the file's one was,
// and the others look at the same place, as wide.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptEvolveViews(Ptr<CSculptScene> pScene)
{
	static const ETurntableKind	aeKinds[SCULPT_VIEWS] = { TTK_Top, TTK_Front, TTK_Left, TTK_Perspective };
	Ptr<CSculptView>			pView;
	int32						i;

	AssertSize(SCULPT_VIEWS, pScene->mpViews->NumElements());
	AssertInt(3, pScene->miActiveView);
	AssertFalse(pScene->mbOneView);
	for (i = 0; i < SCULPT_VIEWS; i++)
	{
		pView = pScene->mpViews->Get((size)i);
		AssertInt(aeKinds[i], pView->msView.eKind);
		AssertFloat3(SFloat32Vec3(1, 2, 3), &pView->msView.sTarget, 6);
		AssertFloat(6.0f, pView->msView.fDistance, 6);
		AssertFloat(0.9f, pView->msView.fFOV, 6);
		AssertInt(0, pView->miShading);
		AssertFalse(pView->mbEdges);
		AssertTrue(pView->mbGrid);
	}
	pView = pScene->GetActiveView();
	AssertFloat(0.7f, pView->msView.fYaw, 6);
	AssertFloat(0.3f, pView->msView.fPitch, 6);
	AssertFloat(0.1f, pView->msView.fRoll, 6);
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
// A Sculpt file of major version 8 doesn't open.  Evolved, it does: its
// scene has four views, and everything else is as it was.  The file as it
// was is kept beside it, and refused as it was.  The evolved file, given
// again with the copy moved away, is refused and left as it is.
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
	AssertTrue(TestSculptEvolveWriteEight(szFile));
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertString(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v8", szCopy.Text());

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	AssertString("Evolved to version 9; the file as it was is " TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v8.", szMessage.Text());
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

		//The copy is the file as major version 8 wrote it: put back as a DRG file, it doesn't open.
		AssertTrue(cFileUtil.Copy(szCopy.Text(), szRestored));
		eOpen = SOP_Opened;
		sLogConfig = gcLogger.SetSilent();
		AssertFalse(pPage->Open(szRestored, &eOpen));
		gcLogger.SetConfig(&sLogConfig);
		AssertInt(SOP_Old, eOpen);

		//The evolved file does, all of it as it was written.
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
		AssertInt(TTK_Perspective, pPage->GetView()->GetDraw()->GetView().eKind);
		AssertInt(1, pPage->GetModifierPanel()->NumModifiers());
		AssertString("Box", pPage->GetModifierPanel()->GetBaseName());
		pScene = pPage->GetScene();
		AssertString(SCULPT_SCENE_NAME, pScene->GetName());
		AssertString("CSculptScene", pScene->ClassName());
		TestSculptEvolveViews(pScene);
		AssertSize(1, pScene->NumMaterials());
		AssertSize(TEST_SCULPT_EVOLVE_OBJECTS, pScene->NumObjects());
		pInstance = pScene->GetObjectAt(0);
		AssertTrue(pPage->GetCurrent() == pInstance);
		AssertString("Box01", pInstance->mszName.Text());
		AssertTrue(pInstance->mbHidden);
		AssertFalse(pInstance->mbFrozen);
		AssertFalse(pInstance->mbCastShadows);
		AssertTrue(pInstance->mbReceiveShadows);
		pObject = pInstance->mpObject;
		AssertSize(1, pObject->mpMaterials->NumElements());
		AssertTrue(pObject->GetMaterial() == pScene->GetMaterialAt(0));
		AssertString("Material01", pObject->GetMaterial()->mszName.Text());
		AssertTrue(pObject->GetMaterial()->mpGraph == pGraph);
		AssertTrue(pObject->GetMaterial()->mbTwoSided);
		AssertInt(1, pObject->mpModifiers->NumModifiers());
		pBase = pObject->mpBase;
		AssertInt(SP_Box, pBase->GetPrimitive());
		AssertTrue(pScene->GetObjectAt(2)->mpObject == pObject);

		//One with no material.
		pInstance = pScene->GetObjectAt(1);
		AssertFalse(pInstance->mbHidden);
		AssertTrue(pInstance->mpParent == pScene->GetObjectAt(0));
		AssertFloat(2.0f, pInstance->msPosition.x, 6);
		AssertTrue(pInstance->mpObject->mpMaterials.IsNotNull());
		AssertFalse(pInstance->mpObject->HasAnyMaterial());
		pBase = pInstance->mpObject->mpBase;
		AssertInt(SP_Sphere, pBase->GetPrimitive());
		pBase = NULL;

		AssertTrue(pScene->GetObjectAt(3)->mpObject->mpBase->IsSame(&MakeSculptBase(SculptGeneratorKind(SG_Tree))->MakeSource(LT_Transient)));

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

	//The file, of version 9 now, isn't evolved again, while its copy is there or once it's moved away; it's left as it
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
// A material's file Sculpt exported at major version 8 is refused.
// Evolved, it reads with its Displacement, as it was.  One of major
// version 7 is two behind, and isn't evolved.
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
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 8, 0);
	AddSculptConstructors();
	AssertTrue(WriteSolidMaterial(MakeSolidWeathered(LT_Persistent, MakeSolidRust(LT_Persistent, 4), Ptr<CShape>(), 1), szFile, 3.0f));
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 7, 0);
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
