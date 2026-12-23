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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ChunkFileObjectWriter.h"
#include "StandardLib/ExternalObjectSerialiser.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/PNGWriter.h"
#include "InputLib/Input.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/KeymapPage.h"
#include "WindowLib/SettingsDialog.h"
#include "WindowLib/WindowInputSource.h"
#include "ProceduralLib/SolidChannel.h"
#include "ProceduralLib/SolidFlat.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptKeys.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "SculptLib/SculptPage.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_PAGE_WIDTH	1000
#define TEST_SCULPT_PAGE_HEIGHT	700


//What the page test's tick works on.
struct STestSculptPage
{
	CSculptPage*	pcPage;  //Held by the test.
	bool			bDropped;
};


//////////////////////////////////////////////////////////////////////////
//
// The first tick is before anything's drawn; at the third a sphere is
// dropped in the middle of the view, and two ticks on it's been meshed,
// baked and drawn.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptPage*	psTest;
	SInt32Vec2			sSize;

	psTest = (STestSculptPage*)pvData;
	if (iTick == 3)
	{
		sSize = psTest->pcPage->GetView()->GetActualSize();
		psTest->bDropped = psTest->pcPage->DropSphere(sSize.x / 2, sSize.y / 2);
	}
	return iTick < 5;
}


//////////////////////////////////////////////////////////////////////////
//
// An event at x, y.
//
//////////////////////////////////////////////////////////////////////////
static SComponentInputEvent TestSculptPageEvent(int32 x, int32 y)
{
	SComponentInputEvent	sEvent;

	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = x;
	sEvent.y = y;
	return sEvent;
}


