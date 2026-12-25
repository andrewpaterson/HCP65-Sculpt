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
#include "BaseLib/Timer.h"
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
#include "WindowLib/SettingsDialog.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptKeys.h"
#include "SculptTick.h"
#include "SculptApp.h"
#include "BaseLib/ThreadRole.h"


THREAD_NAME(SculptJobs);	//The threads a page's bake shares its rows among, gcSculptJobs.


#define SCULPT_FONT_FILE			"Resources/InterVariable.ttf"
#define SCULPT_FONT_HEIGHT			13.0f
#define SCULPT_SNAPSHOT_TICKS		10	//Before its image is saved, so everything has been laid out and drawn.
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
	muiRecent = 0;
	mszTitle.Init();
	GetSculptUserFile(SUF_Keymap, &mszKeymapFile);
	GetSculptUserFile(SUF_Settings, &mszSettingsFile);
	GetSculptUserFile(SUF_Layout, &mszLayoutFile);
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
	Ptr<CClearCanvasDraw>	pBackground;

	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>(SCULPT_PROGRAM_NAME, pcNativeFactory, OTMalloc<CSculptTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetPartialRedraw(true);
	mbValid = MakeLook();
	if (mbValid)
	{
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));
		MakePage();
		StartQueue();
		MakeContent();
		mbValid = MakeInput(pcNativeInput, szInputDirectory);
		mpWindow->SetWindowSize(1280, 800);
		LoadLayout();
		mpPage->GetView()->FocusView();
	}
	return mbValid;
}


//The font, which is white and coloured as it is drawn, and the theme.
bool CSculptApp::MakeLook(void)
{
	Ptr<CFont>	pWhite;

	pWhite = ReadTrueTypeFont(SCULPT_FONT_FILE, "Inter 13px", SCULPT_FONT_HEIGHT, mpWindow->GetColourOrder());
	if (pWhite.IsNull())
	{
		return false;
	}
	mpFontColours = OTMalloc<CFontColours>(pWhite);
	mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
	msDialogLook.Init(&mpTheme, &mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)));
	return true;
}


//And what backs it up, both as the user's settings say.
void CSculptApp::MakePage(void)
{
	Ptr<CFont>	pTurned;
	CChars		szBackupFolder;

	pTurned = ReadTrueTypeFont(SCULPT_FONT_FILE, "Inter 13px Turned", SCULPT_FONT_HEIGHT, mpWindow->GetColourOrder(), FT_Clockwise);
	if (pTurned.IsNotNull())
	{
		pTurned = OTMalloc<CFontColours>(pTurned)->GetFont(mpTheme->GetColour(TC_Text));
	}
	mpPage = OTMalloc<CSculptPage>(mpWindow, &msDialogLook, mpFontColours, true, pTurned);
	mpPage->GetBaker()->GetQueue()->SetJobs(&gcSculptJobs);
	GetSculptUserFile(SUF_Backups, &szBackupFolder);
	mpBackup = OTMalloc<CSculptAutoBackup>(mpPage, szBackupFolder.Text());
	szBackupFolder.Kill();
	ReadSculptSettings(mszSettingsFile.Text(), &msSettings);
	ApplySettings();
}


void CSculptApp::StartQueue(void)
{
	const char*	szMakers;
	int			iMakers;

	if ((getenv(SCULPT_NO_BAKER_VARIABLE) != NULL) || !ObjectsLocking(true))
	{
		return;
	}
	szMakers = getenv(SCULPT_MAKERS_VARIABLE);
	iMakers = (szMakers != NULL) ? atoi(szMakers) : 0;
	mpQueue = OTMalloc<CSculptQueue>(&gcSculptJobs);
	if (mpQueue->Start((iMakers > 0) ? (size)iMakers : SCULPT_QUEUE_MAKERS))
	{
		mpPage->GetBaker()->SetQueue(mpQueue);
	}
}


