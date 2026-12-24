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
#include "SupportLib/Scene.h"
#include "SculptLib/SculptFiles.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_FILES_TEXELS	4.0f	//A unit, at the whole density: what's made doesn't matter here.
#define TEST_SCULPT_FILES_FOLDER	"Output" _FS_ "TestSculptFiles"
#define TEST_SCULPT_FILES_RECENT	TEST_SCULPT_FILES_FOLDER _FS_ "Recent.xml"


//File's commands with no screen: it chooses the file it's told to, gives the answer it's told to, and counts what was
//asked.
class CTestSculptFiles : public CSculptFiles
{
CONSTRUCTABLE(CTestSculptFiles);
DESTRUCTABLE(CTestSculptFiles);
public:
	CChars			mszChoose;  //What ChooseFile chooses, empty to cancel.
	int32			miAnswer;  //What AskToSave answers, an ESculptAnswer.
	int32			miChosen;  //How many times each was asked.
	int32			miAsked;
	int32			miReported;
	CChars			mszReported;  //The last message Report said.
	CChars			mszStart;  //Where ChooseExport was to start.
	int32			miImages;  //What AskExport answers, an ESculptShow, SSH_NumShows to cancel and -1 for what it suggests.
	int32			miSuggested;  //What it last suggested.
	bool			mbMaps;  //Whether AskMaps is answered, with the colour alone at 64.
	bool			mbReplace;  //What AskReplace answers.
	int32			miReplaced;  //How many files it was last asked about.
	int32			miMapsSize;  //What AskMaps last suggested.

	void Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CSculptPage> pPage, const char* szRecentFile)
	{
		mszChoose.Init();
		miAnswer = SAN_Cancel;
		miChosen = 0;
		miAsked = 0;
		miReported = 0;
		mszReported.Init();
		mszStart.Init();
		miImages = -1;
		miSuggested = -1;
		mbMaps = false;
		mbReplace = false;
		miReplaced = 0;
		miMapsSize = 0;
		CSculptFiles::Init(pWindow, psLook, Ptr<CImageCel>(), Ptr<CImageCel>(), pPage, szRecentFile);
	}

	void Class(void) override
	{
		CSculptFiles::Class();
		U_String(mszChoose);
		U_Int32(miAnswer);
		U_Int32(miChosen);
		U_Int32(miAsked);
		U_Int32(miReported);
		U_String(mszReported);
		U_String(mszStart);
		U_Int32(miImages);
		U_Int32(miSuggested);
		U_Bool(mbMaps);
		U_Bool(mbReplace);
		U_Int32(miReplaced);
		U_Int32(miMapsSize);
	}

	void Free(void) override
	{
		mszStart.Kill();
		mszReported.Kill();
		mszChoose.Kill();
		CSculptFiles::Free();
	}

	void Choose(const char* szFilename) { mszChoose.Set(szFilename); }
	void Answer(ESculptAnswer eAnswer) { miAnswer = eAnswer; }

