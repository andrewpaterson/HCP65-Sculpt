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
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptJob.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptEvolve.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_EVOLVE_DIRECTORY	"Output" _FS_ "TestSculptEvolve"


//A class as an older Sculpt had it, under its name: a file written with it is as that Sculpt wrote it (TestStandardLib's
//DescribedObjectTestClasses.h has the same).
#define TEST_SCULPT_OLD_CLASS(c, szName) \
public:\
static const char* StaticClassName(void)\
{\
	return szName;\
}\
const char* ClassName(void) override\
{\
	return szName;\
}\
size ClassSize(void) override\
{\
	return sizeof(c);\
}


//CSculptMaterial and CSculptInstance at major version 3, before 4 gave them an image's size, and a colour and a pivot
//(EditorPlan.txt S0).
class CSculptMaterialThree : public CObject
{
TEST_SCULPT_OLD_CLASS(CSculptMaterialThree, "CSculptMaterial")
DESTRUCTABLE(CSculptMaterialThree)
public:
	CChars				mszName;
	Ptr<CSculptGraph>	mpGraph;

	void Init(void)
	{
		PreInit();
		mszName.Init("Material01");
		PostInit();
	}
	void Class(void) override
	{
		U_String(mszName);
		M_Pointer(mpGraph);
	}
	void Free(void) override { mszName.Kill(); }
};


class CSculptInstanceThree : public CObject
{
TEST_SCULPT_OLD_CLASS(CSculptInstanceThree, "CSculptInstance")
DESTRUCTABLE(CSculptInstanceThree)
public:
	CChars						mszName;
	Ptr<CSculptObject>			mpObject;
	Ptr<CSculptInstanceThree>	mpParent;
	SFloat32Vec3				msPosition;
	SFloat32Vec3				msRotation;
	SFloat32Vec3				msScale;
	bool						mbHidden;
	bool						mbFrozen;
	bool						mbCastShadows;
	bool						mbReceiveShadows;

	void Init(void)
	{
		PreInit();
		mszName.Init();
		msPosition.Init(0, 0, 0);
		msRotation.Init(0, 0, 0);
		msScale.Init(1, 1, 1);
		mbHidden = false;
		mbFrozen = false;
		mbCastShadows = true;
		mbReceiveShadows = true;
		PostInit();
	}
	void Class(void) override
	{
		U_String(mszName);
		M_Pointer(mpObject);
		M_Pointer(mpParent);
		U_3Float32(msPosition);
		U_3Float32(msRotation);
		U_3Float32(msScale);
		U_Bool(mbHidden);
		U_Bool(mbFrozen);
		U_Bool(mbCastShadows);
		U_Bool(mbReceiveShadows);
	}
	void Free(void) override { mszName.Kill(); }
};