//The files, the commands, and the menu bar and toolbar over the page.
void CSculptApp::MakeContent(void)
{
	CChars	szRecentFile;

	MakeIcons();
	GetSculptUserFile(SUF_Recent, &szRecentFile);
	mpFiles = OTMalloc<CSculptFiles>(mpWindow, &msDialogLook, mpFolderIcon, mpFileIcon, mpPage, szRecentFile.Text());
	mpFiles->GetRecentEvent()->Add(this, &CSculptApp::ShowRecentMenu);
	szRecentFile.Kill();
	MakeCommands();
	mpToolbar = OTMalloc<CSculptToolbar>(mpWindow, &msDialogLook, mpCommands, &mpPage);
	MakeMenus();
	ShowRecentMenu();
	mpWindow->SetCloseApprover(this, &CSculptApp::ApproveClose);  //The close button asks before unsaved work is lost.
	mpMain = OTMalloc<CGridContainer>(mpWindow);
	mpMain->AddComponent(mpMenuBar, 0, 0, 1, 1, 1, 0);
	mpMain->AddComponent(mpToolbar, 0, 1, 1, 1, 1, 0);
	mpMain->AddComponent(mpPage, 0, 2, 1, 1, 1, 1);
	mpMain->AddInputAction(CIC_Undo, &mpPage, &CSculptPage::UndoCommand);  //With nothing focussed Undo's keys come to the content, not the page.
	mpMain->AddInputAction(CIC_Redo, &mpPage, &CSculptPage::RedoCommand);
	mpWindow->SetContainer(mpMain);
}


bool CSculptApp::MakeInput(CNativeInput* pcNativeInput, const char* szInputDirectory)
{
	bool	bRead;

	mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
	bRead = mpInput->Read((char*)szInputDirectory);
	mpInput->AddNativeInput(pcNativeInput);
	mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
	mcComponentInput.Init(&mpInputSource, &mpWindow);
	mbInputs = true;
	mcComponentInput.AddKeyboards();
	mcComponentInput.AddMice();
	mcComponentInput.AddGamepads();  //None of its keys are a controller's until the user gives them (Preferences).
	mpWindow->SetComponentInput(&mcComponentInput);
	BindKeys();
	return bRead;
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

	mpFiles->AddCommands(mpCommands);
	pCommand = mpCommands->Add("File.Weather", "Weather", NULL, Ptr<CImageCel>(), &mpPage, &CSculptPage::WeatherMaterial);
	pCommand->SetEnabledCheck(&mpPage, &CSculptPage::HasMaterial);
	mpCommands->AddPosted("File.Exit", "Exit", "Control+Q", Ptr<CImageCel>(), this, &CSculptApp::AskToClose);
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
	Rebind();
}


void CSculptApp::Rebind(void)
{
	mpCommands->BindKeys(&mcComponentInput);
	mpPage->KeysChanged();
}


//The menus' items that are commands' alone, in their order: NULL is a separator.  File's are those after Open Recent,
//Edit's those after the undos, and Views' those after the panels.
static const char* const	gaszSculptFileItems[] =
{
	"File.Save", "File.SaveAs", NULL,
	"File.ImportMaterial", "File.ExportMaterial", NULL,
	"File.Export", "File.ExportSelected", "File.ExportMaps", NULL,
	"File.Weather", NULL,
	"File.Exit",
};

static const char* const	gaszSculptEditItems[] =
{
	NULL,
	"Edit.Delete", "Edit.Clone", "Edit.MakeUnique", "Edit.Unlink", "Edit.MakeCompound", "Edit.ExtractOperand", NULL,
	"Edit.SelectObject", "Edit.Move", "Edit.Rotate", "Edit.Scale", NULL,
	"Edit.SelectAll", "Edit.SelectNone", "Edit.SelectInvert", "Edit.SelectionLock", NULL,
	"Edit.ObjectProperties", NULL,
	"Edit.Preferences",
};

static const char* const	gaszSculptToolsItems[] =
{
	"Edit.Isolate", "Edit.Hide", "Edit.UnhideAll", "Edit.Freeze", "Edit.UnfreezeAll", NULL,
	"Edit.Mirror", "Edit.Array", "Edit.Align", "Edit.Scatter", NULL,
	"Edit.ResetXForm",
};

static const char* const	gaszSculptViewsItems[] =
{
	NULL,
	"View.ZoomExtents", "View.ZoomExtentsAll", "View.Home", "Walk.Start", "View.SwitchRenderer",
};


