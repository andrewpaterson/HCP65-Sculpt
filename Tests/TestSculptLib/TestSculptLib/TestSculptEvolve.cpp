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
#include "SupportLib/Material.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/SolidChecker.h"
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshSheet.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/SolidCavity.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptGenerator.h"
#include "SculptLib/SculptJob.h"
#include "SculptLib/SculptMeshBase.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptEvolve.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_EVOLVE_DIRECTORY	"Output" _FS_ "TestSculptEvolve"
#define TEST_SCULPT_EVOLVE_OBJECTS		8


//Classes as they were until major version 8, of the names of ones Sculpt has now, which no program has both of.
namespace SculptSeven
{

class CMaterial : public CObject
{
CONSTRUCTABLE(CMaterial);
DESTRUCTABLE(CMaterial);
public:
	CChars				mszName;
	CMaterialProperties	msProperties;
	CMaterialImage		msDiffuse;
	CMaterialImage		msDiffuseLevel;
	CMaterialImage		msSpecular;
	CMaterialImage		msIllumination;
	CMaterialImage		msOpacity;
	CMaterialImage		msBump;
	CMaterialImage		msDetail;
	CMaterialImage		msDecal;
	CMaterialImage		msReflection;

	void	Init(void) { Init(""); }
	void	Init(const char* szName);
	void	Class(void) override;
	void	Free(void) override { msProperties.Kill(); mszName.Kill(); }
};


//noinspection DuplicatedCode: SupportLib's CMaterial as a store written before it changed has it, kept here to be evolved.
void CMaterial::Init(const char* szName)
{
	PreInit();
	mszName.Init(szName);
	msProperties.Init();
	msDiffuse.Init();
	msDiffuseLevel.Init();
	msSpecular.Init();
	msIllumination.Init();
	msOpacity.Init();
	msBump.Init();
	msDetail.Init();
	msDecal.Init();
	msReflection.Init();
	PostInit();
}


//noinspection DuplicatedCode: SupportLib's CMaterial as a store written before it changed has it, kept here to be evolved.
void CMaterial::Class(void)
{
	U_String(mszName);
	U_Float32(msProperties.mcDiffuseColour.mfAlpha);
	U_Float32(msProperties.mcDiffuseColour.mfRed);
	U_Float32(msProperties.mcDiffuseColour.mfGreen);
	U_Float32(msProperties.mcDiffuseColour.mfBlue);
	U_Float32(msProperties.mcAmbientColour.mfAlpha);
	U_Float32(msProperties.mcAmbientColour.mfRed);
	U_Float32(msProperties.mcAmbientColour.mfGreen);
	U_Float32(msProperties.mcAmbientColour.mfBlue);
	U_Float32(msProperties.mcEmissiveColour.mfAlpha);
	U_Float32(msProperties.mcEmissiveColour.mfRed);
	U_Float32(msProperties.mcEmissiveColour.mfGreen);
	U_Float32(msProperties.mcEmissiveColour.mfBlue);
	U_Float32(msProperties.mcSpecularColour.mfAlpha);
	U_Float32(msProperties.mcSpecularColour.mfRed);
	U_Float32(msProperties.mcSpecularColour.mfGreen);
	U_Float32(msProperties.mcSpecularColour.mfBlue);
	U_Float32(msProperties.mfShininessPower);
	U_Float32(msProperties.mfShininessBase);
	U_Bool(msProperties.mbLit);
	U_Bool(msProperties.mbUnlit);
	U_Enum(msProperties.meBumpSpace);
	U_Enum(msProperties.meOpacity);
	M_Embedded(msDiffuse);
	M_Embedded(msDiffuseLevel);
	M_Embedded(msSpecular);
	M_Embedded(msIllumination);
	M_Embedded(msOpacity);
	M_Embedded(msBump);
	M_Embedded(msDetail);
	M_Embedded(msDecal);
	M_Embedded(msReflection);
}


class CMeshSheet : public CObject
{
CONSTRUCTABLE(CMeshSheet);
DESTRUCTABLE(CMeshSheet);
public:
	Ptr<CMesh>	mpMesh;
	float32		mfWidth;
	float32		mfHeight;
	float32		mfFiner;
	int32		miSlot;

