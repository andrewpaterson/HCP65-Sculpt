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
#include "BaseLib/ChunkFile.h"
#include "BaseLib/DiskFile.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/SceneFileGeneral.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "SculptPage.h"


//CSculptPage's functions for its scene, new, read and written.


//////////////////////////////////////////////////////////////////////////
//
// File's New: a scene of nothing, held by the root, as Sculpt starts.  The
// panel's Show, Samples, Relief and light are as Sculpt starts with (the
// stack's bake's, CMeshBake::Init); the views stay where they are, as Max's
// New leaves the viewports.  The history starts again, and there's no
// unsaved work.  One page an object system: the name is the scene's, so a
// new scene takes the place of the one there was, as one read does
// (CObjects::AllocateReplacingNamed): the page's pointer and the root's are
// to it then.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NewScene(void)
{
	STurntable	sView;
	bool		bView;

	bView = mpScene.IsNotNull();
	if (bView)
	{
		mpBaker->GetQueue()->DropAll();
		mpScene = Ptr<CSculptScene>(dynamic_cast<CSculptScene*>(gcObjects.AllocateReplacingNamed("CSculptScene", SCULPT_SCENE_NAME)));
		mpScene->Init();
	}
	else
	{
		mpScene = OPNMalloc<CSculptScene>(SCULPT_SCENE_NAME);
		ORoot()->Add(mpScene);
	}

	sView = GetView()->GetDraw()->GetView();
	mpScene->MakeViews(&sView);
	if (bView)
	{
		KeepViews();
	}
	ShowScene(bView);
}


//////////////////////////////////////////////////////////////////////////
//
// The scene, new or read, is shown: nothing is selected, and every object
// is drawn, once made; the scene's settings are the panel's, and its views
// shown as they are in it, with bView where they are too (a change Shift+Z
// undoes, as any other of a view's).
// The history starts again, as Blender's does, and there's no unsaved
// work.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowScene(bool bView)
{
	SetTool(NULL);  //What it's part way through making is of the scene that was,
	EndExport();  //as is what waits to be exported.
	mpCurrent = NULL;
	mpMade = NULL;
	mpBuilder->Reset(mpScene);
	mpExplorer->Changed(true);
	mpMaterialList->Changed(true);
	mbMaterialChosen = false;
	ShowMaterial(Ptr<CSculptMaterial>());  //So that a graph of the scene's own is framed.
	SetCurrent(Ptr<CSculptInstance>());  //First, so that the panel's change events find its Shape the base's.
	meShow = (ESculptShow)mpScene->miShow;
	mpPanel->SetBake(mpScene->miSamples, mpScene->mfRelief, &mpScene->msLight);
	ShowViews(bView);
	mpBaker->BakeAll(true);
	mpHistory->Clear();
	KeepGraph();
}