//////////////////////////////////////////////////////////////////////////
//
// The menu bar along the top, in Max's order.  Its items are the commands'
// (MakeCommands), but Open Recent's, New Material's and Add's: the page's
// nodes make Add's and take its clicks.  Edit's Undo and Redo, and Undo
// Step and Redo Step, each say the step's name (ShowUndoNames).  Open
// Recent's items each call RecentItemClicked: a sub menu's item click
// event isn't called, only the first menu's (File's).
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the menus' items, a line each.
void CSculptApp::MakeMenus(void)
{
	Ptr<CMenuContainer>	pMenu;

	mpMenuBar = OTMalloc<CMenuBar>(mpWindow, mpTheme);
	mpMenuBar->SetAlignment(CSH_Stretch, CSV_Stretch);
	pMenu = mpMenuBar->CreateMenu("File");
	pMenu->AddItem(mpCommands->Find("File.New"));
	pMenu->AddItem(mpCommands->Find("File.Open"));
	mpRecentMenu = pMenu->AddSubMenu("Open Recent");
	AddSculptMenuItems(pMenu, mpCommands, gaszSculptFileItems, sizeof(gaszSculptFileItems) / sizeof(const char*));

	pMenu = mpMenuBar->CreateMenu("Edit");
	mpUndoItem = pMenu->AddItem(mpCommands->Find("Edit.Undo"));
	mpRedoItem = pMenu->AddItem(mpCommands->Find("Edit.Redo"));
	mpUndoStepItem = pMenu->AddItem(mpCommands->Find("Edit.UndoStep"));
	mpRedoStepItem = pMenu->AddItem(mpCommands->Find("Edit.RedoStep"));
	AddSculptMenuItems(pMenu, mpCommands, gaszSculptEditItems, sizeof(gaszSculptEditItems) / sizeof(const char*));

	pMenu = mpMenuBar->CreateMenu("Tools");
	AddSculptMenuItems(pMenu, mpCommands, gaszSculptToolsItems, sizeof(gaszSculptToolsItems) / sizeof(const char*));

	pMenu = mpMenuBar->CreateMenu("Materials");
	mpPage->GetMaterialList()->AddItems(pMenu, mpCommands);

	pMenu = mpMenuBar->CreateMenu("Views");
	pMenu->AddItem(mpCommands->Find("View.Undo"));
	pMenu->AddItem(mpCommands->Find("View.Redo"));
	pMenu->AddSeparator();
	CSceneViews::AddKinds(pMenu->AddSubMenu("Set Active Viewport"), mpCommands);
	CSceneViews::AddShadings(pMenu, mpCommands);
	mpPage->AddShows(pMenu, mpCommands);
	pMenu->AddSeparator();
	pMenu->AddItem(mpCommands->Find("View.Maximise"));
	pMenu->AddItem(mpCommands->Find("View.Grid"));
	pMenu->AddSeparator();
	CSculptLayout::AddItems(pMenu, mpCommands);
	AddSculptMenuItems(pMenu, mpCommands, gaszSculptViewsItems, sizeof(gaszSculptViewsItems) / sizeof(const char*));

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
	M_Pointer(mpToolbar);
	M_Pointer(mpCommands);
	U_String(mszKeymapFile);
	U_String(mszSettingsFile);
	U_String(mszLayoutFile);
	U_Data(SSculptSettings, msSettings);
	M_Pointer(mpBackup);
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
// panels' layout, stops the queue's thread (here, where no Free is running: CSculptQueue says why)
// and takes the menus' listeners, the close approver and the component
// input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptApp::Run(void)
{
	if (mbValid)
	{
		mpWindow->Show();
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
		mpFiles->GetRecentEvent()->Remove(this);
		ClearRecentMenu();
		mpWindow->ClearCloseApprover();
		mpWindow->CancelPosted(this);
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The window's tick: the title, Undo's and Redo's names, the backup and
// the snapshot.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Tick(Ptr<CWindow> pWindow)
{
	int32	iWait;

	ShowTitle();
	ShowUndoNames();
	mpToolbar->ShowState();
	iWait = mpBackup->Tick(GetDebugTickCount());
	if (iWait >= 0)
	{
		pWindow->RequestTick((uint32)iWait);  //Even if the user has gone away.
	}
	if (miSnapshotTicks >= 0)
	{
		Snapshot(pWindow);
	}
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


//File's Exit is this too (posted).
void CSculptApp::AskToClose(void)
{
	if (mpFiles->CanLoseWork())
	{
		mpWindow->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What has them does as msSettings say.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ApplySettings(void)
{
	mpPage->GetHistory()->SetLimit(msSettings.uiUndoLevels);
	mpPage->SetGridSpacing(msSettings.fGridSpacing);
	mpBackup->SetSettings(&msSettings);
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Preferences (posted): General, with Scene Undo's Levels, the
// grid's spacing and Auto Backup, and the Keymap, as the HCP65 IDE's
// Settings has it.  Settings changed are done at once, and written to the
// user's settings file.  What OK keeps is bound now and written to the user's keymap
// file for next time; one that can't be written is said.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::PreferencesCommand(void)
{
	Ptr<CSettingsDialog>	pDialog;
	Ptr<CSculptGeneralPage>	pGeneral;
	Ptr<CKeymapPage>		pKeymap;
	SSculptSettings			sSettings;
	bool					bOK;
	SKeymapGroup*			asGroups;
	size					uiNumGroups;

	pDialog = OTMalloc<CSettingsDialog>(mpWindow, &msDialogLook);
	pGeneral = OTMalloc<CSculptGeneralPage>(pDialog->GetDialog(), &msSettings);
	pDialog->AddPage(pGeneral);
	asGroups = GetSculptKeymapGroups(&uiNumGroups);
	pKeymap = OTMalloc<CKeymapPage>(pDialog->GetDialog(), mpCommands, &mcComponentInput, asGroups, uiNumGroups);
	pDialog->AddPage(pKeymap);
	bOK = pDialog->Show();
	pGeneral->GetSettings(&sSettings);
	pGeneral = NULL;
	pKeymap = NULL;
	pDialog = NULL;

	if (bOK)
	{
		if (!sSettings.IsSame(&msSettings))
		{
			msSettings = sSettings;
			ApplySettings();
			if (!mszSettingsFile.Empty() && !WriteSculptSettings(mszSettingsFile.Text(), &msSettings))
			{
				mpFiles->Report("The settings are changed, but couldn't be kept for next time.", mszSettingsFile.Text());
			}
		}
		Rebind();
		if (!mszKeymapFile.Empty() && !mpCommands->WriteKeys(mszKeymapFile.Text()))
		{
			mpFiles->Report("The keys are changed, but couldn't be kept for next time.", mszKeymapFile.Text());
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

	ClearRecentMenu();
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


void CSculptApp::ClearRecentMenu(void)
{
	size	i;

	for (i = 0; i < mpRecentMenu->NumItems(); i++)
	{
		mpRecentMenu->GetItem(i)->GetClickEvent()->Remove(this);
	}
	mpRecentMenu->RemoveAllItems();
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
	ShowUndoName(mpUndoItem, "Undo", " ", pHistory->GetUndoName());
	ShowUndoName(mpRedoItem, "Redo", " ", pHistory->GetRedoName());
	ShowUndoName(mpUndoStepItem, "Undo Step", ": ", pHistory->GetUndoName(true));
	ShowUndoName(mpRedoStepItem, "Redo Step", ": ", pHistory->GetRedoName(true));
}


//////////////////////////////////////////////////////////////////////////
//
// The item's text: szCommand and what it would undo or redo, NULL for
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::ShowUndoName(Ptr<CMenuItem> pItem, const char* szCommand, const char* szBetween, const char* szStep)
{
	CChars	szText;

	szText.Init(szCommand);
	if (szStep != NULL)
	{
		szText.Append(szBetween);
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
// Counts down to the snapshot, keeping the window ticking, then saves
// what the window shows, and exits if that's asked for too.  The ticks
// while the queue is still making what the page is to show don't count.
//
//////////////////////////////////////////////////////////////////////////
void CSculptApp::Snapshot(Ptr<CWindow> pWindow)
{
	CFileUtil		cFileUtil;
	const char*		szFilename;

	if (mpPage->GetBuilder()->IsMaking())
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
		if (getenv(SCULPT_EXIT_VARIABLE) != NULL)
		{
			pWindow->Stop();
		}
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


void CSculptApp::OpenRecentPosted(void) { mpFiles->OpenRecent(muiRecent); }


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

	pApp = OTMallocHeldByRoot<CSculptApp>();
	bResult = pApp->Setup(pcNativeFactory, pcNativeInput, szInputDirectory);
	if (bResult && (szFilename != NULL))
	{
		pApp->OpenFile(szFilename);
	}
	bResult = pApp->Run();  //Even if it wasn't all set up: it stops the threads that were started.
	ORoot()->Remove(pApp);
	pApp = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}