protected:
	bool ChooseFile(const char* szTitle, bool bSave, const char* szStart, CChars* pszChosen) override
	{
		miChosen++;
		if (mszChoose.Empty())
		{
			return false;
		}
		pszChosen->Set(mszChoose.Text());
		return true;
	}

	bool ChooseExport(const char* szTitle, const char* szStart, CChars* pszChosen) override
	{
		mszStart.Set(szStart);
		return ChooseFile(szTitle, true, szStart, pszChosen);
	}

	bool AskExport(const char* szTitle, SSculptExportOptions* psOptions) override
	{
		miSuggested = psOptions->eShow;
		if (miImages == SSH_NumShows)
		{
			return false;
		}
		psOptions->eShow = (miImages == -1) ? psOptions->eShow : (ESculptShow)miImages;
		return true;
	}

	bool ChooseMaps(const char* szStart, CChars* pszChosen) override
	{
		mszStart.Set(szStart);
		return ChooseFile("Export Maps", true, szStart, pszChosen);
	}

	bool AskMaps(SSculptMapsOptions* psOptions) override
	{
		int32	i;

		miMapsSize = psOptions->iSize;
		psOptions->iSize = 64;
		for (i = 0; i < SMP_NumMaps; i++)
		{
			psOptions->abMaps[i] = (i == SMP_Colour);
		}
		return mbMaps;
	}

	bool AskReplace(CArrayChars* paszFiles) override
	{
		miReplaced = (int32)paszFiles->NumElements();
		return mbReplace;
	}

	ESculptAnswer AskToSave(const char* szQuestion) override
	{
		miAsked++;
		return (ESculptAnswer)miAnswer;
	}

	void Report(const char* szMessage, const char* szFilename) override
	{
		miReported++;
		mszReported.Set(szMessage);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptFilesNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// szName in the tests' folder.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptFilesName(const char* szName, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(TEST_SCULPT_FILES_FOLDER);
	cFileUtil.AppendToPath(pszDest, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szPath is the file szName, wherever it is.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptFilesIs(const char* szPath, const char* szName)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	bool		bIs;

	szFile.Init();
	cFileUtil.GetFileName(&szFile, szPath);
	bIs = szFile.Equals(szName);
	szFile.Kill();
	return bIs;
}


//////////////////////////////////////////////////////////////////////////
//
// The page's title, as the app sets it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptFilesTitle(Ptr<CTestSculptFiles> pFiles, const char* szExpected)
{
	CChars	szTitle;

	pFiles->GetTitle(&szTitle);
	AssertString(szExpected, szTitle.Text());
	szTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// New is a scene of one object, Sphere01, a sphere with the material
// chosen named for it, the panel's settings as Sculpt starts with: the
// history starts again and there's no unsaved work.  Sculpt starts with
// New's first material.  The scene there was leaves the root.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesNew(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		Ptr<CSculptScene>			pScene;
		Ptr<CSculptInstance>		pFirst;
		SDialogLook					sLook;
		SFloat32Vec3				sLight;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, (const char*)NULL);

		AssertString("Marble", GetStartingMaterialName(0));
		AssertString("Sphere01", pPage->GetCurrent()->mszName.Text());
		AssertString("Marble01", pPage->GetCurrent()->mpObject->GetMaterial()->mszName.Text());
		AssertFalse(pPage->IsChanged());
		AssertString("", pFiles->GetFile());
		TestSculptFilesTitle(pFiles, "Untitled - HCP65 Sculpt");

		//Work, and settings that aren't the start's, let go.
		SculptTestSetShape(pPage, STS_Box);
		sLight.Init(1, 0, 0);
		pPage->GetPanel()->SetBake(2, 0.5f, &sLight);
		pPage->GetPanel()->SetShow(SSH_Height);
		AssertTrue(pPage->IsChanged());
		TestSculptFilesTitle(pFiles, "*Untitled - HCP65 Sculpt");
		pScene = pPage->GetScene();
		pFirst = pPage->GetCurrent();
		pFiles->Answer(SAN_DontSave);
		AssertTrue(pFiles->New());
		AssertInt(1, pFiles->miAsked);
		AssertInt(0, pFiles->miChosen);
		AssertTrue(pPage->GetCurrent() != pFirst);
		AssertFalse(pPage->GetScene()->mpObjects->Contains(pFirst));
		AssertTrue(pPage->GetScene() == pScene);  //The new scene took the old one's place, and the name's.
		AssertTrue(ORoot()->GetAll()->Contains(pScene));
		AssertString(SCULPT_SCENE_NAME, pPage->GetScene()->GetName());
		pScene = NULL;
		pFirst = NULL;
		AssertSize(0, pPage->GetScene()->NumObjects());
		AssertSize(0, pPage->GetScene()->NumMaterials());
		AssertSize(0, pPage->GetBuilder()->NumPlaced());
		AssertTrue(pPage->GetCurrent().IsNull());
		AssertTrue(pPage->GetMaterial().IsNull());
		AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
		AssertInt(SSH_Baked, pPage->GetPanel()->GetShow());
		AssertInt(MESH_BAKE_SAMPLES, pPage->GetPanel()->GetSamples());
		AssertFloat(1.0f, pPage->GetPanel()->GetRelief(), 6);
		AssertFalse(pPage->GetHistory()->CanUndo());
		AssertFalse(pPage->IsChanged());
		TestSculptFilesTitle(pFiles, "Untitled - HCP65 Sculpt");

		//No unsaved work: nothing is asked.
		SculptTestAddSphere(pPage, 0);
		AssertSize(1, pPage->GetBuilder()->NumPlaced());
		AssertTrue(pFiles->New());
		AssertInt(1, pFiles->miAsked);
		AssertSize(0, pPage->GetBuilder()->NumPlaced());

		pFiles = NULL;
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
// Unsaved work is a step since the scene was saved, opened or made new,
// undoing back to that step leaving none, or the panel's settings other
// than the scene's.  The view isn't work.  The title has an asterisk
// while there's unsaved work, and names the file once there is one.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesChanged(void)
{
	CFileUtil	cFileUtil;
	CChars		szFile;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER));
	TestSculptFilesName("Changed.DRG", &szFile);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		SDialogLook					sLook;
		SFloat32Vec3				sLight;
		STurntable					sView;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, (const char*)NULL);

		//A step, undone and redone.
		AssertFalse(pPage->IsChanged());
		pPage->WeatherMaterial();
		AssertTrue(pPage->IsChanged());
		AssertTrue(pPage->Undo());
		AssertFalse(pPage->IsChanged());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->IsChanged());
		AssertTrue(pPage->Undo());
		AssertFalse(pPage->IsChanged());

		//The panel's settings, and back.
		pPage->GetPanel()->GetLight(&sLight);
		pPage->GetPanel()->SetBake(2, 1.0f, &sLight);
		AssertTrue(pPage->IsChanged());
		pPage->GetPanel()->SetBake(MESH_BAKE_SAMPLES, 1.0f, &sLight);
		AssertFalse(pPage->IsChanged());
		pPage->GetPanel()->SetShow(SSH_Normals);
		AssertTrue(pPage->IsChanged());
		pPage->GetPanel()->SetShow(SSH_Baked);
		AssertFalse(pPage->IsChanged());

		//The view.
		sView = pPage->GetView()->GetDraw()->GetView();
		sView.fYaw += 0.5f;
		pPage->GetView()->GetDraw()->SetView(&sView);
		AssertFalse(pPage->IsChanged());
		TestSculptFilesTitle(pFiles, "Untitled - HCP65 Sculpt");

		//Saved with no file: Save As, then to the file chosen with nothing asked.
		pPage->WeatherMaterial();
		pFiles->Choose(szFile.Text());
		AssertTrue(pFiles->Save());
		AssertInt(1, pFiles->miChosen);
		AssertFalse(pPage->IsChanged());
		AssertTrue(cFileUtil.Exists(szFile.Text()));
		TestSculptFilesTitle(pFiles, "Changed.DRG - HCP65 Sculpt");
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->IsChanged());  //The step saved was the weathered one.
		TestSculptFilesTitle(pFiles, "*Changed.DRG - HCP65 Sculpt");
		AssertTrue(pFiles->Save());
		AssertInt(1, pFiles->miChosen);
		AssertFalse(pPage->IsChanged());

		//Cancelled, Save As saves nothing.
		pPage->WeatherMaterial();
		pFiles->Choose("");
		AssertFalse(pFiles->SaveAs());
		AssertTrue(pPage->IsChanged());

		//Opened, there's none.
		AssertInt(SOP_Opened, pFiles->OpenFile(szFile.Text()));
		SculptTestSelectFirst(pPage);
		AssertFalse(pPage->IsChanged());
		AssertInt(0, pFiles->miReported);

		pFiles = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before unsaved work is lost at New, Open, a recent file and closing