	void	Init(void) { Init(NULL); }
	void	Init(::CMeshSheet* pcLike) { PreInit(); mpMesh = (pcLike == NULL) ? Ptr<CMesh>() : pcLike->mpMesh; mfWidth = (pcLike == NULL) ? 1.0f : pcLike->mfWidth; mfHeight = (pcLike == NULL) ? 1.0f : pcLike->mfHeight; mfFiner = (pcLike == NULL) ? 1.0f : pcLike->mfFiner; miSlot = 0; PostInit(); }
	void	Class(void) override { M_Pointer(mpMesh); U_Float32(mfWidth); U_Float32(mfHeight); U_Float32(mfFiner); U_Int32(miSlot); }
	void	Free(void) override {}
};


class CSculptMaterial : public CObject
{
CONSTRUCTABLE(CSculptMaterial);
DESTRUCTABLE(CSculptMaterial);
public:
	CChars				mszName;
	Ptr<CSculptGraph>	mpGraph;
	float32				mfTexelsPerUnit;
	int32				miLargestImage;

	void	Init(void) { Init("", NULL); }
	void	Init(const char* szName, Ptr<CSculptGraph> pGraph) { PreInit(); mszName.Init(szName); mpGraph = pGraph; mfTexelsPerUnit = 64.0f; miLargestImage = 1024; PostInit(); }
	void	Class(void) override { U_String(mszName); M_Pointer(mpGraph); U_Float32(mfTexelsPerUnit); U_Int32(miLargestImage); }
	void	Free(void) override { mszName.Kill(); }
};

}


//////////////////////////////////////////////////////////////////////////
//
// A base of eGenerator with 100,001 leaf faces and 2,000 flower faces, its
// settings iLeafFaces and iFlowerFaces.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptBase> TestSculptEvolveGrown(ESculptGenerator eGenerator, int32 iLeafFaces, int32 iFlowerFaces)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSculptKind(SculptGeneratorKind(eGenerator)).fMakeSource(LT_Transient);
	pSettings->SetParameterValue(iLeafFaces, 100001.0);
	pSettings->SetParameterValue(iFlowerFaces, 2000.0);
	return MakeSculptBase(SculptGeneratorKind(eGenerator), &pSettings);
}