//////////////////////////////////////////////////////////////////////////
//
// pCopy is as far as pShape from each of a few points.
//
//////////////////////////////////////////////////////////////////////////
bool TestSculptPageSameShape(Ptr<CShape> pShape, Ptr<CShape> pCopy)
{
	SFloat32Vec3	asPoints[3];
	size			i;

	asPoints[0].Init(0, 0, 0);
	asPoints[1].Init(1.0f, 0.5f, -0.25f);
	asPoints[2].Init(-2.0f, 1.0f, 3.0f);
	for (i = 0; i < 3; i++)
	{
		if (pShape->Distance(&asPoints[i]) != pCopy->Distance(&asPoints[i]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The spheres are the current object's base's, persistent, as the
// history's steps sharing them are, and GetShape's.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageSpheresKept(Ptr<CSculptPage> pPage)
{
	Ptr<CSculptShapeBase>	pBase;

	pBase = pPage->GetShapeBase();
	AssertTrue(pBase == pPage->GetCurrent()->mpObject->mpBase);
	AssertTrue(pPage->GetCurrent() == pPage->GetScene()->GetObjectAt(0));
	AssertFalse(pBase->IsTransient());
	AssertFalse(pBase->mpSculpted->IsTransient());
	AssertTrue(pBase->mpSculpted == pPage->GetShape());
	AssertInt(pPage->NumSpheres(), pBase->miSpheres);
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere can't be dropped before the view's drawn (there's no plane
// of the screen yet).  Dropped in the middle it's drawn there, with the
// background at the view's corners.  With Drop Spheres chosen a click on
// the view drops another, and Clear Spheres (or its command, Shape.Clear)
// takes them away.  The page's material is marble, its graph
// in the node editor under the view, until it's given another.  The
// spheres are the scene's object's, persistent, after an undo and a save
// and an open too.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageSpheres(void)
{
	char		szDirectory[] = "Output" _FS_ "TestSculptPageSpheres";
	char		szFile[] = "Output" _FS_ "TestSculptPageSpheres" _FS_ "Spheres";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSceneView>				pView;
		Ptr<CImage>					pImage;
		Ptr<CCommandSet>			pCommands;
		SFloat32Vec3				sLight;
		SDialogLook					sLook;
		STestSculptPage				sTest;
		SComponentInputEvent		sEvent;
		SInt32Vec2					sSize;
		uint32						uiBackground;
		size						uiNodes;
		size						i;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_PAGE_WIDTH, TEST_SCULPT_PAGE_HEIGHT, TestSculptPageTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));

		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pView = pPage->GetView();
		AssertInt(0, pPage->NumSpheres());

		//It starts with a sphere, baked with relief by a CMeshBake's own settings.
		AssertInt(SS_Sphere, pPage->GetPanel()->GetShape());
		AssertTrue(pPage->GetShape().IsNotNull());
		AssertInt(SSH_Baked, pPage->GetPanel()->GetShow());
		AssertInt(MESH_BAKE_SAMPLES, pPage->GetPanel()->GetSamples());
		AssertInt(pPage->IsCoarse() ? 1 : MESH_BAKE_SAMPLES, pPage->GetBake()->miSamples);  //A coarse bake is one sample a texel.
		AssertFloat(1.0f, pPage->GetBake()->mfRelief, 6);
		AssertTrue(pPage->GetBake()->mpTexture == pPage->GetNodes()->GetGraph()->GetSurface());
		AssertFalse(pPage->DropSphere(10, 10));  //Nothing's dropped on a sphere.

		//The panel's look speed is the view's.
		AssertFloat(1.0f, pPage->GetPanel()->GetLookSpeed(), 6);
		AssertFloat(1.0f, pView->GetLookSpeed(), 6);
		pPage->GetPanel()->SetLookSpeed(2.5f);
		pPage->ViewChanged();
		AssertFloat(2.5f, pView->GetLookSpeed(), 6);
		pPage->GetPanel()->SetLookSpeed(1.0f);
		pPage->ViewChanged();

		//A box, and a sphere and a box, are shapes; a channel shown is a grey of it, with no relief; the colour alone
		//is the material with no relief.
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->PanelChanged();
		AssertTrue(pPage->GetShape().IsNotNull());
		pPage->GetPanel()->SetShape(SS_Both);
		pPage->GetPanel()->SetShow(SSH_Height);
		pPage->PanelChanged();
		AssertTrue(pPage->GetShape().IsNotNull());
		AssertNotNull(dynamic_cast<CSolidChannel*>(&pPage->GetBake()->mpTexture));
		AssertInt(SCH_Height, Ptr<CSolidChannel>(pPage->GetBake()->mpTexture)->meChannel);
		AssertTrue(Ptr<CSolidChannel>(pPage->GetBake()->mpTexture)->mpInput == pPage->GetNodes()->GetGraph()->GetSurface());
		AssertFloat(0.0f, pPage->GetBake()->mfRelief, 6);
		pPage->GetPanel()->SetShow(SSH_Colour);
		pPage->PanelChanged();
		AssertTrue(pPage->GetBake()->mpTexture == pPage->GetNodes()->GetGraph()->GetSurface());
		AssertFloat(0.0f, pPage->GetBake()->mfRelief, 6);
		AssertFalse(pPage->GetBake()->mbNormals);

		//Lit Bumps is the material with its height baked as normals for the renderer to light, and no relief.
		pPage->GetPanel()->SetShow(SSH_LitBumps);
		pPage->PanelChanged();
		AssertTrue(pPage->GetBake()->mpTexture == pPage->GetNodes()->GetGraph()->GetSurface());
		AssertTrue(pPage->GetBake()->mbNormals);
		AssertFloat(0.0f, pPage->GetBake()->mfRelief, 6);

		//The bake's settings are the panel's; the light is made a unit, and none leaves it as it was.
		sLight.Init(0, 0, 4);
		pPage->GetPanel()->SetBake(2, 0.5f, &sLight);
		pPage->GetPanel()->SetShow(SSH_Baked);
		pPage->PanelChanged();
		AssertInt(1, pPage->GetBake()->miSamples);  //Coarse at first: one sample a texel.
		pPage->BakeFine();
		AssertInt(2, pPage->GetBake()->miSamples);
		AssertFloat(0.5f, pPage->GetBake()->mfRelief, 6);
		AssertFloat3(SFloat32Vec3(0, 0, 1), &pPage->GetBake()->msLight, 6);
		sLight.Init(0, 0, 0);
		pPage->GetPanel()->SetBake(1, 0.5f, &sLight);
		pPage->PanelChanged();
		AssertFloat3(SFloat32Vec3(0, 0, 1), &pPage->GetBake()->msLight, 6);

		//Sculpted, with nothing dropped, is no shape.
		pPage->GetPanel()->SetShape(SS_Sculpted);
		pPage->PanelChanged();
		AssertTrue(pPage->GetShape().IsNull());

		//It starts with marble: five nodes.
		AssertSize(5, pPage->GetNodes()->GetEditor()->NumNodes());
		AssertSize(4, pPage->GetNodes()->GetEditor()->NumLinks());
		AssertFalse(pPage->DropSphere(10, 10));
		AssertInt(0, pPage->NumSpheres());

		sTest.pcPage = &pPage;
		sTest.bDropped = false;
		pWindow->SetContainer(pPage);
		pWindow->Show();

		AssertTrue(sTest.bDropped);
		AssertInt(1, pPage->NumSpheres());

		//SCULPT_PAGE_PICTURE=file saves the window as it now is, to look at.
		if (getenv("SCULPT_PAGE_PICTURE") != NULL)
		{
			SavePNG(pWindow->GetCanvas()->ReadPixels(), getenv("SCULPT_PAGE_PICTURE"));
		}
		sSize = pView->GetActualSize();
		AssertInt(TEST_SCULPT_PAGE_WIDTH - SCULPT_PANEL_WIDTH, sSize.x);
		AssertTrue((sSize.y > TEST_SCULPT_PAGE_HEIGHT / 4) && (sSize.y < TEST_SCULPT_PAGE_HEIGHT * 3 / 4));  //Under the two lines of text, over the node editor.
		AssertTrue(pPage->GetNodes()->GetEditor()->GetPosition().y > pView->GetPosition().y + sSize.y);

		pImage = pView->GetDraw()->GetImage();
		AssertTrue(pImage.IsNotNull());
		uiBackground = SculptTestViewPixel(pImage, 0, 0);
		AssertInt(uiBackground, SculptTestViewPixel(pImage, sSize.x - 1, sSize.y - 1));
		AssertTrue(SculptTestViewPixel(pImage, sSize.x / 2, sSize.y / 2) != uiBackground);

		//The sphere was baked coarsely, the whole bake to come; with it done, nothing is.
		pPage->BakeFine();
		AssertFalse(pPage->IsCoarse());
		pPage->BakeFine();
		AssertFalse(pPage->IsCoarse());

		//With no tool chosen a click selects, and drops nothing.
		sEvent = TestSculptPageEvent(40, 30);
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertTrue(pPage->GetCurrent().IsNull());
		AssertTrue(pPage->Undo(true));
		AssertInt(1, pPage->NumSpheres());
		AssertTrue(pPage->GetCurrent().IsNotNull());
		AssertString("Click or drag selects, with Control adds, with Alt removes.  Middle drag pans, Alt turns, Control+Alt zooms; wheel zooms.", pPage->GetHelp());

		//Drop Spheres, a button of the base's rollout: a click on the view drops another; a press that turns into a drag doesn't.
		AssertTrue(pPage->GetClearSpheresButton()->GetParent()->GetParent().IsNotNull());
		pPage->GetDropSpheresButton()->Click();
		AssertTrue(pPage->IsDroppingSpheres());
		AssertTrue(pPage->GetDropSpheresButton()->IsHighlighted());
		sEvent = TestSculptPageEvent(40, 30);
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(2, pPage->NumSpheres());
		AssertTrue(pPage->IsCoarse());
		AssertInt(2, pPage->GetShapeBase()->miSpheres);  //The scene's object holds the spheres shown.
		TestSculptPageSpheresKept(pPage);

		pView->PressAction(&sEvent);
		sEvent = TestSculptPageEvent(80, 30);
		pView->MovementAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(2, pPage->NumSpheres());

		AssertString("Click drops a sphere, right click ends.  Middle drag pans, Alt turns, Control+Alt zooms; wheel zooms.", pPage->GetHelp());
		pCommands = OTMalloc<CCommandSet>();
		pPage->AddCommands(pCommands);
		pPage->KeysChanged();
		AssertString("Click drops a sphere, right click ends.  Middle drag pans, Alt turns, Control+Alt zooms; wheel zooms.  Z fits, Shift+Z undoes, Shift+Y redoes, Home resets, G shows the grid, Up walks.", pPage->GetHelp());
		AssertTrue(pCommands->Find("Walk.Forward").IsNotNull());
		AssertTrue(pCommands->FindKeys("X", SCENE_VIEW_CONTEXT).IsNull());
		AssertTrue(pCommands->FindKeys("Delete", SCENE_VIEW_CONTEXT) == pCommands->Find("Edit.Delete"));  //Of objects, not of the spheres.
		pPage->GetClearSpheresButton()->Click();
		AssertInt(0, pPage->NumSpheres());
		AssertTrue(pPage->GetShapeBase()->mpSculpted.IsNull());

		//Each drop and the clear are undone, and redone, with the material's changes.  The Shape's three changes before
		//them are steps too (EditorPlan.txt E53).
		AssertSize(6, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertInt(2, pPage->NumSpheres());
		AssertTrue(pPage->GetShape().IsNotNull());
		AssertInt(2, pPage->GetShapeBase()->miSpheres);
		TestSculptPageSpheresKept(pPage);
		AssertTrue(pPage->IsCoarse());
		AssertTrue(pPage->Undo());
		AssertInt(1, pPage->NumSpheres());
		AssertTrue(pPage->Undo());
		AssertInt(0, pPage->NumSpheres());
		AssertTrue(pPage->GetShape().IsNull());
		AssertInt(SS_Sculpted, pPage->GetPanel()->GetShape());
		AssertTrue(pPage->Undo());
		AssertInt(SS_Both, pPage->GetPanel()->GetShape());
		AssertInt(SS_Both, pPage->GetShapeBase()->GetShape());
		AssertFalse(pPage->DropSphere(10, 10));
		AssertFalse(pPage->IsDroppingSpheres());  //Another base has no spheres to drop, so the tool ended.
		AssertFalse(pPage->GetDropSpheresButton()->IsHighlighted());
		AssertTrue(pPage->Redo());
		AssertInt(SS_Sculpted, pPage->GetPanel()->GetShape());
		AssertTrue(pPage->Redo());
		AssertInt(1, pPage->NumSpheres());
		AssertTrue(pPage->Redo());
		AssertInt(2, pPage->NumSpheres());
		AssertTrue(pPage->Redo());
		AssertInt(0, pPage->NumSpheres());
		AssertFalse(pPage->GetHistory()->CanRedo());

		//Clearing nothing is no step; a drop after an undo forgets what was undone.
		pPage->Clear();
		AssertSize(6, pPage->GetHistory()->NumDone());
		AssertTrue(pPage->Undo());
		AssertInt(2, pPage->NumSpheres());
		pPage->GetDropSpheresButton()->Click();
		sEvent = TestSculptPageEvent(40, 30);
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(3, pPage->NumSpheres());

		//A right click ends it.  One that cancels a press drops nothing, and doesn't.
		pView->PressAction(&sEvent);
		pView->RightPressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		pView->RightReleaseAction(&sEvent);
		AssertInt(3, pPage->NumSpheres());
		AssertTrue(pPage->IsDroppingSpheres());
		pView->RightPressAction(&sEvent);
		pView->RightReleaseAction(&sEvent);
		AssertFalse(pPage->IsDroppingSpheres());
		AssertSize(6, pPage->GetHistory()->NumDone());
		AssertFalse(pPage->GetHistory()->CanRedo());
		AssertTrue(pPage->Undo());
		AssertInt(2, pPage->NumSpheres());
		AssertTrue(pPage->Redo());
		AssertInt(3, pPage->NumSpheres());
		TestSculptPageSpheresKept(pPage);

		//Saved and opened, the spheres read are the object's.
		AssertTrue(pPage->Save(szFile));
		AssertTrue(pCommands->Run("Shape.Clear"));
		AssertInt(0, pPage->NumSpheres());
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		AssertInt(3, pPage->NumSpheres());
		TestSculptPageSpheresKept(pPage);
		AssertTrue(pCommands->Run("Shape.Clear"));
		AssertInt(0, pPage->NumSpheres());

		//Another material: its graph is in the editor.
		pPage->SetMaterial(MakeSolidWood(LT_Persistent, 1));
		AssertTrue(pPage->GetNodes()->GetGraph()->GetNode(1)->mpTexture == pPage->GetNodes()->GetGraph()->GetSurface());
		AssertString("Material Output", pPage->GetNodes()->GetEditor()->GetNode(0)->GetTitle());
		AssertTrue(pPage->IsCoarse());

		//Each of the materials there are to start from is a graph of more than its output; one there isn't is none.
		AssertSize(6, NumStartingMaterials());
		AssertString("Marble", GetStartingMaterialName(0));
		AssertNull((void*)GetStartingMaterialName(6));
		AssertTrue(MakeStartingMaterial(LT_Persistent, 6, 1).IsNull());
		for (i = 0; i < NumStartingMaterials(); i++)
		{
			pPage->SetMaterial(MakeStartingMaterial(LT_Persistent, i, 1));
			AssertTrue(pPage->GetNodes()->GetEditor()->NumNodes() > 2);
			AssertFalse(pPage->GetHistory()->CanUndo());
		}

		//Weathered it's a larger graph round the same material, whatever it's on, and again on nothing.
		pPage->GetPanel()->SetShape(SS_Sphere);
		pPage->PanelChanged();
		pPage->SetMaterial(MakeStartingMaterial(LT_Persistent, 0, 1));
		uiNodes = pPage->GetNodes()->GetEditor()->NumNodes();
		pPage->WeatherMaterial();
		AssertTrue(pPage->GetNodes()->GetEditor()->NumNodes() > uiNodes + 3);

		//Weathering is undone, and redone.
		AssertTrue(pPage->Undo());
		AssertSize(uiNodes, pPage->GetNodes()->GetEditor()->NumNodes());
		AssertFalse(pPage->GetHistory()->CanUndo());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->GetNodes()->GetEditor()->NumNodes() > uiNodes + 3);
		uiNodes = pPage->GetNodes()->GetEditor()->NumNodes();
		pPage->GetPanel()->SetShape(SS_Sculpted);
		pPage->PanelChanged();
		pPage->WeatherMaterial();
		AssertTrue(pPage->GetNodes()->GetEditor()->NumNodes() > uiNodes + 3);

		//A setting changed in a node bakes coarsely again.
		pPage->BakeFine();
		pPage->GetNodes()->FieldChanged();
		AssertTrue(pPage->IsCoarse());

		pImage = NULL;
		pCommands = NULL;
		pView = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// The red of pTexture at a point.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestSculptPageRed(Ptr<CSolidTexture> pTexture)
{
	SSolidSample	sSample;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;

	sPosition.Init(0.3f, -0.2f, 0.7f);
	sNormal.Init(0, 0, 1);
	pTexture->Sample(&sPosition, &sNormal, 0.01f, &sSample);
	return sSample.sColour.x;
}


//////////////////////////////////////////////////////////////////////////
//
// Never ticked: the window is laid out, not shown.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk file of objects as Sculpt wrote one before files held their
// schema.
//
//////////////////////////////////////////////////////////////////////////
class CChunkFileObjectWriterWithoutSchema : public CChunkFileObjectWriter
{
CONSTRUCTABLE(CChunkFileObjectWriterWithoutSchema)
public:
	bool	HoldsSchema(void) override
	{
		return false;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageWriteWithoutSchema(CBaseObject* pcObject, const char* szDirectory, const char* szName)
{
	CExternalObjectSerialiser				cSerialiser;
	CChunkFileObjectWriterWithoutSchema		cWriter;
	bool									bResult;

	cWriter.Init(szDirectory, "", szName);
	cSerialiser.Init(&cWriter);
	bResult = cSerialiser.Write(pcObject);
	cSerialiser.Kill();
	cWriter.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of szFrom written as szTo, in which each szField is szRenamed
// (as long): a file as a Sculpt whose class had another field would
// have written.  The number of szField changed.
//
//////////////////////////////////////////////////////////////////////////
int TestSculptPageRenameField(const char* szFrom, const char* szTo, const char* szField, const char* szRenamed)
{
	FILE*	pFile;
	char*	pcData;
	long	iLength;
	size_t	uiField;
	long	i;
	int		iChanged;

	pFile = fopen(szFrom, "rb");
	if (pFile == NULL)
	{
		return 0;
	}
	fseek(pFile, 0, SEEK_END);
	iLength = ftell(pFile);
	fseek(pFile, 0, SEEK_SET);
	pcData = (char*)malloc(iLength);
	iLength = (long)fread(pcData, 1, iLength, pFile);
	fclose(pFile);

	uiField = strlen(szField);
	iChanged = 0;
	for (i = 0; i + (long)uiField <= iLength; i++)
	{
		if (memcmp(&pcData[i], szField, uiField) == 0)
		{
			memcpy(&pcData[i], szRenamed, uiField);
			iChanged++;
		}
	}

	pFile = fopen(szTo, "wb");
	if (pFile != NULL)
	{
		fwrite(pcData, 1, iLength, pFile);
		fclose(pFile);
	}
	free(pcData);
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Saved and opened, the page is as it was: the material, its nodes
// where they were, the panel's settings and the view (Shift+Z undoes
// it).  Opening starts the history of changes again.  The material exported is
// what another program reads, and a file of one opens as a graph.  A
// file that's neither changes nothing, nor does one another version of
// Sculpt wrote: it's refused as old.  That's one written before files
// held their schema (the page's own, and a material's, written here as
// they then were; among such files were those written before y was up), or
// one whose classes aren't as they are now, here a field renamed in the
// scene's class and in the material's (EditorPlan.txt F1b), or one of
// another schema: no name, as Sculpt wrote until it named its own, or
// another major version (EditorPlan.txt E38).  Another minor version
// opens.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageFile(void)
{
	char		szDirectory[] = "Output" _FS_ "TestSculptPageFile";
	char		szFile[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Mine";
	char		szMaterial[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Rust.DRG";
	char		szOldMaterial[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Old Rust.DRG";
	char		szOldSculpt[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Old.DRG";
	char		szOtherSculpt[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Other.DRG";
	char		szOtherMaterial[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Other Rust.DRG";
	char		szUnnamedSculpt[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Unnamed.DRG";
	char		szUnnamedMaterial[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Unnamed Rust.DRG";
	char		szLaterSculpt[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Later.DRG";
	char		szMinorSculpt[] = "Output" _FS_ "TestSculptPageFile" _FS_ "Minor.DRG";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CSolidTexture>			pRead;
		SDialogLook					sLook;
		SFloat32Vec3				sLight;
		STurntable					sView;
		STurntable					sSaved;
		size						uiViewUndos;
		CChars						szMaterials;
		CChars						szExport;
		ESculptOpen					eOpen;
		bool						bOld;
		Ptr<CSolidMaterial>			pOldMaterial;
		Ptr<CSculptScene>			pOldScene;
		float32						fRed;
		size						uiNodes;
		size						i;
		SLogConfig					sLogConfig;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptPageNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		//Rust on a box, its height shown, a node moved and a link taken off.
		pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4));
		pGraph = pPage->GetNodes()->GetGraph();
		uiNodes = pGraph->NumNodes();
		pGraph->GetNode(2)->Place(-123, 45);
		pGraph->Unlink(&pGraph->GetNode(1), 0);
		fRed = TestSculptPageRed(pGraph->GetSurface());
		sLight.Init(1, 0, 0);
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->GetPanel()->SetShow(SSH_Height);
		pPage->GetPanel()->SetBake(2, 0.25f, &sLight);
		pPage->PanelChanged();
		sSaved = pPage->GetView()->GetDraw()->GetView();
		sSaved.fYaw += 0.7f;
		sSaved.fDistance *= 2.0f;
		pPage->GetView()->GetDraw()->SetView(&sSaved);

		AssertTrue(pPage->Save(szFile));
		AssertTrue(pPage->ExportMaterial(szMaterial));

		//SCULPT_PAGE_FILE=file saves it there too, to open in Sculpt.
		if (getenv("SCULPT_PAGE_FILE") != NULL)
		{
			AssertTrue(pPage->Save(getenv("SCULPT_PAGE_FILE")));
		}

		//Something else, then the file opened: it's all back, in other objects.
		pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		pPage->GetPanel()->SetShape(SS_Sphere);
		pPage->GetPanel()->SetShow(SSH_Baked);
		pPage->PanelChanged();
		sView = sSaved;
		sView.fYaw = 0.0f;
		pPage->GetView()->GetDraw()->SetView(&sView);
		uiViewUndos = pPage->GetView()->GetDraw()->NumViewUndos();
		AssertTrue(ObjectsLocking(true));  //As the app opens it, with a queue's thread.
		eOpen = SOP_None;
		AssertTrue(pPage->Open(szFile, &eOpen));
		SculptTestSelectFirst(pPage);
		AssertInt(SOP_Opened, eOpen);
		AssertTrue(ObjectsLocking(false));
		AssertTrue(pPage->GetNodes()->GetGraph() != pGraph);
		pGraph = pPage->GetNodes()->GetGraph();
		AssertSize(uiNodes, pGraph->NumNodes());
		AssertSize(uiNodes, pPage->GetNodes()->GetEditor()->NumNodes());
		AssertInt(-123, pGraph->GetNode(2)->msPosition.x);
		AssertInt(45, pGraph->GetNode(2)->msPosition.y);
		AssertInt(-123, pPage->GetNodes()->GetEditor()->GetNode(2)->GetNodePosition().x);
		AssertTrue(CSculptGraph::IsValue(pGraph->GetInput(&pGraph->GetNode(1), 0)));
		AssertFloat(fRed, TestSculptPageRed(pGraph->GetSurface()), 6);
		AssertInt(SS_Box, pPage->GetPanel()->GetShape());
		AssertInt(SSH_Height, pPage->GetPanel()->GetShow());
		AssertInt(2, pPage->GetPanel()->GetSamples());
		AssertFloat3(SFloat32Vec3(1, 0, 0), &pPage->GetBake()->msLight, 6);
		AssertFalse(pPage->GetHistory()->CanUndo());
		AssertFloat(sSaved.fYaw, pPage->GetView()->GetDraw()->GetView().fYaw, 4);
		AssertFloat(sSaved.fDistance, pPage->GetView()->GetDraw()->GetView().fDistance, 4);
		AssertSize(uiViewUndos + 1, pPage->GetView()->GetDraw()->NumViewUndos());
		pPage->GetView()->GetDraw()->UndoView();
		AssertFloat(0.0f, pPage->GetView()->GetDraw()->GetView().fYaw, 4);
		pPage->GetView()->GetDraw()->RedoView();
		AssertFloat(sSaved.fYaw, pPage->GetView()->GetDraw()->GetView().fYaw, 4);

		//The exported material is what another program reads.  Open refuses it, and nothing changes; imported here it's
		//a graph, a step undone, and the panel's as it was.
		pRead = ReadSolidMaterial(szMaterial);
		AssertTrue(pRead.IsNotNull());
		AssertFloat(fRed, TestSculptPageRed(pRead), 6);
		pRead = NULL;
		pPage->GetPanel()->SetShape(SS_Sphere);
		pGraph = pPage->GetNodes()->GetGraph();
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szMaterial, &eOpen));
		AssertInt(SOP_Material, eOpen);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertTrue(pPage->ImportMaterial(szMaterial));
		AssertTrue(pPage->AssignMaterial(pPage->GetMaterial(), pPage->GetSelection()));
		AssertTrue(pPage->GetNodes()->GetGraph()->NumNodes() < uiNodes);  //Only what the surface is made of: not the nodes the link taken off left behind.
		AssertTrue(pPage->GetNodes()->GetGraph()->NumNodes() > 1);
		AssertFloat(fRed, TestSculptPageRed(pPage->GetNodes()->GetGraph()->GetSurface()), 6);
		AssertInt(SS_Sphere, pPage->GetPanel()->GetShape());
		AssertTrue(pPage->GetNodes()->GetGraph()->GetNode(2)->msPosition.x != -123);  //Arranged afresh.

		//SCULPT_MATERIAL_FILES=folder saves a Sculpt file of each material on the sphere and box there, to look at in
		//Sculpt.
		if (getenv("SCULPT_MATERIAL_FILES") != NULL)
		{
			pPage->GetPanel()->SetShape(SS_Both);
			pPage->GetPanel()->SetShow(SSH_Baked);
			sLight.Init(MESH_BAKE_LIGHT_X, MESH_BAKE_LIGHT_Y, MESH_BAKE_LIGHT_Z);
			pPage->GetPanel()->SetBake(MESH_BAKE_SAMPLES, 1.0f, &sLight);
			for (i = 0; i < NumStartingMaterials(); i++)
			{
				szMaterials.Init(getenv("SCULPT_MATERIAL_FILES"));
				cFileUtil.AppendToPath(&szMaterials, GetStartingMaterialName(i));
				pPage->SetMaterial(MakeStartingMaterial(LT_Persistent, i, 1));
				AssertTrue(pPage->Save(szMaterials.Text()));
				szMaterials.Kill();
			}
		}

		//Export Material suggests a file of its own beside the Sculpt file, as both are DRG files; none for no file.
		SculptExportFilename("Output" _FS_ "Dotted.Folder" _FS_ "Mine.DRG", &szExport);
		AssertString("Output" _FS_ "Dotted.Folder" _FS_ "Mine Material.DRG", szExport.Text());
		szExport.Kill();
		SculptExportFilename("Mine", &szExport);
		AssertString("Mine Material.DRG", szExport.Text());
		szExport.Kill();
		SculptExportFilename("", &szExport);
		AssertString("", szExport.Text());
		szExport.Kill();

		//No such file: nothing changes.
		pGraph = pPage->GetNodes()->GetGraph();
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open("Output" _FS_ "TestSculptPageFile" _FS_ "Nothing", &eOpen));
		AssertInt(SOP_None, eOpen);
		bOld = true;
		AssertFalse(pPage->ImportMaterial("Output" _FS_ "TestSculptPageFile" _FS_ "Nothing", &bOld));
		AssertFalse(bOld);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);

		//Files an older Sculpt wrote are refused, and nothing changes.
		pOldScene = pPage->GetScene();
		AssertTrue(TestSculptPageWriteWithoutSchema(&pOldScene, szDirectory, "Old"));
		pOldScene = NULL;
		AssertTrue(cFileUtil.Exists(szOldSculpt));
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szOldSculpt, &eOpen));
		AssertInt(SOP_Old, eOpen);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertTrue(pPage->GetCurrent()->mpObject->mpMaterial->mpGraph == pGraph);  //The page's scene, not one read.
		pOldMaterial = gcObjects.Malloc<CSolidMaterial>(LT_Persistent, SOLID_MATERIAL_NAME);
		pOldMaterial->Init(MakeSolidRust(LT_Persistent, 4), 0.0f);
		AssertTrue(TestSculptPageWriteWithoutSchema(&pOldMaterial, szDirectory, "Old Rust"));
		pOldMaterial = NULL;
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szOldMaterial, &eOpen));
		AssertInt(SOP_Old, eOpen);
		bOld = false;
		AssertFalse(pPage->ImportMaterial(szOldMaterial, &bOld));
		AssertTrue(bOld);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertString("Couldn't open it: another version of Sculpt wrote it.", SCULPT_OLD_FILE);

		//Files whose classes differ from those that wrote them are refused, and nothing changes.  Each refusal is logged.
		AssertInt(1, TestSculptPageRenameField("Output" _FS_ "TestSculptPageFile" _FS_ "Mine.DRG", szOtherSculpt, "msView", "msVieW"));
		eOpen = SOP_Opened;
		sLogConfig = gcLogger.SetSilent();
		AssertFalse(pPage->Open(szOtherSculpt, &eOpen));
		gcLogger.SetConfig(&sLogConfig);
		AssertInt(SOP_Old, eOpen);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertTrue(pPage->GetCurrent()->mpObject->mpMaterial->mpGraph == pGraph);  //The page's scene, not one read.
		AssertInt(1, TestSculptPageRenameField(szMaterial, szOtherMaterial, "mfDisplacement", "mfDisplacemenT"));
		bOld = false;
		sLogConfig = gcLogger.SetSilent();
		AssertNull(ReadSolidMaterial(szOtherMaterial, &bOld).BaseObject());
		AssertTrue(bOld);
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szOtherMaterial, &eOpen));
		gcLogger.SetConfig(&sLogConfig);
		AssertInt(SOP_Old, eOpen);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);

		//The page's files are of Sculpt's schema, at its versions.  One written by a program of no name at 0.0, as
		//Sculpt wrote before it named its schema, is refused, a material's too, and so is one of another major version;
		//nothing changes.  One of another minor version opens.
		AssertString("Sculpt", SCULPT_SCHEMA_NAME);
		AssertInt(5, SCULPT_SCHEMA_MAJOR);
		gcObjects.SetSchemaIdentity("", 0, 0);
		AssertTrue(pPage->Save(szUnnamedSculpt));
		AssertTrue(pPage->ExportMaterial(szUnnamedMaterial));
		gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, SCULPT_SCHEMA_MAJOR + 1, SCULPT_SCHEMA_MINOR);
		AssertTrue(pPage->Save(szLaterSculpt));
		gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, SCULPT_SCHEMA_MAJOR, SCULPT_SCHEMA_MINOR + 1);
		AssertTrue(pPage->Save(szMinorSculpt));
		SetSculptSchemaIdentity();
		sLogConfig = gcLogger.SetSilent();
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szUnnamedSculpt, &eOpen));
		AssertInt(SOP_Old, eOpen);
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szUnnamedMaterial, &eOpen));
		AssertInt(SOP_Old, eOpen);
		bOld = false;
		AssertNull(ReadSolidMaterial(szUnnamedMaterial, &bOld).BaseObject());
		AssertTrue(bOld);
		eOpen = SOP_Opened;
		AssertFalse(pPage->Open(szLaterSculpt, &eOpen));
		AssertInt(SOP_Old, eOpen);
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertTrue(pPage->GetCurrent()->mpObject->mpMaterial->mpGraph == pGraph);
		eOpen = SOP_None;
		AssertTrue(pPage->Open(szMinorSculpt, &eOpen));
		SculptTestSelectFirst(pPage);
		AssertInt(SOP_Opened, eOpen);
		AssertTrue(pPage->GetNodes()->GetGraph() != pGraph);

		pGraph = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//What the rebake test's tick works on.