// (Exit and the close button), Max's question is asked, and each answer
// does what it says: Cancel leaves everything as it was, Don't Save goes
// on, Save saves to the file (Save As with none, cancelling which
// cancels what was asked for) and goes on.  With no unsaved work nothing
// is asked.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesAsk(void)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szOther;
	CChars		szRecent;
	size		uiPlace;
	size		uiAnswer;
	size		uiMarbleNodes;
	size		uiWeatheredNodes;
	bool		bWent;
	int32		iAsked;
	int32		iChosen;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER));
	TestSculptFilesName("Asked.DRG", &szFile);
	TestSculptFilesName("Other.DRG", &szOther);
	TestSculptFilesName("AskedRecent.xml", &szRecent);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CSculptInstance>		pFirst;
		SDialogLook					sLook;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, szRecent.Text());

		uiMarbleNodes = pPage->GetNodes()->GetGraph()->NumNodes();
		pPage->WeatherMaterial();
		uiWeatheredNodes = pPage->GetNodes()->GetGraph()->NumNodes();
		AssertTrue(uiWeatheredNodes > uiMarbleNodes);
		pPage->Undo();
		pFiles->Choose(szFile.Text());
		AssertTrue(pFiles->SaveAs());  //Marble, the file each place's Save saves to and Open opens.

		for (uiPlace = 0; uiPlace < 4; uiPlace++)
		{
			for (uiAnswer = SAN_Save; uiAnswer <= SAN_Cancel; uiAnswer++)
			{
				//The file is marble, the page weathered.
				AssertInt(SOP_Opened, pFiles->OpenFile(szFile.Text()));
				SculptTestSelectFirst(pPage);
				AssertSize(uiMarbleNodes, pPage->GetNodes()->GetGraph()->NumNodes());
				pPage->WeatherMaterial();
				AssertTrue(pPage->IsChanged());
				pGraph = pPage->GetNodes()->GetGraph();
				pFirst = pPage->GetCurrent();
				iAsked = pFiles->miAsked;
				iChosen = pFiles->miChosen;
				pFiles->Answer((ESculptAnswer)uiAnswer);
				pFiles->Choose(szFile.Text());

				if (uiPlace == 0)
				{
					bWent = pFiles->New();
				}
				else if (uiPlace == 1)
				{
					bWent = pFiles->Open();
				}
				else if (uiPlace == 2)
				{
					AssertTrue(TestSculptFilesIs(pFiles->GetRecent(0), "Asked.DRG"));
					bWent = pFiles->OpenRecent(0);
				}
				else
				{
					bWent = pFiles->CanClose();
				}

				AssertInt(iAsked + 1, pFiles->miAsked);
				AssertInt(0, pFiles->miReported);
				if (uiAnswer == SAN_Cancel)
				{
					AssertFalse(bWent);
					AssertInt(iChosen, pFiles->miChosen);  //Open's chooser isn't shown.
					AssertTrue(pPage->IsChanged());
					AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
					AssertTrue(pPage->GetCurrent() == pFirst);
					pFirst = NULL;
					SculptTestNewScene(pPage, 0);
					pFiles->Choose(szFile.Text());
					AssertTrue(pFiles->SaveAs());
					continue;
				}
				AssertTrue(bWent);
				if (uiPlace == 0)
				{
					AssertTrue(pPage->GetCurrent() != pFirst);
					AssertFalse(pPage->IsChanged());
				}
				else if (uiPlace < 3)
				{
					SculptTestSelectFirst(pPage);

					//The file opened is weathered if the answer saved it.
					AssertSize((uiAnswer == SAN_Save) ? uiWeatheredNodes : uiMarbleNodes, pPage->GetNodes()->GetGraph()->NumNodes());
					AssertFalse(pPage->IsChanged());
				}
				else
				{
					AssertTrue(pPage->GetCurrent() == pFirst);
					AssertTrue(pPage->IsChanged() == (uiAnswer == SAN_DontSave));
				}
				AssertInt(iChosen + ((uiPlace == 1) ? 1 : 0), pFiles->miChosen);  //Save had the file: no Save As.
				pFirst = NULL;

				//The file is marble again, and the latest recent file.
				SculptTestNewScene(pPage, 0);
				pFiles->Choose(szFile.Text());
				AssertTrue(pFiles->SaveAs());
			}
		}

		//No unsaved work: nothing is asked anywhere.
		AssertInt(SOP_Opened, pFiles->OpenFile(szFile.Text()));
		SculptTestSelectFirst(pPage);
		iAsked = pFiles->miAsked;
		AssertTrue(pFiles->New());
		AssertTrue(pFiles->Open());
		AssertTrue(pFiles->OpenRecent(0));
		AssertTrue(pFiles->CanClose());
		AssertInt(iAsked, pFiles->miAsked);

		//Save with no file is Save As: cancelled, it cancels New; chosen, New goes on.
		AssertTrue(pFiles->New());
		SculptTestAddSphere(pPage, 0);
		pPage->WeatherMaterial();
		pFirst = pPage->GetCurrent();
		pFiles->Answer(SAN_Save);
		pFiles->Choose("");
		AssertFalse(pFiles->New());
		AssertTrue(pPage->GetCurrent() == pFirst);
		AssertTrue(pPage->IsChanged());
		AssertFalse(cFileUtil.Exists(szOther.Text()));
		pFiles->Choose(szOther.Text());
		AssertTrue(pFiles->New());
		AssertTrue(pPage->GetCurrent() != pFirst);
		pFirst = NULL;
		AssertTrue(cFileUtil.Exists(szOther.Text()));
		AssertString("", pFiles->GetFile());
		AssertSize(0, pPage->GetScene()->NumObjects());

		pGraph = NULL;
		pFiles = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szRecent.Kill();
	szOther.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Open reads Sculpt files alone: a material's file, a scene file of
