/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65Sculpt

Codaphela HCP65Sculpt is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65Sculpt is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65Sculpt.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelImageGenerator.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/KeymapPage.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/SettingsDialog.h"
#include "SculptLib/SculptDocument.h"
#include "SculptLib/SculptKeys.h"
#include "SculptLib/SculptMaterials.h"
#include "SculptTick.h"
#include "SculptApp.h"
#include "BaseLib/ThreadRole.h"


THREAD_NAME(SculptJobs);	//The threads a page's bake shares its rows among, gcSculptJobs.


#define SCULPT_SNAPSHOT_VARIABLE	"HCP65_SCULPT_SNAPSHOT"
#define SCULPT_EXIT_VARIABLE		"HCP65_SCULPT_EXIT"
#define SCULPT_NO_BAKER_VARIABLE	"HCP65_SCULPT_NO_BAKER"


//The threads a page's bake shares its rows among, one for each the hardware runs at once.  They never touch an
//object's count: the thread that bakes (the baker's, or the window's) holds everything they read, and waits for them
//(SupportLib's MeshBake.h).
THREAD_ROLE(SculptJobs);
static CWorkerThreadJobs	gcSculptJobs;


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Init(void)
{
	PreInit();

	memset(&msDialogLook, 0, sizeof(SDialogLook));
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	mszFile.Init();
	mszExportFile.Init();
	GetSculptKeymapFile(&mszKeymapFile);
	miSnapshotTicks = (getenv(SCULPT_SNAPSHOT_VARIABLE) != NULL) ? SCULPT_SNAPSHOT_TICKS : -1;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The window, its menu and its input.  The devices are described by the
// XML in szInputDirectory; pcNativeInput (the platform's keyboard and
// mouse) is added to them.  Run fails if anything here did.  Call it
// once the app is in the root, so that what is made here is built under
// the root rather than as an unrooted graph.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory)
{
	Ptr<CFont>				pWhite;
	Ptr<CClearCanvasDraw>	pBackground;

	pBackground = OMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OMalloc<CWindow>("HCP65 Sculpt", pcNativeFactory, OMalloc<CSculptTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetPartialRedraw(true);

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont(Lifetime(), "Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));
		msDialogLook.Init(&mpTheme, &mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)));

		mpPage = OMalloc<CSculptPage>(mpWindow, &msDialogLook, mpFontColours);
		mpPage->SetJobs(&gcSculptJobs);
		if ((getenv(SCULPT_NO_BAKER_VARIABLE) == NULL) && ObjectsLocking(true))
		{
			mpBaker = OMalloc<CSculptBaker>(&gcSculptJobs);
			if (mpBaker->Start())
			{
				mpPage->SetBaker(mpBaker);
			}
		}
		MakeIcons();
		MakeCommands();
		MakeMenus();
		mpMain = OMalloc<CGridContainer>(mpWindow);
		mpMain->AddComponent(mpMenuBar, 0, 0, 1, 1, 1, 0);
		mpMain->AddComponent(mpPage, 0, 1, 1, 1, 1, 1);
		mpMain->AddInputAction(CIC_Undo, &mpPage->GetNodes(), &CSculptNodes::UndoCommand);  //With nothing focussed Undo's keys come to the content, not the page.
		mpMain->AddInputAction(CIC_Redo, &mpPage->GetNodes(), &CSculptNodes::RedoCommand);
		mpWindow->SetContainer(mpMain);

		mpInput = OMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mcComponentInput.AddGamepads();  //None of its keys are a controller's until the user gives them (Preferences).
		mpWindow->SetComponentInput(&mcComponentInput);
		BindKeys();

		mpWindow->SetWindowSize(1280, 800);
		mpPage->GetView()->FocusView();
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file, or a material's, opened as File's Open would.  A
// Sculpt file is the file Save then saves to.  A material's is imported,
// as Blender imports: it's where Export Material starts, and Save asks
// for a Sculpt file, so the material another program reads isn't
// written over by one.  False if it's neither, or another version of
// Sculpt wrote it (*pbOld, CSculptPage::Open).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::OpenFile(const char* szFilename, bool* pbOld)
{
	bool	bMaterial;

	if (!mpPage->Open(szFilename, &bMaterial, pbOld))
	{
		return false;
	}
	if (bMaterial)
	{
		mszFile.Clear();
		mszExportFile.Set(szFilename);
	}
	else
	{
		mszFile.Set(szFilename);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The file chooser's icons, and Open's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::MakeIcons(void)
{
	CColourFormatHelper	cFormat;

	mpWindow->GetColourFormat(&cFormat);
	mpFolderIcon = CJewelImageGenerator::CreateFolder(mpTheme->GetColour(TC_Icon), &cFormat);
	mpFileIcon = CJewelImageGenerator::CreateFile(mpTheme->GetColour(TC_Icon), &cFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// The window's commands: File's and Edit's, with Blender's keys, and the
// page's and its view's.  Those that show a dialog are posted.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::MakeCommands(void)
{
	Ptr<CCommand>	pCommand;

	mpCommands = OMalloc<CCommandSet>();
	mpCommands->SetPostWindow(mpWindow);
	mpWindow->SetCommands(mpCommands);

	mpCommands->AddPosted("File.Open", "Open...", "Control+O", mpFileIcon, this, &CSculptApp::OpenCommand);
	mpCommands->AddPosted("File.Save", "Save", "Control+S", Ptr<CImageCel>(), this, &CSculptApp::SaveCommand);
	mpCommands->AddPosted("File.SaveAs", "Save As...", "Control+Shift+S", Ptr<CImageCel>(), this, &CSculptApp::SaveAsCommand);
	mpCommands->AddPosted("File.ExportMaterial", "Export Material...", NULL, Ptr<CImageCel>(), this, &CSculptApp::ExportCommand);
	mpCommands->Add("File.Weather", "Weather", NULL, Ptr<CImageCel>(), this, &CSculptApp::WeatherCommand);
	mpCommands->Add("File.Exit", "Exit", "Control+Q", Ptr<CImageCel>(), this, &CSculptApp::ExitCommand);

	//Undo and Redo's keys give the standard commands, which the page takes (the node editor and a field their own).
	pCommand = mpCommands->Add("Edit.Undo", "Undo", "Control+Z", Ptr<CImageCel>(), this, &CSculptApp::UndoCommand);
	pCommand->SetStandardCommand(CIC_Undo);
	pCommand->SetGivesStandard(true);
	pCommand = mpCommands->Add("Edit.Redo", "Redo", "Control+Shift+Z", Ptr<CImageCel>(), this, &CSculptApp::RedoCommand);
	pCommand->SetStandardCommand(CIC_Redo);
	pCommand->SetGivesStandard(true);
	mpCommands->AddPosted("Edit.Preferences", "Preferences...", NULL, Ptr<CImageCel>(), this, &CSculptApp::PreferencesCommand);

	mpPage->AddCommands(mpCommands);
}


//////////////////////////////////////////////////////////////////////////
//
// The commands' keys, the user's where they changed them, bound in the
// component input with the view's contexts.  A keymap file that can't be
// read is logged, and the commands keep their own keys.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::BindKeys(void)
{
	CFileUtil	cFileUtil;

	CSceneView::AddContexts(&mcComponentInput);
	if (!mszKeymapFile.Empty() && cFileUtil.Exists(mszKeymapFile.Text()))
	{
		if (!mpCommands->ReadKeys(mszKeymapFile.Text()))
		{
			gcLogger.Warning2(__METHOD__, " Keymap [", mszKeymapFile.Text(), "] couldn't be read: the default keys are used.", NULL);
		}
	}
	mpCommands->BindKeys(&mcComponentInput);
	mpPage->KeysChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The menu bar along the top: File has New (a material to start from),
// Open, Save and Save As (a Sculpt file), Export Material (the material
// alone, for another program), Weather (the material there is, weathered
// on the shape shown) and Exit; Edit has Undo and Redo of the material's
// graph, and Preferences; and Add the nodes that can be added to it (the
// page's nodes make it and take its clicks).  Its items are the commands'
// (MakeCommands), but New's and Add's.  New's items each call
// NewMenuItemClicked: a sub menu's item click event isn't called, only
// the first menu's (File's).
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::MakeMenus(void)
{
	Ptr<CMenuContainer>	pFileMenu;
	Ptr<CMenuContainer>	pEditMenu;
	size				i;

	mpMenuBar = OMalloc<CMenuBar>(mpWindow, mpTheme);
	mpMenuBar->SetAlignment(CSH_Stretch, CSV_Stretch);
	pFileMenu = OMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("File", pFileMenu);
	mpNewMenu = OMalloc<CMenuContainer>(mpWindow, mpTheme);
	for (i = 0; i < NumSculptMaterials(); i++)
	{
		mpNewMenu->AddItem(GetSculptMaterialName(i))->GetClickEvent()->Add(this, &CSculptApp::NewMenuItemClicked);
	}
	pFileMenu->AddItem("New", NULL, mpNewMenu);
	pFileMenu->AddItem(mpCommands->Find("File.Open"));
	pFileMenu->AddItem(mpCommands->Find("File.Save"));
	pFileMenu->AddItem(mpCommands->Find("File.SaveAs"));
	pFileMenu->AddItem(mpCommands->Find("File.ExportMaterial"));
	pFileMenu->AddSeparator();
	pFileMenu->AddItem(mpCommands->Find("File.Weather"));
	pFileMenu->AddSeparator();
	pFileMenu->AddItem(mpCommands->Find("File.Exit"));
	pEditMenu = OMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("Edit", pEditMenu);
	pEditMenu->AddItem(mpCommands->Find("Edit.Undo"));
	pEditMenu->AddItem(mpCommands->Find("Edit.Redo"));
	pEditMenu->AddSeparator();
	pEditMenu->AddItem(mpCommands->Find("Edit.Preferences"));
	mpMenuBar->AddMenu("Add", mpPage->GetNodes()->MakeAddMenu());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpTheme);
	M_Pointer(mpMain);
	M_Pointer(mpMenuBar);
	M_Pointer(mpCommands);
	U_String(mszKeymapFile);
	M_Pointer(mpFolderIcon);
	M_Pointer(mpFileIcon);
	M_Pointer(mpChooser);
	U_String(mszFile);
	U_String(mszExportFile);
	M_Pointer(mpNewMenu);
	M_Pointer(mpPage);
	M_Pointer(mpBaker);
	U_Data(SDialogLook, msDialogLook);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Bool(mbValid);
	U_Bool(mbInputs);
	U_Bool(mbExit);
	U_Int32(miSnapshotTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window and the input may already
// be freed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
	msDialogLook.Kill();
	mszFile.Kill();
	mszExportFile.Kill();
	mszKeymapFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Setup worked), then stops the
// baker's thread (here, where no Free is running: CSculptBaker says why)
// and takes the menu's listener and the component input out of the
// window.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::Run(void)
{
	size	i;

	if (mbValid)
	{
		mpWindow->Show();
	}

	if (mpBaker.IsNotNull())
	{
		mpBaker->Stop();
		ObjectsLocking(false);
	}

	if (mbInputs)
	{
		for (i = 0; i < NumSculptMaterials(); i++)
		{
			mpNewMenu->GetItem(i)->GetClickEvent()->Remove(this);
		}
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The window's tick: the snapshot, and Exit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Tick(Ptr<CWindow> pWindow)
{
	if (miSnapshotTicks >= 0)
	{
		Snapshot(pWindow);
	}
	if (mbExit)
	{
		pWindow->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// File's Open (posted): asks for a Sculpt file, or a material's, and
// opens it.  One that can't be read is said.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::OpenCommand(void)
{
	CChars	szChosen;
	bool	bOld;

	szChosen.Init();
	bOld = false;
	if (ChooseFile("Open", false, mszFile.Text(), &szChosen) && !OpenFile(szChosen.Text(), &bOld))
	{
		Report(bOld ? SCULPT_OLD_FILE : "Couldn't open it: it isn't a Sculpt file or a material's.", szChosen.Text());
	}
	szChosen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// File's Save (posted): to the file last opened or saved to, or as Save
// As if there's none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::SaveCommand(void)
{
	if (mszFile.Empty())
	{
		SaveAsCommand();
	}
	else if (!mpPage->Save(mszFile.Text()))
	{
		Report("Couldn't save.", mszFile.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// File's Save As (posted): asks for a file and saves to it.  It starts
// at the Sculpt file, or else in the folder of the material imported or
// exported, never at that material's file: as untitled.DRG, as Blender
// calls a file not yet saved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::SaveAsCommand(void)
{
	CChars		szChosen;
	CChars		szStart;
	CChars		szName;
	CFileUtil	cFileUtil;

	szStart.Init();
	if (!mszFile.Empty() || mszExportFile.Empty())
	{
		szStart.Append(mszFile.Text());
	}
	else
	{
		szName.Init();
		cFileUtil.SplitPath(mszExportFile.Text(), &szName, &szStart);
		szName.Kill();
		cFileUtil.AppendToPath(&szStart, SCULPT_UNTITLED_FILE);
	}
	szChosen.Init();
	if (ChooseFile("Save As", true, szStart.Text(), &szChosen))
	{
		if (mpPage->Save(szChosen.Text()))
		{
			mszFile.Set(szChosen.Text());
		}
		else
		{
			Report("Couldn't save.", szChosen.Text());
		}
	}
	szChosen.Kill();
	szStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// File's Export Material (posted): asks for a file and writes the
// material alone to it, as another program reads it.  It starts at the
// file last exported to, or else beside the Sculpt file with a name of
// its own (SculptExportFilename), never at the Sculpt file itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ExportCommand(void)
{
	CChars	szChosen;
	CChars	szStart;

	if (!mszExportFile.Empty())
	{
		szStart.Init(mszExportFile.Text());
	}
	else
	{
		SculptExportFilename(mszFile.Text(), &szStart);
	}
	szChosen.Init();
	if (ChooseFile("Export Material", true, szStart.Text(), &szChosen))
	{
		if (mpPage->ExportMaterial(szChosen.Text()))
		{
			mszExportFile.Set(szChosen.Text());
		}
		else
		{
			Report("Couldn't write the material.", szChosen.Text());
		}
	}
	szChosen.Kill();
	szStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// File's Weather, Exit (at the next tick), and Edit's Undo and Redo of
// the material's graph.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::WeatherCommand(void) { mpPage->WeatherMaterial(); }
void CSculptApp::ExitCommand(void) { mbExit = true; }
void CSculptApp::UndoCommand(void) { mpPage->GetNodes()->Undo(); }
void CSculptApp::RedoCommand(void) { mpPage->GetNodes()->Redo(); }


//////////////////////////////////////////////////////////////////////////
//
// Edit's Preferences (posted): the Keymap, as the HCP65 IDE's Settings
// has it.  What OK keeps is bound now and written to the user's keymap
// file for next time; one that can't be written is said.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::PreferencesCommand(void)
{
	Ptr<CSettingsDialog>	pDialog;
	Ptr<CKeymapPage>		pKeymap;
	bool					bOK;
	SKeymapGroup*			asGroups;
	size					uiNumGroups;

	pDialog = OMalloc<CSettingsDialog>(mpWindow, &msDialogLook);
	asGroups = GetSculptKeymapGroups(&uiNumGroups);
	pKeymap = OMalloc<CKeymapPage>(pDialog->GetDialog(), mpCommands, &mcComponentInput, asGroups, uiNumGroups);
	pDialog->AddPage(pKeymap);
	bOK = pDialog->Show();
	pKeymap = NULL;
	pDialog = NULL;

	if (bOK)
	{
		mpCommands->BindKeys(&mcComponentInput);
		mpPage->KeysChanged();
		if (!mszKeymapFile.Empty() && !mpCommands->WriteKeys(mszKeymapFile.Text()))
		{
			Report("The keys are changed, but couldn't be kept for next time.", mszKeymapFile.Text());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A file chooser, starting at szStart: the file chosen, or false if it
// was cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::ChooseFile(const char* szTitle, bool bSave, const char* szStart, CChars* pszChosen)
{
	static SFileChooserType	asTypes[] =
	{
		{ "Sculpt and Material Files (*.DRG)", "DRG" },
		{ "All Files", NULL },
	};
	bool	bChosen;

	mpChooser = OMalloc<CFileChooser>(mpWindow, &msDialogLook, szTitle, bSave, szStart, asTypes, sizeof(asTypes) / sizeof(SFileChooserType), mpFolderIcon, mpFileIcon);
	bChosen = mpChooser->Show();
	if (bChosen)
	{
		pszChosen->Set(mpChooser->GetChosen());
	}
	mpChooser = NULL;
	return bChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// Says what went wrong with a file, in a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Report(const char* szMessage, const char* szFilename)
{
	Ptr<CMessageDialog>	pMessage;
	CChars				szText;

	szText.Init(szMessage);
	szText.Append("\n");
	szText.Append(szFilename);
	pMessage = OMalloc<CMessageDialog>(mpWindow, &msDialogLook, "HCP65 Sculpt", szText.Text());
	pMessage->Show();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Counts down to the snapshot, keeping the window ticking, then saves
// what the window shows, and exits if that's asked for too.  The ticks
// while a baker is still making what the page is to show don't count.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Snapshot(Ptr<CWindow> pWindow)
{
	CFileUtil		cFileUtil;
	const char*		szFilename;

	if (mpPage->IsBaking())
	{
		//What's to be seen is still being made on the baker's thread: the ticks are counted from when it's shown.
		pWindow->RequestTick(1);
		return;
	}

	if (miSnapshotTicks > 0)
	{
		//The window would otherwise wait for input before the next tick.
		pWindow->Invalidate();
		pWindow->RequestTick(0);
	}
	else
	{
		szFilename = getenv(SCULPT_SNAPSHOT_VARIABLE);
		cFileUtil.TouchDir(szFilename, true);
		SavePNG(pWindow->GetCanvas()->ReadPixels(), (char*)szFilename);
		mbExit = mbExit || (getenv(SCULPT_EXIT_VARIABLE) != NULL);
	}
	miSnapshotTicks--;
}


//////////////////////////////////////////////////////////////////////////
//
// One of File's New's materials was clicked: it's the page's material,
// the item's place in the menu being the material's in the list.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::NewMenuItemClicked(CMenuItem* pcItem)
{
	size	i;

	for (i = 0; i < NumSculptMaterials(); i++)
	{
		if (&mpNewMenu->GetItem(i) == pcItem)
		{
			mpPage->SetMaterial(MakeSculptMaterial(LT_Persistent, i, SCULPT_MATERIAL_SEED));  //The graph's, a database object.
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What every Codaphela program sets up before it makes objects, and
// takes down after.
//
//////////////////////////////////////////////////////////////////////////
void InitSculptGlobals(void)
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
	gcSculptJobs.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillSculptGlobals(void)
{
	ObjectsFlush();
	ObjectsKill();
	gcSculptJobs.Kill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The app (its window and input) is held by the root while it runs on
// the host's window factory and input.  szInputDirectory has
// WinInputLib's XML device descriptions.  szFilename, if it isn't NULL,
// is a file to open to start with: one that can't be is logged, and
// Sculpt starts as it would with none.
//
//////////////////////////////////////////////////////////////////////////
bool RunSculptApp(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, const char* szFilename)
{
	Ptr<CSculptApp>	pApp;
	bool			bResult;
	bool			bOld;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pApp = OMalloc<CSculptApp>();
	ORoot()->Add(pApp);
	bResult = pApp->Setup(pcNativeFactory, pcNativeInput, szInputDirectory);
	bOld = false;
	if (bResult && (szFilename != NULL) && !pApp->OpenFile(szFilename, &bOld))
	{
		gcLogger.Error2(__METHOD__, " Could not open [", szFilename, "].", bOld ? "  " SCULPT_OLD_FILE : "", NULL);
	}
	bResult = bResult && pApp->Run();
	ORoot()->Remove(pApp);
	pApp = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}

