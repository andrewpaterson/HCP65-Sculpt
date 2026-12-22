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
#include "SupportLib/SolidChecker.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptLib/SculptDocument.h"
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


//CSculptNode at major version 1: no Displacement.
class CSculptNodeOne : public CObject
{
TEST_SCULPT_OLD_CLASS(CSculptNodeOne, "CSculptNode")
DESTRUCTABLE(CSculptNodeOne)
public:
	Ptr<CSolidTexture>	mpTexture;
	SInt32Vec2			msPosition;
	bool				mbPlaced;

	void Init(Ptr<CSolidTexture> pTexture, int32 x, int32 y)
	{
		PreInit();
		mpTexture = pTexture;
		msPosition.Init(x, y);
		mbPlaced = true;
		PostInit();
	}
	void Class(void) override
	{
		M_Pointer(mpTexture);
		U_2Int32(msPosition);
		U_Bool(mbPlaced);
	}
	void Free(void) override {}
};


//CSculptGraph, the same at major version 1 but for the nodes it holds.
class CSculptGraphOne : public CObject
{
TEST_SCULPT_OLD_CLASS(CSculptGraphOne, "CSculptGraph")
DESTRUCTABLE(CSculptGraphOne)
public:
	Ptr<CSolidTexture>		mpSurface;
	CArray<CSculptNodeOne>	mapNodes;

	void Init(Ptr<CSolidTexture> pSurface)
	{
		PreInit();
		mapNodes.Init();
		mpSurface = pSurface;
		PostInit();
	}
	void Class(void) override
	{
		M_Pointer(mpSurface);
		M_Embedded(mapNodes);
	}
	void Free(void) override {}
};