// SupportLib's and a file that isn't there are each refused with their
// message, and nothing changes.  Import Material gives the material a
// material's file's graph, a step undone, asking nothing about unsaved
// work; a Sculpt file it refuses.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesOpen(void)
{
	CFileUtil	cFileUtil;
	CChars		szSculpt;
	CChars		szMaterial;
	CChars		szScene;
	CChars		szNothing;
	size		uiWoodNodes;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER));
	TestSculptFilesName("Sculpt.DRG", &szSculpt);
	TestSculptFilesName("Wood.DRG", &szMaterial);
	TestSculptFilesName("Scene.DRG", &szScene);
	TestSculptFilesName("Nothing.DRG", &szNothing);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CScene>					pScene;
		SDialogLook					sLook;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, (const char*)NULL);

		SculptTestNewScene(pPage, 1);
		uiWoodNodes = pPage->GetNodes()->GetGraph()->NumNodes();
		pFiles->Choose(szMaterial.Text());
		AssertTrue(pFiles->ExportMaterial());
		SculptTestNewScene(pPage, 0);
		pFiles->Choose(szSculpt.Text());
		AssertTrue(pFiles->SaveAs());
		pScene = OTMalloc<CScene>();
		AssertTrue(pScene->WriteFile(szScene.Text()));
		pScene = NULL;
		pGraph = pPage->GetNodes()->GetGraph();

		pFiles->Choose(szMaterial.Text());
		AssertFalse(pFiles->Open());
		AssertInt(1, pFiles->miReported);
		AssertString("Couldn't open it: it's a material's file, which File's Import Material reads.", pFiles->mszReported.Text());
		pFiles->Choose(szScene.Text());
		AssertFalse(pFiles->Open());
		AssertInt(2, pFiles->miReported);
		AssertString("Couldn't open it: it's a scene file, which Sculpt doesn't read yet.", pFiles->mszReported.Text());
		pFiles->Choose(szNothing.Text());
		AssertFalse(pFiles->Open());
		AssertInt(3, pFiles->miReported);
		AssertString("Couldn't open it: it isn't a Sculpt file.", pFiles->mszReported.Text());
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertTrue(TestSculptFilesIs(pFiles->GetFile(), "Sculpt.DRG"));
		AssertString(SCULPT_OLD_FILE, CSculptFiles::GetOpenMessage(SOP_Old));

		//Imported, with unsaved work: nothing asked, and undone.
		pPage->WeatherMaterial();
		pGraph = pPage->GetNodes()->GetGraph();
		pFiles->Choose(szMaterial.Text());
		AssertTrue(pFiles->ImportMaterial());
		AssertInt(0, pFiles->miAsked);
		AssertSize(uiWoodNodes, pPage->GetNodes()->GetGraph()->NumNodes());
		AssertTrue(pPage->GetMaterial()->mpGraph == pPage->GetNodes()->GetGraph());
		AssertTrue(pPage->GetMaterial() != pPage->GetCurrentMaterial());
		AssertTrue(pPage->IsChanged());
		AssertTrue(pPage->Undo());
		AssertSize(pGraph->NumNodes(), pPage->GetNodes()->GetGraph()->NumNodes());
		AssertTrue(pPage->GetCurrent()->mpObject->GetMaterial()->mpGraph == pPage->GetNodes()->GetGraph());

		//A Sculpt file isn't a material's.
		pGraph = pPage->GetNodes()->GetGraph();
		pFiles->Choose(szSculpt.Text());
		AssertFalse(pFiles->ImportMaterial());
		AssertInt(4, pFiles->miReported);
		AssertString("Couldn't import it: it isn't a material's file.", pFiles->mszReported.Text());
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);

		pGraph = NULL;
		pFiles = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	szNothing.Kill();
	szScene.Kill();
	szMaterial.Kill();
	szSculpt.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The recent files are the ten opened or saved last, the latest first,
