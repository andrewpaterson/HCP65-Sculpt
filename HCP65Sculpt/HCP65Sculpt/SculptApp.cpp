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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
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
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptKeys.h"
#include "SculptTick.h"
#include "SculptApp.h"
#include "BaseLib/ThreadRole.h"


THREAD_NAME(SculptJobs);	//The threads a page's bake shares its rows among, gcSculptJobs.


#define SCULPT_SNAPSHOT_VARIABLE	"HCP65_SCULPT_SNAPSHOT"
#define SCULPT_EXIT_VARIABLE		"HCP65_SCULPT_EXIT"
#define SCULPT_NO_BAKER_VARIABLE	"HCP65_SCULPT_NO_BAKER"
#define SCULPT_MAKERS_VARIABLE		"HCP65_SCULPT_MAKERS"	//How many threads make the jobs, in place of SCULPT_QUEUE_MAKERS.


//The threads a page's bake shares its rows among, one for each the hardware runs at once.  They never touch an
//object's count: the thread that bakes (the queue's, or the window's) holds everything they read, and waits for them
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
	msSettings.Init();
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	muiRecent = 0;
	mszTitle.Init();
	GetSculptKeymapFile(&mszKeymapFile);
	GetSculptSettingsFile(&mszSettingsFile);
	GetSculptLayoutFile(&mszLayoutFile);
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
	Ptr<CFont>				pTurned;
	Ptr<CClearCanvasDraw>	pBackground;
	CChars					szRecentFile;
	size					uiMakers;

	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("HCP65 Sculpt", pcNativeFactory, OTMalloc<CSculptTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetPartialRedraw(true);

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont("Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));
		msDialogLook.Init(&mpTheme, &mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)));

		pTurned = ReadTrueTypeFont("Resources/InterVariable.ttf", "Inter 13px Turned", 13.0f, mpWindow->GetColourOrder(), FT_Clockwise);
		if (pTurned.IsNotNull())
		{
			pTurned = OTMalloc<CFontColours>(pTurned)->GetFont(mpTheme->GetColour(TC_Text));
		}
		mpPage = OTMalloc<CSculptPage>(mpWindow, &msDialogLook, mpFontColours, true, pTurned);
		ReadSculptSettings(mszSettingsFile.Text(), &msSettings);
		mpPage->GetHistory()->SetLimit(msSettings.uiUndoLevels);
		mpPage->SetJobs(&gcSculptJobs);
		if ((getenv(SCULPT_NO_BAKER_VARIABLE) == NULL) && ObjectsLocking(true))
		{
			mpQueue = OTMalloc<CSculptQueue>(&gcSculptJobs);
			uiMakers = SCULPT_QUEUE_MAKERS;
			if ((getenv(SCULPT_MAKERS_VARIABLE) != NULL) && (atoi(getenv(SCULPT_MAKERS_VARIABLE)) > 0))
			{
				uiMakers = (size)atoi(getenv(SCULPT_MAKERS_VARIABLE));
			}
			if (mpQueue->Start(uiMakers))
			{
				mpPage->SetQueue(mpQueue);
			}
		}
		MakeIcons();
		GetSculptRecentFile(&szRecentFile);
		mpFiles = OTMalloc<CSculptFiles>(mpWindow, &msDialogLook, mpFolderIcon, mpFileIcon, mpPage, szRecentFile.Text());
		szRecentFile.Kill();
		MakeCommands();
		MakeMenus();
		ShowRecentMenu();
		mpWindow->SetCloseApprover(this, &CSculptApp::ApproveClose);  //The close button asks before unsaved work is lost.
		mpMain = OTMalloc<CGridContainer>(mpWindow);
		mpMain->AddComponent(mpMenuBar, 0, 0, 1, 1, 1, 0);
		mpMain->AddComponent(mpPage, 0, 1, 1, 1, 1, 1);
		mpMain->AddInputAction(CIC_Undo, &mpPage, &CSculptPage::UndoCommand);  //With nothing focussed Undo's keys come to the content, not the page.
		mpMain->AddInputAction(CIC_Redo, &mpPage, &CSculptPage::RedoCommand);
		mpWindow->SetContainer(mpMain);

		mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mcComponentInput.AddGamepads();  //None of its keys are a controller's until the user gives them (Preferences).
		mpWindow->SetComponentInput(&mcComponentInput);
		BindKeys();

		mpWindow->SetWindowSize(1280, 800);
		LoadLayout();
		mpPage->GetView()->FocusView();
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The panels are where the user left them.  With no layout file, or one that
// can't be read, they're where they start, the Scene Explorer and the
// materials shown unless an older Sculpt's settings say they weren't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::LoadLayout(void)
{
	Ptr<CSculptLayout>	pLayout;

	pLayout = mpPage->GetLayout();
	if (mszLayoutFile.Empty() || !pLayout->Load(mszLayoutFile.Text()))
	{
		pLayout->Show(SPN_Explorer, msSettings.bExplorer);
		pLayout->Show(SPN_Materials, msSettings.bExplorer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file opened to start with, as File's Open would, with nothing
// asked (CSculptFiles::OpenFile).  One that can't be is logged, saying
// why, and Sculpt starts as it would with none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::OpenFile(const char* szFilename)
{
	ESculptOpen	eResult;

	eResult = mpFiles->OpenFile(szFilename);
	ShowRecentMenu();
	if (eResult != SOP_Opened)
	{
		gcLogger.Error2(__METHOD__, " Could not open [", szFilename, "].  ", CSculptFiles::GetOpenMessage(eResult), NULL);
		return false;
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

	mpCommands = OTMalloc<CCommandSet>();
	mpCommands->SetPostWindow(mpWindow);
	mpWindow->SetCommands(mpCommands);

	mpCommands->AddPosted("File.New", "New", "Control+N", Ptr<CImageCel>(), this, &CSculptApp::NewCommand);
	mpCommands->AddPosted("File.Open", "Open...", "Control+O", mpFileIcon, this, &CSculptApp::OpenCommand);
	mpCommands->AddPosted("File.Save", "Save", "Control+S", Ptr<CImageCel>(), this, &CSculptApp::SaveCommand);
	mpCommands->AddPosted("File.SaveAs", "Save As...", "Control+Shift+S", Ptr<CImageCel>(), this, &CSculptApp::SaveAsCommand);
	mpCommands->AddPosted("File.ImportMaterial", "Import Material...", NULL, Ptr<CImageCel>(), this, &CSculptApp::ImportCommand);
	pCommand = mpCommands->AddPosted("File.ExportMaterial", "Export Material...", NULL, Ptr<CImageCel>(), this, &CSculptApp::ExportCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::HasMaterial);
	pCommand = mpCommands->AddPosted("File.Export", "Export...", NULL, Ptr<CImageCel>(), this, &CSculptApp::ExportSceneCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanExportScene);
	pCommand = mpCommands->AddPosted("File.ExportSelected", "Export Selected...", NULL, Ptr<CImageCel>(), this, &CSculptApp::ExportSelectedCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanExportSelected);
	pCommand = mpCommands->AddPosted("File.ExportMaps", "Export Maps...", NULL, Ptr<CImageCel>(), this, &CSculptApp::ExportMapsCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanExportMaps);
	pCommand = mpCommands->Add("File.Weather", "Weather", NULL, Ptr<CImageCel>(), this, &CSculptApp::WeatherCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::HasMaterial);
	mpCommands->AddPosted("File.Exit", "Exit", "Control+Q", Ptr<CImageCel>(), this, &CSculptApp::ExitCommand);

	//Undo and Redo's keys give the standard commands, which the page takes (the node editor and a field their own).
	pCommand = mpCommands->Add("Edit.Undo", "Undo", "Control+Z", Ptr<CImageCel>(), this, &CSculptApp::UndoCommand);
	pCommand->SetStandardCommand(CIC_Undo);
	pCommand->SetGivesStandard(true);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanUndo);
	pCommand = mpCommands->Add("Edit.Redo", "Redo", "Control+Shift+Z", Ptr<CImageCel>(), this, &CSculptApp::RedoCommand);
	pCommand->SetStandardCommand(CIC_Redo);
	pCommand->SetGivesStandard(true);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanRedo);
	pCommand = mpCommands->Add("Edit.UndoStep", "Undo Step", "Control+Alt+Z", Ptr<CImageCel>(), this, &CSculptApp::UndoStepCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanUndoStep);
	pCommand = mpCommands->Add("Edit.RedoStep", "Redo Step", "Control+Alt+Shift+Z", Ptr<CImageCel>(), this, &CSculptApp::RedoStepCommand);
	pCommand->SetEnabledCheck(this, &CSculptApp::CanRedoStep);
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
// The menu bar along the top: File has New (an empty scene),
// Open, Open Recent, Save and Save As (a Sculpt file), Import Material
// and Export Material (the material alone, as another program reads
// it), Export and Export Selected (the scene for a game), Export Maps, Weather (the
// material shown, weathered by whatever it's on) and Exit, in Max's order; Edit has Undo and Redo, and Undo Step and Redo
// Step, each saying the step's name (ShowUndoNames), Select All, None and
// Invert, and Preferences; Materials has the
// material list's commands (CSculptMaterialList); Views, as Max's, has the view's
// commands that aren't walking's; and Add the nodes that can be added to it (the page's
// nodes make it and take its clicks).  Its items are the commands'
// (MakeCommands), but Open Recent's, New Material's and Add's.  Open
// Recent's items each call RecentItemClicked: a sub menu's item click
// event isn't called, only the first menu's (File's).
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::MakeMenus(void)
{
	Ptr<CMenuContainer>	pFileMenu;
	Ptr<CMenuContainer>	pEditMenu;
	Ptr<CMenuContainer>	pToolsMenu;
	Ptr<CMenuContainer>	pMaterialsMenu;
	Ptr<CMenuContainer>	pViewsMenu;
	Ptr<CMenuContainer>	pKindsMenu;

	mpMenuBar = OTMalloc<CMenuBar>(mpWindow, mpTheme);
	mpMenuBar->SetAlignment(CSH_Stretch, CSV_Stretch);
	pFileMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("File", pFileMenu);
	pFileMenu->AddItem(mpCommands->Find("File.New"));
	pFileMenu->AddItem(mpCommands->Find("File.Open"));
	mpRecentMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	pFileMenu->AddItem("Open Recent", NULL, mpRecentMenu);
	pFileMenu->AddItem(mpCommands->Find("File.Save"));
	pFileMenu->AddItem(mpCommands->Find("File.SaveAs"));
	pFileMenu->AddSeparator();
	pFileMenu->AddItem(mpCommands->Find("File.ImportMaterial"));
	pFileMenu->AddItem(mpCommands->Find("File.ExportMaterial"));
	pFileMenu->AddSeparator();
	pFileMenu->AddItem(mpCommands->Find("File.Export"));
	pFileMenu->AddItem(mpCommands->Find("File.ExportSelected"));
	pFileMenu->AddItem(mpCommands->Find("File.ExportMaps"));
	pFileMenu->AddSeparator();
	pFileMenu->AddItem(mpCommands->Find("File.Weather"));
	pFileMenu->AddSeparator();
	pFileMenu->AddItem(mpCommands->Find("File.Exit"));
	pEditMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("Edit", pEditMenu);
	mpUndoItem = pEditMenu->AddItem(mpCommands->Find("Edit.Undo"));
	mpRedoItem = pEditMenu->AddItem(mpCommands->Find("Edit.Redo"));
	mpUndoStepItem = pEditMenu->AddItem(mpCommands->Find("Edit.UndoStep"));
	mpRedoStepItem = pEditMenu->AddItem(mpCommands->Find("Edit.RedoStep"));
	pEditMenu->AddSeparator();
	pEditMenu->AddItem(mpCommands->Find("Edit.Delete"));
	pEditMenu->AddItem(mpCommands->Find("Edit.Clone"));
	pEditMenu->AddItem(mpCommands->Find("Edit.MakeUnique"));
	pEditMenu->AddItem(mpCommands->Find("Edit.Unlink"));
	pEditMenu->AddItem(mpCommands->Find("Edit.MakeCompound"));
	pEditMenu->AddItem(mpCommands->Find("Edit.ExtractOperand"));
	pEditMenu->AddSeparator();
	pEditMenu->AddItem(mpCommands->Find("Edit.SelectObject"));
	pEditMenu->AddItem(mpCommands->Find("Edit.Move"));
	pEditMenu->AddItem(mpCommands->Find("Edit.Rotate"));
	pEditMenu->AddItem(mpCommands->Find("Edit.Scale"));
	pEditMenu->AddSeparator();
	pEditMenu->AddItem(mpCommands->Find("Edit.SelectAll"));
	pEditMenu->AddItem(mpCommands->Find("Edit.SelectNone"));
	pEditMenu->AddItem(mpCommands->Find("Edit.SelectInvert"));
	pEditMenu->AddItem(mpCommands->Find("Edit.SelectionLock"));
	pEditMenu->AddSeparator();
	pEditMenu->AddItem(mpCommands->Find("Edit.ObjectProperties"));
	pEditMenu->AddSeparator();
	pEditMenu->AddItem(mpCommands->Find("Edit.Preferences"));
	pToolsMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("Tools", pToolsMenu);
	pToolsMenu->AddItem(mpCommands->Find("Edit.Isolate"));
	pToolsMenu->AddSeparator();
	pToolsMenu->AddItem(mpCommands->Find("Edit.Mirror"));
	pToolsMenu->AddItem(mpCommands->Find("Edit.Array"));
	pToolsMenu->AddItem(mpCommands->Find("Edit.Align"));
	pToolsMenu->AddSeparator();
	pToolsMenu->AddItem(mpCommands->Find("Edit.ResetXForm"));
	pMaterialsMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("Materials", pMaterialsMenu);
	mpPage->GetMaterialList()->AddItems(pMaterialsMenu, mpCommands);
	pViewsMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	mpMenuBar->AddMenu("Views", pViewsMenu);
	pViewsMenu->AddItem(mpCommands->Find("View.Undo"));
	pViewsMenu->AddItem(mpCommands->Find("View.Redo"));
	pViewsMenu->AddSeparator();
	pKindsMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
	CSceneViews::AddKinds(pKindsMenu, mpCommands);
	pViewsMenu->AddItem("Set Active Viewport", NULL, pKindsMenu);
	CSceneViews::AddShadings(pViewsMenu, mpCommands);
	mpPage->AddShows(pViewsMenu, mpCommands);
	pViewsMenu->AddSeparator();
	pViewsMenu->AddItem(mpCommands->Find("View.Maximise"));
	pViewsMenu->AddItem(mpCommands->Find("View.Grid"));
	pViewsMenu->AddSeparator();
	CSculptLayout::AddItems(pViewsMenu, mpCommands);
	pViewsMenu->AddSeparator();
	pViewsMenu->AddItem(mpCommands->Find("View.ZoomExtents"));
	pViewsMenu->AddItem(mpCommands->Find("View.ZoomExtentsAll"));
	pViewsMenu->AddItem(mpCommands->Find("View.Home"));
	pViewsMenu->AddItem(mpCommands->Find("View.SwitchRenderer"));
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
	U_String(mszSettingsFile);
	U_String(mszLayoutFile);
	U_Data(SSculptSettings, msSettings);
	M_Pointer(mpFolderIcon);
	M_Pointer(mpFileIcon);
	M_Pointer(mpFiles);
	M_Pointer(mpRecentMenu);
	M_Pointer(mpUndoItem);
	M_Pointer(mpRedoItem);
	M_Pointer(mpUndoStepItem);
	M_Pointer(mpRedoStepItem);
	U_Size(muiRecent);
	U_String(mszTitle);
	M_Pointer(mpPage);
	M_Pointer(mpQueue);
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
	mszTitle.Kill();
	mszLayoutFile.Kill();
	mszSettingsFile.Kill();
	mszKeymapFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Setup worked), then keeps the
// settings, stops the
// queue's thread (here, where no Free is running: CSculptQueue says why)
// and takes the menus' listeners, the close approver and the component
// input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::Run(void)
{
	size	i;

	if (mbValid)
	{
		mpWindow->Show();
		if (!KeepSettings())
		{
			gcLogger.Warning2(__METHOD__, " Settings [", mszSettingsFile.Text(), "] couldn't be written.", NULL);
		}
		if (!mszLayoutFile.Empty() && !mpPage->GetLayout()->Save(mszLayoutFile.Text()))
		{
			gcLogger.Warning2(__METHOD__, " Layout [", mszLayoutFile.Text(), "] couldn't be written.", NULL);
		}
	}

	if (mpQueue.IsNotNull())
	{
		mpQueue->Stop();
		ObjectsLocking(false);
	}

	if (mbInputs)
	{
		for (i = 0; i < mpRecentMenu->NumItems(); i++)
		{
			mpRecentMenu->GetItem(i)->GetClickEvent()->Remove(this);
		}
		mpWindow->ClearCloseApprover();
		mpWindow->CancelPosted(this);
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The window's tick: the title, Undo's and Redo's names, the snapshot,
// and Exit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Tick(Ptr<CWindow> pWindow)
{
	ShowTitle();
	ShowUndoNames();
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
// File's commands (posted), done by CSculptFiles, which asks what it
// must; the recent files may have changed after each.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::NewCommand(void) { mpFiles->New(); ShowRecentMenu(); }
void CSculptApp::OpenCommand(void) { mpFiles->Open(); ShowRecentMenu(); }
void CSculptApp::OpenRecentPosted(void) { mpFiles->OpenRecent(muiRecent); ShowRecentMenu(); }
void CSculptApp::SaveCommand(void) { mpFiles->Save(); ShowRecentMenu(); }
void CSculptApp::SaveAsCommand(void) { mpFiles->SaveAs(); ShowRecentMenu(); }
void CSculptApp::ImportCommand(void) { mpFiles->ImportMaterial(); }
void CSculptApp::ExportCommand(void) { mpFiles->ExportMaterial(); }
void CSculptApp::ExportSceneCommand(void) { mpFiles->Export(false); }
void CSculptApp::ExportSelectedCommand(void) { mpFiles->Export(true); }
void CSculptApp::ExportMapsCommand(void) { mpFiles->ExportMaps(); }
bool CSculptApp::CanExportScene(void) { return mpPage->CanExport(false); }
bool CSculptApp::CanExportSelected(void) { return mpPage->CanExport(true); }
bool CSculptApp::CanExportMaps(void) { return mpPage->CanExportMaps(); }


//////////////////////////////////////////////////////////////////////////
//
// File's Exit (posted): the window stops at the next tick, once any
// unsaved work is saved or let go.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ExitCommand(void)
{
	mbExit = mpFiles->CanClose();
	ShowRecentMenu();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's close button: it closes now with no unsaved work, else
// the question is asked at the next tick (a dialog isn't shown from the
// input that closes), which closes it unless cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::ApproveClose(void)
{
	if (!mpPage->IsChanged())
	{
		return true;
	}
	mpWindow->Post(this, &CSculptApp::AskToClose);
	return false;
}


void CSculptApp::AskToClose(void)
{
	if (mpFiles->CanClose())
	{
		mpWindow->Stop();
	}
	ShowRecentMenu();
}


//////////////////////////////////////////////////////////////////////////
//
// File's Weather, enabled as Import and Export Material are while the
// current object has a material, and Edit's Undo and Redo of the scene's
// history, each enabled while there's a step to undo or redo.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::WeatherCommand(void) { mpPage->WeatherMaterial(); }
void CSculptApp::UndoCommand(void) { mpPage->Undo(); }
void CSculptApp::RedoCommand(void) { mpPage->Redo(); }
void CSculptApp::UndoStepCommand(void) { mpPage->Undo(true); }
void CSculptApp::RedoStepCommand(void) { mpPage->Redo(true); }
bool CSculptApp::HasMaterial(void) { return mpPage->HasMaterial(); }
bool CSculptApp::CanUndo(void) { return mpPage->GetHistory()->CanUndo(); }
bool CSculptApp::CanRedo(void) { return mpPage->GetHistory()->CanRedo(); }
bool CSculptApp::CanUndoStep(void) { return mpPage->GetHistory()->CanUndo(true); }
bool CSculptApp::CanRedoStep(void) { return mpPage->GetHistory()->CanRedo(true); }


//////////////////////////////////////////////////////////////////////////
//
// Writes the settings as they are now to the user's file, if they aren't
// as it has them: the undo levels when they're changed, and the rest when
// the window closes.  False if they couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::KeepSettings(void)
{
	SSculptSettings	sNow;

	sNow.uiUndoLevels = mpPage->GetHistory()->GetLimit();
	sNow.bExplorer = msSettings.bExplorer;
	if (sNow.uiUndoLevels == msSettings.uiUndoLevels)
	{
		return true;
	}
	msSettings = sNow;
	return mszSettingsFile.Empty() || WriteSculptSettings(mszSettingsFile.Text(), &msSettings);
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Preferences (posted): General, as Max's, with Scene Undo's
// Levels, and the Keymap, as the HCP65 IDE's Settings has it.  Levels
// changed are the history's at once, and written to the user's settings
// file.  What OK keeps is bound now and written to the user's keymap
// file for next time; one that can't be written is said.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::PreferencesCommand(void)
{
	Ptr<CSettingsDialog>	pDialog;
	Ptr<CSculptGeneralPage>	pGeneral;
	Ptr<CKeymapPage>		pKeymap;
	size					uiLevels;
	bool					bOK;
	SKeymapGroup*			asGroups;
	size					uiNumGroups;

	pDialog = OTMalloc<CSettingsDialog>(mpWindow, &msDialogLook);
	pGeneral = OTMalloc<CSculptGeneralPage>(pDialog->GetDialog(), mpPage->GetHistory()->GetLimit());
	pDialog->AddPage(pGeneral);
	asGroups = GetSculptKeymapGroups(&uiNumGroups);
	pKeymap = OTMalloc<CKeymapPage>(pDialog->GetDialog(), mpCommands, &mcComponentInput, asGroups, uiNumGroups);
	pDialog->AddPage(pKeymap);
	bOK = pDialog->Show();
	uiLevels = pGeneral->GetUndoLevels();
	pGeneral = NULL;
	pKeymap = NULL;
	pDialog = NULL;

	if (bOK)
	{
		if (uiLevels != mpPage->GetHistory()->GetLimit())
		{
			mpPage->GetHistory()->SetLimit(uiLevels);
			if (!KeepSettings())
			{
				Report("The undo levels are changed, but couldn't be kept for next time.", mszSettingsFile.Text());
			}
		}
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
// Open Recent's items, one for each recent file, the latest first,
// numbered as the HCP65 IDE's recent solutions: "1 D:\...\Marble.DRG".
// With none, one that says so.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ShowRecentMenu(void)
{
	Ptr<CMenuItem>	pItem;
	CChars			szText;
	size			i;

	for (i = 0; i < mpRecentMenu->NumItems(); i++)
	{
		mpRecentMenu->GetItem(i)->GetClickEvent()->Remove(this);
	}
	mpRecentMenu->RemoveAllItems();
	if (mpFiles->NumRecent() == 0)
	{
		mpRecentMenu->AddItem("(No recent files)")->SetEnabled(false);
		return;
	}
	szText.Init();
	for (i = 0; i < mpFiles->NumRecent(); i++)
	{
		szText.Clear();
		szText.Append((uint32)(i + 1));
		szText.Append(' ');
		szText.Append(mpFiles->GetRecent(i));
		pItem = mpRecentMenu->AddItem(szText.Text());
		pItem->SetTag((int32)i);
		pItem->GetClickEvent()->Add(this, &CSculptApp::RecentItemClicked);
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's title is set to CSculptFiles::GetTitle's, if that changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ShowTitle(void)
{
	CChars	szTitle;

	mpFiles->GetTitle(&szTitle);
	if (!szTitle.Equals(mszTitle))
	{
		mszTitle.Set(szTitle.Text());
		mpWindow->SetWindowTitle(szTitle.Text());
	}
	szTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Undo and Redo say the step they'd undo or redo, as Max's do:
// "Undo Move"; "Undo" alone with none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ShowUndoNames(void)
{
	Ptr<CSculptHistory>	pHistory;

	pHistory = mpPage->GetHistory();
	ShowUndoName(mpUndoItem, "Undo", pHistory->GetUndoName());
	ShowUndoName(mpRedoItem, "Redo", pHistory->GetRedoName());
	ShowUndoName(mpUndoStepItem, "Undo Step", pHistory->GetUndoName(true));
	ShowUndoName(mpRedoStepItem, "Redo Step", pHistory->GetRedoName(true));
}


//////////////////////////////////////////////////////////////////////////
//
// The item's text: szCommand and what it would undo or redo, NULL for
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ShowUndoName(Ptr<CMenuItem> pItem, const char* szCommand, const char* szStep)
{
	CChars	szText;

	szText.Init(szCommand);
	if (szStep != NULL)
	{
		szText.Append((StringCompare(szCommand, "Undo") == 0) || (StringCompare(szCommand, "Redo") == 0) ? " " : ": ");
		szText.Append(szStep);
	}
	if (StringCompare(pItem->GetText(), szText.Text()) != 0)
	{
		pItem->SetText(szText.Text());
	}
	szText.Kill();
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
	pMessage = OTMalloc<CMessageDialog>(mpWindow, &msDialogLook, "HCP65 Sculpt", szText.Text());
	pMessage->Show();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Counts down to the snapshot, keeping the window ticking, then saves
// what the window shows, and exits if that's asked for too.  The ticks
// while the queue is still making what the page is to show don't count.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Snapshot(Ptr<CWindow> pWindow)
{
	CFileUtil		cFileUtil;
	const char*		szFilename;

	if (mpPage->IsBaking())
	{
		//What's to be seen is still being made on the queue's thread: the ticks are counted from when it's shown.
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
// One of Open Recent's files was clicked: it's opened at the next tick,
// once its menu is done with the click.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::RecentItemClicked(CMenuItem* pcItem)
{
	muiRecent = (size)pcItem->GetTag();
	mpWindow->Post(this, &CSculptApp::OpenRecentPosted);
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
	NumberInit();
	ObjectsInit();
	gcSculptJobs.Init(NumSculptBakeThreads());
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
	NumberKill();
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

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pApp = OTMalloc<CSculptApp>();
	ORoot()->Add(pApp);
	bResult = pApp->Setup(pcNativeFactory, pcNativeInput, szInputDirectory);
	if (bResult && (szFilename != NULL))
	{
		pApp->OpenFile(szFilename);
	}
	bResult = bResult && pApp->Run();
	ORoot()->Remove(pApp);
	pApp = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}