//CSculptDocument at major version 1: the Displacement its own.
class CSculptDocumentOne : public CObject
{
TEST_SCULPT_OLD_CLASS(CSculptDocumentOne, "CSculptDocument")
DESTRUCTABLE(CSculptDocumentOne)
public:
	Ptr<CSculptGraphOne>	mpGraph;
	Ptr<CShape>				mpSculpted;
	int32					miSpheres;
	int32					miShape;
	int32					miShow;
	int32					miSamples;
	float32					mfRelief;
	SFloat32Vec3			msLight;
	STurntable				msView;
	Ptr<CSculptModifiers>	mpModifiers;
	float32					mfDisplacement;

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
		mfDisplacement = 0.0f;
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
		U_Float32(mfDisplacement);
	}
	void Free(void) override {}
};


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file as major version 1 wrote it, with its own object system:
// a checker's graph, its output and node placed, a sphere dropped, the
// panel's settings, a view turned, modifiers, and fDisplacement.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptEvolveWriteOne(const char* szFilename, float32 fDisplacement)
{
	bool	bWritten;

	ObjectsInit();
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 1, 0);
	AddSolidTextureConstructors();
	gcObjects.AddConstructor<CSculptDocumentOne>();
	gcObjects.AddConstructor<CSculptGraphOne>();
	gcObjects.AddConstructor<CSculptNodeOne>();
	gcObjects.AddConstructor<CArray<CSculptNodeOne> >();
	gcObjects.AddConstructor<CSculptModifiers>();
	{
		Ptr<CSolidChecker>			pChecker;
		Ptr<CSculptGraphOne>		pGraph;
		Ptr<CSculptDocumentOne>		pDocument;
		SFloat32Vec3				sCentre;
		ARGB32						uiRed;
		ARGB32						uiBlue;

		uiRed = Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)255);
		uiBlue = Set32BitColour((uint32)0, (uint32)0, (uint32)255, (uint32)255);
		pChecker = OPMalloc<CSolidChecker>(0.5f, uiRed, uiBlue);
		pGraph = OPMalloc<CSculptGraphOne>(pChecker);
		pGraph->mapNodes.Add(OPMalloc<CSculptNodeOne>(Ptr<CSolidTexture>(), 300, 40));
		pGraph->mapNodes.Add(OPMalloc<CSculptNodeOne>(pChecker, 10, 20));

		pDocument = OPNMalloc<CSculptDocumentOne>(SCULPT_DOCUMENT_NAME);
		pDocument->mpGraph = pGraph;
		sCentre.Init(0.25f, 0, 0);
		pDocument->mpSculpted = OPMalloc<CSphere>(&sCentre, 1.0f);
		pDocument->miSpheres = 1;
		pDocument->miShape = SS_Box;
		pDocument->miShow = SSH_Height;
		pDocument->miSamples = 2;
		pDocument->mfRelief = 0.25f;
		pDocument->msLight.Init(1, 0, 0);
		pDocument->msView.fYaw = 0.7f;
		pDocument->mpModifiers = OPMalloc<CSculptModifiers>();
		pDocument->mfDisplacement = fDisplacement;
		ORoot()->Add(pDocument);

		bWritten = WriteNamedObjectFile(&pDocument, szFilename);
	}
	ORoot()->RemoveAll();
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
// A Sculpt file of major version 1 doesn't open.  Evolved, it does: its
// Displacement on its Output node, and everything else as it was.  The
// file as it was is kept beside it, and refused as it was.  The evolved
// file, given again with the copy moved away, is refused and left as it
// is.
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
	AssertTrue(TestSculptEvolveWriteOne(szFile, 12.5f));
	SculptEvolvedCopyName(szFile, &szCopy);
	AssertString(TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v1", szCopy.Text());

	AssertTrue(EvolveSculptFile(szFile, &szMessage));
	AssertString("Evolved to version 2; the file as it was is " TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Old.DRG.v1.", szMessage.Text());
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

		//The copy is the file as major version 1 wrote it: put back as a DRG file, it doesn't open.
		AssertTrue(cFileUtil.Copy(szCopy.Text(), szRestored));
		bOld = false;
		sLogConfig = gcLogger.SetSilent();
		AssertFalse(pPage->Open(szRestored, NULL, &bOld));
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(bOld);

		//The evolved file does, all of it as it was written, the Displacement on the Output node.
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
		AssertTrue(pPage->GetSculpted().IsNotNull());
		AssertFloat(0.7f, pPage->GetView()->GetDraw()->GetView().fYaw, 6);

		//Saved again, it opens again with it.
		AssertTrue(pPage->Save(szSaved));
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		AssertFloat(0.0f, pPage->GetNodes()->GetDisplacement(), 6);
		AssertTrue(pPage->Open(szSaved, NULL, NULL));
		AssertFloat(12.5f, pPage->GetNodes()->GetDisplacement(), 6);

		pGraph = NULL;
		pChecker = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	//The file, of version 2 now, isn't evolved again, while its copy is there or once it's moved away; it's left as it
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
// A material's file Sculpt exported at major version 1 is refused; it
// holds none of the classes that changed, and evolved, with its version
// raised, it reads with its Displacement.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptEvolveMaterial(void)
{
	char			szFile[] = TEST_SCULPT_EVOLVE_DIRECTORY _FS_ "Rust.DRG";
	CFileUtil		cFileUtil;
	CChars			szMessage;
	float32			fDisplacement;
	bool			bOld;
	SLogConfig		sLogConfig;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_EVOLVE_DIRECTORY));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_EVOLVE_DIRECTORY));

	ObjectsInit();
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, 1, 0);
	AddSculptConstructors();
	AssertTrue(WriteSolidMaterial(MakeSolidRust(LT_Persistent, 4), szFile, 3.0f));
	ORoot()->RemoveAll();
	ObjectsKill();

	ObjectsInit();
	SetSculptSchemaIdentity();
	AddSculptConstructors();
	bOld = false;
	sLogConfig = gcLogger.SetSilent();
	AssertNull(ReadSolidMaterial(szFile, &bOld).BaseObject());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bOld);
	ORoot()->RemoveAll();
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
	ORoot()->RemoveAll();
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