// each once; they're kept between runs; one no longer there says so when
// it's chosen, and leaves the list.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesRecent(void)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szName;
	size		i;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		Ptr<CTestSculptFiles>		pAgain;
		SDialogLook					sLook;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, TEST_SCULPT_FILES_RECENT);
		AssertSize(0, pFiles->NumRecent());

		//Twelve saved: the last ten, the latest first.
		for (i = 0; i < 12; i++)
		{
			szName.Init("F");
			szName.Append((int32)i);
			szName.Append(".DRG");
			TestSculptFilesName(szName.Text(), &szFile);
			pFiles->Choose(szFile.Text());
			AssertTrue(pFiles->SaveAs());
			szFile.Kill();
			szName.Kill();
		}
		AssertSize(10, pFiles->NumRecent());
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(0), "F11.DRG"));
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(9), "F2.DRG"));

		//One opened again goes first, not twice.
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(6), "F5.DRG"));
		AssertTrue(pFiles->OpenRecent(6));
		AssertSize(10, pFiles->NumRecent());
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(0), "F5.DRG"));
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(1), "F11.DRG"));
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(6), "F6.DRG"));
		AssertTrue(TestSculptFilesIs(pFiles->GetFile(), "F5.DRG"));

		//Kept between runs.
		pAgain = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, TEST_SCULPT_FILES_RECENT);
		AssertSize(10, pAgain->NumRecent());
		for (i = 0; i < 10; i++)
		{
			AssertString(pFiles->GetRecent(i), pAgain->GetRecent(i));
		}
		pAgain = NULL;

		//One no longer there.
		TestSculptFilesName("F11.DRG", &szFile);
		AssertTrue(cFileUtil.Delete(szFile.Text()));
		szFile.Kill();
		AssertFalse(pFiles->OpenRecent(1));
		AssertInt(1, pFiles->miReported);
		AssertString("It isn't there any more.", pFiles->mszReported.Text());
		AssertSize(9, pFiles->NumRecent());
		AssertTrue(TestSculptFilesIs(pFiles->GetRecent(1), "F10.DRG"));
		AssertTrue(TestSculptFilesIs(pFiles->GetFile(), "F5.DRG"));
		pAgain = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, TEST_SCULPT_FILES_RECENT);
		AssertSize(9, pAgain->NumRecent());
		pAgain = NULL;
		AssertFalse(pFiles->OpenRecent(9));

		pFiles = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
