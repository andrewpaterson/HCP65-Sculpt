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
#ifndef __SCULPT_APP_H__
#define __SCULPT_APP_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/MenuBar.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "SculptLib/SculptAutoBackup.h"
#include "SculptLib/SculptFiles.h"
#include "SculptLib/SculptGeneralPage.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptToolbar.h"


#define SCULPT_SNAPSHOT_TICKS	10	//Ticks before HCP65_SCULPT_SNAPSHOT's image is saved, so everything has been laid out and drawn.


//HCP65 Sculpt: its window (a menu bar over its page, SculptLib's CSculptPage), its commands and the input that drives it.
//main makes it, adds it to the root, runs it and removes it from the root.
//
//What it does is commands (WindowLib's CCommandSet, the window's): File's and Edit's, which the menus are made from, and
//the page's and its view's (CSculptPage::AddCommands).  Their keys can be changed in Edit, Preferences, Keymap (WindowLib's
//CKeymapPage, as the HCP65 IDE's), kept in the user's keymap file: %APPDATA%\HCP65Sculpt\Keymap.xml, or
//~/.config/HCP65Sculpt/Keymap.xml on Linux, only for the commands changed; HCP65_SCULPT_KEYMAP if it is set.  A command that
//shows a dialog is posted (CCommandSet::AddPosted), done at the window's next tick, as a dialog reads the input itself.
//
//File's commands are SculptLib's CSculptFiles: before unsaved work is lost at New, Open, a recent file, Exit and the
//window's close button it asks whether to save it, and the window's title names the file, an asterisk first while
//there's unsaved work.
//
//Unsaved work is backed up as the window ticks (SculptLib's CSculptAutoBackup).
//
//The page's bakes are made on a thread of their own (SculptLib's CSculptQueue), so the window is drawn, and answers,
//without waiting for one: the objects' locking is on while the app runs.  The queue is stopped when the window closes.
//
//From the environment: HCP65_SCULPT_SNAPSHOT=file saves the window as a PNG there once it's been drawn, and
//HCP65_SCULPT_EXIT then closes it, which is how it's looked at on the reference screen (HCP65SculptRef).
//HCP65_SCULPT_NO_BAKER has the page bake on the window's thread: its queue isn't started.  HCP65_SCULPT_MAKERS is how
//many threads its queue makes on, in place of SCULPT_QUEUE_MAKERS.
class CSculptApp : public CObject
{
CONSTRUCTABLE(CSculptApp);
DESTRUCTABLE(CSculptApp);
protected:
	Ptr<CWindow>				mpWindow;
	Ptr<CFontColours>			mpFontColours;  //msDialogLook's dim font is one of its fonts.
	Ptr<CWindowTheme>			mpTheme;  //msDialogLook's theme.
	Ptr<CGridContainer>			mpMain;  //The menu bar over the toolbar and the page.
	Ptr<CMenuBar>				mpMenuBar;
	Ptr<CSculptToolbar>			mpToolbar;  //Under the menu bar.
	Ptr<CCommandSet>			mpCommands;  //The window's.
	CChars						mszKeymapFile;  //Where the user's keys are kept, empty for nowhere.
	CChars						mszSettingsFile;  //Where msSettings are kept, empty for nowhere.
	CChars						mszLayoutFile;  //Where the panels' layout is kept, empty for nowhere.
	SSculptSettings				msSettings;  //As they were last read or written.
	Ptr<CImageCel>				mpFolderIcon;  //The file chooser's.
	Ptr<CImageCel>				mpFileIcon;
	Ptr<CSculptFiles>			mpFiles;  //File's commands.
	Ptr<CSculptAutoBackup>		mpBackup;
	Ptr<CMenuContainer>			mpRecentMenu;  //Open Recent's: the recent files, the latest first.
	size						muiRecent;  //Open Recent's item clicked, opened at the next tick (OpenRecentPosted).
	CChars						mszTitle;  //The window's title as last set.
	Ptr<CMenuItem>				mpUndoItem;  //Edit's Undo and Redo, which say the step's name.
	Ptr<CMenuItem>				mpRedoItem;
	Ptr<CMenuItem>				mpUndoStepItem;  //And its Undo Step and Redo Step, which step through what was selected too.
	Ptr<CMenuItem>				mpRedoStepItem;
	Ptr<CSculptPage>			mpPage;
	Ptr<CSculptQueue>			mpQueue;  //Whose thread bakes for the page; NULL if the page's own, not started, does.
	SDialogLook					msDialogLook;
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	bool						mbValid;
	bool						mbInputs;  //The menu's listener and the component input are set up.
	bool						mbExit;  //File's Exit was run: the window stops at the next tick.
	int32						miSnapshotTicks;  //Ticks until the snapshot is saved, -1 once it has been or if none is asked for.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory);
	void	LoadLayout(void);
	bool	OpenFile(const char* szFilename);
	void	Class(void) override;
	void	Free(void) override;

	bool	Run(void);
	void	Tick(Ptr<CWindow> pWindow);
	void	RecentItemClicked(CMenuItem* pcItem);
	bool	ApproveClose(void);

	void	NewCommand(void);
	void	OpenCommand(void);
	void	OpenRecentPosted(void);
	void	SaveCommand(void);
	void	SaveAsCommand(void);
	void	ImportCommand(void);
	void	ExportCommand(void);
	void	ExportSceneCommand(void);
	void	ExportSelectedCommand(void);
	void	ExportMapsCommand(void);
	bool	CanExportScene(void);
	bool	CanExportSelected(void);
	bool	CanExportMaps(void);
	void	WeatherCommand(void);
	void	ExitCommand(void);
	void	PreferencesCommand(void);

protected:
	void	MakeIcons(void);
	void	MakeCommands(void);
	void	BindKeys(void);
	void	MakeMenus(void);
	void	ApplySettings(void);
	void	ShowRecentMenu(void);
	void	ShowTitle(void);
	void	ShowUndoNames(void);
	void	ShowUndoName(Ptr<CMenuItem> pItem, const char* szCommand, const char* szStep);
	bool	HasMaterial(void);
	void	AskToClose(void);
	void	Snapshot(Ptr<CWindow> pWindow);
	void	Report(const char* szMessage, const char* szFilename);
};


void	InitSculptGlobals(void);
void	KillSculptGlobals(void);
bool	RunSculptApp(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, const char* szFilename);


#endif // __SCULPT_APP_H__