//////////////////////////////////////////////////////////////////////////
//
// A class's constructor is kept by its name past the object system it was
// added to, and one there already isn't replaced.  An old class here has
// the name of one Sculpt has now, which no program has both of, so each
// is forgotten before the other is added.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptEvolveForgetConstructors(void)
{
	gcConstructors.Kill();
	gcConstructors.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file as major version 3 wrote it, with its own object system:
// a material of a checker's graph, its output and node placed and its
// Displacement 12.5; a CSculptObject of it, of a box with a sphere
// dropped and an edge collapse; iObjects objects of that, Box01 at 1, 2,
// 3, turned and scaled, hidden and not casting, and the rest linked to
// it, one along from each other; the panel's settings, and a view turned.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveWriteThree(const char* szFilename, int32 iObjects)
{
	bool	bWritten;

	TestSculptEvolveForgetConstructors();
	ObjectsInit();
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 3, 0);
	AddSolidTextureConstructors();
	gcObjects.AddConstructor<CSculptScene>();
	gcObjects.AddConstructor<CSculptInstanceThree>();
	gcObjects.AddConstructor<CSculptMaterialThree>();
	gcObjects.AddConstructor<CSculptObject>();
	gcObjects.AddConstructor<CSculptShapeBase>();
	gcObjects.AddConstructor<CSculptGraph>();
	gcObjects.AddConstructor<CSculptNode>();
	gcObjects.AddConstructor<CSculptModifiers>();
	{
		Ptr<CSculptScene>			pScene;
		Ptr<CSculptMaterialThree>	pMaterial;
		Ptr<CSculptInstanceThree>	pFirst;
		Ptr<CSculptInstanceThree>	pInstance;
		Ptr<CSculptObject>			pObject;
		Ptr<CSolidChecker>			pChecker;
		Ptr<CMeshEditor>			pEditor;
		SFloat32Vec3				sCentre;
		ARGB32						uiRed;
		ARGB32						uiBlue;
		int32						i;

		uiRed = Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)255);
		uiBlue = Set32BitColour((uint32)0, (uint32)0, (uint32)255, (uint32)255);
		pChecker = OPMalloc<CSolidChecker>(0.5f, uiRed, uiBlue);
		pMaterial = OPMalloc<CSculptMaterialThree>();
		pMaterial->mpGraph = OPMalloc<CSculptGraph>(pChecker);
		pMaterial->mpGraph->GetOutput()->Place(300, 40);
		pMaterial->mpGraph->GetNode(1)->Place(10, 20);
		pMaterial->mpGraph->GetOutput()->mfDisplacement = 12.5f;

		pEditor = CSculptJob::MakeEditor();
		pEditor->mcModifiers.InsertModifier(CSculptJob::UserModifierIndex(0), OTMalloc<CMeshEdgeCollapse>(0.01f, 1.0f, 1.0f, 1.0f));
		sCentre.Init(0.25f, 0, 0);
		pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Box, OPMalloc<CSphere>(&sCentre, 1.0f), 1), OPMalloc<CSculptModifiers>(&pEditor), Ptr<CSculptMaterial>());
		pObject->mpMaterial = CPointer(pMaterial);
		pEditor = NULL;

		pScene = OPNMalloc<CSculptScene>(SCULPT_SCENE_NAME);
		pScene->miShow = SSH_Height;
		pScene->miSamples = 2;
		pScene->mfRelief = 0.25f;
		pScene->msLight.Init(1, 0, 0);
		pScene->msView.fYaw = 0.7f;
		((CArrayObject*)&pScene->mpMaterials)->Add(pMaterial);
		for (i = 0; i < iObjects; i++)
		{
			pInstance = OPMalloc<CSculptInstanceThree>();
			pInstance->mszName.Append((i < 9) ? "Box0" : "Box");
			pInstance->mszName.Append(i + 1);
			pInstance->mpObject = pObject;
			if (i == 0)
			{
				pFirst = pInstance;
				pInstance->msPosition.Init(1, 2, 3);
				pInstance->msRotation.Init(0.1f, 0.2f, 0.3f);
				pInstance->msScale.Init(2, 2, 2);
				pInstance->mbHidden = true;
				pInstance->mbCastShadows = false;
			}
			else
			{
				pInstance->mpParent = pFirst;
				pInstance->msPosition.Init((float32)i, 0, 0);
			}
			((CArrayObject*)&pScene->mpObjects)->Add(pInstance);
		}
		ORoot()->Add(pScene);

		bWritten = WriteNamedObjectFile(&pScene, szFilename);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	TestSculptEvolveForgetConstructors();
	return bWritten;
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
// A Sculpt file of major version 3 doesn't open.  Evolved, it does: its
// object has the palette's first colour and a pivot at its origin, its
// material an image of 128 texels a unit and at most 2,048 a side, and
// everything else is as it was.  The file as it was is kept beside it,
// and refused as it was.  The evolved file, given again with the copy
// moved away, is refused and left as it is.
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
	AssertTrue(TestSculptEvolveWriteThree(szFile, 1));
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertString(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v3", szCopy.Text());

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	AssertString("Evolved to version 4; the file as it was is " TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v3.", szMessage.Text());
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
		SDialogLook					sLook;
		SFloat32Vec3				sLight;
		ESculptOpen					eOpen;
		SLogConfig					sLogConfig;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptEvolveNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		//The copy is the file as major version 3 wrote it: put back as a DRG file, it doesn't open.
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
		AssertInt(SS_Box, pPage->GetPanel()->GetShape());
		AssertInt(SSH_Height, pPage->GetPanel()->GetShow());
		AssertInt(2, pPage->GetPanel()->GetSamples());
		AssertFloat(0.25f, pPage->GetPanel()->GetRelief(), 6);
		pPage->GetPanel()->GetLight(&sLight);
		AssertFloat(1.0f, sLight.x, 6);
		AssertInt(1, pPage->NumSpheres());
		AssertTrue(pPage->GetShapeBase()->mpSculpted.IsNotNull());
		AssertFloat(0.7f, pPage->GetView()->GetDraw()->GetView().fYaw, 6);
		AssertInt(1, pPage->GetModifierPanel()->NumModifiers());
		AssertString("Box", pPage->GetModifierPanel()->GetBaseName());
		pScene = pPage->GetScene();
		AssertString(SCULPT_SCENE_NAME, pScene->GetName());
		AssertString("CSculptScene", pScene->ClassName());
		AssertSize(1, pScene->NumObjects());
		AssertSize(1, pScene->NumMaterials());
		pInstance = pScene->GetObjectAt(0);
		AssertTrue(pPage->GetCurrent() == pInstance);
		AssertString("Box01", pInstance->mszName.Text());
		AssertTrue(pInstance->mpParent.IsNull());
		AssertFloat3(SFloat32Vec3(1, 2, 3), &pInstance->msPosition, 6);
		AssertFloat3(SFloat32Vec3(0.1f, 0.2f, 0.3f), &pInstance->msRotation, 6);
		AssertFloat3(SFloat32Vec3(2, 2, 2), &pInstance->msScale, 6);
		AssertTrue(pInstance->mbHidden);
		AssertFalse(pInstance->mbFrozen);
		AssertFalse(pInstance->mbCastShadows);
		AssertTrue(pInstance->mbReceiveShadows);
		AssertInt((int32)SculptObjectColour(0), (int32)pInstance->muiColour);
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pInstance->msPivotPosition, 6);
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pInstance->msPivotRotation, 6);
		pObject = pInstance->mpObject;
		AssertTrue(pObject->mpMaterial == pScene->GetMaterialAt(0));
		AssertString("Material01", pObject->mpMaterial->mszName.Text());
		AssertTrue(pObject->mpMaterial->mpGraph == pGraph);
		AssertFloat(128.0f, pObject->mpMaterial->mfTexelsPerUnit, 6);
		AssertInt(2048, pObject->mpMaterial->miLargestImage);
		AssertInt(SS_Box, pPage->GetShapeBase()->GetShape());
		AssertInt(1, pObject->mpModifiers->NumModifiers());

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

	//The file, of version 4 now, isn't evolved again, while its copy is there or once it's moved away; it's left as it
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
// Each object of a scene of many has the palette's colour for its place
// in the list, the palette again past its end; they share their
// CSculptObject and are linked as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolveObjects(void)
{
	char		szFile[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Many.DRG";
	int32		iObjects = SCULPT_OBJECT_COLOURS + 3;
	CFileUtil	cFileUtil;
	CChars		szMessage;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(TestSculptEvolveWriteThree(szFile, iObjects));
	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	szMessage.Kill();

	ObjectsInit();
	SetSculptSchemaIdentity();
	AddSculptConstructors();
	{
		Ptr<CSculptScene>		pScene;
		Ptr<CSculptInstance>	pInstance;
		int32					i;

		pScene = Ptr<CSculptScene>(dynamic_cast<CSculptScene*>(ReadNamedObjectFile(szFile, SCULPT_SCENE_NAME)));
		AssertTrue(pScene.IsNotNull());
		AssertSize((size)iObjects, pScene->NumObjects());
		AssertSize(1, pScene->NumMaterials());
		for (i = 0; i < iObjects; i++)
		{
			pInstance = pScene->GetObjectAt(i);
			AssertInt((int32)SculptObjectColour(i % SCULPT_OBJECT_COLOURS), (int32)pInstance->muiColour);
			AssertTrue(pInstance->mpObject == pScene->GetObjectAt(0)->mpObject);
			AssertTrue(pInstance->mpParent == ((i == 0) ? Ptr<CSculptInstance>() : pScene->GetObjectAt(0)));
			AssertFloat((i == 0) ? 1.0f : (float32)i, pInstance->msPosition.x, 6);
		}
		AssertString("Box15", pInstance->mszName.Text());
		AssertTrue(pInstance->mpObject->mpMaterial == pScene->GetMaterialAt(0));
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A material's file Sculpt exported at major version 3 is refused; it
// holds none of the classes that changed, and evolved, with its version
// raised, it reads with its Displacement.  One of major version 2 is two
// behind, and isn't evolved.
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
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 3, 0);
	AddSculptConstructors();
	AssertTrue(WriteSolidMaterial(MakeSolidRust(LT_Persistent, 4), szFile, 3.0f));
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 2, 0);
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
	TestSculptEvolveObjects();
	TestSculptEvolveMaterial();
	TestSculptEvolveNotObjects();

	TestStatistics();
}