// Export starts beside the Sculpt file with a name of its own, and then
// where it last exported to.  It won't write over the Sculpt file, says
// when it couldn't write, and is asked for nothing with nothing to write.
// The images it suggests are what's shown, if a file can have them, and
// then those last chosen; cancelled there, nothing is written.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesExport(void)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szScene;
	CChars		szNowhere;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER));
	TestSculptFilesName("Work.DRG", &szFile);
	TestSculptFilesName("Work Scene.DRG", &szScene);
	TestSculptFilesName("Nowhere" _FS_ "Work.OBJ", &szNowhere);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		SDialogLook					sLook;
		filePos						uiSize;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, (const char*)NULL);

		AssertFalse(pFiles->Export(false));  //Cancelled.
		AssertString("", pFiles->mszStart.Text());
		pFiles->Choose(szFile.Text());
		AssertTrue(pFiles->SaveAs());
		uiSize = cFileUtil.Size(szFile.Text());

		AssertFalse(pFiles->Export(false));
		AssertString(szScene.Text(), pFiles->mszStart.Text());
		AssertInt(1, pFiles->miReported);
		AssertTrue(cFileUtil.Size(szFile.Text()) == uiSize);

		pFiles->Choose(szScene.Text());
		AssertInt(-1, pFiles->miSuggested);  //Refused before it's asked.
		pFiles->miImages = SSH_NumShows;
		AssertFalse(pFiles->Export(true));
		AssertInt(SSH_Baked, pFiles->miSuggested);
		AssertFalse(cFileUtil.Exists(szScene.Text()));
		pFiles->miImages = SSH_LitBumps;
		AssertTrue(pFiles->Export(true));
		AssertInt(1, pFiles->miReported);
		AssertTrue(cFileUtil.Exists(szScene.Text()));
		AssertFalse(pPage->IsChanged());
		AssertString(szFile.Text(), pFiles->GetFile());

		pFiles->miImages = -1;
		AssertTrue(pFiles->Export(true));
		AssertInt(SSH_LitBumps, pFiles->miSuggested);
		pFiles->Choose(szNowhere.Text());
		AssertTrue(pFiles->Export(false));
		AssertInt(SSH_Colour, pFiles->miSuggested);  //An OBJ has no normals.
		AssertInt(2, pFiles->miReported);
		AssertString("Couldn't export.", pFiles->mszReported.Text());
		AssertString(szScene.Text(), pFiles->mszStart.Text());

		AssertTrue(pFiles->New());
		pFiles->miChosen = 0;
		AssertFalse(pFiles->Export(false));
		AssertFalse(pFiles->Export(true));
		AssertInt(0, pFiles->miChosen);

		pFiles = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	szNowhere.Kill();
	szScene.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Export Maps starts with the object's name, less what a file's can't