//////////////////////////////////////////////////////////////////////////
//
// The scene written to szFilename (with the object files' extension,
// given or not): its objects and materials as they are, and the panel's
// settings and the views, set in it now.  Nothing is copied.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Save(const char* szFilename)
{
	KeepSettings();
	if (!WriteNamedObjectFile(&mpScene, szFilename))
	{
		return false;
	}
	mpHistory->Saved();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Show, the panel's settings and the views are set in the scene, as Save
// writes them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepSettings(void)
{
	SSculptShown	sShown;

	GetShown(&sShown);
	mpScene->SetShown(&sShown);
	KeepViews();
}


//////////////////////////////////////////////////////////////////////////
//
// The scene written to szFilename as Save would, but it's no less unsaved
// than it was: a backup.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::WriteCopy(const char* szFilename)
{
	SSculptShown	sWas;
	bool			bWritten;

	mpScene->GetShown(&sWas);
	KeepSettings();
	bWritten = WriteNamedObjectFile(&mpScene, szFilename);
	mpScene->SetShown(&sWas);
	return bWritten;
}


//Show and the panel's settings now, which are the scene's once it's saved.
void CSculptPage::GetShown(SSculptShown* psDest)
{
	psDest->iShow = meShow;
	psDest->iSamples = mpPanel->GetSamples();
	psDest->fRelief = mpPanel->GetRelief();
	mpPanel->GetLight(&psDest->sLight);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's unsaved work: the history is at another step than it
// was when the scene was saved, opened or made new (so undoing back to
// that step leaves none), or Show or the panel's Samples, Relief or light
// isn't the scene's.  The views aren't work: a file keeps them, written
// whenever it's saved, but one only looked round closes unasked.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsChanged(void)
{
	SSculptShown	sShown;
	SSculptShown	sSaved;

	if (mpHistory->IsChanged())
	{
		return true;
	}
	GetShown(&sShown);
	mpScene->GetShown(&sSaved);
	return !sShown.IsSame(&sSaved);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFilename is a scene file of SupportLib's (CScene::WriteFile's).
//
//////////////////////////////////////////////////////////////////////////
static bool IsSculptSupportSceneFile(const char* szFilename)
{
	CChunkFile	cFile;
	bool		bScene;

	cFile.Init(DiskFile(szFilename));
	bScene = cFile.ReadOpen() && (cFile.GetUserID() == SCENE_FILE_ID);
	cFile.ReadClose();
	cFile.Kill();
	return bScene;
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file read, in place of the page's scene, and shown
// (ShowScene), its view too.  *peResult, if given, says what was made
// of the file; false, with nothing changed, but for a Sculpt file.
// Open reads scenes alone, as Max's does: a material's file is refused,
// as Import Material reads it, and so is a scene file of SupportLib's.
// So is a file another version of Sculpt wrote: one without a schema,
// written before files held theirs (among them those written before y
// was up), or one its schema refuses: another schema name or major
// version, or a class that isn't as it was written with.  Old files
// fail to open, and nothing in Sculpt converts them: Sculpt's evolver
// does.  A scene may have no object, and an object no material.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Open(const char* szFilename, ESculptOpen* peResult)
{
	Ptr<CSculptScene>		pScene;
	Ptr<CSculptObject>		pObject;
	CArray<CSculptInstance>	apAll;
	ESculptOpen				eResult;
	ENamedObjectFile		eKind;
	bool					bMismatched;
	size					i;

	eKind = NamedObjectFileKind(szFilename);
	eResult = SOP_None;
	if (IsSculptSupportSceneFile(szFilename))
	{
		eResult = SOP_Scene;  //A chunk file, which NamedObjectFileKind takes for one of objects without a schema.
	}
	else if (eKind == NOF_Plain)
	{
		eResult = SOP_Old;
	}
	else if (eKind == NOF_Described)
	{
		pScene = Ptr<CSculptScene>(dynamic_cast<CSculptScene*>(ReadNamedObjectFile(szFilename, SCULPT_SCENE_NAME, &bMismatched)));
		if (bMismatched)
		{
			eResult = SOP_Old;
		}
		else if (pScene.IsNotNull())
		{
			eResult = SOP_Opened;
		}
		else if (ReadSolidMaterial(szFilename).IsNotNull())
		{
			eResult = SOP_Material;
		}
	}
	if (peResult != NULL)
	{
		*peResult = eResult;
	}
	if (eResult != SOP_Opened)
	{
		return false;
	}

	mpBaker->GetQueue()->DropAll();  //The jobs are of the scene that was.
	mpScene = pScene;  //It is already: what was read took the place of the page's scene.
	apAll.Init();
	mpScene->GetAll(&apAll);
	for (i = 0; i < apAll.NumElements(); i++)
	{
		pObject = apAll.Get(i)->mpObject;
		if (pObject.IsNotNull() && pObject->mpBase.IsNull())
		{
			pObject->mpBase = OPMalloc<CSculptPrimitiveBase>(SP_Sphere);
		}
		if (pObject.IsNotNull() && pObject->mpModifiers.IsNull())
		{
			pObject->mpModifiers = OPMalloc<CSculptModifiers>();
		}
	}
	apAll.Kill();
	ShowScene(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Import Material: the material of a material's file
// (WriteSolidMaterial's, as Export Material writes) is added to the
// scene's, its nodes arranged, named for the file, and chosen.  A step that
// is undone, so nothing is asked about unsaved work.  False, with nothing
// changed, if the file isn't a material's, or another version of Sculpt
// wrote it, which *pbOld says (ReadSolidMaterial).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ImportMaterial(const char* szFilename, bool* pbOld)
{
	Ptr<CSolidTexture>	pSurface;
	Ptr<CSculptGraph>	pGraph;
	CFileUtil			cFileUtil;
	CChars				szName;
	CChars				szNew;
	float32				fDisplacement;

	pSurface = ReadSolidMaterial(szFilename, pbOld, &fDisplacement);
	if (pSurface.IsNull())
	{
		return false;
	}
	pGraph = OPMalloc<CSculptGraph>(pSurface);
	pGraph->GetOutput()->mfDisplacement = fDisplacement;
	szName.Init(FindPathFileName(szFilename));
	cFileUtil.RemoveExtension(&szName);
	if (mpScene->GetMaterialNamed(szName.Text()).IsNotNull())
	{
		mpScene->NewMaterialNameLike(szName.Text(), &szNew);
		szName.Set(szNew.Text());
		szNew.Kill();
	}
	ChooseMaterial(AddMaterial(szName.Text(), pGraph, "Import Material"));
	szName.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The material shown alone, as another program reads it, with its
// displacement.  False if it isn't written, or there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ExportMaterial(const char* szFilename)
{
	if (mpNodes->GetGraph().IsNull())
	{
		return false;
	}
	return WriteSolidMaterial(mpNodes->GetGraph()->GetSurface(), szFilename, mpNodes->GetDisplacement());
}

