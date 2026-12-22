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
#include "SculptLib/SculptBake.h"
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


//CSculptDocument at major version 2, which 3 renamed CSculptScene (EditorPlan.txt F2a): the graph, the shape and the
//spheres, the panel's settings, the view and the modifiers, the one object's things its own.
class CSculptDocumentTwo : public CObject
{
TEST_SCULPT_OLD_CLASS(CSculptDocumentTwo, "CSculptDocument")
DESTRUCTABLE(CSculptDocumentTwo)
public:
	Ptr<CSculptGraph>		mpGraph;
	Ptr<CShape>				mpSculpted;
	int32					miSpheres;
	int32					miShape;
	int32					miShow;
	int32					miSamples;
	float32					mfRelief;
	SFloat32Vec3			msLight;
	STurntable				msView;
	Ptr<CSculptModifiers>	mpModifiers;

	void Init(void)
	{
		PreInit();
		miSpheres = 0;
		miShape = 0;
		miShow = 0;
		miSamples = 1;
		mfRelief = 0.0f;
		msLight.Init(0, 0, 1);
		msView.Init();
		PostInit();
	}
	void Class(void) override
	{
		M_Pointer(mpGraph);
		M_Pointer(mpSculpted);
		U_Int32(miSpheres);
		U_Int32(miShape);
		U_Int32(miShow);
		U_Int32(miSamples);
		U_Float32(mfRelief);
		U_3Float32(msLight);
		U_Data(STurntable, msView);
		M_Pointer(mpModifiers);
	}
	void Free(void) override {}
};


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file as major version 2 wrote it, with its own object system:
// a checker's graph, its output and node placed and its Displacement
// 12.5, a sphere dropped with the Shape eShape, the panel's settings, a
// view turned, and an edge collapse in the modifiers if bModifiers, none
// at all if not.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveWriteTwo(const char* szFilename, ESculptShape eShape, bool bModifiers)
{
	bool	bWritten;

	ObjectsInit();
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 2, 0);
	AddSolidTextureConstructors();
	gcObjects.AddConstructor<CSculptDocumentTwo>();
	gcObjects.AddConstructor<CSculptGraph>();
	gcObjects.AddConstructor<CSculptNode>();
	gcObjects.AddConstructor<CSculptModifiers>();
	{
		Ptr<CSolidChecker>			pChecker;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CSculptDocumentTwo>		pDocument;
		Ptr<CMeshEditor>			pEditor;
		SFloat32Vec3				sCentre;
		ARGB32						uiRed;
		ARGB32						uiBlue;

		uiRed = Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)255);
		uiBlue = Set32BitColour((uint32)0, (uint32)0, (uint32)255, (uint32)255);
		pChecker = OPMalloc<CSolidChecker>(0.5f, uiRed, uiBlue);
		pGraph = OPMalloc<CSculptGraph>(pChecker);
		pGraph->GetOutput()->Place(300, 40);
		pGraph->GetNode(1)->Place(10, 20);
		pGraph->GetOutput()->mfDisplacement = 12.5f;

		pDocument = OPNMalloc<CSculptDocumentTwo>(SCULPT_SCENE_NAME);
		pDocument->mpGraph = pGraph;
		sCentre.Init(0.25f, 0, 0);
		pDocument->mpSculpted = OPMalloc<CSphere>(&sCentre, 1.0f);
		pDocument->miSpheres = 1;
		pDocument->miShape = eShape;
		pDocument->miShow = SSH_Height;
		pDocument->miSamples = 2;
		pDocument->mfRelief = 0.25f;
		pDocument->msLight.Init(1, 0, 0);
		pDocument->msView.fYaw = 0.7f;
		if (bModifiers)
		{
			pEditor = CSculptBake::MakeEditor();
			pEditor->mcModifiers.InsertModifier(CSculptBake::UserModifierIndex(0), OTMalloc<CMeshEdgeCollapse>(0.01f, 1.0f, 1.0f, 1.0f));
			pDocument->mpModifiers = OPMalloc<CSculptModifiers>(&pEditor);
			pEditor = NULL;
		}
		ORoot()->Add(pDocument);

		bWritten = WriteNamedObjectFile(&pDocument, szFilename);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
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
// A Sculpt file of major version 2 doesn't open.  Evolved, it does: the
// scene, renamed from the document, has one object, Box01, of a
// CSculptObject of its shape, spheres and modifiers, and a material,
// Material01, of its graph; everything else is as it was.  The file as it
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
	AssertTrue(TestSculptEvolveWriteTwo(szFile, SS_Box, true));
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertString(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v2", szCopy.Text());

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	AssertString("Evolved to version 3; the file as it was is " TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v2.", szMessage.Text());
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
		bool						bMaterial;
		bool						bOld;
		SLogConfig					sLogConfig;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptEvolveNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		//The copy is the file as major version 2 wrote it: put back as a DRG file, it doesn't open.
		AssertTrue(cFileUtil.Copy(szCopy.Text(), szRestored));
		bOld = false;
		sLogConfig = gcLogger.SetSilent();
		AssertFalse(pPage->Open(szRestored, NULL, &bOld));
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(bOld);

		//The evolved file does, all of it as it was written, the one object's things in it.
		bOld = true;
		bMaterial = true;
		AssertTrue(pPage->Open(szFile, &bMaterial, &bOld));
		AssertFalse(bOld);
		AssertFalse(bMaterial);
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
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pInstance->msPosition, 6);
		AssertFloat3(SFloat32Vec3(0, 0, 0), &pInstance->msRotation, 6);
		AssertFloat3(SFloat32Vec3(1, 1, 1), &pInstance->msScale, 6);
		AssertFalse(pInstance->mbHidden);
		AssertFalse(pInstance->mbFrozen);
		AssertTrue(pInstance->mbCastShadows);
		AssertTrue(pInstance->mbReceiveShadows);
		pObject = pInstance->mpObject;
		AssertTrue(pObject->mpMaterial == pScene->GetMaterialAt(0));
		AssertString("Material01", pObject->mpMaterial->mszName.Text());
		AssertTrue(pObject->mpMaterial->mpGraph == pGraph);
		AssertInt(SS_Box, pPage->GetShapeBase()->GetShape());
		AssertInt(1, pObject->mpModifiers->NumModifiers());

		//Saved again, it opens again with it.
		AssertTrue(pPage->Save(szSaved));
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertFloat(0.0f, pPage->GetNodes()->GetDisplacement(), 6);
		AssertTrue(pPage->Open(szSaved, NULL, NULL));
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

	//The file, of version 3 now, isn't evolved again, while its copy is there or once it's moved away; it's left as it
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
// The object the rule makes is named for the shape, and a file without
// modifiers has an object with none.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolveShapes(void)
{
	char			szFile[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Shape.DRG";
	const char*		aszNames[SS_NumShapes] = { "Sphere01", "Box01", "Sphere and Box01", "Sculpted01" };
	CFileUtil		cFileUtil;
	CChars			szMessage;
	CChars			szCopy;
	size			i;

	SculptEvolvedCopyName(szFile, &szCopy);
	for (i = 0; i < SS_NumShapes; i++)
	{
		AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY));
		AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_EVOLVE_DIRECTORY));
		AssertTrue(TestSculptEvolveWriteTwo(szFile, (ESculptShape)i, false));
		AssertTrue(EvolveSculptFile(szFile, &szMessage));
		szMessage.Kill();

		ObjectsInit();
		SetSculptSchemaIdentity();
		AddSculptConstructors();
		{
			Ptr<CSculptScene>		pScene;
			Ptr<CSculptObject>		pObject;
			Ptr<CSculptShapeBase>	pBase;

			pScene = Ptr<CSculptScene>(dynamic_cast<CSculptScene*>(ReadNamedObjectFile(szFile, SCULPT_SCENE_NAME)));
			AssertTrue(pScene.IsNotNull());
			AssertSize(1, pScene->NumObjects());
			AssertString(aszNames[i], pScene->GetObjectAt(0)->mszName.Text());
			pObject = pScene->GetObjectAt(0)->mpObject;
			pBase = Ptr<CSculptShapeBase>(dynamic_cast<CSculptShapeBase*>(&pObject->mpBase));
			AssertTrue(pBase.IsNotNull());
			AssertInt((int32)i, pBase->GetShape());
			AssertInt(1, pBase->miSpheres);
			AssertTrue(pBase->mpSculpted.IsNotNull());
			AssertTrue(pObject->mpModifiers.IsNotNull());
			AssertInt(0, pObject->mpModifiers->NumModifiers());
			AssertFloat(12.5f, pObject->mpMaterial->mpGraph->GetOutput()->mfDisplacement, 6);
		}
		AssertTrue(ORoot()->RemoveAll());
		ObjectsFlush();
		ObjectsKill();
	}
	szCopy.Kill();
	cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A material's file Sculpt exported at major version 2 is refused; it
// holds none of the classes that changed, and evolved, with its version
// raised, it reads with its Displacement.  One of major version 1 is two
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
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 2, 0);
	AddSculptConstructors();
	AssertTrue(WriteSolidMaterial(MakeSolidRust(LT_Persistent, 4), szFile, 3.0f));
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 1, 0);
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
	TestSculptEvolveShapes();
	TestSculptEvolveMaterial();
	TestSculptEvolveNotObjects();

	TestStatistics();
}