struct STestSculptRebake
{
	CSculptPage*	pcPage;  //Held by the test.
	uint32			auiSeen[4];  //The middle of the view after each change has been drawn.
	int32			iTick;  //The ticks counted: those at which the queue had nothing of the page's still to make.
	int32			iBaking;  //The ticks at which one had.
	int64			iTicked;  //When the last tick ended, in microseconds.
	int64			iLongest;  //The longest the window has taken from one tick's end to the next's start: a frame.
	bool			bMarble;  //Marble follows the colours, coarsely and then finely: what a frame is timed with.
};


//////////////////////////////////////////////////////////////////////////
//
// The material is made red, then green coarsely, then green finely, then
// blue, a few ticks apart so each is drawn; the middle of the view is
// noted before each change.  While the queue's thread is still making what
// a change asked for, the ticks wait for it and aren't counted (ten
// seconds of them stop the test).  With bMarble the material is then
// marble, coarsely and then finely: a bake that takes as long as Sculpt's.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageRebakeTick(Ptr<CWindow> pWindow, int32 iWindowTick, void* pvData)
{
	STestSculptRebake*	psTest;
	Ptr<CSceneView>		pView;
	SSolidSample		sSample;
	SInt32Vec2			sSize;
	int32				iStep;
	int32				iTick;

	psTest = (STestSculptRebake*)pvData;
	if ((psTest->iTicked != 0) && (GetDebugMicroseconds() - psTest->iTicked > psTest->iLongest))
	{
		psTest->iLongest = GetDebugMicroseconds() - psTest->iTicked;
	}
	if (psTest->pcPage->IsBaking())
	{
		ThreadSleep(1);
		psTest->iBaking++;
		psTest->iTicked = GetDebugMicroseconds();
		return psTest->iBaking < 10000;
	}
	psTest->iTick++;
	iTick = psTest->iTick;
	pView = psTest->pcPage->GetView();
	iStep = iTick / 4;
	if ((iTick % 4 == 0) && (iStep >= 1) && (iStep <= 4))
	{
		sSize = pView->GetActualSize();
		if (iStep >= 2)
		{
			psTest->auiSeen[iStep - 2] = SculptTestViewPixel(pView->GetDraw()->GetImage(), sSize.x / 2, sSize.y / 2);
		}
		if (iStep == 1)
		{
			sSample.Init(Set32BitColour((uint8)255, (uint8)0, (uint8)0));
			psTest->pcPage->SetMaterial(OPMalloc<CSolidFlat>(&sSample));
		}
		else if (iStep == 2)
		{
			sSample.Init(Set32BitColour((uint8)0, (uint8)255, (uint8)0));
			psTest->pcPage->SetMaterial(OPMalloc<CSolidFlat>(&sSample));
		}
		else if (iStep == 3)
		{
			psTest->pcPage->BakeFine();
		}
		else
		{
			sSample.Init(Set32BitColour((uint8)0, (uint8)0, (uint8)255));
			psTest->pcPage->SetMaterial(OPMalloc<CSolidFlat>(&sSample));
		}
	}
	if (iTick == 20)
	{
		sSize = pView->GetActualSize();
		psTest->auiSeen[3] = SculptTestViewPixel(pView->GetDraw()->GetImage(), sSize.x / 2, sSize.y / 2);
		if (psTest->bMarble)
		{
			psTest->pcPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
		}
	}
	if (iTick == 24)
	{
		psTest->pcPage->BakeFine();
	}
	psTest->iTicked = GetDebugMicroseconds();
	return iTick < (psTest->bMarble ? 28 : 20);
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn is the material as it now is, after each change and after
// the coarse bake gives way to the whole one: with the rasteriser and,
// where there's a device for it, with Vulkan.  The view's bytes are B, G,
// R.  With bThread each bake is made on the queue's thread and shown when
// it's made: the same is drawn, the window's thread having waited for
// none of them in its frames.
//
// SCULPT_BAKE_REPORT prints the longest frame of each, baked on a thread
// for each the hardware runs at once as the app bakes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageRebaked(bool bVulkan, bool bThread)
{
	CWorkerThreadJobs	cJobs;
	CJobs*				pcJobs;

	pcJobs = NULL;
	if (getenv("SCULPT_BAKE_REPORT") != NULL)
	{
		cJobs.Init();
		pcJobs = &cJobs;
	}
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptQueue>			pQueue;
		SDialogLook					sLook;
		STestSculptRebake			sTest;
		size						uiThreadErrors;
		size						i;

		uiThreadErrors = ObjectsNumThreadErrors();
		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptPageRebakeTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, bVulkan);
		pPage->SetJobs(pcJobs);
		if (bThread)
		{
			AssertTrue(ObjectsLocking(true));
			pQueue = OTMalloc<CSculptQueue>(pcJobs);
			ORoot()->Add(pQueue);
			AssertTrue(pQueue->Start());
			pPage->SetQueue(pQueue);
		}
		sTest.pcPage = &pPage;
		sTest.iTick = 0;
		sTest.iBaking = 0;
		sTest.iTicked = 0;
		sTest.iLongest = 0;
		sTest.bMarble = pcJobs != NULL;
		for (i = 0; i < 4; i++)
		{
			sTest.auiSeen[i] = 0;
		}
		pWindow->SetContainer(pPage);
		pWindow->Show();
		AssertInt(sTest.bMarble ? 28 : 20, sTest.iTick);
		AssertFalse(pPage->IsBaking());
		AssertTrue(bThread == (sTest.iBaking > 0));
		if (pcJobs != NULL)
		{
			printf("The page's longest frame, drawn by %s, baked by %s: %d ms\n", bVulkan ? "Vulkan" : "the rasteriser", bThread ? "the queue's thread" : "the window's thread", (int)(sTest.iLongest / 1000));
			fflush(stdout);
		}

		//Red; green, coarse and whole; blue.  Each is mostly its own colour, shaded.
		AssertTrue(((sTest.auiSeen[0] >> 16) & 0xFF) > 2 * (((sTest.auiSeen[0] >> 8) & 0xFF) + (sTest.auiSeen[0] & 0xFF)));
		AssertTrue(((sTest.auiSeen[1] >> 8) & 0xFF) > 2 * (((sTest.auiSeen[1] >> 16) & 0xFF) + (sTest.auiSeen[1] & 0xFF)));
		AssertTrue(((sTest.auiSeen[2] >> 8) & 0xFF) > 2 * (((sTest.auiSeen[2] >> 16) & 0xFF) + (sTest.auiSeen[2] & 0xFF)));
		AssertTrue((sTest.auiSeen[3] & 0xFF) > 2 * (((sTest.auiSeen[3] >> 16) & 0xFF) + ((sTest.auiSeen[3] >> 8) & 0xFF)));

		if (bThread)
		{
			pQueue->Stop();
			ORoot()->Remove(pQueue);
			pQueue = NULL;
			AssertTrue(ObjectsLocking(false));
			AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
		}
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	if (pcJobs != NULL)
	{
		cJobs.Kill();
	}
}