// have, beside the Sculpt file, and then where maps were last written.
// Cancelled at the name or the maps, nothing is written, and the maps
// aren't remembered.  Files that are there are asked about first.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFilesMaps(void)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szStart;
	CChars		szMaps;
	CChars		szColour;
	CChars		szNowhere;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER));
	TestSculptFilesName("Work.DRG", &szFile);
	TestSculptFilesName("A_Ball_.PNG", &szStart);
	TestSculptFilesName("Maps" _FS_ "Ball.png", &szMaps);
	TestSculptFilesName("Maps" _FS_ "Ball_Colour.png", &szColour);
	TestSculptFilesName("Nowhere" _FS_ "Ball.png", &szNowhere);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTestSculptFiles>		pFiles;
		SDialogLook					sLook;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptFilesNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pPage->SetTexelsPerUnit(TEST_SCULPT_FILES_TEXELS);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pFiles = OTMalloc<CTestSculptFiles>(pWindow, &sLook, pPage, (const char*)NULL);

		pPage->GetCurrent()->mszName.Set("A:Ball?");
		AssertFalse(pFiles->ExportMaps());  //Cancelled.
		AssertString("A_Ball_.PNG", pFiles->mszStart.Text());
		AssertInt(0, pFiles->miMapsSize);
		pFiles->Choose(szFile.Text());
		AssertTrue(pFiles->SaveAs());
		AssertTrue(cFileUtil.TouchDir(TEST_SCULPT_FILES_FOLDER _FS_ "Maps"));

		pFiles->Choose(szMaps.Text());
		AssertFalse(pFiles->ExportMaps());
		AssertString(szStart.Text(), pFiles->mszStart.Text());
		AssertInt(1024, pFiles->miMapsSize);
		AssertFalse(cFileUtil.Exists(szColour.Text()));

		pFiles->mbMaps = true;
		AssertTrue(pFiles->ExportMaps());
		AssertInt(1024, pFiles->miMapsSize);
		AssertInt(0, pFiles->miReplaced);
		AssertInt(0, pFiles->miReported);
		AssertTrue(cFileUtil.Exists(szColour.Text()));
		AssertFalse(pPage->IsChanged());

		AssertFalse(pFiles->ExportMaps());
		AssertInt(64, pFiles->miMapsSize);
		AssertInt(1, pFiles->miReplaced);
		szStart.Kill();
		TestSculptFilesName("Maps" _FS_ "A_Ball_.PNG", &szStart);
		AssertString(szStart.Text(), pFiles->mszStart.Text());
		pFiles->mbReplace = true;
		AssertTrue(pFiles->ExportMaps());
		AssertInt(0, pFiles->miReported);

		pFiles->Choose(szNowhere.Text());
		AssertTrue(pFiles->ExportMaps());
		AssertInt(1, pFiles->miReported);
		AssertString("Couldn't export.", pFiles->mszReported.Text());

		pPage->SetCurrent(Ptr<CSculptInstance>());
		pFiles->miChosen = 0;
		AssertFalse(pFiles->ExportMaps());
		AssertInt(0, pFiles->miChosen);

		pFiles = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_FILES_FOLDER));
	szNowhere.Kill();
	szColour.Kill();
	szMaps.Kill();
	szStart.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptFiles(void)
{
	BeginTests();

	TestSculptFilesNew();
	TestSculptFilesChanged();
	TestSculptFilesAsk();
	TestSculptFilesOpen();
	TestSculptFilesRecent();
	TestSculptFilesExport();
	TestSculptFilesMaps();

	TestStatistics();
}

