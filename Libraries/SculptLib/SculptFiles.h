/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SculptLib

Codaphela SculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SCULPT_FILES_H__
#define __SCULPT_FILES_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "BaseLib/RecentFiles.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/ImageCel.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/Window.h"
#include "SculptMaps.h"
#include "SculptPage.h"
#include "SculptToolDialogs.h"


#define SCULPT_PROGRAM_NAME		"HCP65 Sculpt"	//The end of the window's title, and the title of its messages.
#define SCULPT_UNTITLED			"Untitled"	//What the title calls a scene not yet saved, as Max's does.
#define SCULPT_OLD_FILE			"Couldn't open it: another version of Sculpt wrote it."
#define SCULPT_UNTITLED_FILE	"untitled.DRG"	//What Save As suggests with no Sculpt file yet.
#define SCULPT_ASK_TO_SAVE		"The scene has been modified.\nDo you want to save your changes?"	//Max's question.


#define SCULPT_SCENE_FILE		" Scene.DRG"	//What Export suggests, after the Sculpt file's name.


//An answer to the question before unsaved work is lost.
enum ESculptAnswer
{
	SAN_Save,
	SAN_DontSave,
	SAN_Cancel,
};


//File's commands (AddCommands): New, Open, Save, Save As, Import Material, Export Material, Export, Export Selected and Export Maps; and
//Open Recent's files, and whether unsaved work may be lost, as Exit and the window's close button ask.  Each asks what it must through
//ChooseFile (a file chooser), AskToSave (Save, Don't Save or Cancel) and Report (what went wrong), each a dialog over the window,
//from a tick, not from input (CWindow::ShowModal), so the commands are posted.  A test makes a class of its own that answers them.
//
//Before unsaved work is lost (CSculptPage::IsChanged), at New, Open, a recent file and closing, it asks Max's question:
//Save saves (Save As with no file, cancelling which cancels what was asked for), Don't Save goes on, Cancel leaves
//everything as it was.  The recent files are the ten opened or saved last, the latest first (BaseLib's CRecentFiles),
//kept in the user's file (GetSculptRecentFile) after every change; one no longer there says so when it's chosen and
//leaves the list.  GetTitle is the window's: the file's name, Untitled with none, an asterisk first while there's
//unsaved work.
//
//Export and Export Selected write a scene file, or an OBJ if the name chosen ends as one, once the page has made
//everything (CSculptPage::Export); one that couldn't be written says so then.  They never write over the Sculpt file.
//Which images it's written with is asked after the file (AskExport), first suggesting what the Settings tab's Show is and then
//what was last chosen.
//
//Export Maps writes the current object's materials as images (CSculptPage::ExportMaps), whose names all start with the one chosen.  Which and what
//size is asked after (AskMaps), and then, if any of them is there already, whether to replace them (AskReplace).
//Design page: Docs/sculpt/design.md
class CSculptFiles : public CObject
{
CONSTRUCTABLE(CSculptFiles);
DESTRUCTABLE(CSculptFiles);
protected:
	Ptr<CWindow>		mpWindow;  //What the dialogs are shown over.
	SDialogLook*		mpsLook;  //Not held: the app keeps it.
	Ptr<CImageCel>		mpFolderIcon;  //The file chooser's.
	Ptr<CImageCel>		mpFileIcon;
	Ptr<CSculptPage>	mpPage;
	CChars				mszFile;  //The Sculpt file last opened or saved to, empty if none has been.
	CChars				mszMaterialFile;  //The material's file last exported to or imported, empty if none has been.
	CChars				mszSceneFile;  //The file the scene was last exported to, empty if none has been.
	ESculptShow			meExportShow;  //What it was last exported with, SSH_NumShows if it hasn't been.
	CChars				mszMapsFile;  //What maps were last exported as, empty if none have been.
	SSculptMapsOptions	msMaps;  //And how.
	bool				mbMapsLast;  //The export going on, or the last there was, was of maps.
	CRecentFiles		mcRecent;
	CChars				mszRecentFile;  //Where mcRecent is kept, empty for nowhere.
	CComponentEvent<CSculptFiles>	mcRecentChanged;

public:
	void				Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CImageCel> pFolderIcon, Ptr<CImageCel> pFileIcon, Ptr<CSculptPage> pPage, const char* szRecentFile);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);

	bool				New(void);
	bool				Open(void);
	bool				OpenRecent(size uiIndex);
	ESculptOpen			OpenFile(const char* szFilename);
	bool				Save(void);
	bool				SaveAs(void);
	bool				ImportMaterial(void);
	bool				ExportMaterial(void);
	bool				ExportScene(void);
	bool				ExportSelected(void);
	bool				ExportMaps(void);
	void				Exported(CSculptPage* pcPage);
	bool				CanLoseWork(void);

	const char*			GetFile(void) const;
	void				GetTitle(CChars* pszDest);
	size				NumRecent(void) const;
	const char*			GetRecent(size uiIndex);
	CComponentEvent<CSculptFiles>*	GetRecentEvent(void);
	static const char*	GetOpenMessage(ESculptOpen eResult);
	virtual void		Report(const char* szMessage, const char* szFilename);

protected:
	virtual bool			ChooseFile(const char* szTitle, bool bSave, const char* szStart, CChars* pszChosen);
	virtual bool			ChooseExport(const char* szTitle, const char* szStart, CChars* pszChosen);
	virtual bool			AskExport(const char* szTitle, SSculptExportOptions* psOptions);
	virtual bool			ChooseMaps(const char* szStart, CChars* pszChosen);
	virtual bool			AskMaps(SSculptMapsOptions* psOptions);
	virtual bool			AskReplace(CArrayChars* paszFiles);
	virtual ESculptAnswer	AskToSave(void);

	bool				ShowChooser(const char* szTitle, bool bSave, const char* szStart, SFileChooserType* asTypes, size uiNumTypes, CChars* pszChosen);
	void				SuggestExport(CChars* pszLast, const char* szWhat, CChars* pszDest);
	void				SuggestMaps(CChars* pszDest);
	bool				OpenChosen(const char* szFilename);
	bool				SaveTo(const char* szFilename);
	bool				CanExportScene(void);
	bool				CanExportSelected(void);
	bool				Export(bool bSelected);
	void				KeepRecent(const char* szFilename);
	void				RecentChanged(void);
};


#endif // __SCULPT_FILES_H__