struct STestSculptNormals
{
	CSculptPage*	pcPage;  //Held by the test.
	uint32			auiSeen[3];  //The middle of the view from the front, the back and the side.
	int32			iTick;
};


//////////////////////////////////////////////////////////////////////////
//
// The page shows the normals, baked finely; the middle of the view is
// noted from the front, then the view is turned half way round, then a
// quarter more, a few ticks apart so each is drawn.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageNormalsTick(Ptr<CWindow> pWindow, int32 iWindowTick, void* pvData)
{
	STestSculptNormals*	psTest;
	Ptr<CSceneView>		pView;
	STurntable			sTurntable;
	SInt32Vec2			sSize;

	psTest = (STestSculptNormals*)pvData;
	if (psTest->pcPage->IsBaking())
	{
		ThreadSleep(1);
		return true;
	}
	psTest->iTick++;
	pView = psTest->pcPage->GetView();
	sSize = pView->GetActualSize();
	if (psTest->iTick == 2)
	{
		psTest->pcPage->BakeFine();
	}
	else if ((psTest->iTick == 6) || (psTest->iTick == 10) || (psTest->iTick == 14))
	{
		psTest->auiSeen[(psTest->iTick - 6) / 4] = SculptTestViewPixel(pView->GetDraw()->GetImage(), sSize.x / 2, sSize.y / 2);
		sTurntable = pView->GetDraw()->GetView();
		sTurntable.fYaw += (psTest->iTick == 6) ? 3.14159265f : 1.57079633f;
		pView->GetDraw()->SetView(&sTurntable);
	}
	return psTest->iTick < 14;
}


