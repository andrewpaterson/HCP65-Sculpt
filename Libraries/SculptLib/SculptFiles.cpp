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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/MessageDialog.h"
#include "SculptStartingMaterials.h"
#include "SculptFiles.h"


static const char	gszSculptNotInFilenames[] = "\\/:*?\"<>|";


//////////////////////////////////////////////////////////////////////////
//
// The recent files are read from szRecentFile, NULL or empty for none
// kept.  One that can't be read is logged, and the list starts empty.
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CImageCel> pFolderIcon, Ptr<CImageCel> pFileIcon, Ptr<CSculptPage> pPage, const char* szRecentFile)
{
	CFileUtil	cFileUtil;

	PreInit();

	mpWindow = pWindow;
	mpsLook = psLook;
	mpFolderIcon = pFolderIcon;
	mpFileIcon = pFileIcon;
	mpPage = pPage;
	mszFile.Init();
	mszExportFile.Init();
	mszSceneFile.Init();
	miExportShow = SSH_NumShows;
	mszMapsFile.Init();
	msMaps.Init();
	mbMapsLast = false;
	mpPage->GetExportEvent()->Add(this, &CSculptFiles::Exported);
	mcRecent.Init();
	mszRecentFile.Init(szRecentFile);
	if (!mszRecentFile.Empty() && cFileUtil.Exists(mszRecentFile.Text()) && !mcRecent.Read(mszRecentFile.Text()))
	{
		gcLogger.Warning2(__METHOD__, " Recent files [", mszRecentFile.Text(), "] couldn't be read.", NULL);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::Class(void)
{
	Transient();  //The UI's: never saved.
	M_Pointer(mpWindow);
	U_Pointer(mpsLook);
	M_Pointer(mpFolderIcon);
	M_Pointer(mpFileIcon);
	M_Pointer(mpPage);
	U_String(mszFile);
	U_String(mszExportFile);
	U_String(mszSceneFile);
	U_Int32(miExportShow);
	U_String(mszMapsFile);
	U_Unknown(SSculptMapsOptions, msMaps);
	U_Bool(mbMapsLast);
	U_Unknown(CRecentFiles, mcRecent);
	U_String(mszRecentFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::Free(void)
{
	if (mpPage.IsNotNull())
	{
		mpPage->GetExportEvent()->Remove(this);
	}
	mszRecentFile.Kill();
	mcRecent.Kill();
	mszSceneFile.Kill();
	mszExportFile.Kill();
	mszMapsFile.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// File's New: an empty scene (CSculptPage::NewScene), with no file, once
// any unsaved work is saved or let go.  False if that was cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::New(void)
{
	if (!CanLoseWork())
	{
		return false;
	}
	mpPage->NewScene();
	mszFile.Clear();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Open: once any unsaved work is saved or let go, as Max asks
// before its file dialog, asks for a Sculpt file and opens it.  One that
// can't be opened says why.  False if nothing was opened.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::Open(void)
{
	CChars		szChosen;
	ESculptOpen	eResult;

	if (!CanLoseWork())
	{
		return false;
	}
	szChosen.Init();
	eResult = SOP_None;
	if (ChooseFile("Open", false, mszFile.Text(), &szChosen))
	{
		eResult = OpenFile(szChosen.Text());
		if (eResult != SOP_Opened)
		{
			Report(GetOpenMessage(eResult), szChosen.Text());
		}
	}
	szChosen.Kill();
	return eResult == SOP_Opened;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Open Recent: the recent file uiIndex (0 the latest) is opened
// as Open opens, once any unsaved work is saved or let go.  One that
// isn't there any more says so and leaves the list.  False if nothing
// was opened.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::OpenRecent(size uiIndex)
{
	CFileUtil	cFileUtil;
	CChars		szFilename;
	ESculptOpen	eResult;

	if ((uiIndex >= mcRecent.NumFiles()) || !CanLoseWork())
	{
		return false;
	}
	szFilename.Init(mcRecent.GetFile(uiIndex));
	if (!cFileUtil.Exists(szFilename.Text()))
	{
		mcRecent.Remove(szFilename.Text());
		if (!mszRecentFile.Empty())
		{
			mcRecent.Write(mszRecentFile.Text());
		}
		Report("It isn't there any more.", szFilename.Text());
		szFilename.Kill();
		return false;
	}
	eResult = OpenFile(szFilename.Text());
	if (eResult != SOP_Opened)
	{
		Report(GetOpenMessage(eResult), szFilename.Text());
	}
	szFilename.Kill();
	return eResult == SOP_Opened;
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file opened (CSculptPage::Open), with nothing asked: it's the
// file Save saves to, and the latest recent file.  What was made of it.
//
//////////////////////////////////////////////////////////////////////////
ESculptOpen CSculptFiles::OpenFile(const char* szFilename)
{
	ESculptOpen	eResult;

	mpPage->Open(szFilename, &eResult);
	if (eResult == SOP_Opened)
	{
		mszFile.Set(szFilename);
		KeepRecent(szFilename);
	}
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Save: to the file last opened or saved to, or as Save As if
// there's none.  False if it wasn't saved.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::Save(void)
{
	if (mszFile.Empty())
	{
		return SaveAs();
	}
	if (!mpPage->Save(mszFile.Text()))
	{
		Report("Couldn't save.", mszFile.Text());
		return false;
	}
	KeepRecent(mszFile.Text());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Save As: asks for a file and saves to it, which is then the
// file Save saves to.  It starts at the Sculpt file, or else in the
// folder of the material imported or exported, never at that material's
// file: as untitled.DRG, as Blender calls a file not yet saved.  False
// if it wasn't saved.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::SaveAs(void)
{
	CChars		szChosen;
	CChars		szStart;
	CChars		szName;
	CFileUtil	cFileUtil;
	bool		bSaved;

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
	bSaved = false;
	if (ChooseFile("Save As", true, szStart.Text(), &szChosen))
	{
		bSaved = mpPage->Save(szChosen.Text());
		if (bSaved)
		{
			mszFile.Set(szChosen.Text());
			KeepRecent(szChosen.Text());
		}
		else
		{
			Report("Couldn't save.", szChosen.Text());
		}
	}
	szChosen.Kill();
	szStart.Kill();
	return bSaved;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Import Material: asks for a material's file and gives the
// current object's material its graph, a step that is undone
// (CSculptPage::ImportMaterial), so nothing is asked about unsaved work.
// It starts at the material last imported or exported, or beside the
// Sculpt file.  One that can't be read says why.  False if nothing was
// imported.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::ImportMaterial(void)
{
	CChars	szChosen;
	CChars	szStart;
	bool	bImported;
	bool	bOld;

	if (!mszExportFile.Empty())
	{
		szStart.Init(mszExportFile.Text());
	}
	else
	{
		SculptExportFilename(mszFile.Text(), &szStart);
	}
	szChosen.Init();
	bImported = false;
	if (ChooseFile("Import Material", false, szStart.Text(), &szChosen))
	{
		bOld = false;
		bImported = mpPage->ImportMaterial(szChosen.Text(), &bOld);
		if (bImported)
		{
			mszExportFile.Set(szChosen.Text());
		}
		else
		{
			Report(bOld ? SCULPT_OLD_FILE : "Couldn't import it: it isn't a material's file.", szChosen.Text());
		}
	}
	szChosen.Kill();
	szStart.Kill();
	return bImported;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Export Material: asks for a file and writes the material alone
// to it, as another program reads it.  It starts at the file last
// exported to or imported, or else beside the Sculpt file with a name of
// its own (SculptExportFilename), never at the Sculpt file itself.
// False if nothing was written.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::ExportMaterial(void)
{
	CChars	szChosen;
	CChars	szStart;
	bool	bWritten;

	if (!mszExportFile.Empty())
	{
		szStart.Init(mszExportFile.Text());
	}
	else
	{
		SculptExportFilename(mszFile.Text(), &szStart);
	}
	szChosen.Init();
	bWritten = false;
	if (ChooseFile("Export Material", true, szStart.Text(), &szChosen))
	{
		bWritten = mpPage->ExportMaterial(szChosen.Text());
		if (bWritten)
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
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Export, and with bSelected Export Selected: asks for a file, and
// which images it's to have, and has the page write what the objects are made into there, as soon as
// it's all made.  It starts at the file last exported to, or else beside
// the Sculpt file with a name of its own.  The Sculpt file itself is
// refused: a game's file has nothing in it to edit again.  False if
// nothing is to be written.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::Export(bool bSelected)
{
	SSculptExportOptions	sOptions;
	CChars					szChosen;
	CChars					szStart;
	const char*				szTitle;
	bool					bExports;

	if (!mpPage->CanExport(bSelected))
	{
		return false;
	}
	szTitle = bSelected ? "Export Selected" : "Export";
	if (!mszSceneFile.Empty())
	{
		szStart.Init(mszSceneFile.Text());
	}
	else
	{
		SculptExportFilename(mszFile.Text(), &szStart, SCULPT_SCENE_FILE);
	}
	szChosen.Init();
	bExports = false;
	if (ChooseExport(szTitle, szStart.Text(), &szChosen))
	{
		if (!mszFile.Empty() && (CompareFileNamesNTFS(szChosen.Text(), mszFile.Text()) == 0))
		{
			Report("That's the Sculpt file itself: export to another.", szChosen.Text());
		}
		else
		{
			sOptions.Init((miExportShow == SSH_NumShows) ? mpPage->GetPanel()->GetShow() : (ESculptShow)miExportShow, !CSculptExport::IsOBJ(szChosen.Text()));
			if (AskExport(szTitle, &sOptions))
			{
				mszSceneFile.Set(szChosen.Text());
				miExportShow = sOptions.eShow;
				mbMapsLast = false;
				bExports = mpPage->Export(szChosen.Text(), bSelected, sOptions.eShow);
			}
		}
	}
	szChosen.Kill();
	szStart.Kill();
	return bExports;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Export Maps, of the current object: asks for a name, which every
// file's starts with, and which maps and what size, and has the page write
// them.  It starts at the last name for the maps, or else the object's
// beside the Sculpt file.  A chooser asks about a file of the very name
// chosen, and none of these has that, so it's asked here.  False if nothing
// is to be written.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::ExportMaps(void)
{
	CArrayChars			aszFiles;
	SSculptMapsOptions	sOptions;
	CChars				szChosen;
	CChars				szStart;
	bool				bExports;

	if (!mpPage->CanExportMaps())
	{
		return false;
	}
	SuggestMaps(&szStart);
	szChosen.Init();
	sOptions = msMaps;
	bExports = false;
	if (ChooseMaps(szStart.Text(), &szChosen) && AskMaps(&sOptions) && sOptions.HasAny())
	{
		aszFiles.Init();
		CSculptMapsExport::FindFiles(&aszFiles, szChosen.Text(), &mpPage->GetCurrentObject()->mpBase, &sOptions);
		if ((aszFiles.NumElements() == 0) || AskReplace(&aszFiles))
		{
			mszMapsFile.Set(szChosen.Text());
			msMaps = sOptions;
			mbMapsLast = true;
			bExports = mpPage->ExportMaps(szChosen.Text(), &sOptions);
		}
		aszFiles.Kill();
	}
	szChosen.Kill();
	szStart.Kill();
	return bExports;
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's name, less what a file's can't have, in the folder
// maps were last written to, or the Sculpt file's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::SuggestMaps(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	size		i;

	pszDest->Init(mszMapsFile.Empty() ? mszFile.Text() : mszMapsFile.Text());
	if (!pszDest->Empty())
	{
		cFileUtil.RemoveLastFromPath(pszDest);
	}
	szName.Init(mpPage->GetCurrent()->mszName.Text());
	for (i = 0; gszSculptNotInFilenames[i] != '\0'; i++)
	{
		szName.Replace(gszSculptNotInFilenames[i], '_');
	}
	szName.Append("." SCULPT_MAPS_FILE);
	if (pszDest->Empty())
	{
		pszDest->Set(szName.Text());
	}
	else
	{
		cFileUtil.AppendToPath(pszDest, szName.Text());
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The page's export event.
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::Exported(CSculptPage* pcPage)
{
	if (!pcPage->WasExportWritten())
	{
		Report("Couldn't export.", mbMapsLast ? mszMapsFile.Text() : mszSceneFile.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// File's Exit and the window's close button: whether Sculpt may close,
// once any unsaved work is saved or let go.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::CanClose(void)
{
	return CanLoseWork();
}


//////////////////////////////////////////////////////////////////////////
//
// With unsaved work, asks Max's question: Save saves it (as Save As with
// no file), Don't Save lets it go, Cancel keeps it.  Whether what was
// asked for may go on: true with no unsaved work.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::CanLoseWork(void)
{
	ESculptAnswer	eAnswer;

	if (!mpPage->IsChanged())
	{
		return true;
	}
	eAnswer = AskToSave(SCULPT_ASK_TO_SAVE);
	if (eAnswer == SAN_Save)
	{
		return Save();
	}
	return eAnswer == SAN_DontSave;
}


//////////////////////////////////////////////////////////////////////////
//
// szFilename is the latest recent file, kept in the user's file.  One
// that can't be written is logged.
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::KeepRecent(const char* szFilename)
{
	CFileUtil	cFileUtil;

	mcRecent.Add(szFilename);
	if (!mszRecentFile.Empty())
	{
		cFileUtil.TouchDir(mszRecentFile.Text(), true);
		if (!mcRecent.Write(mszRecentFile.Text()))
		{
			gcLogger.Warning2(__METHOD__, " Recent files [", mszRecentFile.Text(), "] couldn't be written.", NULL);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window's title: the Sculpt file's name, without its folder,
// Untitled with none, after an asterisk while there's unsaved work.
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::GetTitle(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;

	pszDest->Init();
	if (mpPage->IsChanged())
	{
		pszDest->Append('*');
	}
	if (mszFile.Empty())
	{
		pszDest->Append(SCULPT_UNTITLED);
	}
	else
	{
		szName.Init();
		cFileUtil.GetFileName(&szName, mszFile.Text());
		pszDest->Append(szName);
		szName.Kill();
	}
	pszDest->Append(" - " SCULPT_PROGRAM_NAME);
}


//////////////////////////////////////////////////////////////////////////
//
// What Open says of a file it didn't open, as eResult says.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptFiles::GetOpenMessage(ESculptOpen eResult)
{
	switch (eResult)
	{
	case SOP_Old:
		return SCULPT_OLD_FILE;
	case SOP_Material:
		return "Couldn't open it: it's a material's file, which File's Import Material reads.";
	case SOP_Scene:
		return "Couldn't open it: it's a scene file, which Sculpt doesn't read yet.";
	case SOP_Opened:
		return "";
	default:
		return "Couldn't open it: it isn't a Sculpt file.";
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file Save saves to, empty if none, and the recent files, the
// latest first.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptFiles::GetFile(void) const { return mszFile.Text(); }
size CSculptFiles::NumRecent(void) const { return mcRecent.NumFiles(); }
const char* CSculptFiles::GetRecent(size uiIndex) { return mcRecent.GetFile(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// A file chooser, starting at szStart: the file chosen, or false if it
// was cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::ChooseFile(const char* szTitle, bool bSave, const char* szStart, CChars* pszChosen)
{
	static SFileChooserType	asTypes[] =
	{
		{ "Sculpt and Material Files (*.DRG)", "DRG" },
		{ "All Files", NULL },
	};

	return ShowChooser(szTitle, bSave, szStart, asTypes, sizeof(asTypes) / sizeof(SFileChooserType), pszChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// The first type is what szStart is, as the chooser adds the chosen
// type's extension to a name without it.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::ChooseExport(const char* szTitle, const char* szStart, CChars* pszChosen)
{
	static SFileChooserType	asTypes[] =
	{
		{ "Scene Files (*.DRG)", "DRG" },
		{ "Wavefront OBJ Files (*.OBJ)", SCULPT_EXPORT_OBJ },
		{ "Scene Files (*.DRG)", "DRG" },
	};

	return ShowChooser(szTitle, true, szStart, &asTypes[CSculptExport::IsOBJ(szStart) ? 1 : 0], 2, pszChosen);
}


bool CSculptFiles::AskExport(const char* szTitle, SSculptExportOptions* psOptions)
{
	Ptr<CSculptExportDialog>	pDialog;

	pDialog = OTMalloc<CSculptExportDialog>(mpWindow, mpsLook, szTitle, psOptions);
	if (!pDialog->Show())
	{
		return false;
	}
	pDialog->Get(psOptions);
	return true;
}


bool CSculptFiles::ChooseMaps(const char* szStart, CChars* pszChosen)
{
	static SFileChooserType	asTypes[] =
	{
		{ "PNG Images (*.PNG)", SCULPT_MAPS_FILE },
	};

	return ShowChooser("Export Maps", true, szStart, asTypes, 1, pszChosen);
}


bool CSculptFiles::AskMaps(SSculptMapsOptions* psOptions)
{
	Ptr<CSculptMapsDialog>	pDialog;

	pDialog = OTMalloc<CSculptMapsDialog>(mpWindow, mpsLook, psOptions);
	if (!pDialog->Show())
	{
		return false;
	}
	pDialog->Get(psOptions);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the maps there already are to be written over.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptFiles::AskReplace(CArrayChars* paszFiles)
{
	Ptr<CMessageDialog>	pMessage;
	CChars				szText;
	bool				bReplace;

	szText.Init("Replace what's there already?\n");
	szText.Append(paszFiles->Get(0)->Text());
	if (paszFiles->NumElements() > 1)
	{
		szText.Append("\nand ");
		szText.Append((int32)paszFiles->NumElements() - 1);
		szText.Append(" more");
	}
	pMessage = OTMalloc<CMessageDialog>(mpWindow, mpsLook, SCULPT_PROGRAM_NAME, szText.Text());
	pMessage->GetDialog()->SetOKCaption("Replace");
	pMessage->GetDialog()->AddExtraButton("Cancel");
	bReplace = pMessage->Show();
	szText.Kill();
	return bReplace;
}


bool CSculptFiles::ShowChooser(const char* szTitle, bool bSave, const char* szStart, SFileChooserType* asTypes, size uiNumTypes, CChars* pszChosen)
{
	Ptr<CFileChooser>	pChooser;
	bool				bChosen;

	pChooser = OTMalloc<CFileChooser>(mpWindow, mpsLook, szTitle, bSave, szStart, asTypes, uiNumTypes, mpFolderIcon, mpFileIcon);
	bChosen = pChooser->Show();
	if (bChosen)
	{
		pszChosen->Set(pChooser->GetChosen());
	}
	return bChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// Asks szQuestion with Save, Don't Save and Cancel.
//
//////////////////////////////////////////////////////////////////////////
ESculptAnswer CSculptFiles::AskToSave(const char* szQuestion)
{
	Ptr<CMessageDialog>	pMessage;
	CChars				szClicked;
	ESculptAnswer		eAnswer;

	pMessage = OTMalloc<CMessageDialog>(mpWindow, mpsLook, SCULPT_PROGRAM_NAME, szQuestion);
	pMessage->GetDialog()->SetOKCaption("Save");
	pMessage->GetDialog()->AddExtraButton("Don't Save");
	eAnswer = SAN_Cancel;
	if (pMessage->Show())
	{
		eAnswer = SAN_Save;
	}
	else
	{
		szClicked.Init(pMessage->GetClicked());
		if (szClicked.Equals("Don't Save"))
		{
			eAnswer = SAN_DontSave;
		}
		szClicked.Kill();
	}
	return eAnswer;
}


//////////////////////////////////////////////////////////////////////////
//
// Says what went wrong with a file, in a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptFiles::Report(const char* szMessage, const char* szFilename)
{
	Ptr<CMessageDialog>	pMessage;
	CChars				szText;

	szText.Init(szMessage);
	szText.Append("\n");
	szText.Append(szFilename);
	pMessage = OTMalloc<CMessageDialog>(mpWindow, mpsLook, SCULPT_PROGRAM_NAME, szText.Text());
	pMessage->Show();
	szText.Kill();
}