//The mesh of one triangle, of the second of two slots' sheet, as one collapsed from a tree has.
static Ptr<CSculptBase> TestSculptEvolveCollapsed(void)
{
	Ptr<CMesh>						pMesh;
	Ptr<CMeshSheet>					pLike;
	Ptr<SculptSeven::CMeshSheet>	pSheet;
	Ptr<CArray<CMeshSheet>>			pSheets;
	Ptr<SculptSeven::CMaterial>		pMaterial;

	pMesh = OPMalloc<CMesh>();
	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(1, 0, 0);
	pMesh->AddCorner(0, 1, 0);
	pMesh->AddFace(0, 1, 2);
	pMesh->mcMaterials.mbInUse = true;
	pMaterial = OPMalloc<SculptSeven::CMaterial>("Bark");
	pMesh->mcMaterials.mapMaterials.Add(CPointer(pMaterial));
	pMaterial = OPMalloc<SculptSeven::CMaterial>("Leaf");
	pMaterial->msProperties.mfShininessPower = 3.5f;
	pMesh->mcMaterials.mapMaterials.Add(CPointer(pMaterial));
	pMesh->mcMaterials.mcFaces.Resize(1);
	pMesh->mcMaterials.mcFaces.SetValue(0, 2);
	pLike = OPMalloc<CMeshSheet>(2.0f, 3.0f, 4.0f);
	pSheet = OPMalloc<SculptSeven::CMeshSheet>(&pLike);
	pSheet->miSlot = 1;
	pSheets = OPMalloc<CArray<CMeshSheet>>();
	pSheets->Add(CPointer(pSheet));
	return OPMalloc<CSculptSheetsBase>(pMesh, Ptr<CShape>(), pSheets);
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file as major version 7 wrote it, with its own object system
// and constructors, as three of its classes are others of their names:
// Box01, a box of a checker's graph, its output and node placed and its
// Displacement 12.5, with an edge collapse, hidden and casting nothing;
// Sphere01, linked to it, with no material; Box02, of Box01's object;
// a tree, a plant and a climber, with settings of leaves' and flowers'
// faces; a rock; and a tree's mesh collapsed.  The panel's settings, and a
// view turned.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveWriteSeven(const char* szFilename)
{
	CConstructors	cConstructors;
	CUnknowns		cUnknowns;
	bool			bWritten;

	cConstructors.Init();
	cUnknowns.Init("Seven", &cConstructors);
	ObjectsInit(&cUnknowns, NULL, &gcTransientSequence);
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 7, 0);
	gcObjects.AddConstructor<SculptSeven::CMaterial>();  //First, as one there already isn't replaced.
	gcObjects.AddConstructor<SculptSeven::CMeshSheet>();
	gcObjects.AddConstructor<SculptSeven::CSculptMaterial>();
	AddSculptConstructors();
	{
		Ptr<CSculptScene>					pScene;
		Ptr<SculptSeven::CSculptMaterial>	pMaterial;
		Ptr<CSculptGraph>					pGraph;
		Ptr<CSculptInstance>				pInstance;
		Ptr<CSculptObject>					apObjects[TEST_SCULPT_EVOLVE_OBJECTS];
		Ptr<CMeshEditor>					pEditor;
		const char*							aszNames[TEST_SCULPT_EVOLVE_OBJECTS] = { "Box01", "Sphere01", "Box02", "Tree01", "Plant01", "Climber01", "Rock01", "Mesh01" };
		ARGB32								uiRed;
		ARGB32								uiBlue;
		int32								i;

		uiRed = Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)255);
		uiBlue = Set32BitColour((uint32)0, (uint32)0, (uint32)255, (uint32)255);
		pGraph = OPMalloc<CSculptGraph>(OPMalloc<CSolidChecker>(0.5f, uiRed, uiBlue));
		pGraph->GetOutput()->Place(300, 40);
		pGraph->GetNode(1)->Place(10, 20);
		pGraph->GetOutput()->mfDisplacement = 12.5f;
		pMaterial = OPMalloc<SculptSeven::CSculptMaterial>("Material01", pGraph);
		pEditor = CSculptJob::MakeEditor();
		pEditor->mcModifiers.InsertModifier(CSculptJob::UserModifierIndex(0), OTMalloc<CMeshEdgeCollapse>(0.01f, 1.0f, 1.0f, 1.0f));

		apObjects[0] = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Box), OPMalloc<CSculptModifiers>(&pEditor), Ptr<CSculptMaterial>());
		apObjects[0]->mpMaterials->Add(CPointer(pMaterial));
		apObjects[1] = OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		apObjects[2] = apObjects[0];
		apObjects[3] = OPMalloc<CSculptObject>(TestSculptEvolveGrown(SG_Tree, MTS_LeafFaces, MTS_FlowerFaces), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		apObjects[4] = OPMalloc<CSculptObject>(TestSculptEvolveGrown(SG_Plant, MPS_LeafFaces, MPS_FlowerFaces), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		apObjects[5] = OPMalloc<CSculptObject>(TestSculptEvolveGrown(SG_Climber, MCS_LeafFaces, MCS_FlowerFaces), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		apObjects[6] = OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Rock)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		apObjects[7] = OPMalloc<CSculptObject>(TestSculptEvolveCollapsed(), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());

		pScene = OPNMalloc<CSculptScene>(SCULPT_SCENE_NAME);
		pScene->miShow = SSH_Height;
		pScene->miSamples = 2;
		pScene->mfRelief = 0.25f;
		pScene->msLight.Init(1, 0, 0);
		pScene->msView.fYaw = 0.7f;
		pScene->mpMaterials->Add(CPointer(pMaterial));
		for (i = 0; i < TEST_SCULPT_EVOLVE_OBJECTS; i++)
		{
			pInstance = OPMalloc<CSculptInstance>(aszNames[i], apObjects[i], (i == 1) ? pScene->GetObjectAt(0) : Ptr<CSculptInstance>());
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
// What pObject's generator has at iSetting now, and has kept at another.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptEvolveHalved(Ptr<CSculptInstance> pInstance, int32 iLeafFaces, int32 iFlowerFaces, int32 iOther)
{
	Ptr<CSculptGeneratorBase>	pBase;
	Ptr<CSculptBase>			pDefault;

	pBase = pInstance->mpObject->mpBase;
	pDefault = MakeSculptBase(pBase->GetKind());
	AssertDouble(50000.0, pBase->GetValue(iLeafFaces), 6);
	AssertDouble(1000.0, pBase->GetValue(iFlowerFaces), 6);
	AssertDouble(static_cast<CSculptGeneratorBase*>(&pDefault)->GetValue(iOther), pBase->GetValue(iOther), 6);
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
// A Sculpt file of major version 7 doesn't open.  Evolved, it does: no
// material is two sided, nor a collapsed tree's leaves, a tree, a plant and
// a climber may have half the faces, and everything else is as it was.  The file as it was is kept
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
	AssertTrue(TestSculptEvolveWriteSeven(szFile));
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertString(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v7", szCopy.Text());

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	AssertString("Evolved to version 8; the file as it was is " TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v7.", szMessage.Text());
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
		Ptr<CSculptBase>			pCollapsed;
		Ptr<CMaterial>				pLeaf;
		SDialogLook					sLook;
		SFloat32Vec3				sLight;
		ESculptOpen					eOpen;
		SLogConfig					sLogConfig;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptEvolveNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		//The copy is the file as major version 7 wrote it: put back as a DRG file, it doesn't open.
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
		AssertInt(1, pPage->GetModifierPanel()->NumModifiers());
		AssertString("Box", pPage->GetModifierPanel()->GetBaseName());
		pScene = pPage->GetScene();
		AssertString(SCULPT_SCENE_NAME, pScene->GetName());
		AssertString("CSculptScene", pScene->ClassName());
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
		AssertFloat(64.0f, pObject->GetMaterial()->mfTexelsPerUnit, 6);
		AssertInt(1024, pObject->GetMaterial()->miLargestImage);
		AssertFalse(pObject->GetMaterial()->mbTwoSided);
		AssertFalse(pPage->GetNodes()->IsTwoSided());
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

		//The grown ones have half the faces, rounded down, and a rock's settings are its own.
		TestSculptEvolveHalved(pScene->GetObjectAt(3), MTS_LeafFaces, MTS_FlowerFaces, MTS_Leaves);
		TestSculptEvolveHalved(pScene->GetObjectAt(4), MPS_LeafFaces, MPS_FlowerFaces, MPS_Leaves);
		TestSculptEvolveHalved(pScene->GetObjectAt(5), MCS_LeafFaces, MCS_FlowerFaces, MCS_Leaves);
		pCollapsed = MakeSculptBase(SculptGeneratorKind(SG_Rock));
		AssertTrue(pScene->GetObjectAt(6)->mpObject->mpBase->IsSame(&pCollapsed->MakeSource(LT_Transient)));

		//The collapsed one's sheet and materials are as they were, one sided.
		pCollapsed = pScene->GetObjectAt(7)->mpObject->mpBase;
		AssertInt(2, pCollapsed->NumSlots());
		AssertString("Leaf", pCollapsed->GetSlotName(1));
		AssertInt(1, pCollapsed->NumSheets());
		AssertInt(1, pCollapsed->GetSheetSlot(0));
		AssertFalse(pCollapsed->IsSheetTwoSided(0));
		AssertInt(1, pCollapsed->GetMesh()->NumFaces());
		pLeaf = pCollapsed->GetMesh()->mcMaterials.mapMaterials.Get(1);
		AssertFloat(3.5f, pLeaf->msProperties.mfShininessPower, 6);
		AssertFalse(pLeaf->msProperties.mbTwoSided);
		pLeaf = NULL;
		pCollapsed = NULL;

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

	//The file, of version 8 now, isn't evolved again, while its copy is there or once it's moved away; it's left as it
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
// A material's file Sculpt exported at major version 7 is refused.
// Evolved, it reads with its Displacement, as it was.  One of major
// version 6 is two behind, and isn't evolved.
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
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 7, 0);
	AddSculptConstructors();
	AssertTrue(WriteSolidMaterial(MakeSolidWeathered(LT_Persistent, MakeSolidRust(LT_Persistent, 4), Ptr<CShape>(), 1), szFile, 3.0f));
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 6, 0);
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