//////////////////////////////////////////////////////////////////////////
//
// The channel of a pixel, 0xRRGGBB, iShift up, is about iExpected.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptNear(uint32 uiPixel, int iShift, int iExpected)
{
	return abs((int)((uiPixel >> iShift) & 0xFF) - iExpected) <= 12;
}


//////////////////////////////////////////////////////////////////////////
//
// Show's Normals draws the sphere's normals, in the shape's space, as
// colours whatever the light: the middle of the view is the normal facing
// it, +z from the front (128, 128, 255), -z from the back (128, 128, 0) and
// x from the side (0 or 255, 128, 128), with the rasteriser and, where
// there's a device for it, with Vulkan.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageNormals(bool bVulkan)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		STestSculptNormals			sTest;
		int							i;

		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptPageNormalsTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, bVulkan);
		pPage->GetPanel()->SetShow(SSH_Normals);
		pPage->PanelChanged();
		AssertTrue(pPage->GetBake()->mbNormalColours);
		AssertFalse(pPage->GetBake()->mbNormals);
		AssertFloat(0.0f, pPage->GetBake()->mfRelief, 6);
		SculptTestViewFront(pPage);
		sTest.pcPage = &pPage;
		sTest.iTick = 0;
		for (i = 0; i < 3; i++)
		{
			sTest.auiSeen[i] = 0;
		}
		pWindow->SetContainer(pPage);
		pWindow->Show();
		AssertInt(14, sTest.iTick);

		AssertTrue(TestSculptNear(sTest.auiSeen[0], 16, 128));
		AssertTrue(TestSculptNear(sTest.auiSeen[0], 8, 128));
		AssertTrue(TestSculptNear(sTest.auiSeen[0], 0, 255));
		AssertTrue(TestSculptNear(sTest.auiSeen[1], 16, 128));
		AssertTrue(TestSculptNear(sTest.auiSeen[1], 8, 128));
		AssertTrue(TestSculptNear(sTest.auiSeen[1], 0, 0));
		AssertTrue(TestSculptNear(sTest.auiSeen[2], 16, 0) || TestSculptNear(sTest.auiSeen[2], 16, 255));
		AssertTrue(TestSculptNear(sTest.auiSeen[2], 8, 128));
		AssertTrue(TestSculptNear(sTest.auiSeen[2], 0, 128));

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
// The page's line of help has szText in it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageHelpSays(Ptr<CSculptPage> pPage, const char* szText)
{
	CChars	szHelp;

	szHelp.Fake(pPage->GetHelp());
	return szHelp.Contains(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Sculpt's keymap, with the page's commands and a keyboard: every command
// is in one of Sculpt's groups; Preferences' Keymap page gives Zoom
// Extents F, which then fits and the help says; the keys are written to a
// keymap file and read back after they were reset; and the file is where
// Sculpt keeps it.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageKeymap(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "SculptKeymap";
	char		szFile[] = "Output" _FS_ "SculptKeymap" _FS_ "Keymap.xml";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSceneView>				pView;
		Ptr<CCommandSet>			pCommands;
		Ptr<CCommand>				pCommand;
		Ptr<CSettingsDialog>		pDialog;
		Ptr<CKeymapPage>			pKeymap;
		Ptr<CInput>					pInput;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cInput;
		CProgramInput*				pcProgram;
		CProgramDeviceDetail*		pcKeyboard;
		CProgramDeviceDetail*		pcGamepad;
		STurntable					sBefore;
		STurntable					sAfter;
		SDialogLook					sLook;
		STestSculptPage				sTest;
		SKeymapGroup*				asGroups;
		size						uiNumGroups;
		size						uiUndos;
		size						i;
		size						j;
		bool						bGrouped;
		CChars						szName;
		CChars						szLook;
		CChars						szPlace;
		const char*					aszKeys[] = { "F", "Z", "X", "Delete" };

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_PAGE_WIDTH, TEST_SCULPT_PAGE_HEIGHT, TestSculptPageTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pView = pPage->GetView();
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		pInput = OTMalloc<CInput>((CNativeInput*)NULL);
		ORoot()->Add(pInput);
		pcProgram = pInput->GetProgramInput();
		pcProgram->AddDetail("Programmatic: Keyboard", "Test Keyboard");
		pcProgram->AddDetail("Programmatic: Gamepad", "Test Gamepad");
		pcKeyboard = pcProgram->macPDeviceDetails.Get(0);
		pcGamepad = pcProgram->macPDeviceDetails.Get(1);
		for (i = 0; i < sizeof(aszKeys) / sizeof(aszKeys[0]); i++)
		{
			pcKeyboard->AddSource((char*)aszKeys[i]);
		}
		pcGamepad->AddSource("Gamepad Left Stick Up");
		pInput->AddProgramInput();
		pInputSource = OTMalloc<CWindowInputSource>(pInput);
		cInput.Init(&pInputSource, &pWindow);
		AssertTrue(cInput.AddKeyboard(pInput->GetDevices()->GetDevice(pcKeyboard->miUniqueID)));
		AssertTrue(cInput.AddGamepad(pInput->GetDevices()->GetDevice(pcGamepad->miUniqueID)));
		pWindow->SetComponentInput(&cInput);

		pCommands = OTMalloc<CCommandSet>();
		pWindow->SetCommands(pCommands);
		pPage->AddCommands(pCommands);
		AssertTrue(CSceneView::AddContexts(&cInput));
		AssertTrue(pCommands->BindKeys(&cInput));
		pPage->KeysChanged();

		//Every command is in one of Sculpt's groups: the part of its name before the dot.
		asGroups = GetSculptKeymapGroups(&uiNumGroups);
		AssertSize(6, uiNumGroups);
		AssertTrue(pCommands->NumCommands() > 20);
		for (i = 0; i < pCommands->NumCommands(); i++)
		{
			pCommand = pCommands->GetCommand(i);
			bGrouped = false;
			for (j = 0; j < uiNumGroups; j++)
			{
				szName.Init(asGroups[j].szPrefix);
				szName.Append('.');
				szLook.Fake(pCommand->GetName());
				bGrouped |= szLook.StartsWith(szName.Text());
				szName.Kill();
			}
			AssertTrue(bGrouped);
		}
		pCommand = NULL;

		//Preferences' Keymap gives Zoom Extents F, as a user does; once kept and bound, F fits and the help says so.
		pDialog = OTMalloc<CSettingsDialog>(pWindow, &sLook);
		pKeymap = OTMalloc<CKeymapPage>(pDialog->GetDialog(), pCommands, &cInput, asGroups, uiNumGroups);
		pDialog->AddPage(pKeymap);
		pKeymap->ApplyEdits("select:View.ZoomExtents;add:F");
		pKeymap->Keep();
		pKeymap = NULL;
		pDialog = NULL;
		AssertTrue(pCommands->BindKeys(&cInput));
		pPage->KeysChanged();
		AssertString("View.ZoomExtents", pCommands->FindKeys("F", SCENE_VIEW_CONTEXT)->GetName());
		AssertTrue(TestSculptPageHelpSays(pPage, "Z or F fits"));
		pView->FocusView();
		uiUndos = pView->GetDraw()->NumViewUndos();
		pcKeyboard->AddEvent((char*)"F", 1.0f);
		cInput.Update();
		pcKeyboard->AddEvent((char*)"F", 0.0f);
		cInput.Update();
		AssertSize(uiUndos + 1, pView->GetDraw()->NumViewUndos());

		//A controller's stick given to Walk Forward: pushed while walking, the view walks; let go, it stops.
		pDialog = OTMalloc<CSettingsDialog>(pWindow, &sLook);
		pKeymap = OTMalloc<CKeymapPage>(pDialog->GetDialog(), pCommands, &cInput, asGroups, uiNumGroups);
		pDialog->AddPage(pKeymap);
		pKeymap->ApplyEdits("select:Walk.Forward;add:Walking:Gamepad Left Stick Up");
		pKeymap->Keep();
		pKeymap = NULL;
		pDialog = NULL;
		AssertTrue(pCommands->BindKeys(&cInput));
		AssertString("Walk.Forward", pCommands->FindKeys("Gamepad Left Stick Up", SCENE_VIEW_WALKING_CONTEXT)->GetName());
		AssertTrue(pCommands->Find("Walk.Start")->Run());
		sBefore = pView->GetDraw()->GetView();
		pcGamepad->AddEvent((char*)"Gamepad Left Stick Up", 1.0f);
		cInput.Update();
		AssertTrue(pCommands->Find("Walk.Forward")->IsDown());
		sAfter = pView->GetDraw()->GetView();
		AssertTrue(sAfter.sTarget.z < sBefore.sTarget.z);
		pcGamepad->AddEvent((char*)"Gamepad Left Stick Up", 0.0f);
		cInput.Update();
		AssertFalse(pCommands->Find("Walk.Forward")->IsDown());
		AssertTrue(pCommands->Find("Walk.End")->Run());

		//Written to a keymap file; reset, F is nothing; read back, F is Zoom Extents's again.
		AssertTrue(pCommands->WriteKeys(szFile));
		pCommands->ResetKeys();
		AssertTrue(pCommands->BindKeys(&cInput));
		pPage->KeysChanged();
		AssertTrue(pCommands->FindKeys("F", SCENE_VIEW_CONTEXT).IsNull());
		AssertTrue(TestSculptPageHelpSays(pPage, "  Z fits"));
		AssertTrue(pCommands->ReadKeys(szFile));
		AssertTrue(pCommands->BindKeys(&cInput));
		pPage->KeysChanged();
		AssertString("View.ZoomExtents", pCommands->FindKeys("F", SCENE_VIEW_CONTEXT)->GetName());
		AssertTrue(TestSculptPageHelpSays(pPage, "Z or F fits"));

		//Sculpt's own file, in the user's settings, unless HCP65_SCULPT_KEYMAP names another.
		GetSculptKeymapFile(&szPlace);
		if (getenv(SCULPT_KEYMAP_VARIABLE) == NULL)
		{
			AssertTrue(szPlace.EndsWith(SCULPT_USER_DIRECTORY _FS_ SCULPT_KEYMAP_FILE));
		}
		else
		{
			AssertString(getenv(SCULPT_KEYMAP_VARIABLE), szPlace.Text());
		}
		szPlace.Kill();

		pWindow->SetComponentInput(NULL);
		pWindow->SetCommands(NULL);
		pCommands = NULL;
		cInput.Kill();
		pInputSource = NULL;
		ORoot()->Remove(pInput);
		pInput = NULL;
		pView = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The right column's tabs: Modify first and shown, then Settings, each
// reached by the pointer and by keys.  Modify's stack is the page's
// editor's: its bottom row the shape, named for it, the unwrap and bake
// not listed and always shown.  A change in either tab bakes again,
// coarsely first; what's added is baked onto, and Show end result off
// still unwraps and bakes.  Distances are shares of the shape's size.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModify(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CTabbedContainer>		pTabs;
		Ptr<CTabComponent>			pTab;
		Ptr<CModifierStackPanel>	pModifiers;
		Ptr<CMeshEditor>			pEditor;
		SDialogLook					sLook;
		size						uiFaces;
		size						uiChanges;

		pWindow = SculptTestWindow(pFactory, TEST_SCULPT_PAGE_WIDTH, TEST_SCULPT_PAGE_HEIGHT, TestSculptPageNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pTabs = pPage->GetTabs();
		pModifiers = pPage->GetModifierPanel();
		pEditor = pPage->GetMeshEditor();

		AssertSize(4, pTabs->NumTabs());
		AssertString("Create", pTabs->GetTab(0)->GetText());
		AssertString("Modify", pTabs->GetTab(1)->GetText());
		AssertString("Hierarchy", pTabs->GetTab(2)->GetText());
		AssertString("Settings", pTabs->GetTab(3)->GetText());
		AssertTrue(pTabs->GetSelected() == pTabs->GetTab(0));
		AssertTrue(pTabs->GetPage(0) == pPage->GetCreatePanel()->GetParent());
		AssertTrue(pTabs->GetPage(1) == pModifiers->GetParent());
		AssertTrue(pTabs->GetPage(1) == pPage->GetNameRow()->GetParent());
		AssertTrue(pTabs->GetPage(3) == pPage->GetPanel());
		AssertInt(MODIFIER_STACK_PANEL_WIDTH, pTabs->GetActualSize().x);

		//Settings by keys, Modify by the pointer.
		pTab = pTabs->GetTab(3);
		pWindow->GetFocus()->SetFocus(pTab);
		pWindow->InputCommand(CIC_Space, true);
		AssertTrue(pTabs->GetSelected() == pTab);
		AssertTrue(pPage->GetPanel()->GetParent().IsNotNull());
		pTab = pTabs->GetTab(1);
		pWindow->Layout();
		pWindow->PointerMoved(pTab->GetPosition().x + 2, pTab->GetPosition().y + 2);
		pWindow->InputCommand(CIC_ActivateComponent, true);
		pWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(pTabs->GetSelected() == pTab);
		AssertTrue(pPage->GetPanel()->GetParent().IsNull());

		//The stack: the shape at the bottom, unwrap and bake hidden.
		AssertString("Sphere", pModifiers->GetBaseName());
		AssertInt(0, pModifiers->NumModifiers());
		AssertInt(-1, pModifiers->GetSelected());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pEditor->mcModifiers.NumModifiers());
		AssertFalse(pEditor->mcModifiers.IsAlwaysShown(SCULPT_SHAPE_MODIFIERS - 1));
		AssertTrue(pEditor->mcModifiers.IsAlwaysShown(SCULPT_SHAPE_MODIFIERS));
		AssertTrue(pEditor->mcModifiers.IsAlwaysShown(SCULPT_SHAPE_MODIFIERS + 1));
		uiFaces = pEditor->GetOutput()->NumFaces();

		//A modifier added is baked onto, coarsely first.
		pPage->BakeFine();
		AssertFalse(pPage->IsCoarse());
		uiChanges = pEditor->NumModifierChanges();
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Edge collapse")));
		AssertTrue(pPage->IsCoarse());
		AssertTrue(pEditor->NumModifierChanges() > uiChanges);
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS + 1, pEditor->mcModifiers.NumModifiers());
		AssertTrue(&pEditor->mcModifiers.GetModifier(SCULPT_SHAPE_MODIFIERS) == &pModifiers->GetModifier(0));
		AssertDouble(0.01, pModifiers->GetModifier(0)->GetParameterValue(0), 6);  //A hundredth of the sphere's radius.
		pModifiers->SetParameter(0, 0.05);
		pPage->BakeFine();
		AssertTrue((size)pEditor->GetOutput()->NumFaces() < uiFaces);
		AssertTrue(pEditor->GetOutput()->mcUVs.mcLayers.NumElements() > 0);

		//Show end result off, the shape selected: the shape alone, baked.
		pModifiers->SetShowEndResult(false);
		pModifiers->Select(-1);
		AssertInt(SCULPT_SHAPE_MODIFIERS, pEditor->mcModifiers.GetShown());
		pPage->BakeFine();
		AssertSize(uiFaces, pEditor->GetOutput()->NumFaces());
		AssertTrue(pEditor->GetOutput()->mcUVs.mcLayers.NumElements() > 0);
		pModifiers->SetShowEndResult(true);

		//A change in Settings bakes again, and names the bottom row for the shape.
		pPage->BakeFine();
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->PanelChanged();
		AssertTrue(pPage->IsCoarse());
		AssertString("Box", pModifiers->GetBaseName());
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Edge collapse")));
		AssertInt(0, pModifiers->GetSelected());  //Added above the shape, selected.
		AssertDouble(0.008, pModifiers->GetModifier(0)->GetParameterValue(0), 6);  //A hundredth of the box's 0.8.
		pPage->GetPanel()->SetShape(SS_Sculpted);
		pPage->PanelChanged();
		AssertString("Sculpted", pModifiers->GetBaseName());

		pTab = NULL;
		pTabs = NULL;
		pModifiers = NULL;
		pEditor = NULL;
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


struct STestSculptModifyBaked
{
	CSculptPage*	pcPage;  //Held by the test.
	int32			iTick;
	int32			iBaking;
	bool			bAddedBaking;  //A job was given to the queue as the modifier was added,
	bool			bUndoneBaking;  //and as it was undone.
	uint32			uiSeen;  //The middle of the view once the modifier's bake is shown,
	uint32			uiUndone;  //and once it's undone.
};


//////////////////////////////////////////////////////////////////////////
//
// At the fourth tick counted an edge collapse is added in the Modify tab,
// and at the ninth it's undone; ticks while a bake is being made wait for
// it and aren't counted.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptPageModifyBakedTick(Ptr<CWindow> pWindow, int32 iWindowTick, void* pvData)
{
	STestSculptModifyBaked*	psTest;
	Ptr<CSceneView>			pView;
	SInt32Vec2				sSize;

	psTest = (STestSculptModifyBaked*)pvData;
	if (psTest->pcPage->IsBaking())
	{
		ThreadSleep(1);
		psTest->iBaking++;
		return psTest->iBaking < 10000;
	}
	psTest->iTick++;
	if (psTest->iTick == 4)
	{
		psTest->pcPage->GetModifierPanel()->AddModifier(SculptTestListed("Edge collapse"));
		psTest->pcPage->GetModifierPanel()->SetParameter(0, 0.05);
		psTest->bAddedBaking = psTest->pcPage->IsBaking();
	}
	if (psTest->iTick == 8)
	{
		pView = psTest->pcPage->GetView();
		sSize = pView->GetActualSize();
		psTest->uiSeen = SculptTestViewPixel(pView->GetDraw()->GetImage(), sSize.x / 2, sSize.y / 2);
	}
	if (psTest->iTick == 9)
	{
		psTest->pcPage->Undo();
		psTest->pcPage->Undo();
		psTest->bUndoneBaking = psTest->pcPage->IsBaking();
	}
	if (psTest->iTick == 12)
	{
		pView = psTest->pcPage->GetView();
		sSize = pView->GetActualSize();
		psTest->uiUndone = SculptTestViewPixel(pView->GetDraw()->GetImage(), sSize.x / 2, sSize.y / 2);
	}
	return psTest->iTick < 12;
}


//////////////////////////////////////////////////////////////////////////
//
// With a queue's thread, a modifier added in the Modify tab is baked on
// the thread from copies of the page's modifiers, with no object
// touched from the wrong thread, and drawn: the material, red, is in the
// middle of the view.  Undone, the stack the history puts back is baked
// on the queue's thread too, and drawn.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageModifyBaked(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptQueue>			pQueue;
		SDialogLook					sLook;
		SSolidSample				sSample;
		STestSculptModifyBaked		sTest;
		size						uiThreadErrors;

		uiThreadErrors = ObjectsNumThreadErrors();
		pWindow = SculptTestWindow(pFactory, 600, 500, TestSculptPageModifyBakedTick, &sTest);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		sSample.Init(Set32BitColour((uint8)255, (uint8)0, (uint8)0));
		pPage->SetMaterial(OPMalloc<CSolidFlat>(&sSample));
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start());
		pPage->SetQueue(pQueue);
		sTest.pcPage = &pPage;
		sTest.iTick = 0;
		sTest.iBaking = 0;
		sTest.bAddedBaking = false;
		sTest.bUndoneBaking = false;
		sTest.uiSeen = 0;
		sTest.uiUndone = 0;
		pWindow->SetContainer(pPage);
		pWindow->Show();
		AssertInt(12, sTest.iTick);
		AssertTrue(sTest.bAddedBaking);  //Not iBaking > 0: a bake made within one look (SCULPT_BAKED_PAUSE) is shown before a tick sees it.
		AssertTrue(sTest.bUndoneBaking);
		AssertFalse(pPage->IsBaking());
		AssertInt(SCULPT_SHAPE_MODIFIERS + SCULPT_BAKE_MODIFIERS, pPage->GetMeshEditor()->mcModifiers.NumModifiers());
		AssertInt(0, pPage->GetModifierPanel()->NumModifiers());
		AssertTrue(((sTest.uiSeen >> 16) & 0xFF) > 2 * (((sTest.uiSeen >> 8) & 0xFF) + (sTest.uiSeen & 0xFF)));
		AssertTrue(((sTest.uiUndone >> 16) & 0xFF) > 2 * (((sTest.uiUndone >> 8) & 0xFF) + (sTest.uiUndone & 0xFF)));

		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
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
// The page keeps its scene, the database objects, from the start:
// persistent, named for Sculpt files and held by the root, where the page
// is transient.  Its one object is a sphere named Sphere01 of a material
// named Material01; the object's material holds the graph shown, and the
// object the user's modifiers, persistent, as the history is kept,
// undone and redone.  A file opened takes its place, in the root as in
// the page.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageScene(void)
{
	char		szDirectory[] = "Output" _FS_ "TestSculptPageScene";
	char		szFile[] = "Output" _FS_ "TestSculptPageScene" _FS_ "Mine";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptNodes>			pNodes;
		Ptr<CModifierStackPanel>	pModifiers;
		Ptr<CSculptScene>			pScene;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptGraph>			pGraph;
		Ptr<CSculptModifiers>		pKept;
		SDialogLook					sLook;
		size						uiRootObjects;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptPageNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();
		pNodes = pPage->GetNodes();
		pModifiers = pPage->GetModifierPanel();

		//Persistent and the root's; the page is transient.
		pScene = pPage->GetScene();
		AssertTrue(pScene.IsNotNull());
		AssertTrue(pPage->IsTransient());
		AssertFalse(pScene->IsTransient());
		AssertString(SCULPT_SCENE_NAME, pScene->GetName());
		AssertTrue(ORoot()->GetAll()->Contains(pScene));
		AssertSize(1, pScene->NumObjects());
		AssertSize(1, pScene->NumMaterials());
		AssertTrue(pPage->GetCurrent() == pScene->GetObjectAt(0));
		AssertString("Sphere01", pPage->GetCurrent()->mszName.Text());
		AssertTrue(pPage->GetCurrent()->mpParent.IsNull());
		AssertFalse(pPage->GetCurrent()->IsTransient());
		pObject = pPage->GetCurrent()->mpObject;
		AssertFalse(pObject->IsTransient());
		AssertTrue(pObject->mpMaterial == pScene->GetMaterialAt(0));
		AssertString("Marble01", pObject->mpMaterial->mszName.Text());
		AssertTrue(pObject->mpMaterial->mpGraph == pNodes->GetGraph());
		AssertFalse(pObject->mpMaterial->mpGraph->IsTransient());
		AssertInt(SS_Sphere, pPage->GetShapeBase()->GetShape());
		AssertTrue(pObject->mpModifiers.IsNotNull());
		AssertFalse(pObject->mpModifiers->IsTransient());
		AssertTrue(pObject->mpModifiers->Same(&pPage->GetMeshEditor()));

		//Another graph, and back: it holds the one shown, persistent as the graph it replaced.
		pGraph = pNodes->GetGraph();
		pPage->WeatherMaterial();
		AssertTrue(pObject->mpMaterial->mpGraph == pNodes->GetGraph());
		AssertTrue(pObject->mpMaterial->mpGraph != pGraph);
		AssertTrue(pPage->Undo());
		AssertTrue(pObject->mpMaterial->mpGraph == pNodes->GetGraph());
		AssertFalse(pObject->mpMaterial->mpGraph->IsTransient());

		//A modifier added, undone and redone: the object's modifiers, persistent, the steps'.
		pKept = pObject->mpModifiers;
		AssertTrue(pModifiers->AddModifier(SculptTestListed("Edge collapse")));
		AssertTrue(pObject->mpModifiers != pKept);
		AssertInt(1, pObject->mpModifiers->NumModifiers());
		AssertFalse(pObject->mpModifiers->IsTransient());
		AssertTrue(pPage->Undo());
		AssertTrue(pObject->mpModifiers == pKept);
		AssertInt(0, pObject->mpModifiers->NumModifiers());
		AssertTrue(pPage->Redo());
		AssertInt(1, pObject->mpModifiers->NumModifiers());
		pKept = NULL;

		//The Shape makes another base, a step undone with the rest; the spheres dropped are kept in it.
		pPage->GetPanel()->SetShape(SS_Box);
		pPage->PanelChanged();
		AssertInt(SS_Box, pPage->GetShapeBase()->GetShape());
		AssertString("Box", pPage->GetModifierPanel()->GetBaseName());
		AssertTrue(pPage->Undo());
		AssertInt(SS_Sphere, pPage->GetShapeBase()->GetShape());
		AssertInt(SS_Sphere, pPage->GetPanel()->GetShape());
		AssertString("Sphere", pPage->GetModifierPanel()->GetBaseName());
		AssertTrue(pPage->Redo());
		AssertInt(SS_Box, pPage->GetPanel()->GetShape());
		AssertTrue(pPage->Undo());

		//Saved, another material, then opened: what's read takes the scene's place, and the root holds no more.
		AssertTrue(pPage->Save(szFile));
		pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4));
		AssertTrue(pObject->mpMaterial->mpGraph == pNodes->GetGraph());
		pGraph = pNodes->GetGraph();
		uiRootObjects = ORoot()->NumObjects();
		pScene = NULL;
		pObject = NULL;
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		pScene = pPage->GetScene();
		AssertTrue(pNodes->GetGraph() != pGraph);
		AssertTrue(pPage->GetCurrent() == pScene->GetObjectAt(0));
		AssertTrue(pPage->GetCurrent()->mpObject->mpMaterial->mpGraph == pNodes->GetGraph());
		AssertInt(1, pPage->GetCurrent()->mpObject->mpModifiers->NumModifiers());
		AssertTrue(ORoot()->GetAll()->Contains(pScene));
		AssertSize(uiRootObjects, ORoot()->NumObjects());

		pScene = NULL;
		pGraph = NULL;
		pModifiers = NULL;
		pNodes = NULL;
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
// Nothing current: the Modify tab and the node editor are empty, and
// what would change the current object does nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptPageNothingCurrent(Ptr<CSculptPage> pPage)
{
	CChars	szStatus;
	size	uiDone;

	AssertTrue(pPage->GetCurrent().IsNull());
	AssertTrue(pPage->GetCurrentObject().IsNull());
	AssertTrue(pPage->GetCurrentMaterial().IsNull());
	AssertTrue(pPage->GetMeshEditor().IsNull());
	AssertTrue(pPage->GetBake().IsNull());
	AssertTrue(pPage->GetShape().IsNull());
	AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
	AssertSize(0, pPage->GetNodes()->GetEditor()->NumNodes());
	AssertInt(0, pPage->GetModifierPanel()->NumModifiers());
	AssertTrue(pPage->GetModifierPanel()->GetParameterField(0).IsNull());

	uiDone = pPage->GetHistory()->NumDone();
	AssertFalse(pPage->GetModifierPanel()->AddModifier(SculptTestListed("Edge collapse")));
	pPage->GetModifierPanel()->SetShowEndResult(false);
	pPage->GetModifierPanel()->SetShowEndResult(true);
	pPage->GetPanel()->SetShape(SS_Box);
	pPage->PanelChanged();
	pPage->GetPanel()->SetShape(SS_Sphere);
	pPage->PanelChanged();
	pPage->GetNodes()->SetDisplacement(0.1f);
	pPage->WeatherMaterial();
	pPage->SetMaterial(MakeSolidMarble(LT_Persistent, 1));
	pPage->Clear();
	AssertFalse(pPage->DropSphere(100, 100));
	AssertInt(0, pPage->NumSpheres());
	AssertFalse(pPage->ExportMaterial("Output" _FS_ "TestSculptPageNone" _FS_ "Material"));
	AssertFalse(pPage->ImportMaterial("Output" _FS_ "TestSculptPageNone" _FS_ "Material"));
	AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
	AssertSize(uiDone, pPage->GetHistory()->NumDone());
	pPage->BakeFine();

	szStatus.Init();
	pPage->MakeStatus(&szStatus, false);
	AssertTrue(StringStartsWith(szStatus.Text(), (pPage->GetScene()->NumObjects() == 1) ? "Sculpt: 1 object" : "Sculpt: 0 objects"));
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object deleted leaves none, undone it's current again with
// its stack and graph, and the page works with none (above).  A scene of
// no object is saved and opened, and an object added isn't selected.
// One with no material shows no graph, and is made; given one it has its
// graph.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPageNone(void)
{
	char		szDirectory[] = "Output" _FS_ "TestSculptPageNone";
	char		szFile[] = "Output" _FS_ "TestSculptPageNone" _FS_ "Empty";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pBare;
		Ptr<CSculptObject>			pObject;
		Ptr<CSculptGraph>			pGraph;
		SDialogLook					sLook;
		ESculptOpen					eOpen;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptPageNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = SculptTestPage(pWindow, &sLook, pFontColours, false);
		pWindow->SetContainer(pPage);
		pWindow->Layout();

		//Deleted, undone, redone.
		pFirst = pPage->GetCurrent();
		pGraph = pPage->GetNodes()->GetGraph();
		AssertTrue(pPage->GetModifierPanel()->AddModifier(SculptTestListed("Edge collapse")));
		AssertTrue(pPage->RemoveObject(pFirst));
		AssertSize(0, pPage->GetScene()->NumObjects());
		TestSculptPageNothingCurrent(pPage);
		AssertTrue(pPage->Undo());
		AssertTrue(pPage->GetCurrent() == pFirst);
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertInt(1, pPage->GetModifierPanel()->NumModifiers());
		AssertTrue(pPage->GetMeshEditor().IsNotNull());
		AssertTrue(pFirst->mpObject->mpModifiers->Same(&pPage->GetMeshEditor()));
		AssertTrue(pPage->Undo());  //The modifier, of the editor there is now.
		AssertInt(0, pPage->GetModifierPanel()->NumModifiers());
		AssertTrue(pPage->Redo());
		AssertTrue(pPage->Redo());
		TestSculptPageNothingCurrent(pPage);

		//None current, with the object still in the scene: its whole stack is drawn, though only part of it was shown.
		AssertTrue(pPage->Undo());
		pPage->GetModifierPanel()->Select(-1);
		pPage->GetModifierPanel()->SetShowEndResult(false);
		AssertTrue(pPage->GetMeshEditor()->mcModifiers.GetShown() != MESH_MODIFIER_STACK_ALL);
		pPage->SetCurrent(Ptr<CSculptInstance>());
		AssertTrue(pPage->GetBuilder()->FindBuilt(pFirst->mpObject)->mpEditor->mcModifiers.GetShown() == MESH_MODIFIER_STACK_ALL);
		AssertTrue(pPage->GetMeshEditor().IsNull());
		pPage->SetCurrent(pFirst);
		AssertInt(1, pPage->GetModifierPanel()->NumModifiers());
		AssertTrue(pPage->GetNodes()->GetGraph() == pGraph);
		AssertTrue(pPage->RemoveObject(pFirst));

		//A scene of no object, saved and opened.
		AssertTrue(pPage->Save(szFile));
		SculptTestNewScene(pPage, 0);
		AssertTrue(pPage->GetCurrent().IsNotNull());
		eOpen = SOP_None;
		AssertTrue(pPage->Open(szFile, &eOpen));
		SculptTestSelectFirst(pPage);
		AssertInt(SOP_Opened, eOpen);
		AssertSize(0, pPage->GetScene()->NumObjects());
		TestSculptPageNothingCurrent(pPage);

		//One with no material, the first added: made, and with no graph once it's current.
		pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Box, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>());
		pBare = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
		AssertString("Box01", pBare->mszName.Text());
		TestSculptPageNothingCurrent(pPage);
		pPage->SetCurrent(pBare);
		AssertTrue(pPage->GetCurrentMaterial().IsNull());
		AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
		AssertInt(SS_Box, pPage->GetPanel()->GetShape());
		AssertString("Box", pPage->GetModifierPanel()->GetBaseName());
		pPage->WeatherMaterial();
		AssertTrue(pPage->GetNodes()->GetGraph().IsNull());
		AssertTrue(pPage->GetModifierPanel()->AddModifier(SculptTestListed("Edge collapse")));
		AssertTrue(pPage->Undo());
		pPage->BakeFine();
		AssertTrue(pPage->Save(szFile));
		pBare = NULL;
		pObject = NULL;
		AssertTrue(pPage->Open(szFile));
		SculptTestSelectFirst(pPage);
		AssertTrue(pPage->GetCurrentObject().IsNotNull());
		AssertTrue(pPage->GetCurrentMaterial().IsNull());

		//Given one.
		pPage->SetMaterial(MakeSolidRust(LT_Persistent, 4));
		AssertTrue(pPage->GetCurrentMaterial().IsNotNull());
		AssertTrue(pPage->GetCurrentMaterial()->mpGraph == pPage->GetNodes()->GetGraph());
		pPage->WeatherMaterial();
		AssertTrue(pPage->Undo());
		pPage->BakeFine();

		//Added with one current: that one still is.
		pBare = pPage->GetCurrent();
		pPage->AddObject(NULL, pBare->mpObject, Ptr<CSculptInstance>());
		AssertTrue(pPage->GetCurrent() == pBare);

		pFirst = NULL;
		pBare = NULL;
		pGraph = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPage(void)
{
	BeginTests();

	TestSculptPageSpheres();
	TestSculptPageKeymap();
	TestSculptPageModify();
	TestSculptPageModifyBaked();
	TestSculptPageFile();
	TestSculptPageScene();
	TestSculptPageNone();
	TestSculptPageRebaked(false, false);
	TestSculptPageRebaked(false, true);
	TestSculptPageNormals(false);
#ifndef __SANITIZE_THREAD__
	//The driver Vulkan finds has threads of its own, which ThreadSanitizer stops in.
	TestSculptPageRebaked(true, false);
	TestSculptPageRebaked(true, true);
	TestSculptPageNormals(true);
#endif // !__SANITIZE_THREAD__

	TestStatistics();
}

