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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/ChunkFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/Float4x4.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Instance.h"
#include "SupportLib/SceneFileGeneral.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptScene.h"
#include "SculptStartingMaterials.h"
#include "ProceduralLib/SolidChannel.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/Window.h"
#include "SculptCreateTool.h"
#include "SculptPage.h"
#include "SculptRepeat.h"


#define SCULPT_STACK_SIZE	1.0	//What a new modifier's distances are a share of, until the object's own size is known (ShowShapeInStack).
#define SCULPT_DISPLACED_NOTE	"Displaced by its material, so meshed from\nits shape, by the cells below."
#define SCULPT_NO_INSIDE_NOTE	"This has no inside: add\na Displace modifier."  //In a node, which is narrow.
#define SCULPT_SCATTER_NOTE		"A scatter has no mesh for the Displacement to move."
#define SCULPT_SLOTS_NOTE		"Not one of several: add\na Displace modifier."
#define SCULPT_MESH_NOTE		"This is a plain mesh: add\na Displace modifier."
#define SCULPT_LEAST_PERCENT	0.01f	//The least an object can be scaled to by a number: at 0 it would be flat, with no way back.
#define SCULPT_CAMERA_DISTANCE	10.0f	//From the origin, where the view starts,
#define SCULPT_CAMERA_YAW		0.5235988f	//to one side of it and from above, as 3D Studio Max's Perspective does: 30 degrees
#define SCULPT_CAMERA_PITCH		0.4363323f	//and 25.
#define SCULPT_CAMERA_FOV		(3.14159265f / 3.0f)


//////////////////////////////////////////////////////////////////////////
//
// What the view's Zoom Extents fits and its orbit turns about, pvPage the
// page.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptFocus(SFloat32Vec3* psCentre, float32* pfRadius, void* pvPage)
{
	return ((CSculptPage*)pvPage)->GetFocus(psCentre, pfRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// bVulkan false has the view drawn by the rasteriser without a device
// for Vulkan being looked for: the tests.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, bool bVulkan, Ptr<CFont> pTurnedFont)
{
	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	AddSculptConstructors();  //For Open: they can't be added once objects are shared between threads, as a queue's are.
	SetSculptSchemaIdentity();  //For Open, Save and Export Material: what the page reads and writes is of Sculpt's schema.
	mpsLook = psLook;
	mbCloneInstances = false;
	miSlot = 0;
	mbCoarse = false;
	mbShowing = false;
	mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;
	msPrioritised.Init();
	muiMakingShown = 0;
	mbExportWritten = false;
	mcExported.Init();

	meAxes = SA_World;
	meCentreOfOne = SC_Pivot;
	meCentreOfSeveral = SC_Selection;
	mbPivotOnly = false;
	mpStatusBar = OTMalloc<CSculptStatusBar>(pWindow, psLook, pFontColours, this);

	MakeViews(bVulkan);
	mapModified.Init();
	mbApplying = false;
	mbStacksApplied = false;
	mbBuiltApplied = false;
	mbLocked = false;
	meShow = SSH_Baked;
	mpTool = OTMalloc<CSculptSelectTool>();
	mszPrompt = NULL;
	mszNotice.Init();
	KeysChanged();

	MakeNodeEditor();
	mpPanel = OTMalloc<CSculptPanel>(pWindow, psLook->pcTheme);
	mpPanel->GetChangeEvent()->Add(this, &CSculptPage::PanelChanged);
	mpPanel->GetViewChangeEvent()->Add(this, &CSculptPage::ViewChanged);
	ViewChanged();
	MakeCreateTab();
	MakeModifyTab();
	MakeHierarchyTab();
	mpTabs = OTMalloc<CTabbedContainer>(pWindow, psLook->pcTheme);
	mpTabs->GetSelectionEvent()->Add(this, &CSculptPage::TabChosen);
	mpTabs->AddTab("Create", mpCreatePane);
	mpTabs->AddTab("Modify", mpModify);
	mpTabs->AddTab("Hierarchy", mpHierarchy);
	mpMaterialForm = OTMalloc<CSculptMaterialForm>(pWindow, psLook, this, mpNodes);
	mpTabs->AddTab("Material", mpMaterialForm);
	mpTabs->AddTab("Settings", mpPanel);

	mpExplorer = OTMalloc<CSculptExplorer>(pWindow, psLook, this);
	mpMaterialList = OTMalloc<CSculptMaterialList>(pWindow, psLook, this);
	mpLayout = OTMalloc<CSculptLayout>(pWindow, psLook->pcTheme, mpViews, mpExplorer, mpMaterialList, mpTabs, mpEditor, pTurnedFont);
	mpLayout->Show(SPN_Explorer, false);  //A page starts without them; Sculpt shows them.
	mpLayout->Show(SPN_Materials, false);
	mpLayout->GetShownEvent()->Add(this, &CSculptPage::PaneShown);
	AddComponent(mpLayout->GetArea(), 0, 0, 1, 1, 1, 1);
	AddComponent(mpStatusBar, 0, 1, 1, 1, 1, 0);

	mpQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
	mpHistory = OTMalloc<CSculptHistory>(SCULPT_UNDO_LEVELS);
	MakeDrawnScene();
	NewScene();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The views, and what the page draws over the scene in each: the brackets
// round what is selected, and its tool's lines.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeViews(bool bVulkan)
{
	Ptr<CSceneView>	pView;
	size			i;

	mpViews = OTMalloc<CSceneViews>(mpWindow, mpsLook->pcTheme, &mpStatusBar->GetStatus());
	mpViews->GetViewed()->UseVulkan(bVulkan);
	mpViews->GetViewed()->GetMeshesWantedEvent()->Add(this, &CSculptPage::GiveMeshes);
	mpViews->GetActivatedEvent()->Add(this, &CSculptPage::ViewActivated);
	mpBrackets = OTMalloc<CRenderLines>(false);
	mpToolLines = OTMalloc<CRenderLines>(true);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		pView = mpViews->GetView(i);
		pView->GetLeftEvent()->Add(this, &CSculptPage::LeftButton);
		pView->GetRightEvent()->Add(this, &CSculptPage::RightClicked);
		pView->GetDraw()->SetTripodShown(true);
		pView->GetDraw()->GetDrawingEvent()->Add(this, &CSculptPage::MakeLines);
		pView->GetDraw()->AddLines(mpBrackets);
		pView->GetDraw()->AddLines(mpToolLines);
		pView->GetDraw()->SetFocus(SculptFocus, this);
		pView->GetDraw()->SetEdgeColour(EdgeColour, this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeNodeEditor(void)
{
	mpEditor = OTMalloc<CNodeEditor>(mpWindow, mpsLook->pcTheme);
	mpNodes = OTMalloc<CSculptNodes>(mpEditor);
	mpNodes->GetChangeEvent()->Add(this, &CSculptPage::MaterialChanged);
	mpNodes->GetEditEvent()->Add(this, &CSculptPage::NodesEdited);
	mpNodes->GetOutputSetEvent()->Add(this, &CSculptPage::OutputSet);
	AddInputAction(CIC_Undo, this, &CSculptPage::UndoCommand);  //Wherever in the page the focus is, the node editor too.
	AddInputAction(CIC_Redo, this, &CSculptPage::RedoCommand);
	mpEditorUndo = mpEditor->AddInputAction(CIC_Undo, this, &CSculptPage::UndoCommand);
	mpEditorRedo = mpEditor->AddInputAction(CIC_Redo, this, &CSculptPage::RedoCommand);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeCreateTab(void)
{
	mpCreate = OTMalloc<CSculptCreatePanel>(mpWindow, mpsLook);
	mpCreate->GetKindEvent()->Add(this, &CSculptPage::CreateClicked);
	mpCreate->GetSettingEvent()->Add(this, &CSculptPage::CreateSettingChanged);
	mpCreate->GetPresetEvent()->Add(this, &CSculptPage::CreatePresetChosen);
	mpCreate->GetTypedEvent()->Add(this, &CSculptPage::CreateTyped);
	mpCreate->GetCompoundButton()->GetClickEvent()->Add(this, &CSculptPage::CompoundCommand);
	mpCreate->GetScatterButton()->GetClickEvent()->Add(this, &CSculptPage::ScatterCommand);
	mpCreatePane = OTMalloc<CScrollPane>(mpWindow, mpsLook->pcTheme);
	mpCreatePane->SetContent(mpCreate);
	mpCreatePane->SetPolicy(SBO_Horizontal, SPP_Never);
	mpCreatePane->SetBesideBar(true);
	mpCreatePane->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpCreate->GetNameRow()->GetNameEvent()->Add(this, &CSculptPage::NameEdited);
	mpCreate->GetNameRow()->GetColourEvent()->Add(this, &CSculptPage::ColourEdited);
}


//////////////////////////////////////////////////////////////////////////
//
// Its rows but for the name's and the stack are put in by ShowModifyRow.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeModifyTab(void)
{
	mpModifiers = OTMalloc<CModifierStackPanel>(mpWindow, mpsLook);
	mpModifiers->SetFixed(SCULPT_SHAPE_MODIFIERS, SCULPT_BAKE_MODIFIERS);
	mpModifiers->SetInstanced(false);  //Each CSculptObject keeps its own.
	mpModifiers->SetCountsShown(false);  //They'd make the mesh with the page's stack, which the queue makes.
	mpModifiers->GetChangeEvent()->Add(this, &CSculptPage::ModifiersChanged);
	mpNameRow = OTMalloc<CSculptNameRow>(mpWindow, mpsLook);
	mpNameRow->GetNameEvent()->Add(this, &CSculptPage::NameEdited);
	mpNameRow->GetColourEvent()->Add(this, &CSculptPage::ColourEdited);
	mpUnique = MakeButton("Make Unique", &CSculptPage::MakeUniqueCommand);
	mpUniqueRow = OTMalloc<CGridContainer>(mpWindow);
	mpUniqueRow->AddComponent(mpUnique, 0, 0, 1, 1, 1, 0);
	mpUniqueRow->AddGap(0, 1, 1, mpsLook->pcTheme->GetMetric(TM_DialogRowGap));
	mpUniqueRow->SetInsets(4, 0, 4, 0);
	mpUniqueRow->SetAlignment(CSH_Stretch, CSV_Center);
	mpModify = OTMalloc<CGridContainer>(mpWindow);
	mpModify->AddComponent(mpNameRow, 0, SMR_Name, 1, 1, 1, 0);
	mpModify->AddGap(0, SMR_NameGap, 1, mpsLook->pcTheme->GetMetric(TM_DialogRowGap));
	mpOperandForm = OTMalloc<CSculptOperandForm>(mpWindow, mpsLook, this);
	mpSlots = OTMalloc<CSculptSlotList>(mpWindow, mpsLook, this);
	mpSlots->SetInsets(4, 0, 4, mpsLook->pcTheme->GetMetric(TM_DialogRowGap));
	mpSurroundings = OTMalloc<CSculptSurroundingsForm>(mpWindow, mpsLook, this);
	mpScatterForm = OTMalloc<CSculptScatterForm>(mpWindow, mpsLook, this);
	mpTileForm = OTMalloc<CSculptTileForm>(mpWindow, mpsLook);
	mpPresets = OTMalloc<CSculptPresetForm>(mpWindow, mpsLook);
	mpPresets->SetInsets(4, 0, 4, mpsLook->pcTheme->GetMetric(TM_DialogRowGap));
	mpPresets->GetChosenEvent()->Add(this, &CSculptPage::PresetChosen);
	mpModify->AddComponent(mpModifiers, 0, SMR_Stack, 1, 1, 1, 1);  //Under the rows ShowModifyRow puts there.
	mpModify->SetAlignment(CSH_Stretch, CSV_Stretch);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeHierarchyTab(void)
{
	Ptr<CForm>	pPivot;

	mpPivotOnly = MakeButton("Affect Pivot Only", &CSculptPage::PivotOnlyClicked);
	mpResetPivot = MakeButton("Reset Pivot", &CSculptPage::ResetPivot);
	pPivot = OTMalloc<CForm>(mpWindow, mpsLook);
	pPivot->AddDivider("Adjust Pivot");
	pPivot->AddRow(NULL, mpPivotOnly);
	pPivot->AddRow(NULL, mpResetPivot);
	mpResetXForm = MakeButton("Reset XForm", &CSculptPage::ResetXFormClicked);
	pPivot->AddDivider("Adjust Transform");
	pPivot->AddRow(NULL, mpResetXForm);
	mpHierarchy = OTMalloc<CGridContainer>(mpWindow);
	mpHierarchy->AddComponent(pPivot, 0, 0, 1, 1, 1, 0);
	mpHierarchy->AddComponent(OTMalloc<CLabel>(mpWindow, mpsLook->pcTheme->GetFont(), ""), 0, 1, 1, 1, 1, 1);  //What room is left is under the rows.
	mpHierarchy->SetInsets(4, 6, 4, 6);
	mpHierarchy->SetAlignment(CSH_Stretch, CSV_Stretch);
}


//As wide as the tab it's in.
Ptr<CButton> CSculptPage::MakeButton(const char* szCaption, void (CSculptPage::*fClicked)(void))
{
	Ptr<CButton>	pButton;

	pButton = OTMalloc<CButton>(mpWindow, mpsLook->pcTheme, szCaption);
	pButton->SetAlignment(CSH_Stretch, CSV_Center);
	pButton->GetClickEvent()->Add(this, fClicked);
	return pButton;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpStatusBar);
	M_Pointer(mpViews);
	M_Pointer(mpLayout);
	M_Pointer(mpEditor);
	M_Pointer(mpNodes);
	M_Pointer(mpExplorer);
	M_Pointer(mpMaterialList);
	M_Pointer(mpCreate);
	M_Pointer(mpCreatePane);
	M_Pointer(mpNameRow);
	M_Pointer(mpPanel);
	M_Pointer(mpModifiers);
	M_Pointer(mpModify);
	M_Pointer(mpHierarchy);
	M_Pointer(mpUniqueRow);
	M_Pointer(mpOperandForm);
	M_Pointer(mpSlots);
	M_Pointer(mpSurroundings);
	M_Pointer(mpScatterForm);
	M_Pointer(mpTileForm);
	M_Pointer(mpMaterialForm);
	M_Pointer(mpPresets);
	M_Pointer(mpUnique);
	M_Pointer(mpClones);
	U_Bool(mbCloneInstances);
	U_Pointer(mpsLook);
	M_Pointer(mpTabs);
	M_Pointer(mpBuilder);
	M_Pointer(mpQueue);
	W_Pointer(mwCommands);
	M_Pointer(mpHistory);
	M_Pointer(mpEditorUndo);
	M_Pointer(mpEditorRedo);
	M_Pointer(mpScene);
	M_Pointer(mpSelection);
	M_Pointer(mpCurrent);
	M_Pointer(mpMaterial);
	U_Bool(mbMaterialChosen);
	U_Int32(miSlot);
	M_Pointer(mpMade);
	M_Embedded(mapModified);
	U_Bool(mbLocked);
	U_Enum(meShow);
	M_Pointer(mpTool);
	U_Pointer(mszPrompt);
	U_String(mszNotice);
	U_Enum(meAxes);
	U_Enum(meCentreOfOne);
	U_Enum(meCentreOfSeveral);
	U_Bool(mbPivotOnly);
	M_Pointer(mpPivotOnly);
	M_Pointer(mpResetPivot);
	M_Pointer(mpResetXForm);
	M_Pointer(mpBrackets);
	M_Pointer(mpToolLines);
	U_Bool(mbShowing);
	U_Bool(mbApplying);
	U_Bool(mbStacksApplied);
	U_Bool(mbBuiltApplied);
	U_Bool(mbCoarse);
	U_Unknown(STurntable, msPrioritised);
	U_Size(muiMakingShown);
	M_Pointer(mpExport);
	U_Bool(mbExportWritten);
	U_Unknown(CComponentEvent<CSculptPage>, mcExported);
	U_Float32(mfTexelsPerUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// The views and the nodes may outlive the page (something else may hold
// them), so it's no longer told of clicks and changes; nor is the whole
// bake still to come.  A started queue finishes what it was given
// without the page: it holds the jobs itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Free(void)
{
	Ptr<CSceneView>	pView;
	size			i;

	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
		if (mpClones.IsNotNull())
		{
			mpWindow->CancelPosted(&mpClones);
		}
	}
	if (mpViews.IsNotNull())
	{
		mpViews->GetViewed()->GetMeshesWantedEvent()->Remove(this);
		mpViews->GetActivatedEvent()->Remove(this);
		for (i = 0; i < SCENE_VIEWS_NUM; i++)
		{
			pView = mpViews->GetView(i);
			pView->GetLeftEvent()->Remove(this);
			pView->GetRightEvent()->Remove(this);
			pView->GetDraw()->GetDrawingEvent()->Remove(this);
			pView->GetDraw()->SetFocus(NULL, NULL);
			pView->GetDraw()->SetEdgeColour(NULL, NULL);
		}
	}
	if (mpNodes.IsNotNull())
	{
		mpNodes->GetChangeEvent()->Remove(this);
		mpNodes->GetEditEvent()->Remove(this);
		mpNodes->GetOutputSetEvent()->Remove(this);
	}
	if (mpEditor.IsNotNull())
	{
		mpEditor->RemoveInputAction(mpEditorUndo);
		mpEditor->RemoveInputAction(mpEditorRedo);
	}
	if (mpPanel.IsNotNull())
	{
		mpPanel->GetChangeEvent()->Remove(this);
		mpPanel->GetViewChangeEvent()->Remove(this);
	}
	if (mpModifiers.IsNotNull())
	{
		mpModifiers->GetChangeEvent()->Remove(this);
	}
	if (mpCreate.IsNotNull())
	{
		mpCreate->GetKindEvent()->Remove(this);
		mpCreate->GetSettingEvent()->Remove(this);
		mpCreate->GetTypedEvent()->Remove(this);
		mpCreate->GetPresetEvent()->Remove(this);
		mpCreate->GetCompoundButton()->GetClickEvent()->Remove(this);
		mpCreate->GetScatterButton()->GetClickEvent()->Remove(this);
		mpCreate->GetNameRow()->GetNameEvent()->Remove(this);
		mpCreate->GetNameRow()->GetColourEvent()->Remove(this);
	}
	if (mpNameRow.IsNotNull())
	{
		mpNameRow->GetNameEvent()->Remove(this);
		mpNameRow->GetColourEvent()->Remove(this);
	}
	if (mpUnique.IsNotNull())
	{
		mpUnique->GetClickEvent()->Remove(this);
	}
	if (mpPresets.IsNotNull())
	{
		mpPresets->GetChosenEvent()->Remove(this);
	}
	if (mpResetXForm.IsNotNull())
	{
		mpPivotOnly->GetClickEvent()->Remove(this);
		mpResetPivot->GetClickEvent()->Remove(this);
		mpResetXForm->GetClickEvent()->Remove(this);
	}
	if (mpTabs.IsNotNull())
	{
		mpTabs->GetSelectionEvent()->Remove(this);
	}
	if (mpLayout.IsNotNull())
	{
		mpLayout->GetShownEvent()->Remove(this);
	}
	mszNotice.Kill();
	mcExported.Kill();
	CGridContainer::Free();
}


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
		mpQueue->DropAll();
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
	Rebake(true, SRB_All);
	mpHistory->Clear();
	KeepGraph();
}


//////////////////////////////////////////////////////////////////////////
//
// Only pObject is selected, or nothing for NULL, and it's the current
// object.  Not a step: what a scene is shown with.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetCurrent(Ptr<CSculptInstance> pObject)
{
	mpSelection = OLMalloc<CSculptSelection>(Lifetime(), pObject);
	ShowSelection();
	ShowCurrent(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
// pSelection is what's selected, and its last object the current one.
// Not a step: a step's doing, undoing or redoing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplySelection(Ptr<CSculptSelection> pSelection)
{
	mpSelection = pSelection;
	ShowSelection();
	ShowCurrent(mpSelection->GetLast());
}


//////////////////////////////////////////////////////////////////////////
//
// pSelection is what's selected now, as a step that only selects.  False,
// and no step, if that's what was.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Select(Ptr<CSculptSelection> pSelection)
{
	Ptr<CSculptStep>	pStep;

	if (mpSelection->IsSame(pSelection))
	{
		return false;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Select", false, true);
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pSelection));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every object that can be selected is, or none, or those that weren't
// (Edit's Select All, Select None and Select Invert, as Max's).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectAll(void) { SelectAllBut(Ptr<CSculptSelection>()); }
void CSculptPage::SelectNone(void) { Select(OLMalloc<CSculptSelection>(Lifetime())); }
void CSculptPage::SelectInvert(void) { SelectAllBut(mpSelection); }


//////////////////////////////////////////////////////////////////////////
//
// Every object that can be selected is, but those of pBut (NULL for none).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectAllBut(Ptr<CSculptSelection> pBut)
{
	Ptr<CSculptSelection>	pSelection;
	Ptr<CSculptInstance>	pObject;
	size					i;

	pSelection = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		if (IsSelectable(pObject) && (pBut.IsNull() || !pBut->Has(pObject)))
		{
			pSelection->AddNew(pObject);
		}
	}
	Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// The view shows what's selected now.  With nothing, there's nothing for
// the lock to keep.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowSelection(void)
{
	mpBuilder->SetSelected(mpSelection);
	mpViews->LinesChanged();
	mpExplorer->Changed(false);
	mpStatusBar->Changed();
	if (!HasSelection())
	{
		mbLocked = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Selection Lock Toggle: while it's on, clicks and rectangles in
// the view select nothing else.  Edit's commands and undoing still do.
// It can't be put on with nothing selected.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetSelectionLocked(bool bLocked) { mbLocked = bLocked && HasSelection(); }
bool CSculptPage::IsSelectionLocked(void) { return mbLocked; }
void CSculptPage::LockCommand(void) { SetSelectionLocked(!mbLocked); }


//////////////////////////////////////////////////////////////////////////
//
// Max's Isolate Selection: everything but what's selected is hidden until
// the command is given again, or there's another scene.  It's how the
// scene is looked at, and not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::IsolateCommand(void)
{
	if (mpBuilder->IsIsolated())
	{
		mpBuilder->EndIsolate();
	}
	else if (!mpBuilder->Isolate())
	{
		return;
	}
	mpViews->GetViewed()->SceneChanged(NULL);
	Prioritise(true);
}


bool CSculptPage::IsIsolated(void) { return mpBuilder->IsIsolated(); }


//////////////////////////////////////////////////////////////////////////
//
// The middle of what's selected and the radius of a sphere about it.
// False with nothing selected that has a size.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::GetFocus(SFloat32Vec3* psCentre, float32* pfRadius)
{
	SFloat32Bounds	sWorld;
	SFloat32Vec3	sSize;

	if (!mpBuilder->GetSelectedBounds(&sWorld))
	{
		return false;
	}
	sWorld.GetCenter(psCentre);
	sWorld.GetSize(&sSize);
	*pfRadius = sqrtf(sSize.x * sSize.x + sSize.y * sSize.y + sSize.z * sSize.z) * 0.5f;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The left button was clicked at the view's x, y: the object there that
// may be selected is, alone, or nothing if there's none.  bAdd adds it to
// what's selected, or takes it out if it is, as Max's Control does;
// bRemove takes it out.  A click on nothing with either changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectAt(int32 x, int32 y, bool bAdd, bool bRemove)
{
	Ptr<CSculptSelection>	pSelection;
	Ptr<CSculptInstance>	pObject;

	if (mbLocked)
	{
		return;
	}
	pObject = PickObject(x, y, true);
	if (!bAdd && !bRemove)
	{
		pSelection = OLMalloc<CSculptSelection>(Lifetime());
		if (pObject.IsNotNull())
		{
			pSelection->AddNew(FindOperandAt(pObject, x, y));
		}
	}
	else
	{
		if (pObject.IsNull())
		{
			return;
		}
		pSelection = OLMalloc<CSculptSelection>(Lifetime(), mpSelection);
		if (!pSelection->Remove(pObject) && !bRemove)
		{
			pSelection->AddNew(pObject);
		}
	}
	Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// A rectangle was dragged from psFrom to psTo: the objects it meets that
// may be selected are, in the scene's order, alone, or added to what is
// selected, or taken out of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectInside(SInt32Vec2* psFrom, SInt32Vec2* psTo, bool bAdd, bool bRemove)
{
	SRenderLinesView			sView;
	CArray<CSculptInstance>		apInside;
	Ptr<CSculptSelection>		pInside;
	Ptr<CSculptSelection>		pSelection;
	Ptr<CSculptInstance>		pObject;
	size						i;

	if (mbLocked || !GetView()->GetDraw()->GetLinesView(&sView))
	{
		return;
	}
	apInside.Init();
	mpBuilder->FindInside(&apInside, &sView, psFrom, psTo);
	pSelection = (bAdd || bRemove) ? OLMalloc<CSculptSelection>(Lifetime(), mpSelection) : OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < apInside.NumElements(); i++)
	{
		pObject = apInside.Get(i);
		if (!IsSelectable(pObject))
		{
			continue;
		}
		if (bRemove)
		{
			pSelection->Remove(pObject);
		}
		else if (bAdd)
		{
			pSelection->Add(pObject);
		}
		else
		{
			pSelection->AddNew(pObject);
		}
	}
	apInside.Kill();
	Select(pSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// If any of pObjects is selected, pStep has it not be, before what else the step
// does: undone, it's selected again last.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddDeselect(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptSelection>	pAfter;
	bool					bChanged;
	size					i;

	pAfter = OLMalloc<CSculptSelection>(Lifetime(), mpSelection);
	bChanged = false;
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		bChanged |= pAfter->Remove(pObjects->GetObjectAt(i));
	}
	if (bChanged)
	{
		pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	}
}


bool CSculptPage::IsSelectable(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptPlaced>	pPlaced;

	if (pObject->mbHidden || pObject->mbFrozen)
	{
		return false;
	}
	if (!mpBuilder->IsIsolated())
	{
		return true;
	}
	pPlaced = mpBuilder->FindPlaced(pObject);
	return pPlaced.IsNotNull() && pPlaced->IsShown();
}
Ptr<CSculptSelection> CSculptPage::GetSelection(void) const { return mpSelection; }


//////////////////////////////////////////////////////////////////////////
//
// pObject is the current object: the Modify tab shows its stack and the
// other selected objects', the node editor its material's graph, moved to
// only if it's another, and the panel its shape; NULL, or an object with
// no material, leaves empty what there's none of.  Not a step, and
// nothing is baked: but if the tab showed only part of the stacks it had
// ("Show end result" off), they're made whole again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowCurrent(Ptr<CSculptInstance> pObject)
{
	bool	bOther;

	if ((mapModified.NumElements() > 0) && (mapModified.Get(0)->mpEditor->mcModifiers.GetShown() != MESH_MODIFIER_STACK_ALL))
	{
		mpModifiers->SetShowEndResult(true);
	}

	bOther = (mpCurrent != pObject);
	mpCurrent = pObject;
	if (mpMade != pObject)
	{
		mpMade = NULL;
	}
	ShowNames();
	ShowStacks();
	if (GetMeshEditor().IsNotNull())
	{
		ShowShapeInStack(GetShape());
	}
	ShowMade();
	EndUnusableTool();

	if (!mbMaterialChosen || (bOther && pObject.IsNotNull()))
	{
		mbMaterialChosen = false;
		ShowMaterial(GetCurrentMaterial());
	}
	ShowModifyRows();
	ShowStatus(false);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial, one of the scene's or NULL for none, is in the node editor, and
// is the list's row.  The editor is only given its graph if it's another, as
// it frames what it's given.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowMaterial(Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptGraph>	pGraph;

	mpMaterial = pMaterial;
	if (pMaterial.IsNotNull())
	{
		pGraph = pMaterial->mpGraph;
		mpNodes->ShowImageSize(pMaterial->mfTexelsPerUnit, pMaterial->miLargestImage);
		mpNodes->ShowTwoSided(pMaterial->mbTwoSided);
	}
	mpMaterialForm->ShowName(pMaterial);
	if (mpNodes->GetGraph() != pGraph)
	{
		mpMaterialForm->CloseAll();
		mpNodes->SetGraph(pGraph);
	}
	ShowDisplaced();
	KeepGraph();
	mpMaterialList->Changed(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node says so if its Displacement doesn't move the current
// object, whose material is shown, as it has no inside to have a distance
// shape (a plane), or is a plain mesh.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowDisplaced(void)
{
	const char*			szNote;
	Ptr<CSculptBase>	pBase;

	szNote = "";
	if (mpCurrent.IsNotNull() && mpMaterial.IsNotNull() && (mpMaterial == GetCurrentMaterial()))
	{
		pBase = mpCurrent->mpObject->mpBase;
		if (!pBase->CanBeDisplaced())
		{
			szNote = pBase->GetMesh().IsNotNull() ? SCULPT_MESH_NOTE : ((pBase->NumSlots() > 1) ? SCULPT_SLOTS_NOTE : (pBase->MakesCopies() ? SCULPT_SCATTER_NOTE : SCULPT_NO_INSIDE_NOTE));
		}
	}
	mpNodes->ShowNote(szNote);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial is chosen in the list, so it's what the node editor shows
// until an object is selected; NULL for none, and it's the current
// object's again.  Not a step, as in Max.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ChooseMaterial(Ptr<CSculptMaterial> pMaterial)
{
	mbMaterialChosen = pMaterial.IsNotNull();
	ShowMaterial(mbMaterialChosen ? pMaterial : GetCurrentMaterial());
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's iSlot'th material is what the node editor shows,
// and that slot what a material is assigned to, of every selected object
// that has it.  Kept when another object is selected.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ChooseSlot(int32 iSlot)
{
	miSlot = iSlot;
	mbMaterialChosen = false;
	ShowMaterial(GetCurrentMaterial());
	ShowSlots();
}


int32 CSculptPage::GetSlotOf(Ptr<CSculptObject> pObject) { return (miSlot < pObject->NumSlots()) ? miSlot : 0; }


//////////////////////////////////////////////////////////////////////////
//
// pRow is in the Modify tab, at eRow, or isn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifyRow(Ptr<CComponent> pRow, ESculptModifyRow eRow, bool bShown)
{
	if (bShown == pRow->GetParent().IsNotNull())
	{
		return;
	}
	if (bShown)
	{
		pRow->MoveToWindow(mpModify->GetWindow());  //The panel may have been floated while the row wasn't in it.
		mpModify->AddComponent(pRow, 0, eRow, 1, 1, 1, 0);
	}
	else
	{
		mpModify->RemoveComponent(pRow);
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab's lines of whether the current object, a tile, repeats.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowTile(void)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptGraph>	pGraph;
	bool				bShown;

	pObject = GetCurrentObject();
	bShown = false;
	if (pObject.IsNotNull())
	{
		pGraph = GetGraph(pObject->GetMaterial());
		bShown = pGraph.IsNotNull() && mpTileForm->Show(&pObject->mpBase, pGraph->GetSurface());
	}
	ShowModifyRow(mpTileForm, SMR_Tile, bShown);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab's list of the current object's slots, there only if it
// has several.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowSlots(void)
{
	int32	iSlot;

	iSlot = mpCurrent.IsNull() ? 0 : GetSlotOf(mpCurrent->mpObject);
	ShowModifyRow(mpSlots, SMR_Slots, mpSlots->Show(mpCurrent, iSlot));
	mpMaterialForm->ShowSlots(mpCurrent, iSlot);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab is given the selected objects' stacks, the current
// object's first, whose values it shows.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowStacks(void)
{
	CArray<CMeshEditor>	apEditors;
	size				i;

	for (i = 0; i < mapModified.NumElements(); i++)
	{
		mapModified.Get(i)->mbModified = false;
	}
	mapModified.RemoveAll();
	AddModified(mpCurrent);
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		AddModified(mpSelection->GetObjectAt(i));
	}

	apEditors.Init();
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		apEditors.Add(mapModified.Get(i)->mpEditor);
	}
	mbShowing = true;
	mpModifiers->SetEditors(&apEditors, SCULPT_STACK_SIZE);
	mpModifiers->SetAddable(mpCurrent.IsNull() || !mpCurrent->mpObject->mpBase->MakesCopies());
	mbShowing = false;
	apEditors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddModified(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;

	if (pObject.IsNull())
	{
		return;
	}
	pBuilt = mpBuilder->FindBuilt(pObject->mpObject);
	if (pBuilt.IsNotNull() && pObject->mpObject->mpBase->MakesCopies() && (pObject != mpCurrent))
	{
		return;  //It has no modifiers, so there's nothing of its stack to share.
	}
	if (pBuilt.IsNotNull() && !pBuilt->mbModified)
	{
		pBuilt->mbModified = true;
		mapModified.Add(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The history has a copy of the shown material's graph, for the next
// edit's before, if it hasn't one yet.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepGraph(void)
{
	if (mpMaterial.IsNotNull() && mpMaterial->mpGraph.IsNotNull() && mpHistory->GetKept(mpMaterial).IsNull())
	{
		mpHistory->SetKept(mpMaterial, mpMaterial->mpGraph->Copy(Lifetime()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The builder's drawn scene, with a camera ten from the origin, looking
// at it from above and to one side, so the home grid is seen as the ground.
// Each object's instance goes in with its first mesh: until then there's
// nothing to draw.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeDrawnScene(void)
{
	Ptr<CCamera>	pCamera;
	STurntable		sStart;

	mpBuilder = OTMalloc<CSculptBuilder>(mpViews->GetViewed());

	pCamera = OTMalloc<CCamera>();
	pCamera->mfFOV = SCULPT_CAMERA_FOV;
	pCamera->mpConnection = OTMalloc<CConnection>();
	sStart.Init();
	sStart.fDistance = SCULPT_CAMERA_DISTANCE;
	sStart.fYaw = SCULPT_CAMERA_YAW;
	sStart.fPitch = SCULPT_CAMERA_PITCH;
	sStart.World(&pCamera->mpConnection->msWorldMatrix);
	pCamera->mpConnection->msLocalMatrix = pCamera->mpConnection->msWorldMatrix;
	mpBuilder->GetDrawn()->mapCameras.Add(pCamera);

	mpViews->GetViewed()->SetScene(mpBuilder->GetDrawn(), "Sculpt: nothing made");
}


//////////////////////////////////////////////////////////////////////////
//
// What the material is looked at on: the current object's base's shape
// (CSculptBase::MakeShape).  NULL for none yet, or a base of no
// mesh.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::GetShape(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	if (pObject.IsNull() || pObject->mpBase.IsNull())
	{
		return NULL;
	}
	return pObject->mpBase->MakeShape();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's base if it's a primitive.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPrimitiveBase> CSculptPage::GetPrimitiveBase(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	if (pObject.IsNull())
	{
		return NULL;
	}
	return Ptr<CSculptPrimitiveBase>(dynamic_cast<CSculptPrimitiveBase*>(&pObject->mpBase));
}


//////////////////////////////////////////////////////////////////////////
//
// What's baked of pSurface, a material's surface: it, or for one of its
// channels a grey of that channel of it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptPage::GetShown(Ptr<CSolidTexture> pSurface)
{
	if (pSurface.IsNull())
	{
		return NULL;
	}
	switch (GetBakedShow())
	{
	case SSH_Height:	return OTMalloc<CSolidChannel>(SCH_Height, pSurface);
	case SSH_Shine:		return OTMalloc<CSolidChannel>(SCH_Shine, pSurface);
	case SSH_Gloss:		return OTMalloc<CSolidChannel>(SCH_Gloss, pSurface);
	case SSH_Glow:		return OTMalloc<CSolidChannel>(SCH_Glow, pSurface);
	default:			return pSurface;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pShape moved by pSurface's height, fDisplacement times it, averaged
// over the smallest cell pEditor's stack meshes with
// (CSculptJob::Displace).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::DisplaceShape(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor)
{
	return CSculptJob::Displace(pShape, pSurface, fDisplacement, CSculptJob::GetMeshing(&pEditor)->mfSmallest);
}


//////////////////////////////////////////////////////////////////////////
//
// A bake of pShape, a CSculptObject's base's, displaced by pSurface, its
// material's surface (the page's own or a copy), fDisplacement times its
// height, and pSurface baked as the panel says at pMaterial's density, or a
// share of it for a coarse one, and no larger than its largest image.
// pMaterial and pSurface are NULL for an object with none.  Only the
// baked show has relief, as a channel's greys and the colour alone are
// the texture's own.  A light of no length leaves pEditor's bake's as it
// was.  The shape is meshed as pEditor's base row says, the
// CSculptObject's editor's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptPage::DescribeBake(Ptr<CShape> pShape, Ptr<CSculptMaterial> pMaterial, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor, bool bCoarse)
{
	SFloat32Vec3					sLight;
	float32							fShare;
	Ptr<CSculptJob>					pBake;
	Ptr<CSculptMaterialProperties>	pImage;
	ESculptShow						eShow;

	eShow = GetBakedShow();
	pImage = OTMalloc<CSculptMaterialProperties>(pMaterial);
	if (!mpPanel->GetUnitLight(&sLight))
	{
		sLight = CSculptJob::GetBake(&pEditor)->msLight;
	}
	fShare = bCoarse ? SCULPT_COARSE_SHARE : 1.0f;
	pBake = OTMalloc<CSculptJob>(DisplaceShape(pShape, pSurface, fDisplacement, pEditor), GetShown(pSurface),
			pImage->mfTexelsPerUnit * fShare,
			bCoarse ? 1 : mpPanel->GetSamples(),  //A coarse bake is to see a change as it's made: one sample a texel.
			(eShow == SSH_Baked) ? mpPanel->GetRelief() : 0.0f, &sLight, bCoarse,
			(eShow == SSH_LitBumps) ? SBN_Bumps : ((eShow == SSH_Normals) ? SBN_Colours : SBN_None));
	pBake->miLargestImage = pImage->miLargestImage;
	pBake->mbTwoSided = pImage->mbTwoSided;
	pBake->mfDensityShare = fShare;
	pBake->mpDisplacing = pSurface;
	pBake->CopyMeshing(&pEditor);
	return pBake;
}


//////////////////////////////////////////////////////////////////////////
//
// The CSculptObjects eWhich says are baked again, as they are now, and
// those that read them, and theirs: the queue is asked for a job for
// each (AskFor), what is read before what reads it, and what it has
// made is shown.  A coarse bake posts the whole ones for
// SCULPT_FINE_PAUSE from now, in place of any already posted, for every
// object asked for coarsely meanwhile; so does a whole one, if a reader
// was asked for coarsely, as what it read was.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Rebake(bool bCoarse, ESculptRebake eWhich, Ptr<CSculptBuilt> pOnly)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CSculptGraph>	pCopied;
	Ptr<CSculptGraph>	pCopy;
	size				i;
	int32				iDepth;

	mpWindow->CancelPosted(this);
	mbCoarse = bCoarse;
	FindInView();
	mpBuilder->FindReads();
	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		pBuilt->mbToAsk = IsRebaked(pBuilt, eWhich, pOnly);
		pBuilt->mbApplied = pBuilt->mbApplied && !pBuilt->mbToAsk;
	}
	mpBuilder->MarkReaders();

	for (iDepth = 0; iDepth <= mpBuilder->GetDeepest(); iDepth++)
	{
		for (i = 0; i < mpBuilder->NumBuilt(); i++)
		{
			pBuilt = mpBuilder->GetBuilt(i);
			if (pBuilt->mbToAsk && (pBuilt->miDepth == iDepth))
			{
				pBuilt->mbToAsk = false;
				AskFor(pBuilt, bCoarse, eWhich == SRB_Coarse, pCopied, pCopy);
			}
		}
	}
	if (mbCoarse)
	{
		mpWindow->PostAfter(SCULPT_FINE_PAUSE, this, &CSculptPage::BakeFine);
	}
	ShowBaked();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsRebaked(Ptr<CSculptBuilt> pBuilt, ESculptRebake eWhich, Ptr<CSculptBuilt> pOnly)
{
	switch (eWhich)
	{
	case SRB_Modified:	return pBuilt->mbModified;
	case SRB_Applied:	return pBuilt->mbApplied;
	case SRB_Material:	return pBuilt->mpObject->HasMaterial(&mpMaterial);
	case SRB_Coarse:	return pBuilt->mbCoarseAsked;
	case SRB_One:		return pBuilt == pOnly;
	default:			return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's graph: the node editor's for the material it shows, which
// the material is given at each edit.  NULL for no material.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptGraph> CSculptPage::GetGraph(Ptr<CSculptMaterial> pMaterial)
{
	if (pMaterial.IsNull())
	{
		return NULL;
	}
	if (pMaterial == mpMaterial)
	{
		return mpNodes->GetGraph();
	}
	return pMaterial->mpGraph;
}


//////////////////////////////////////////////////////////////////////////
//
// pGraph's surface for a job to bake: NULL for no graph.  One that
// weathers is a copy of the job's own, given pInside, the shape of
// something with an inside (NULL for none, and it's baked as something
// flat).  With a started queue any other is a copy too, which nothing
// changes while a maker reads it: pCopied and pCopy are the graph last
// copied and its copy, as the objects of one material share one.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptPage::GetJobSurface(Ptr<CSculptGraph> pGraph, Ptr<CShape> pInside, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy)
{
	Ptr<CSculptGraph>	pOwn;

	if (pGraph.IsNull())
	{
		return NULL;
	}
	if (pInside.IsNotNull() && pGraph->NeedsShape())
	{
		pOwn = pGraph->Copy(Lifetime());
		pOwn->GiveShape(pInside);
		return pOwn->GetSurface();
	}
	if (!mpQueue->IsStarted())
	{
		return pGraph->GetSurface();
	}
	if (pCopied != pGraph)
	{
		pCopied = pGraph;
		pCopy = pGraph->Copy(Lifetime());
	}
	return pCopy->GetSurface();
}


//////////////////////////////////////////////////////////////////////////
//
// The queue is asked for a job for pBuilt's CSculptObject as it is now,
// with a copy of its modifiers, and its editor is given the job's
// settings (Apply), and its materials' surfaces are for the job's to read
// (GetJobSurface, with pCopied and pCopy).  An object of several slots
// gives the job what each is baked with.  A base that keeps a mesh has that made of it,
// its shape, if any, only weathering it.  The current object's editor's
// bottom row is named for its base.  With no shape and no mesh of its own
// there's nothing to make, and nothing asked for earlier is shown.  The
// job's priority is its CSculptObject's now, and the shape's bounds are
// kept for finding it again.  bUnchanged, nothing has changed
// since the last job was asked for: if that was a coarse one and still
// waits, it's left to be shown before the whole one.
//
// A base that reads what is made of others (CSculptBase::ReadsMade) has
// its shape made by the maker, from the jobs the builder gives the job
// (GiveReads): none is made here, and its bounds aren't known.  If one of
// those jobs is coarse the job is too, and the whole ones are posted; if
// one has nothing to read, or a read of the base's was refused as a
// ring, there's nothing to make.
//
// A scatter's has no surface to go over with nothing it reads, and is of no
// mesh: its bounds are for the builder to find (CSculptBuilder::FindCopies).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AskFor(Ptr<CSculptBuilt> pBuilt, bool bCoarse, bool bUnchanged, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CShape>			pShape;
	Ptr<CShape>			pMeshed;  //What it's meshed from, or has its normals from.
	Ptr<CShape>			pInside;
	Ptr<CSculptGraph>	pGraph;
	Ptr<CSolidTexture>	pSurface;
	Ptr<CSculptJob>		pJob;
	Ptr<CSculptJob>		pBefore;
	float32				fDisplacement;
	bool				bCurrent;
	bool				bReader;
	bool				bReadCoarse;
	bool				bOwnMesh;
	bool				bCopies;

	pObject = pBuilt->mpObject;
	bCurrent = (pObject == GetCurrentObject());
	mpBuilder->Sync(pBuilt);
	if (pBuilt->mbOperand)
	{
		KeepOperandShape(pBuilt, bCurrent);
		return;
	}
	bReader = pObject->mpBase->ReadsMade();
	bReadCoarse = false;
	pGraph = GetGraph(pObject->GetMaterial());
	if (pBuilt->mbRing || (bReader && !mpBuilder->HasReads(pBuilt, &bReadCoarse)))
	{
		mpBuilder->NothingToMake(pBuilt);
		return;
	}
	bCopies = pObject->mpBase->MakesCopies();
	if (bCopies || (!pObject->HasAnyMaterial() && (dynamic_cast<CSculptGeneratorBase*>(&pObject->mpBase) == NULL)))
	{
		bCoarse = false;  //Nothing is baked, and what's made is the same either way, so it's whole at once.
	}
	if (bReadCoarse && !bCoarse)
	{
		bCoarse = true;
		mbCoarse = true;
	}
	pShape = bReader ? Ptr<CShape>() : pObject->mpBase->MakeShape();
	if (pShape.IsNotNull() && !HasSculptEnds(&pShape))
	{
		pShape = NULL;  //A compound of half spaces alone.
	}
	bOwnMesh = CSculptJob::GetShapeEditor(&pBuilt->mpEditor).IsNull();
	pMeshed = pObject->mpBase->GetMesh().IsNotNull() ? Ptr<CShape>() : pShape;
	pInside = pObject->mpBase->HasInside() ? pShape : Ptr<CShape>();
	fDisplacement = (pGraph.IsNotNull() && pObject->mpBase->CanBeDisplaced()) ? pGraph->GetOutput()->mfDisplacement : 0.0f;
	pSurface = MakeRepeat(pObject->mpBase, GetJobSurface(pGraph, pInside, pCopied, pCopy));
	if (bCurrent)
	{
		ShowTile();  //A change to the material may change what it says.
	}
	pJob = DescribeBake(pMeshed, pObject->GetMaterial(), pSurface, fDisplacement, pBuilt->mpEditor, bCoarse);
	if (pObject->mpBase->NumMeshSlots() > 1)
	{
		DescribeSlots(pJob, pObject, pObject->NumSlots(), pInside, pCopied, pCopy);
	}
	if (bOwnMesh && (pJob->mpShape == pMeshed))
	{
		pJob->mpSource = pObject->mpBase;  //Its own mesh, as nothing displaces it.
	}
	if (CSculptJob::SetDisplaced(&pBuilt->mpEditor, bOwnMesh && (pJob->mpShape != pMeshed)) && pBuilt->mbModified)
	{
		ShowStacksApplied();
	}
	pJob->Apply(&pBuilt->mpEditor);
	if (bCurrent)
	{
		ShowShapeInStack(pShape);
	}

	if (pShape.IsNull() && !bReader && (!bOwnMesh || bCopies))
	{
		mpBuilder->NothingToMake(pBuilt);
		if (bCurrent)
		{
			ShowStatus(true);
		}
		return;
	}
	if (bReader)
	{
		pJob->SetReads(pObject->mpBase, fDisplacement);
		mpBuilder->GiveReads(pBuilt, pJob);
	}
	pJob->CopyModifiers(&pBuilt->mpEditor);
	if (!bCopies)  //The builder has a scatter's, of its copies as they are.
	{
		FindBounds(pBuilt, pJob, pShape);
	}
	pJob->miPriority = GetPriority(pBuilt);
	pJob->mbHidden = pBuilt->mbAllHidden;
	if (bUnchanged && !bCoarse && pBuilt->mpAsked.IsNotNull() && pBuilt->mpAsked->mbCoarse)
	{
		pBefore = pBuilt->mpAsked;
	}
	mpBuilder->Asked(pBuilt, pJob, pBefore);
	mpQueue->Ask(pJob, pBefore);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is made of a compound's operand but the shape its compound
// reads, which is asked for after it (CSculptBuilder::MarkReaders).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepOperandShape(Ptr<CSculptBuilt> pBuilt, bool bCurrent)
{
	Ptr<CShape>	pShape;

	pShape = pBuilt->mpObject->mpBase->MakeShape();
	mpBuilder->KeepOperand(pBuilt, &pShape);
	if (bCurrent)
	{
		ShowShapeInStack(pShape);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pSurface repeating as pBase does, or as it is on one that doesn't.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptPage::MakeRepeat(Ptr<CSculptBase> pBase, Ptr<CSolidTexture> pSurface)
{
	SSolidPeriod	sPeriod;
	bool			bBlended;

	if (pSurface.IsNull() || !pBase->GetTilePeriod(&sPeriod, &bBlended))
	{
		return pSurface;
	}
	return OTMalloc<CSculptRepeater>(&sPeriod)->Make(pSurface);
}


//////////////////////////////////////////////////////////////////////////
//
// Its base's, as the modifiers pJob has move it, or none while the base
// can't say: they're known once it's made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::FindBounds(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CShape> pShape)
{
	SFloat32Bounds	sBase;
	SFloat4x4		sXForms;

	pBuilt->msBounds.Init();
	if (pBuilt->mpObject->mpBase->GetBounds(&pShape, &sBase))
	{
		CSculptJob::GetXForms(&pJob->mapModifiers, &sXForms);
		pBuilt->msBounds.AddTransformed(&sBase, &sXForms);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pJob is given what each of pObject's slots is baked with, shown as the
// job's own texture is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DescribeSlots(Ptr<CSculptJob> pJob, Ptr<CSculptObject> pObject, int32 iNumSlots, Ptr<CShape> pInside, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy)
{
	Ptr<CSculptMaterialProperties>	pImage;
	Ptr<CSolidTexture>				pSurface;
	int32							i;

	for (i = 0; i < iNumSlots; i++)
	{
		pSurface = GetJobSurface(GetGraph(pObject->GetMaterial(i)), pInside, pCopied, pCopy);
		pImage = OTMalloc<CSculptMaterialProperties>(pObject->GetMaterial(i));
		pJob->mapSlots.Add(OTMalloc<CSculptJobSlot>(GetShown(pSurface), pSurface, pImage->mfTexelsPerUnit * pJob->mfDensityShare, pImage->miLargestImage, pImage->mbTwoSided));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the queue has made is shown (CSculptBuilder::ShowMade), and the
// status says it, and how many are still to make.  The waiting jobs'
// priorities follow the view.  While there are jobs still to be made
// this is posted again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowBaked(void)
{
	bool	bShown;

	Prioritise();
	bShown = mpBuilder->ShowMade(!mpQueue->IsStarted());
	if (bShown || (mpBuilder->NumMaking() != muiMakingShown))
	{
		ShowStatus(false);
	}
	if (IsBaking())
	{
		mpWindow->PostAfter(SCULPT_BAKED_PAUSE, this, &CSculptPage::ShowBaked);
	}
	else if (IsExporting() && !mbCoarse)
	{
		mpWindow->PostAfter(SCULPT_BAKED_PAUSE, this, &CSculptPage::FinishExport);  //Not now: this may be from input.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's job's priority: SCULPT_JOB_IN_VIEW if some object of it was in
// the view at the last FindInView, and SCULPT_JOB_CURRENT if it's a
// selected object's.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptPage::GetPriority(Ptr<CSculptBuilt> pBuilt)
{
	int32	iPriority;

	iPriority = 0;
	if (pBuilt->mbInView)
	{
		iPriority += SCULPT_JOB_IN_VIEW;
	}
	if (pBuilt->mbModified)
	{
		iPriority += SCULPT_JOB_CURRENT;
	}
	return iPriority;
}


//////////////////////////////////////////////////////////////////////////
//
// Which CSculptObjects are in the view as it is now, and which hidden
// (CSculptBuilder::FindInView), for their jobs' priorities.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::FindInView(void)
{
	SInt32Vec2	sSize;

	msPrioritised = GetView()->GetDraw()->GetView();
	sSize = GetView()->GetActualSize();
	mpBuilder->FindInView(&msPrioritised, sSize.x, sSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The view moved since the waiting jobs' priorities were found, or with
// bShown what's shown changed: they're found again, so what is in view now
// is made first.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Prioritise(bool bShown)
{
	STurntable			sView;
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	sView = GetView()->GetDraw()->GetView();
	if (!bShown && (memcmp(&sView, &msPrioritised, sizeof(STurntable)) == 0))
	{
		return;
	}
	FindInView();
	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		PrioritiseJob(pBuilt, pBuilt->mpAsked);
		PrioritiseJob(pBuilt, pBuilt->mpBefore);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, one of pBuilt's or NULL, has pBuilt's priority if it still waits.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PrioritiseJob(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	if (pJob.IsNotNull() && (pJob->GetState() == SJS_Waiting))
	{
		mpQueue->SetPriority(pJob, GetPriority(pBuilt), pBuilt->mbAllHidden);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsBaking(void)
{
	return mpBuilder->IsMaking();
}


//////////////////////////////////////////////////////////////////////////
//
// The view is told the drawn scene changed, and the status says what the
// current object is, and whether its mesh shown is at the coarse
// density; bNothing, it has nothing to make, and the coarse density is
// the last asked for.  With more than one CSculptObject, how many are
// still to make, of how many ("making 37 of 100").  With no current
// object, how many objects there are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowStatus(bool bNothing)
{
	CChars	szName;

	muiMakingShown = mpBuilder->NumMaking();
	szName.Init();
	MakeStatus(&szName, bNothing);
	mpViews->GetViewed()->SceneChanged(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What ShowStatus says, appended to pszName->
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeStatus(CChars* pszName, bool bNothing)
{
	Ptr<CSculptBuilt>	pBuilt;
	bool				bCoarse;
	size				uiMaking;
	size				uiCopies;

	pBuilt = mpBuilder->FindBuilt(GetCurrentObject());
	bCoarse = bNothing ? mbCoarse : (pBuilt.IsNotNull() && pBuilt->mbCoarseShown);
	pszName->Append("Sculpt: ");
	if (GetCurrentObject().IsNull())
	{
		pszName->Append(mpScene->NumObjects());
		pszName->Append((mpScene->NumObjects() == 1) ? " object" : " objects");
	}
	else if (GetCurrentMaterial().IsNull())
	{
		pszName->Append(mpCurrent->mszName.Text());
	}
	else
	{
		pszName->Append("a material");
	}
	if (pBuilt.IsNotNull() && pBuilt->mpObject->mpBase->MakesCopies())
	{
		uiCopies = mpBuilder->NumCopies(mpBuilder->FindPlaced(mpCurrent));
		pszName->Append(", ");
		pszName->Append(uiCopies);
		pszName->Append((uiCopies == 1) ? " copy" : " copies");
	}
	if (bCoarse)
	{
		pszName->Append(", coarse");
	}
	if (IsExporting())
	{
		pszName->Append(", exporting");
	}
	uiMaking = mpBuilder->NumMaking();
	if ((uiMaking > 0) && ((mpBuilder->NumBuilt() > 1) || IsExporting()))
	{
		pszName->Append(", making ");
		pszName->Append(uiMaking);
		pszName->Append(" of ");
		pszName->Append(mpBuilder->NumBuilt());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The active one, which is where what the user does in a view is done.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSceneView> CSculptPage::GetView(void)
{
	return mpViews->GetActive();
}


Ptr<CSceneViews> CSculptPage::GetViews(void) const { return mpViews; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptNodes> CSculptPage::GetNodes(void) const
{
	return mpNodes;
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's material is the one pSurface is the top of: its
// graph is in the node editor and it's baked onto what's made; an object
// with no material has a new one, of the scene's.  Not a step: the
// history starts again, and there's unsaved work.  Nothing with no
// current object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetMaterial(Ptr<CSolidTexture> pSurface, float32 fDisplacement)
{
	Ptr<CSculptGraph>		pGraph;
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptObject>		pObject;
	int32					iSlot;

	pObject = GetCurrentObject();
	if (pObject.IsNull())
	{
		return;
	}
	iSlot = GetSlotOf(pObject);
	pGraph = OPMalloc<CSculptGraph>(pSurface);
	pGraph->GetOutput()->mfDisplacement = fDisplacement;
	if (pObject->GetMaterial(iSlot).IsNull())
	{
		pObject->SetMaterial(iSlot, AddMaterial(NULL, pGraph));
		mpBuilder->MaterialGiven(pObject);
	}
	pMaterial = pObject->GetMaterial(iSlot);
	pMaterial->mpGraph = pGraph;
	mbMaterialChosen = false;
	ShowMaterial(pMaterial);
	mpHistory->Clear(true);
	mpHistory->SetKept(pMaterial, pGraph->Copy(Lifetime()));
	MaterialChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The material as it would be after years outside (MakeSolidWeathered):
// dirt in the hollows and wear along the edges of whatever it's on, and
// moss on what faces up, round the material there is.  A change to undo.
// Nothing with no material.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::WeatherMaterial(void)
{
	if (mpNodes->GetGraph().IsNotNull())
	{
		mpNodes->ChangeGraph(OPMalloc<CSculptGraph>(MakeSolidWeathered(LT_Persistent, mpNodes->GetGraph()->GetSurface(), Ptr<CShape>(), SCULPT_MATERIAL_SEED)), "Weather");
	}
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

	mpQueue->DropAll();  //The jobs are of the scene that was.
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
		mpScene->NewNameLike(szName.Text(), true, &szNew);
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


//////////////////////////////////////////////////////////////////////////
//
// The graph's surface, which may be another texture now, is baked again
// onto every CSculptObject of its material.  A setting's step is timed
// from now, once shown (CSculptHistory::SettingHandled).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MaterialChanged(void)
{
	Rebake(true, SRB_Material);
	mpHistory->SettingHandled();
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's bake settings were changed: they're every object's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PanelChanged(void)
{
	Rebake(true, SRB_All);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab changed the stack, which is baked again.  A change of
// what's made, not of "Show end result", is a step: the current
// object's CSculptObject is given the stack's values, new ones, as
// they're never changed once made.  A parameter's is a setting's, so
// one dragged is one step.  The mesh drawn is kept until the queue's is
// shown, as the view would otherwise make the stack's output now, bake
// and all, seeing it changed.  Not while the tab is given another
// object's stack (ShowStacks).  An operand has no modifiers, so one added
// to it is taken off again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ModifiersChanged(void)
{
	Ptr<CSculptBuilt>			pBuilt;
	Ptr<CSculptModifiers>		pAfter;
	CArray<CSculptModifiers>	apAfter;
	Ptr<CSculptStep>			pStep;
	size						i;
	bool						bSameKinds;
	bool						bAllSameKinds;
	bool						bChanged;
	bool						bPutBack;

	if (mbShowing || (mapModified.NumElements() == 0))
	{
		return;
	}

	apAfter.Init();
	bChanged = false;
	bPutBack = false;
	bAllSameKinds = true;
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		pBuilt = mapModified.Get(i);
		pAfter = pBuilt->mpObject->mpModifiers;
		if (pBuilt->mbOperand)
		{
			if (pBuilt->mpEditor->mcModifiers.GetShown() == MESH_MODIFIER_STACK_ALL)
			{
				bPutBack |= !pAfter->Same(&pBuilt->mpEditor);
				mpBuilder->Sync(pBuilt);
			}
		}
		else if (!pAfter->Same(&pBuilt->mpEditor, &bSameKinds))
		{
			pAfter = OPMalloc<CSculptModifiers>(&pBuilt->mpEditor);
			bChanged = true;
			bAllSameKinds = bAllSameKinds && bSameKinds;
		}
		apAfter.Add(pAfter);
	}
	if (bChanged)
	{
		pStep = OLMalloc<CSculptStep>(Lifetime(), bAllSameKinds ? "Parameter Change" : "Modifier Stack", bAllSameKinds);
		for (i = 0; i < mapModified.NumElements(); i++)
		{
			pBuilt = mapModified.Get(i);
			pStep->Add(OLMalloc<CSculptStackEdit>(Lifetime(), pBuilt->mpObject, apAfter.Get(i)));
			pBuilt->mpObject->mpModifiers = apAfter.Get(i);
		}
		mpHistory->Add(pStep);
	}
	apAfter.Kill();
	if (bPutBack)
	{
		mpModifiers->StacksChanged();
	}

	KeepBaseSettings();

	for (i = 0; i < mapModified.NumElements(); i++)
	{
		mpViews->GetViewed()->KeepMesh(mapModified.Get(i)->mpEditor);
	}
	Rebake(true, SRB_Modified);
	mpHistory->SettingHandled();
}


//////////////////////////////////////////////////////////////////////////
//
// Each selected object's base has the settings the bottom of its
// stack does, if the panel changed them there: one step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepBaseSettings(void)
{
	Ptr<CSculptObject>			pObject;
	Ptr<CSculptBase>			pBase;
	Ptr<CSculptBase>			pAfter;
	Ptr<CMeshModifier>			pSettings;
	Ptr<CSculptStep>			pStep;
	size						i;
	bool						bChanged;

	pStep = OLMalloc<CSculptStep>(Lifetime(), "Parameter Change", true);
	bChanged = false;
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		pObject = mapModified.Get(i)->mpObject;
		pBase = pObject->mpBase;
		if (pBase->GetKind() == -1)
		{
			continue;
		}
		pAfter = pBase;
		pSettings = mapModified.Get(i)->mpEditor->mcModifiers.GetModifier(0);
		if (!pBase->IsSame(&pSettings))
		{
			pAfter = pBase->MakeLike(&pSettings);
			bChanged = true;
		}
		pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pObject, pAfter));
		pObject->mpBase = pAfter;
	}
	if (bChanged)
	{
		mpHistory->Add(pStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The stack's bottom row is named for the current object's base, or says
// how many objects are selected if their bases aren't all of its kind,
// and its distances are shares of the shape's size, half the longest side
// of its bounds.  No shape leaves the size as it was.  A
// note says why a primitive that its material displaces has the meshing's
// settings too, and what a plain mesh is, which has none.
// There must be a current object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowShapeInStack(Ptr<CShape> pShape)
{
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sSize;
	float32			fLongest;
	Ptr<CMesh>		pMesh;
	CChars			szName;
	CChars			szNote;
	size			i;

	szName.Init(mpCurrent->mpObject->mpBase->GetKindName());
	for (i = 1; i < mapModified.NumElements(); i++)
	{
		if (!szName.Equals(mapModified.Get(i)->mpObject->mpBase->GetKindName()))
		{
			szName.Clear();
			szName.Append(mpSelection->NumObjects());
			szName.Append(" objects");
			break;
		}
	}
	if (!szName.Equals(mpModifiers->GetBaseName()))
	{
		mpModifiers->SetBaseName(szName.Text());
	}
	szName.Kill();
	szNote.Init(CSculptJob::IsDisplaced(&GetMeshEditor()) ? SCULPT_DISPLACED_NOTE : "");
	pMesh = mpCurrent->mpObject->mpBase->GetMesh();
	if (pMesh.IsNotNull())
	{
		szNote.Append("A plain mesh of ");
		szNote.Append(pMesh->NumFaces());
		szNote.Append(" faces.");
	}
	mpModifiers->SetBaseNote(szNote.Text());
	szNote.Kill();
	if (mpCurrent->mpObject->mpBase->GetBounds(&pShape, &sBounds))
	{
		sBounds.GetSize(&sSize);
		fLongest = (sSize.x > sSize.y) ? sSize.x : sSize.y;
		fLongest = (sSize.z > fLongest) ? sSize.z : fLongest;
		if (fLongest > 0.0f)
		{
			mpModifiers->SetSize(fLongest * 0.5f);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's view settings changed: they bake nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ViewChanged(void)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mpViews->GetView(i)->SetLookSpeed(mpPanel->GetLookSpeed());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the current object shares, its material and its editor: NULL if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptObject> CSculptPage::GetCurrentObject(void) { return mpCurrent.IsNull() ? Ptr<CSculptObject>() : mpCurrent->mpObject; }
Ptr<CSculptMaterial> CSculptPage::GetCurrentMaterial(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	return pObject.IsNull() ? Ptr<CSculptMaterial>() : pObject->GetMaterial(GetSlotOf(pObject));
}
Ptr<CSculptMaterial> CSculptPage::GetMaterial(void) const { return mpMaterial; }
Ptr<CSculptSlotList> CSculptPage::GetSlotList(void) const { return mpSlots; }
Ptr<CMeshEditor> CSculptPage::GetMeshEditor(void)
{
	Ptr<CSculptBuilt>	pBuilt;

	pBuilt = mpBuilder->FindBuilt(GetCurrentObject());
	return pBuilt.IsNull() ? Ptr<CMeshEditor>() : pBuilt->mpEditor;
}
Ptr<CMeshBake> CSculptPage::GetBake(void)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = GetMeshEditor();
	return pEditor.IsNull() ? Ptr<CMeshBake>() : CSculptJob::GetBake(&pEditor);
}


Ptr<CSculptPanel> CSculptPage::GetPanel(void) const { return mpPanel; }
Ptr<CSculptCreatePanel> CSculptPage::GetCreatePanel(void) const { return mpCreate; }
Ptr<CSculptNameRow> CSculptPage::GetNameRow(void) const { return mpNameRow; }
Ptr<CSculptExplorer> CSculptPage::GetExplorer(void) const { return mpExplorer; }
Ptr<CSculptMaterialList> CSculptPage::GetMaterialList(void) const { return mpMaterialList; }
Ptr<CSculptLayout> CSculptPage::GetLayout(void) const { return mpLayout; }
Ptr<CModifierStackPanel> CSculptPage::GetModifierPanel(void) const { return mpModifiers; }
Ptr<CTabbedContainer> CSculptPage::GetTabs(void) const { return mpTabs; }
Ptr<CSculptStatusBar> CSculptPage::GetStatusBar(void) const { return mpStatusBar; }
Ptr<CButton> CSculptPage::GetPivotOnlyButton(void) const { return mpPivotOnly; }
Ptr<CButton> CSculptPage::GetResetPivotButton(void) const { return mpResetPivot; }
Ptr<CButton> CSculptPage::GetResetXFormButton(void) const { return mpResetXForm; }
Ptr<CSculptScene> CSculptPage::GetScene(void) const { return mpScene; }
Ptr<CSculptInstance> CSculptPage::GetCurrent(void) const { return mpCurrent; }
Ptr<CSculptBuilder> CSculptPage::GetBuilder(void) const { return mpBuilder; }


//////////////////////////////////////////////////////////////////////////
//
// The density of every material there is, and of those made from now on.
// Not a step: a test's, to be quick.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetTexelsPerUnit(float32 fTexelsPerUnit)
{
	size	i;

	mfTexelsPerUnit = fTexelsPerUnit;
	for (i = 0; i < mpScene->NumMaterials(); i++)
	{
		mpScene->GetMaterialAt(i)->mfTexelsPerUnit = fTexelsPerUnit;
	}
	mpNodes->ShowImageSize(fTexelsPerUnit, mpNodes->GetLargestImage());
}


void CSculptPage::SetJobs(CJobs* pcJobs) { mpQueue->SetJobs(pcJobs); }
Ptr<CSculptQueue> CSculptPage::GetQueue(void) const { return mpQueue; }


//////////////////////////////////////////////////////////////////////////
//
// Bakes are pQueue's to make from now, and every object is asked for
// again from it.  Given a started one, the objects leave the drawn scene
// until the queue has made theirs, so that nothing asks a stack for a
// mesh, which it would make then and there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetQueue(Ptr<CSculptQueue> pQueue)
{
	mpQueue = pQueue;
	if (mpQueue->IsStarted())
	{
		mpBuilder->TakeOutOfScene();
	}
	Rebake(mbCoarse, SRB_All);
}


//////////////////////////////////////////////////////////////////////////
//
// The last bakes asked for are at the coarse density: the whole ones are
// to come.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsCoarse(void) const
{
	return mbCoarse;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing has changed for a while: every object last asked for at the
// coarse density is baked at the whole one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::BakeFine(void)
{
	if (mbCoarse)
	{
		Rebake(false, SRB_Coarse);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A material whose graph is pGraph, persistent, for the scene to have.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::MakeMaterial(const char* szName, Ptr<CSculptGraph> pGraph)
{
	Ptr<CSculptMaterial>	pMaterial;

	pMaterial = OPMalloc<CSculptMaterial>(szName, pGraph);
	pMaterial->mfTexelsPerUnit = mfTexelsPerUnit;
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// A material of the scene, the last, named szName (NULL for Material01
// and on), whose graph is pGraph, persistent.  A step, called szStep.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::AddMaterial(const char* szName, Ptr<CSculptGraph> pGraph, const char* szStep)
{
	Ptr<CSculptMaterial>	pMaterial;
	CChars					szNew;

	if (szName == NULL)
	{
		mpScene->NewName("Material", true, &szNew);
		pMaterial = MakeMaterial(szNew.Text(), pGraph);
		szNew.Kill();
	}
	else
	{
		pMaterial = MakeMaterial(szName, pGraph);
	}
	DoEdit(szStep, OLMalloc<CSculptMaterialListEdit>(Lifetime(), pMaterial, mpScene->NumMaterials(), true));
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// The starting material uiStarting (SculptStartingMaterials.h) added to
// the scene, named for it (Marble01), and chosen.  No object has it yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::NewMaterial(size uiStarting)
{
	Ptr<CSculptMaterial>	pMaterial;
	CChars					szName;

	mpScene->NewName(GetStartingMaterialName(uiStarting), true, &szName);
	pMaterial = AddMaterial(szName.Text(), OPMalloc<CSculptGraph>(MakeStartingMaterial(LT_Persistent, uiStarting, SCULPT_MATERIAL_SEED)));
	szName.Kill();
	ChooseMaterial(pMaterial);
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of pMaterial, with the next name like its, chosen.  No object
// has it yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::CopyMaterial(Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptMaterial>	pCopy;
	CChars					szName;

	mpScene->NewNameLike(pMaterial->mszName.Text(), true, &szName);
	pCopy = AddMaterial(szName.Text(), pMaterial->mpGraph->Copy(pMaterial->Lifetime()), "Copy Material");
	szName.Kill();
	OTMalloc<CSculptMaterialProperties>(pMaterial)->GiveImage(pCopy);
	ChooseMaterial(pCopy);
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting's step, as an object's name typed is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RenameMaterial(Ptr<CSculptMaterial> pMaterial, const char* szName)
{
	Ptr<CSculptMaterialProperties>	pAfter;

	if (pMaterial->mszName.Equals(szName))
	{
		return;
	}
	pAfter = OLMalloc<CSculptMaterialProperties>(Lifetime(), pMaterial);
	pAfter->mszName.Set(szName);
	DoEdit("Rename", OLMalloc<CSculptMaterialEdit>(Lifetime(), pMaterial, pAfter), true);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial taken out of the scene, the objects that have it left with
// none, in their colours: one step.  False if it isn't in the scene.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DeleteMaterial(Ptr<CSculptMaterial> pMaterial)
{
	CHashMapSculptUses	cDone;
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptStep>	pStep;
	size				uiIndex;
	size				i;
	size				j;

	uiIndex = FindMaterial(pMaterial);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	mpTool->Cancel(this);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Delete Material");
	cDone.Init();
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i)->mpObject;
		if (pObject->HasMaterial(&pMaterial) && !cDone.HasKey(&pObject))
		{
			*cDone.Put(&pObject) = 1;
			for (j = 0; j < pObject->mpMaterials->NumElements(); j++)
			{
				if (pObject->GetMaterial((int32)j) == pMaterial)
				{
					pStep->Add(OLMalloc<CSculptAssignEdit>(Lifetime(), pObject, (int32)j, Ptr<CSculptMaterial>()));
				}
			}
		}
	}
	cDone.Kill();
	pStep->Add(OLMalloc<CSculptMaterialListEdit>(Lifetime(), pMaterial, uiIndex, false));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of pObjects has pMaterial, or none for NULL, in the page's slot
// (GetSlotOf): one step.  Instances
// share a material, so if only some of an object's are in pObjects it's
// asked whether those are to be of a copy, instances of each other
// still, or all of them have it.  Operands have none.  False if that's
// cancelled, or they all have it already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::AssignMaterial(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptSelection> pObjects)
{
	CArray<CSculptObject>	apWithout;  //What pObjects are of, each once, that hasn't pMaterial,
	CArray<CSculptObject>	apGiven;  //and what's given it: the same, or a copy.
	CHashMapSculptUses		cSeen;
	Ptr<CSculptObjectsEdit>	pCopies;
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptStep>		pStep;
	bool					bAssigned;
	size					i;

	apWithout.Init();
	apGiven.Init();
	cSeen.Init();
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i)->mpObject;
		if ((pObject->GetMaterial(GetSlotOf(pObject)) != pMaterial) && !cSeen.HasKey(&pObject) && !CSculptCompoundBase::IsOperand(&pObjects->GetObjectAt(i)))
		{
			*cSeen.Put(&pObject) = 1;
			apWithout.Add(pObject);
		}
	}
	pCopies = OLMalloc<CSculptObjectsEdit>(Lifetime());
	bAssigned = (apWithout.NumElements() > 0) &&
				ChooseInstances(pObjects, &apWithout, &apGiven, pCopies, "Materials", "What's selected has instances that aren't, which share its material.");
	if (bAssigned)
	{
		mpTool->Cancel(this);
		pStep = OLMalloc<CSculptStep>(Lifetime(), pMaterial.IsNull() ? "Take Material Off" : "Assign Material");
		if (pCopies->mapInstances.NumElements() > 0)
		{
			pStep->Add(pCopies);
		}
		for (i = 0; i < apGiven.NumElements(); i++)
		{
			pStep->Add(OLMalloc<CSculptAssignEdit>(Lifetime(), apGiven.Get(i), GetSlotOf(apGiven.Get(i)), pMaterial));
		}
		Do(pStep);
	}
	cSeen.Kill();
	apGiven.Kill();
	apWithout.Kill();
	return bAssigned;
}


//////////////////////////////////////////////////////////////////////////
//
// What a command that changes papObjects, each once, that some of
// pObjects are of, is to change, put in papGiven in their order: each
// itself, or, if some of its instances aren't in pObjects and the user
// says so, a copy, which pCopies gives those that are.  False if the user
// cancels.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ChooseInstances(Ptr<CSculptSelection> pObjects, CArray<CSculptObject>* papObjects, CArray<CSculptObject>* papGiven, Ptr<CSculptObjectsEdit> pCopies, const char* szTitle, const char* szMessage)
{
	CHashMapSculptUses	cLeft;  //How many instances each has that aren't in pObjects,
	CHashMapSculptUses	cCopied;  //and where in papGiven the copies of those copied are.
	Ptr<CSculptObject>	pObject;
	int32*				piUses;
	ESculptAssign		eAssign;
	size				i;

	cLeft.Init();
	cCopied.Init();
	CountUses(&cLeft);
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		piUses = cLeft.Get(&pObjects->GetObjectAt(i)->mpObject);
		if (piUses != NULL)
		{
			(*piUses)--;
		}
	}
	eAssign = SAS_All;
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		if (*cLeft.Get(&papObjects->Get(i)) > 0)
		{
			eAssign = AskInstances(szTitle, szMessage);
			break;
		}
	}
	if (eAssign != SAS_Cancel)
	{
		for (i = 0; i < papObjects->NumElements(); i++)
		{
			pObject = papObjects->Get(i);
			if ((eAssign == SAS_Copy) && (*cLeft.Get(&pObject) > 0))
			{
				*cCopied.Put(&pObject) = (int32)i;
				pObject = pObject->Copy();
			}
			papGiven->Add(pObject);
		}
		for (i = 0; i < pObjects->NumObjects(); i++)
		{
			piUses = cCopied.Get(&pObjects->GetObjectAt(i)->mpObject);
			if (piUses != NULL)
			{
				pCopies->Add(pObjects->GetObjectAt(i), papGiven->Get((size)*piUses));
			}
		}
	}
	cCopied.Kill();
	cLeft.Kill();
	return eAssign != SAS_Cancel;
}


//////////////////////////////////////////////////////////////////////////
//
// Shown from a tick: the commands that ask it are posted.
//
//////////////////////////////////////////////////////////////////////////
ESculptAssign CSculptPage::AskInstances(const char* szTitle, const char* szMessage)
{
	Ptr<CMessageDialog>	pMessage;

	pMessage = OTMalloc<CMessageDialog>(mpWindow, mpsLook, szTitle, szMessage);
	pMessage->GetDialog()->SetOKCaption("Make a Copy");
	pMessage->GetDialog()->AddExtraButton("All Instances");
	if (pMessage->Show())
	{
		return SAS_Copy;
	}
	return (StringCompare(pMessage->GetClicked(), "All Instances") == 0) ? SAS_All : SAS_Cancel;
}


//////////////////////////////////////////////////////////////////////////
//
// Where pMaterial is in the scene's list, ARRAY_ELEMENT_NOT_FOUND if it
// isn't in it.
//
//////////////////////////////////////////////////////////////////////////
size CSculptPage::FindMaterial(Ptr<CSculptMaterial> pMaterial)
{
	size	i;

	for (i = 0; i < mpScene->NumMaterials(); i++)
	{
		if (mpScene->GetMaterialAt(i) == pMaterial)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


void CSculptPage::CopyMaterialCommand(void) { CopyMaterial(mpMaterial); }
void CSculptPage::DeleteMaterialCommand(void) { DeleteMaterial(mpMaterial); }
void CSculptPage::AssignMaterialCommand(void) { AssignMaterial(mpMaterial, mpSelection); }
void CSculptPage::TakeMaterialOffCommand(void) { AssignMaterial(Ptr<CSculptMaterial>(), mpSelection); }
bool CSculptPage::HasMaterial(void) { return mpMaterial.IsNotNull(); }


bool CSculptPage::CanAssignMaterial(void)
{
	size	i;

	for (i = 0; HasMaterial() && (i < mpSelection->NumObjects()); i++)
	{
		if (!CSculptCompoundBase::IsOperand(&mpSelection->GetObjectAt(i)))
		{
			return true;
		}
	}
	return false;
}


bool CSculptPage::CanTakeMaterialOff(void)
{
	Ptr<CSculptObject>	pObject;
	size				i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pObject = mpSelection->GetObjectAt(i)->mpObject;
		if (pObject->GetMaterial(GetSlotOf(pObject)).IsNotNull())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An object of the scene, the last, of pObject, which other objects may
// share, hung from pParent (NULL for the world), named szName (NULL for
// its base's kind and the next two digits, as Max names a new object).
// At the origin, unturned, at scale 1, shown, not frozen, casting and
// receiving shadows, its colour the palette's for its place in the
// scene's list.  Drawn once made: the queue is asked for its
// CSculptObject if no other object has it yet.  A step, Create.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::AddObject(const char* szName, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pInstance;
	CChars					szNew;

	if (szName == NULL)
	{
		mpScene->NewName(pObject->mpBase.IsNotNull() ? pObject->mpBase->GetKindName() : "Object", false, &szNew);
		pInstance = OPMalloc<CSculptInstance>(szNew.Text(), pObject, pParent);
		szNew.Kill();
	}
	else
	{
		pInstance = OPMalloc<CSculptInstance>(szName, pObject, pParent);
	}
	pInstance->muiColour = SculptObjectColour(mpScene->NumObjects());
	DoEdit("Create", OLMalloc<CSculptObjectEdit>(Lifetime(), pInstance, mpScene->NumObjects(), true));
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Where pObject is, from its parent: its position, its rotation (three
// angles in radians, Max's Euler XYZ) and its scale; NULL leaves one as
// it was.  Drawn there, its children with it.  A step, named for what
// was given, as Max's are: Move, Rotate, Scale, or Transform for more.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PlaceObject(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	const char*				szName;

	pEdit = OLMalloc<CSculptPlaceEdit>(Lifetime());
	pEdit->Add(pObject, psPosition, psRotation, psScale);
	szName = "Transform";
	if ((psRotation == NULL) && (psScale == NULL))
	{
		szName = "Move";
	}
	else if ((psPosition == NULL) && (psScale == NULL))
	{
		szName = "Rotate";
	}
	else if ((psPosition == NULL) && (psRotation == NULL))
	{
		szName = "Scale";
	}
	PlaceObjects(pEdit, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The objects of pEdit placed as it has them after, as one step named
// szName: one move of many objects is one step of one edit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PlaceObjects(Ptr<CSculptPlaceEdit> pEdit, const char* szName)
{
	DoEdit(szName, pEdit);
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden object isn't drawn.  A step, Object Properties, as Max's
// dialog is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetObjectFlags(Ptr<CSculptInstance> pObject, bool bHidden, bool bFrozen, bool bCastShadows, bool bReceiveShadows)
{
	Ptr<CSculptProperties>	pChosen;

	pChosen = OLMalloc<CSculptProperties>(Lifetime(), pObject);
	pChosen->mbHidden = bHidden;
	pChosen->mbFrozen = bFrozen;
	pChosen->mbCastShadows = bCastShadows;
	pChosen->mbReceiveShadows = bReceiveShadows;
	SetProperties(OLMalloc<CSculptSelection>(Lifetime(), pObject), OLMalloc<CSculptProperties>(Lifetime(), pObject), pChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's name is szName: a step, Rename, a name typed being one.  Two
// objects may have one name, as Max's may.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Rename(Ptr<CSculptInstance> pObject, const char* szName)
{
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;

	if (pObject->mszName.Equals(szName))
	{
		return;
	}
	pAfter = OLMalloc<CSculptProperties>(Lifetime(), pObject);
	pAfter->mszName.Set(szName);
	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	pEdit->Add(pObject, pAfter);
	DoEdit("Rename", pEdit, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Every selected object's colour is uiColour, as Max's swatch does: a
// step, Object Colour, a colour dragged being one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetSelectedColour(ARGB32 uiColour)
{
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;
	size						i;

	if (!HasSelection())
	{
		return;
	}
	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pAfter = OLMalloc<CSculptProperties>(Lifetime(), mpSelection->GetObjectAt(i));
		pAfter->muiColour = uiColour;
		pEdit->Add(mpSelection->GetObjectAt(i), pAfter);
	}
	DoEdit("Object Colour", pEdit, true);
}


//////////////////////////////////////////////////////////////////////////
//
// pChild linked to pParent, as Max's Select and Link, or with NULL to
// the world, as its Unlink: it stays where it is in the world, and moves
// with its parent from then.  A step, Link or Unlink.  False, with
// nothing changed, if either isn't in the scene, pParent is pChild or
// under it, which would close a ring, or it's linked there already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Link(Ptr<CSculptInstance> pChild, Ptr<CSculptInstance> pParent)
{
	if (pChild.IsNull())
	{
		return false;
	}
	return Link(OTMalloc<CSculptSelection>(pChild), pParent);
}


//////////////////////////////////////////////////////////////////////////
//
// Several as one step.  One that hangs from another of them, however far
// below, stays with it, as it does when they're moved.  If any would
// close a ring none are linked.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Link(Ptr<CSculptSelection> pChildren, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pChild;
	Ptr<CSculptLinkEdit>	pLinks;
	size					i;

	if (pParent.IsNotNull() && (!mpScene->mpObjects->Contains(pParent) || pChildren->Has(pParent) || pChildren->HasAbove(pParent)))
	{
		return false;
	}

	pLinks = OLMalloc<CSculptLinkEdit>(Lifetime());
	for (i = 0; i < pChildren->NumObjects(); i++)
	{
		pChild = pChildren->GetObjectAt(i);
		if (!pChildren->HasAbove(pChild) && (pChild->mpParent != pParent) && mpScene->mpObjects->Contains(pChild))
		{
			pLinks->Add(pChild, pParent);
		}
	}
	if (pLinks->NumObjects() == 0)
	{
		return false;
	}
	DoEdit(pParent.IsNull() ? "Unlink" : "Link", pLinks);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects hidden or frozen, or no longer: a step.  Those that become
// either aren't selected after it.  False if none of them change.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::SetObjectsFlag(Ptr<CSculptSelection> pObjects, ESculptObjectFlag eFlag, bool bSet)
{
	Ptr<CSculptInstance>		pObject;
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;
	Ptr<CSculptStep>			pStep;
	const char*					szName;
	size						i;

	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		if (((eFlag == SOF_Hidden) ? pObject->mbHidden : pObject->mbFrozen) == bSet)
		{
			continue;
		}
		pAfter = OLMalloc<CSculptProperties>(Lifetime(), pObject);
		if (eFlag == SOF_Hidden)
		{
			pAfter->mbHidden = bSet;
		}
		else
		{
			pAfter->mbFrozen = bSet;
		}
		pEdit->Add(pObject, pAfter);
	}
	if (pEdit->mapObjects.NumElements() == 0)
	{
		return false;
	}
	szName = (eFlag == SOF_Hidden) ? (bSet ? "Hide" : "Unhide") : (bSet ? "Freeze" : "Unfreeze");
	pStep = OLMalloc<CSculptStep>(Lifetime(), szName);
	if (bSet)
	{
		AddDeselect(pStep, pObjects);
	}
	pStep->Add(pEdit);
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ClearFlag(ESculptObjectFlag eFlag)
{
	CArray<CSculptInstance>	apAll;
	Ptr<CSculptSelection>	pAll;
	size					i;

	apAll.Init();
	mpScene->GetAll(&apAll);
	pAll = OTMalloc<CSculptSelection>();
	for (i = 0; i < apAll.NumElements(); i++)
	{
		pAll->AddNew(apAll.Get(i));
	}
	apAll.Kill();
	SetObjectsFlag(pAll, eFlag, false);
}


void CSculptPage::HideCommand(void) { SetObjectsFlag(mpSelection, SOF_Hidden, true); }
void CSculptPage::UnhideAllCommand(void) { ClearFlag(SOF_Hidden); }
void CSculptPage::FreezeCommand(void) { SetObjectsFlag(mpSelection, SOF_Frozen, true); }
void CSculptPage::UnfreezeAllCommand(void) { ClearFlag(SOF_Frozen); }


//////////////////////////////////////////////////////////////////////////
//
// A panel that wasn't shown is: the lists catch up with the scene, which
// they don't follow while they're hidden.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PaneShown(void)
{
	mpExplorer->Changed(true);
	mpMaterialList->Changed(true);
}


void CSculptPage::UnlinkCommand(void) { Link(mpSelection, Ptr<CSculptInstance>()); }


//////////////////////////////////////////////////////////////////////////
//
// Edit's Clone: the selected objects again, where they are.  Posted, as it
// shows a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CloneCommand(void)
{
	mpTool->Cancel(this);
	if (!HasSelection())
	{
		return;
	}
	MakeClones();
	AskForClones();
}


//////////////////////////////////////////////////////////////////////////
//
// Clones of what's selected are to be dragged: drawn where it is, and moved
// by what's returned.  They're drawn until they're kept or dropped.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptTransform> CSculptPage::BeginClones(void)
{
	MakeClones();
	return mpClones->Drag();
}


//////////////////////////////////////////////////////////////////////////
//
// Clones of what's selected, moved by the page's settings.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeClones(void)
{
	SSculptTransformBy	sBy;

	DescribeTransform(&sBy);
	mpClones = OLMalloc<CSculptClones>(Lifetime(), this, WithoutInner(mpSelection), &sBy);
}


bool CSculptPage::IsCloning(void) { return mpClones.IsNotNull(); }


//////////////////////////////////////////////////////////////////////////
//
// The drag of them has ended, psAmount from where it began.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ClonesDragged(SSculptTransformAmount* psAmount)
{
	mpClones->Dragged(psAmount);
	mpWindow->Post(&mpClones, &CSculptClones::Ask);
}


//////////////////////////////////////////////////////////////////////////
//
// False if nothing was being cloned.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DropClones(void)
{
	Ptr<CSculptClones>	pClones;

	if (mpClones.IsNull())
	{
		return false;
	}
	pClones = mpClones;
	mpClones = NULL;
	mpWindow->CancelPosted(&pClones);
	pClones->Drop();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Asks how they're to be cloned, and does it or drops them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AskForClones(void)
{
	SSculptCloneOptions	sOptions;
	bool				bOne;

	if (mpClones.IsNull())
	{
		return;
	}
	sOptions.Init();
	sOptions.bInstance = mbCloneInstances;
	sOptions.bCanInstance = CanInstance(mpClones->GetOf());
	bOne = (mpClones->GetOf()->NumObjects() == 1);
	if (bOne)
	{
		sOptions.szName.Kill();
		mpScene->NewNameLike(mpClones->GetOf()->GetLast()->mszName.Text(), false, &sOptions.szName);
	}
	if (AskCloneOptions(&sOptions, mpClones->IsDragged(), bOne))
	{
		KeepClones(&sOptions);
	}
	else
	{
		DropClones();
	}
	sOptions.Kill();
}


bool CSculptPage::AskCloneOptions(SSculptCloneOptions* psOptions, bool bCopies, bool bName)
{
	return AskSculptDialog(OTMalloc<CSculptCloneDialog>(mpWindow, mpsLook, psOptions, bCopies, bName), psOptions);
}


//////////////////////////////////////////////////////////////////////////
//
// One of them at least can be an instance: neither a compound nor an
// operand is ever one, nor what depends on where it stands from others.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::CanInstance(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptInstance>	pObject;
	size					i;

	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		if ((CSculptCompoundBase::From(&pObject) == NULL) && pObject->mpObject->mpBase->CanBeShared() && !CSculptCompoundBase::IsOperand(&pObject))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The clones are added to the scene and selected, as one step.  The first of
// one object has the name it was given.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepClones(SSculptCloneOptions* psOptions)
{
	Ptr<CSculptClones>		pClones;
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptStep>		pStep;
	int32					iTimes;

	pClones = mpClones;
	if (!DropClones())
	{
		return;
	}
	mbCloneInstances = psOptions->bInstance;
	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Clone");
	for (iTimes = 1; iTimes <= psOptions->iCopies; iTimes++)
	{
		AddCloneSet(pStep, pClones->GetOf(), pClones->Make(psOptions->bInstance, iTimes), psOptions->szName.Empty() ? NULL : psOptions->szName.Text(), iTimes, pAfter);
	}
	AddedClones(pStep, pAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// A set of clones of pOf, the iTimes-th, put in the scene, in pStep and in
// pAfter.  Each has the next name like its original's; or with a szName the
// first set has that, and those after it the next like it.  An operand's
// clone is another of its compound's operands, and a compound's clone has
// clones of its operands.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCloneSet(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pOf, Ptr<CSculptSelection> pSet, const char* szName, int32 iTimes, Ptr<CSculptSelection> pAfter)
{
	Ptr<CSculptInstance>	pClone;
	CChars					szNext;
	size					i;

	for (i = 0; i < pSet->NumObjects(); i++)
	{
		pClone = pSet->GetObjectAt(i);
		if ((iTimes == 1) && (szName != NULL))
		{
			pClone->mszName.Set(szName);
		}
		else
		{
			mpScene->NewNameLike((szName == NULL) ? pClone->mszName.Text() : szName, false, &szNext);
			pClone->mszName.Set(szNext.Text());
			szNext.Kill();
		}
		pAfter->AddNew(pClone);
		if (!CSculptCompoundBase::IsOperand(&pOf->GetObjectAt(i)))
		{
			pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pClone, mpScene->NumObjects(), true));
			mpScene->mpObjects->Add(pClone);
		}
	}
	AddOperandClones(pStep, pOf, pSet, iTimes);
	for (i = 0; i < pSet->NumObjects(); i++)
	{
		NameOperands(pSet->GetObjectAt(i));
	}
}


//pStep's clones are all in the scene: they're selected, and it's done.
void CSculptPage::AddedClones(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pAfter)
{
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	mpExplorer->Changed(true);
	mpHistory->Add(pStep);
	ApplySelection(pAfter);
	AskForMoved();  //They were drawn as their originals are.
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the scene's objects are of each CSculptObject.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CountUses(CHashMapSculptUses* pcUses)
{
	CSculptObject*	pcObject;
	int32*			piUses;
	int32			iUses;
	size			i;

	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pcObject = &mpScene->GetPlainAt(i)->mpObject;
		piUses = pcUses->Get(pcObject);
		iUses = (piUses != NULL) ? *piUses + 1 : 1;
		*pcUses->Put(pcObject) = iUses;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Make Unique: each of pObjects that's an instance has a CSculptObject
// of its own, a copy of the one it shared, and is drawn as it was.  The last
// of an object's instances keeps it.  False if none is one.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::MakeUnique(Ptr<CSculptSelection> pObjects)
{
	CHashMapSculptUses		cUses;
	Ptr<CSculptObjectsEdit>	pEdit;
	Ptr<CSculptInstance>	pObject;
	int32*					piUses;
	size					i;

	cUses.Init();
	CountUses(&cUses);
	pEdit = OLMalloc<CSculptObjectsEdit>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i);
		piUses = cUses.Get(&pObject->mpObject);
		if ((piUses != NULL) && (*piUses > 1))
		{
			(*piUses)--;
			pEdit->Add(pObject, pObject->mpObject->Copy());
		}
	}
	cUses.Kill();
	if (pEdit->mapInstances.NumElements() == 0)
	{
		return false;
	}
	mpTool->Cancel(this);
	DoEdit("Make Unique", pEdit);
	return true;
}


void CSculptPage::MakeUniqueCommand(void) { MakeUnique(mpSelection); }
Ptr<CButton> CSculptPage::GetMakeUniqueButton(void) const { return mpUnique; }
bool CSculptPage::IsMakeUniqueShown(void) { return mpUniqueRow->GetParent().IsNotNull(); }


//////////////////////////////////////////////////////////////////////////
//
// Its button is there only while there's something to make unique, which
// says too that what's selected is an instance.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowUnique(void)
{
	ShowModifyRow(mpUniqueRow, SMR_Unique, HasInstances());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each command has anything to act on: it's greyed if not.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::HasObjects(void) { return mpScene->NumObjects() > 0; }
bool CSculptPage::HasSelection(void) { return mpSelection->NumObjects() > 0; }
bool CSculptPage::HasHidden(void) { return HasFlag(SOF_Hidden); }
bool CSculptPage::HasFrozen(void) { return HasFlag(SOF_Frozen); }
bool CSculptPage::CanIsolate(void) { return HasSelection() || IsIsolated(); }


bool CSculptPage::HasFlag(ESculptObjectFlag eFlag)
{
	CArray<CSculptInstance>	apAll;
	bool					bHas;
	size					i;

	apAll.Init();
	mpScene->GetAll(&apAll);
	bHas = false;
	for (i = 0; !bHas && (i < apAll.NumElements()); i++)
	{
		bHas = (eFlag == SOF_Hidden) ? apAll.Get(i)->mbHidden : apAll.Get(i)->mbFrozen;
	}
	apAll.Kill();
	return bHas;
}


bool CSculptPage::HasLinked(void)
{
	size	i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		if (mpSelection->GetObjectAt(i)->mpParent.IsNotNull() && !CSculptCompoundBase::IsOperand(&mpSelection->GetObjectAt(i)))
		{
			return true;
		}
	}
	return false;
}


bool CSculptPage::HasInstances(void)
{
	CHashMapSculptUses	cUses;  //Of the selected objects' alone.
	CSculptObject*		pcObject;
	int32*				piUses;
	size				i;
	bool				bFound;

	if (!HasSelection())
	{
		return false;
	}
	cUses.Init();
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pcObject = &mpSelection->GetObjectAt(i)->mpObject;
		*cUses.Put(pcObject) = 0;
	}
	bFound = false;
	for (i = 0; !bFound && (i < mpScene->NumObjects()); i++)
	{
		pcObject = &mpScene->GetPlainAt(i)->mpObject;
		piUses = cUses.Get(pcObject);
		if (piUses != NULL)
		{
			(*piUses)++;
			bFound = *piUses > 1;
		}
	}
	cUses.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveObject(Ptr<CSculptInstance> pObject)
{
	if (pObject.IsNull())
	{
		return false;
	}
	return RemoveObjects(OLMalloc<CSculptSelection>(Lifetime(), pObject));
}


//////////////////////////////////////////////////////////////////////////
//
// pObjects taken out of the scene, and out of what's drawn; a
// CSculptObject goes from the builder if no other object has it.  Their
// children that aren't among them stay where they are, linked to the
// world, as Max's Unlink leaves them (AddLink).  False, with nothing
// changed, if none is in the scene.  A step, Delete: they're
// deselected, the children placed and linked to the world, then the
// objects removed from the last in the scene's list to the first, so
// each goes back where it was.  An operand is taken out of its
// compound, and what grew by one of them does so no more.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveObjects(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptInstance>	pObject;
	Ptr<CSculptLinkEdit>	pLinks;
	Ptr<CSculptStep>		pStep;
	size					uiRemoved;
	size					i;

	pStep = OLMalloc<CSculptStep>(Lifetime(), "Delete");
	AddDeselect(pStep, pObjects);
	AddWithoutSurroundings(pStep, pObjects);
	uiRemoved = AddWithoutOperands(pStep, pObjects);
	pLinks = OLMalloc<CSculptLinkEdit>(Lifetime());
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		if (pObject->mpParent.IsNotNull() && pObjects->Has(pObject->mpParent) && !pObjects->Has(pObject))
		{
			pLinks->Add(pObject, Ptr<CSculptInstance>());
		}
	}
	if (pLinks->NumObjects() > 0)
	{
		pStep->Add(pLinks);
	}
	for (i = mpScene->NumObjects(); i > 0; i--)
	{
		pObject = mpScene->GetObjectAt(i - 1);
		if (pObjects->Has(pObject))
		{
			pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pObject, i - 1, false));
			uiRemoved++;
		}
	}
	if (uiRemoved == 0)
	{
		return false;
	}
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Delete: what's selected.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DeleteCommand(void)
{
	RemoveObjects(mpSelection);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object that's drawn may not be selected (CScenePick::Pick),
// pvPage the page: a click goes through it to what's behind.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptPassOver(CInstanceMesh* pcInstanceMesh, void* pvPage)
{
	CSculptPage*			pcPage;
	Ptr<CSculptInstance>	pObject;

	pcPage = (CSculptPage*)pvPage;
	pObject = pcPage->GetBuilder()->FindObject(Ptr<CInstanceMesh>(pcInstanceMesh));
	return pObject.IsNull() || !pcPage->IsSelectable(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
// The object drawn at the view's point x, y (CSceneCanvasDraw::PickAt);
// NULL for none, or before the view has been drawn.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::PickObject(int32 x, int32 y, bool bSelectable)
{
	return mpBuilder->FindObject(GetView()->GetDraw()->PickAt(x, y, NULL, bSelectable ? SculptPassOver : NULL, this));
}


//////////////////////////////////////////////////////////////////////////
//
// The point of an object drawn at the view's x, y, and the way out of its
// face there.  Any object that's drawn, selectable or not.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::FindSurface(int32 x, int32 y, SFloat32Vec3* psPoint, SFloat32Vec3* psNormal)
{
	SScenePickHit	sHit;
	SFloat32Ray		sRay;

	if (GetView()->GetDraw()->PickAt(x, y, &sHit).IsNull() || !GetView()->GetDraw()->ScreenRay(x, y, &sRay) || !mpBuilder->FindFacing(&sHit, &sRay.sDirection, psNormal))
	{
		return false;
	}
	*psPoint = sHit.sPoint;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The node editor edited the shown material's graph: a step
// named as the edit, a setting's if it was one, of the graph as the
// history had it before and a copy of it now, which is the next edit's
// before.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NodesEdited(void)
{
	Ptr<CSculptGraph>	pBefore;
	Ptr<CSculptGraph>	pAfter;
	Ptr<CSculptStep>	pStep;

	mpMaterial->mpGraph = mpNodes->GetGraph();
	pBefore = mpHistory->GetKept(mpMaterial);
	pAfter = mpNodes->GetGraph()->Copy(Lifetime());
	mpHistory->SetKept(mpMaterial, pAfter);
	pStep = OLMalloc<CSculptStep>(Lifetime(), mpNodes->GetEditName(), mpNodes->IsSettingEdit());
	pStep->Add(OLMalloc<CSculptGraphEdit>(Lifetime(), mpMaterial, pBefore, pAfter));
	mpHistory->Add(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node's Texels per Unit or Largest Image was set: the
// material's, a setting's step.  Or its 2-Sided was ticked, a step each
// time.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::OutputSet(void)
{
	Ptr<CSculptMaterialProperties>	pAfter;
	const char*						szName;
	bool							bTicked;

	pAfter = OLMalloc<CSculptMaterialProperties>(Lifetime(), mpMaterial);
	pAfter->mbTwoSided = mpNodes->IsTwoSided();
	pAfter->mfTexelsPerUnit = mpNodes->GetTexelsPerUnit();
	pAfter->miLargestImage = mpNodes->GetLargestImage();
	if (pAfter->IsImageAs(mpMaterial))
	{
		return;
	}
	bTicked = (pAfter->mbTwoSided != mpMaterial->mbTwoSided);
	szName = bTicked ? "2-Sided" : ((pAfter->miLargestImage != mpMaterial->miLargestImage) ? "Largest Image" : "Texels per Unit");
	DoEdit(szName, OLMalloc<CSculptMaterialEdit>(Lifetime(), mpMaterial, pAfter), !bTicked);
}


//////////////////////////////////////////////////////////////////////////
//
// pStep done, and added to the history: its edits made, first to last,
// through the Apply functions, and what they changed asked for together,
// as an undo's is.  A setting's step is timed from now, once shown
// (CSculptHistory::SettingHandled).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Do(Ptr<CSculptStep> pStep)
{
	BeginApplying();
	pStep->Redo(this);
	mpHistory->Add(pStep);
	Applied(true);
	mpHistory->SettingHandled();
}


//////////////////////////////////////////////////////////////////////////
//
// A step of the one edit, done.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DoEdit(const char* szName, Ptr<CSculptEdit> pEdit, bool bSetting)
{
	Ptr<CSculptStep>	pStep;

	pStep = OLMalloc<CSculptStep>(Lifetime(), szName, bSetting);
	pStep->Add(pEdit);
	Do(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's CSculptObject's base is pBase: a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetBase(Ptr<CSculptInstance> pObject, Ptr<CSculptBase> pBase, const char* szStep, bool bSetting)
{
	DoEdit(szStep, OLMalloc<CSculptBaseEdit>(Lifetime(), pObject->mpObject, pBase), bSetting);
}


//////////////////////////////////////////////////////////////////////////
//
// Edit's Undo and Redo, and with bStep its Undo Step and Redo Step
// (CSculptHistory).  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Undo(bool bStep)
{
	mpTool->Cancel(this);
	BeginApplying();
	return Applied(mpHistory->Undo(this, bStep));
}


bool CSculptPage::Redo(bool bStep)
{
	mpTool->Cancel(this);
	BeginApplying();
	return Applied(mpHistory->Redo(this, bStep));
}


//////////////////////////////////////////////////////////////////////////
//
// A step is done, undone or redone: what it changed is asked for, all together,
// and the Modify tab shows its stacks as they are.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Applied(bool bDone)
{
	mbBuiltApplied = mpBuilder->FindMoved() || mbBuiltApplied;
	EndApplying(false);
	ShowModifyRows();
	return bDone;
}


//////////////////////////////////////////////////////////////////////////
//
// Between these two the Apply functions only mark what they change, and at
// the end it's shown and asked for all together.  One pair may be inside
// another: bWas is what BeginApplying returned, and only the outer one's end
// asks.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::BeginApplying(void)
{
	bool	bWas;

	bWas = mbApplying;
	mbApplying = true;
	return bWas;
}


void CSculptPage::EndApplying(bool bWas)
{
	mbApplying = bWas;
	if (mbApplying)
	{
		return;
	}
	if (mbStacksApplied)
	{
		mbStacksApplied = false;
		mpModifiers->StacksChanged();
	}
	if (mbBuiltApplied)
	{
		mbBuiltApplied = false;
		Rebake(true, SRB_Applied);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab's rows under the stack are those the current object has.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifyRows(void)
{
	ShowUnique();
	ShowOperandForm();
	ShowSlots();
	ShowSurroundings();
	ShowScatter();
	ShowTile();
	ShowPresets();
}


void CSculptPage::ShowStacksApplied(void)
{
	if (mbApplying)
	{
		mbStacksApplied = true;
		return;
	}
	mpModifiers->StacksChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's undo and redo commands (Control+Z and Control+Shift+Z: a
// chord's key isn't given as a key, only as its command).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::UndoCommand(void) { Undo(); }
void CSculptPage::RedoCommand(void) { Redo(); }
void CSculptPage::UndoStepCommand(void) { Undo(true); }
void CSculptPage::RedoStepCommand(void) { Redo(true); }
bool CSculptPage::CanUndo(void) { return mpHistory->CanUndo(); }
bool CSculptPage::CanRedo(void) { return mpHistory->CanRedo(); }
bool CSculptPage::CanUndoStep(void) { return mpHistory->CanUndo(true); }
bool CSculptPage::CanRedoStep(void) { return mpHistory->CanRedo(true); }
Ptr<CSculptHistory> CSculptPage::GetHistory(void) const { return mpHistory; }


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's graph is a copy of pGraph, which the history holds, the
// node editor showing it if it's the current object's material, and
// every CSculptObject of it is made again.  Not a step: an undo or a
// redo of one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyGraph(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pGraph)
{
	pMaterial->mpGraph = pGraph->Copy(pMaterial->Lifetime());  //Persistent, as the graph it replaces.
	mpHistory->SetKept(pMaterial, pGraph);
	if (pMaterial == mpMaterial)
	{
		mpNodes->ShowGraph(pMaterial->mpGraph);
	}
	RebakeMaterial(pMaterial);
}


//////////////////////////////////////////////////////////////////////////
//
// Its name, its image's size and 2-Sided are pProperties'.  What it's on is
// made again if either of the last two is another.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyMaterial(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptMaterialProperties> pProperties)
{
	bool	bAnother;
	bool	bNamed;

	bNamed = !pMaterial->mszName.Equals(pProperties->mszName);
	bAnother = !pProperties->IsImageAs(pMaterial);
	pMaterial->mszName.Set(pProperties->mszName.Text());
	pProperties->GiveImage(pMaterial);
	if (pMaterial == mpMaterial)
	{
		mpNodes->ShowImageSize(pMaterial->mfTexelsPerUnit, pMaterial->miLargestImage);
		mpNodes->ShowTwoSided(pMaterial->mbTwoSided);
		mpMaterialForm->ShowName(pMaterial);
	}
	if (bNamed)
	{
		mpMaterialList->Changed(true);
	}
	if (bAnother)
	{
		RebakeMaterial(pMaterial);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial put in the scene's list at uiIndex.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyMaterialAdd(Ptr<CSculptMaterial> pMaterial, size uiIndex)
{
	if (uiIndex >= mpScene->NumMaterials())
	{
		mpScene->mpMaterials->Add(pMaterial);
	}
	else
	{
		mpScene->mpMaterials->Insert(uiIndex, pMaterial);
	}
	mpMaterialList->Changed(true);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial taken out of the scene's list; the objects that had it are its
// step's to take it off first.  If it was shown, the current object's is.
// Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyMaterialRemove(Ptr<CSculptMaterial> pMaterial)
{
	mpScene->mpMaterials->RemoveAt(FindMaterial(pMaterial));
	mpMaterialList->Changed(true);
	if (pMaterial == mpMaterial)
	{
		ChooseMaterial(Ptr<CSculptMaterial>());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject has pMaterial in iSlot, or none for NULL: it's made again, baked
// with it or in its instances' colours.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyAssign(Ptr<CSculptObject> pObject, int32 iSlot, Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptBuilt>	pBuilt;

	pObject->SetMaterial(iSlot, pMaterial);
	mpBuilder->MaterialGiven(pObject);
	if ((pObject == GetCurrentObject()) && !mbMaterialChosen)
	{
		ShowMaterial(GetCurrentMaterial());
	}
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (pBuilt.IsNotNull())
	{
		RebakeBuilt(pBuilt);
	}
	ShowStatus(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything pMaterial is on is baked again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RebakeMaterial(Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	if ((pMaterial == mpMaterial) && !mbApplying)
	{
		Rebake(true, SRB_Material);
		return;
	}
	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		if (pBuilt->mpObject->HasMaterial(&pMaterial))
		{
			RebakeBuilt(pBuilt);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's modifiers are pModifiers, which the Modify tab shows if it's
// a selected object's, and it's made again.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyModifiers(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pModifiers)
{
	Ptr<CSculptBuilt>	pBuilt;

	pObject->mpModifiers = pModifiers;
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (pBuilt.IsNotNull())
	{
		ShowModifiers(pBuilt);
		RebakeBuilt(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's base is pBase, which the panel's Shape says if it's the
// current object's, and it's made again.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyBase(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pBase)
{
	Ptr<CSculptBuilt>	pBuilt;
	bool				bEditor;
	bool				bCompound;

	bCompound = (dynamic_cast<CSculptCompoundBase*>(&pObject->mpBase) != NULL) || (dynamic_cast<CSculptCompoundBase*>(&pBase) != NULL);  //A compound collapsed is one no longer.
	pObject->mpBase = pBase;
	if (mpBuilder->FindOperands(pObject))
	{
		mpBuilder->SetSelected(mpSelection);
	}
	if (bCompound)
	{
		mpExplorer->Changed(true);
		mpViews->LinesChanged();
		ShowOperandForm();
	}
	bEditor = mpBuilder->GiveBase(pObject);
	mpBuilder->MaterialGiven(pObject);  //It may have other slots.
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (bEditor && pBuilt->mbModified)
	{
		ShowStacksApplied();
	}
	if (pObject == GetCurrentObject())
	{
		if (!mbMaterialChosen && (mpMaterial != GetCurrentMaterial()))
		{
			ShowMaterial(GetCurrentMaterial());
		}
		ShowDisplaced();
		ShowMade();
		EndUnusableTool();
	}
	if (pBuilt.IsNotNull())
	{
		RebakeBuilt(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where pObject is, from its parent, and its pivot.  Drawn there, its
// children with it; an operand's compound is made again.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyPlace(Ptr<CSculptInstance> pObject, SSculptPlace* psPlace)
{
	Ptr<CSculptBuilt>	pCompound;

	psPlace->Set(&pObject);
	pCompound = CSculptCompoundBase::IsOperand(&pObject) ? mpBuilder->FindBuilt(pObject->mpParent->mpObject) : Ptr<CSculptBuilt>();
	if (pCompound.IsNotNull())
	{
		RebakeBuilt(pCompound);
	}
	mpBuilder->Placed(pObject);
	mpViews->GetViewed()->SceneChanged(NULL);
	mpStatusBar->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Several, and what they change is asked for together: a drag of a
// thousand operands makes their compound once.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyPlaces(CArray<CSculptInstance>* papObjects, CArraySculptPlaces* pasPlaces)
{
	bool	bApplying;
	size	i;

	bApplying = BeginApplying();
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		ApplyPlace(papObjects->Get(i), pasPlaces->Get(i));
	}
	EndApplying(bApplying);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's name, parent and flags are pProperties'.  A hidden object
// isn't drawn.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyProperties(Ptr<CSculptInstance> pObject, Ptr<CSculptProperties> pProperties)
{
	pObject->mszName.ReInit();
	pObject->mszName.Append(pProperties->mszName.Text());
	pObject->mpParent = pProperties->mpParent;
	pObject->mbHidden = pProperties->mbHidden;
	pObject->mbFrozen = pProperties->mbFrozen;
	pObject->mbCastShadows = pProperties->mbCastShadows;
	pObject->mbReceiveShadows = pProperties->mbReceiveShadows;
	if (pObject->muiColour != pProperties->muiColour)
	{
		pObject->muiColour = pProperties->muiColour;
		mpBuilder->ColourChanged(pObject);
	}
	mpBuilder->Placed(pObject);
	mpBuilder->FlagsChanged(pObject);
	if (pObject == mpCurrent)
	{
		ShowNames();
	}
	mpExplorer->Changed(true);
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject put in the scene's list at uiIndex, and drawn once made: the
// queue is asked for its CSculptObject if no other object has it yet.
// Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyAdd(Ptr<CSculptInstance> pObject, size uiIndex)
{
	if (uiIndex >= mpScene->NumObjects())
	{
		mpScene->mpObjects->Add(pObject);
	}
	else
	{
		mpScene->mpObjects->Insert(uiIndex, pObject);
	}
	mpExplorer->Changed(true);
	DrawObject(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DrawObject(Ptr<CSculptInstance> pObject, Ptr<CSculptObject> pLike)
{
	Ptr<CSculptBuilt>	pBuilt;

	mpBuilder->Added(pObject);
	pBuilt = mpBuilder->FindBuilt(pObject->mpObject);
	if (pBuilt.IsNotNull() && (pBuilt->muiAsked == 0) && (pLike.IsNull() || !mpBuilder->TakeMade(pBuilt, pLike)))
	{
		RebakeBuilt(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of papInstances is of the CSculptObject beside it in papObjects.
// What's made for the one it was of is its new one's too, as one is a copy
// of the other that nothing has changed since.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyObjects(CArray<CSculptInstance>* papInstances, CArray<CSculptObject>* papObjects)
{
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptObject>		pWas;
	Ptr<CSculptBuilt>		pBuilt;
	size					i;

	for (i = 0; i < papInstances->NumElements(); i++)
	{
		pInstance = papInstances->Get(i);
		pWas = pInstance->mpObject;
		pInstance->mpObject = papObjects->Get(i);
		mpBuilder->ObjectGiven(pInstance);
		pBuilt = mpBuilder->FindBuilt(pInstance->mpObject);
		if (pBuilt.IsNotNull() && (pBuilt->muiAsked == 0) && !mpBuilder->TakeMade(pBuilt, pWas))
		{
			RebakeBuilt(pBuilt);
		}
	}
	ShowCurrent(mpCurrent);
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// An object of its own CSculptObject, of pBase with no modifiers, named and
// coloured as the scene's next.  It's in no scene yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::NewInstance(Ptr<CSculptBase> pBase, Ptr<CSculptMaterial> pMaterial, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pInstance;
	CChars					szName;

	mpScene->NewName(pBase->GetKindName(), false, &szName);
	pInstance = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), pMaterial), pParent);
	szName.Kill();
	pInstance->muiColour = SculptObjectColour(mpScene->NumObjects());
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// An object of pBase, with no material, being made with the mouse: it's
// drawn, and isn't the scene's until it's kept, so nothing else that's
// done meanwhile meets it.  Its name and colour are the next.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::DrawMaking(Ptr<CSculptBase> pBase, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation)
{
	Ptr<CSculptInstance>	pMaking;

	pMaking = NewInstance(pBase, Ptr<CSculptMaterial>(), Ptr<CSculptInstance>());
	pMaking->msPosition = *psPosition;
	pMaking->msRotation = *psRotation;
	DrawObject(pMaking);
	return pMaking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DropMaking(Ptr<CSculptInstance> pObject)
{
	mpBuilder->Removed(pObject);
	mpViews->GetViewed()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What was being made is the scene's, and all that's selected: a step,
// Create, already done.  Or, made on a compound's surface, it's pCompound's
// last operand, a union, where it is.  The Create tab's settings are its.
// It has the materials of the preset chosen in Create, if one was.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepMaking(Ptr<CSculptInstance> pObject, Ptr<CSculptInstance> pCompound)
{
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptStep>		pStep;

	if (pCompound.IsNotNull())
	{
		mpBuilder->Removed(pObject);
		CSculptBuilder::PlaceUnder(&pObject, pCompound);
		pObject->mpParent = pCompound;
		KeepOperand(pCompound, pObject, SOO_Union);
		mpMade = pObject;
		ShowMade();
		return;
	}
	pAfter = OLMalloc<CSculptSelection>(Lifetime(), pObject);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Create");
	pStep->Add(OLMalloc<CSculptObjectEdit>(Lifetime(), pObject, mpScene->NumObjects(), true));
	pStep->Add(OLMalloc<CSculptSelectEdit>(Lifetime(), mpSelection, pAfter));
	mpScene->mpObjects->Add(pObject);
	mpExplorer->Changed(true);
	GiveCreatePreset(pStep, pObject);
	mpHistory->Add(pStep);
	mpMade = pObject;
	ApplySelection(pAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject taken out of the scene, and out of what's drawn; its
// CSculptObject goes from the builder if no other object has it.  Its
// children are its step's to move first, and it's its step's to have it
// selected no more.  Nothing for one not in the scene.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ApplyRemove(Ptr<CSculptInstance> pObject)
{
	size	uiIndex;

	uiIndex = FindObject(pObject);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	mpScene->mpObjects->RemoveAt(uiIndex);
	mpExplorer->Changed(true);
	mpBuilder->Removed(pObject);
	ShowStatus(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Where pObject is in the scene's list, ARRAY_ELEMENT_NOT_FOUND if it
// isn't in it.
//
//////////////////////////////////////////////////////////////////////////
size CSculptPage::FindObject(Ptr<CSculptInstance> pObject)
{
	size	i;

	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		if (mpScene->GetObjectAt(i) == pObject)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt is made again: now, or at the end of the undo or the redo that's
// going on, with all else it changes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RebakeBuilt(Ptr<CSculptBuilt> pBuilt)
{
	if (mbApplying)
	{
		pBuilt->mbApplied = true;
		mbBuiltApplied = true;
		return;
	}
	Rebake(true, SRB_One, pBuilt);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's editor's stack has its CSculptObject's modifiers, unless it
// has already, and the Modify tab shows them, if it's one of those it
// shows.  Not a change of the tab's, so not a step: whoever calls this
// bakes them.  The mesh drawn is kept until the queue makes the next, as
// for a change in the tab.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifiers(Ptr<CSculptBuilt> pBuilt)
{
	if (!pBuilt->mbModified || pBuilt->mpObject->mpModifiers->Same(&pBuilt->mpEditor))
	{
		return;
	}
	mpBuilder->Sync(pBuilt);
	ShowStacksApplied();
}


//////////////////////////////////////////////////////////////////////////
//
// The left button did something in the view: what, is for the tool.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::LeftButton(CSceneView* pcView)
{
	Ptr<CSculptTool>	pTool;

	pTool = mpTool;  //Held, as what it does may end it.
	pTool->Left(this, pcView->GetLeft());
	ShowPrompt();
}


//////////////////////////////////////////////////////////////////////////
//
// pTool is what the left button does from now, NULL for selecting.  The
// one there was is let go of with whatever it was in the middle of.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetTool(Ptr<CSculptTool> pTool)
{
	CSculptCreateTool*	pcCreate;

	mpTool->Cancel(this);
	mpTool = pTool.IsNotNull() ? pTool : Ptr<CSculptTool>(OLMalloc<CSculptSelectTool>(Lifetime()));
	TellHover();
	mpOperandForm->SetAdding(IsPicking(SPK_Operand));
	mpSurroundings->SetAdding(IsPicking(SPK_Surrounding));
	mpScatterForm->SetAdding(IsPicking(SPK_Copied));
	mpScatterForm->SetPicking(IsPicking(SPK_Surface));
	mpCreate->GetScatterButton()->SetHighlighted(IsPicking(SPK_Scatter));
	mpStatusBar->Changed();
	pcCreate = dynamic_cast<CSculptCreateTool*>(&mpTool);
	mpCreate->SetHighlighted((pcCreate != NULL) ? pcCreate->GetKind() : -1);
	mpViews->LinesChanged();
	KeysChanged();
}


Ptr<CSculptTool> CSculptPage::GetTool(void) const { return mpTool; }


//////////////////////////////////////////////////////////////////////////
//
// The tool is told of the pointer's movements in the active view alone, if
// it wants to be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::TellHover(void)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mpViews->GetView(i)->SetHoverTold((i == mpViews->GetActiveIndex()) && mpTool->WantsHover());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another view is the active one: what the tool was part way through in
// the one that was, a cylinder yet to be given its height, is dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ViewActivated(void)
{
	mpTool->Cancel(this);
	TellHover();
	mpViews->LinesChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A right click in the view is for the tool, or with nothing for it to do
// opens the view's menu (AddViewMenus).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RightClicked(CSceneView* pcView)
{
	if (!EndTool())
	{
		pcView->OpenMenu();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the tool is part way through is dropped, or with nothing part way it's
// back to selecting.  False if it's a tool that stays, with nothing to drop.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::EndTool(void)
{
	if (mpTool->Cancel(this))
	{
		return true;
	}
	if (mpTool->Stays())
	{
		return false;
	}
	SetTool(NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's four: Select Object, and Select and Move, Rotate and Scale.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SelectCommand(void) { SetTool(NULL); }
void CSculptPage::MoveCommand(void) { SetTool(OLMalloc<CSculptTransformTool>(Lifetime(), TG_Move)); }
void CSculptPage::RotateCommand(void) { SetTool(OLMalloc<CSculptTransformTool>(Lifetime(), TG_Rotate)); }
void CSculptPage::ScaleCommand(void) { SetTool(OLMalloc<CSculptTransformTool>(Lifetime(), TG_Scale)); }
bool CSculptPage::IsMoving(void) { return IsTransforming(TG_Move); }
bool CSculptPage::IsRotating(void) { return IsTransforming(TG_Rotate); }
bool CSculptPage::IsScaling(void) { return IsTransforming(TG_Scale); }


bool CSculptPage::IsSelecting(void)
{
	return (dynamic_cast<CSculptSelectTool*>(&mpTool) != NULL) && (dynamic_cast<CSculptTransformTool*>(&mpTool) == NULL);
}


bool CSculptPage::IsTransforming(ETransformGizmo eKind)
{
	CSculptTransformTool*	pcTool;

	pcTool = dynamic_cast<CSculptTransformTool*>(&mpTool);
	return (pcTool != NULL) && (pcTool->GetKind() == eKind);
}


//////////////////////////////////////////////////////////////////////////
//
// What the transform tools and the status bar's numbers go along, and what
// they turn and scale about.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetTransformAxes(ESculptAxes eAxes)
{
	mpTool->Cancel(this);
	meAxes = eAxes;
	mpStatusBar->Changed();
	mpViews->LinesChanged();
}


void CSculptPage::SetTransformCentre(ESculptCentre eCentre)
{
	mpTool->Cancel(this);
	if (mpSelection->NumObjects() > 1)
	{
		meCentreOfSeveral = eCentre;
	}
	else
	{
		meCentreOfOne = eCentre;
	}
	mpStatusBar->Changed();
	mpViews->LinesChanged();
}


ESculptAxes CSculptPage::GetTransformAxes(void) const { return meAxes; }
ESculptCentre CSculptPage::GetTransformCentre(void) { return (mpSelection->NumObjects() > 1) ? meCentreOfSeveral : meCentreOfOne; }


//////////////////////////////////////////////////////////////////////////
//
// Max's Affect Pivot Only: the transform tools and the numbers move and
// turn the selected objects' pivots, and the objects stay.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetPivotOnly(bool bPivotOnly)
{
	if (mbPivotOnly == bPivotOnly)
	{
		return;
	}
	mpTool->Cancel(this);
	mbPivotOnly = bPivotOnly;
	mpPivotOnly->SetHighlighted(bPivotOnly);
	mpStatusBar->Changed();
	mpViews->LinesChanged();
}


bool CSculptPage::IsPivotOnly(void) const { return mbPivotOnly; }
void CSculptPage::PivotOnlyClicked(void) { SetPivotOnly(!mbPivotOnly); }


//////////////////////////////////////////////////////////////////////////
//
// The selected objects' pivots are put back at their objects' own middles,
// unturned.  A step, if any wasn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ResetPivot(void)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	SSculptPlace			sBefore;
	SSculptPlace			sAfter;
	size					i;

	mpTool->Cancel(this);
	pEdit = OLMalloc<CSculptPlaceEdit>(Lifetime());
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		sBefore.Get(&mpSelection->GetObjectAt(i));
		sAfter = sBefore;
		sAfter.sPivotPosition.Init(0.0f, 0.0f, 0.0f);
		sAfter.sPivotRotation.Init(0.0f, 0.0f, 0.0f);
		if (!sAfter.IsSame(&sBefore))
		{
			pEdit->Add(mpSelection->GetObjectAt(i), &sBefore, &sAfter);
		}
	}
	if (pEdit->mapObjects.NumElements() > 0)
	{
		PlaceObjects(pEdit, "Reset Pivot");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing seen of what's selected to have a middle, each is turned
// about its own pivot.  A pivot is always turned about itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::DescribeTransform(SSculptTransformBy* psBy)
{
	SFloat32Bounds	sBounds;

	psBy->eAxes = meAxes;
	psBy->eCentre = mbPivotOnly ? SC_Pivot : GetTransformCentre();
	psBy->bPivot = mbPivotOnly;
	psBy->sMiddle.Init(0.0f, 0.0f, 0.0f);
	if (psBy->eCentre == SC_Selection)
	{
		if (mpBuilder->GetSelectedBounds(&sBounds))
		{
			sBounds.GetCenter(&psBy->sMiddle);
		}
		else
		{
			psBy->eCentre = SC_Pivot;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The gizmo of what's selected: at the selection's middle, or the pivot of
// the object selected last of those that are moved.  False for none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::GetGizmo(ETransformGizmo eKind, STransformGizmo* psGizmo)
{
	Ptr<CSculptSelection>	pLast;
	Ptr<CSculptTransform>	pTransform;
	SSculptTransformBy		sBy;
	SFloat32Vec3			sPivot;
	SFloat32Vec3			asAxes[3];

	if (!HasSelection())
	{
		return false;
	}
	DescribeTransform(&sBy);
	pLast = OLMalloc<CSculptSelection>(Lifetime());
	pLast->Add(mbPivotOnly ? mpSelection->GetLast() : CSculptTransform::FindLastMoved(mpSelection));
	pTransform = OLMalloc<CSculptTransform>(Lifetime(), pLast, &sBy);
	pTransform->GetPivot(&sPivot, asAxes);
	psGizmo->Init(eKind, (sBy.eCentre == SC_Selection) ? &sBy.sMiddle : &sPivot);
	if (meAxes == SA_Local)
	{
		memcpy(psGizmo->asAxes, asAxes, sizeof(asAxes));
	}
	return true;
}


//What moves, turns and scales what's selected, by the page's settings: it moves nothing until it's told to.
Ptr<CSculptTransform> CSculptPage::MakeTransform(void)
{
	SSculptTransformBy	sBy;

	DescribeTransform(&sBy);
	return OLMalloc<CSculptTransform>(Lifetime(), mpSelection, &sBy);
}


//////////////////////////////////////////////////////////////////////////
//
// What pTransform did is a step; false for nothing.  A setting's merges
// with the one before (CSculptHistory::SettingHandled).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::KeepTransform(Ptr<CSculptTransform> pTransform, const char* szName, bool bSetting)
{
	Ptr<CSculptPlaceEdit>	pEdit;
	Ptr<CSculptStep>		pStep;

	pEdit = pTransform->MakeEdit();
	if (pEdit.IsNull())
	{
		return false;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), szName, bSetting);
	pStep->Add(pEdit);
	mpHistory->Add(pStep);
	AskForMoved();
	mpHistory->SettingHandled();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The status bar's numbers, of the kind the tool says: a position, degrees
// or percent.  Along an object's own axes where it is and how it's turned
// are 0, and what's set is how much further it goes (AreNumbersFurther).
// False, and 0s, with nothing selected.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::GetTransformNumbers(SFloat32Vec3* psNumbers)
{
	Ptr<CSculptTransform>	pTransform;
	SFloat32Vec3			asAxes[3];
	ETransformGizmo			eKind;

	psNumbers->Init(0.0f, 0.0f, 0.0f);
	if (!HasSelection())
	{
		return false;
	}
	eKind = mpTool->GetNumbers();
	if (AreNumbersFurther())
	{
		return true;
	}
	pTransform = MakeTransform();
	if (eKind == TG_Move)
	{
		pTransform->GetPivot(psNumbers, asAxes);
	}
	else if (eKind == TG_Rotate)
	{
		pTransform->GetRotation(psNumbers);
		*psNumbers *= 180.0f / N_PI;
	}
	else
	{
		pTransform->GetScale(psNumbers);
		*psNumbers *= 100.0f;
	}
	return true;
}


void CSculptPage::SetTransformNumber(int32 iAxis, float32 fNumber)
{
	Ptr<CSculptTransform>	pTransform;
	SFloat32Vec3			sFurther;
	const char*				szName;

	if (!HasSelection())
	{
		return;
	}
	mpTool->Cancel(this);
	pTransform = MakeTransform();
	sFurther.Init(0.0f, 0.0f, 0.0f);
	switch (mpTool->GetNumbers())
	{
	case TG_Rotate:
		szName = mbPivotOnly ? "Rotate Pivot" : "Rotate";
		if (AreNumbersFurther())
		{
			pTransform->Turn(this, iAxis, NULL, fNumber * (N_PI / 180.0f));
		}
		else
		{
			pTransform->SetRotation(this, iAxis, fNumber * (N_PI / 180.0f));
		}
		break;

	case TG_Scale:
		szName = "Scale";
		pTransform->SetScale(this, iAxis, (fabsf(fNumber) < SCULPT_LEAST_PERCENT) ? SCULPT_LEAST_PERCENT / 100.0f : fNumber / 100.0f);
		break;

	default:
		szName = mbPivotOnly ? "Move Pivot" : "Move";
		if (AreNumbersFurther())
		{
			(&sFurther.x)[iAxis] = fNumber;
			pTransform->Move(this, &sFurther);
		}
		else
		{
			pTransform->SetPosition(this, iAxis, fNumber);
		}
		break;
	}
	KeepTransform(pTransform, szName, true);
}


bool CSculptPage::AreNumbersFurther(void) { return (meAxes == SA_Local) && (mpTool->GetNumbers() != TG_Scale); }


//////////////////////////////////////////////////////////////////////////
//
// The view is about to draw a frame: the brackets of what's selected and
// the tool's lines are made for it.  Once the active one has, the status
// bar says how far apart its grid's lines are and what the tool wants.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeLines(CSceneCanvasDraw* pcDraw)
{
	SRenderLinesView	sView;

	mpBrackets->Clear();
	mpToolLines->Clear();
	if (pcDraw->GetLinesView(&sView))
	{
		mpBuilder->AddBrackets(&mpBrackets, &sView);
		mpBuilder->AddOutlines(&mpToolLines);
		mpTool->AddLines(this, &mpToolLines, &sView, pcDraw == &GetView()->GetDraw());
	}
	if (pcDraw == &GetView()->GetDraw())
	{
		mpStatusBar->Changed();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The view is about to draw with a renderer that has none of the meshes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::GiveMeshes(void)
{
	if (mpBuilder.IsNotNull())
	{
		mpBuilder->GiveMeshes();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of the Create tab's buttons: its kind is made with the mouse
// from now, or no longer if it was already.  What was made last isn't
// what the settings are of, as the next will be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreateClicked(CSculptCreatePanel* pcPanel)
{
	CSculptCreateTool*	pcTool;
	int32				iKind;

	iKind = pcPanel->GetClicked();
	pcTool = dynamic_cast<CSculptCreateTool*>(&mpTool);
	if ((pcTool != NULL) && (pcTool->GetKind() == iKind))
	{
		SetTool(NULL);
		return;
	}
	mpMade = NULL;
	pcPanel->ShowKind(iKind);
	SetTool(OLMalloc<CSculptCreateTool>(Lifetime(), iKind));
}


//////////////////////////////////////////////////////////////////////////
//
// The base of what Create made last, while it's current and of the kind
// Create shows.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBase> CSculptPage::GetMadeBase(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	if (mpMade.IsNull() || pObject.IsNull() || (pObject->mpBase->GetKind() == -1) || (pObject->mpBase->GetKind() != mpCreate->GetKind()))
	{
		return NULL;
	}
	return pObject->mpBase;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting in the Create tab is the object's it made last, while that's
// current: another base, a step, a drag's changes being one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreateSettingChanged(CSculptCreatePanel* pcPanel)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptBase>	pAfter;
	Ptr<CMeshModifier>	pSettings;

	pBase = GetMadeBase();
	pSettings = pcPanel->GetSettings();
	if (pBase.IsNull() || pBase->IsSame(&pSettings))
	{
		return;
	}
	pAfter = pBase->MakeLike(&pSettings);
	DoEdit("Parameter Change", OLMalloc<CSculptBaseEdit>(Lifetime(), mpMade->mpObject, pAfter), true);
}


//////////////////////////////////////////////////////////////////////////
//
// Keyboard Entry's Create: what's typed is made, as one the mouse
// makes is.  Something part way made with the mouse is dropped.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::CreateTyped(CSculptCreatePanel* pcPanel)
{
	Ptr<CMeshModifier>	pTyped;
	SFloat32Vec3		sPosition;
	SFloat32Vec3		sRotation;

	mpTool->Cancel(this);
	pTyped = pcPanel->GetTyped(&sPosition);
	sRotation.Init(0, 0, 0);
	KeepMaking(DrawMaking(MakeSculptBase(pcPanel->GetKind(), &pTyped), &sPosition, &sRotation));
	ShowMade();
}


//////////////////////////////////////////////////////////////////////////
//
// The Create tab's settings are as what it made last has them, if they
// were changed elsewhere: undone, or in the Modify tab.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowMade(void)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CMeshModifier>	pSettings;
	int32				i;

	pBase = GetMadeBase();
	if (pBase.IsNull())
	{
		return;
	}
	pSettings = pBase->MakeSource(LT_Transient);
	for (i = 0; i < pSettings->NumParameters(); i++)
	{
		mpCreate->SetSetting(i, pSettings->GetParameterValue(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowNames(void)
{
	mpCreate->GetNameRow()->Show(mpCurrent);
	mpNameRow->Show(mpCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
// The name typed is the current object's, once it has any letters.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NameEdited(CSculptNameRow* pcRow)
{
	if (mpCurrent.IsNotNull() && (pcRow->GetNameField()->GetText()[0] != 0))
	{
		Rename(mpCurrent, pcRow->GetNameField()->GetText());
	}
}


void CSculptPage::ColourEdited(CSculptNameRow* pcRow) { SetSelectedColour(pcRow->GetColour()); }


//////////////////////////////////////////////////////////////////////////
//
// Another tab than Create ends making things, as Max's does.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::TabChosen(void)
{
	if (mpTabs->IndexOf(mpTabs->GetSelected()) != mpTabs->IndexOfPage(mpHierarchy))
	{
		SetPivotOnly(false);  //As Max: it's seen only there.
	}
	if ((dynamic_cast<CSculptCreateTool*>(&mpTool) != NULL) && (mpTabs->IndexOf(mpTabs->GetSelected()) != mpTabs->IndexOfPage(mpCreatePane)))
	{
		SetTool(NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The current object, or its base, is another: a tool that can't be used
// on it is ended.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::EndUnusableTool(void)
{
	if (!mpTool->CanBeUsed(this))
	{
		SetTool(NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of AddCommands' table.  A view's own has its keys, NULL for none, read
// over the view alone: its context is set before it's given any, as they'd
// be every place's otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCommand(Ptr<CCommandSet> pCommands, const SSculptCommand* psCommand)
{
	Ptr<CCommand>	pCommand;
	Ptr<CImageCel>	pIcon;

	if (psCommand->eIcon != SIC_Count)
	{
		pIcon = MakeIcon(psCommand->eIcon);
	}
	if ((psCommand->eKind == SCC_Posted) || (psCommand->eKind == SCC_PostedInView))
	{
		pCommand = pCommands->AddPosted(psCommand->szName, psCommand->szText, NULL, pIcon, this, psCommand->fRun);
	}
	else
	{
		pCommand = pCommands->Add(psCommand->szName, psCommand->szText, NULL, pIcon, this, psCommand->fRun);
	}
	if ((psCommand->eKind == SCC_View) || (psCommand->eKind == SCC_PostedInView))
	{
		pCommand->SetContext(SCENE_VIEW_CONTEXT);
		pCommand->AddDefaultKeys(psCommand->szKeys);
	}
	if (psCommand->fIsEnabled != NULL)
	{
		pCommand->SetEnabledCheck(this, psCommand->fIsEnabled);
	}
	if (psCommand->fIsChecked != NULL)
	{
		pCommand->SetCheckedCheck(this, psCommand->fIsChecked);
	}
}


Ptr<CImageCel> CSculptPage::MakeIcon(ESculptIcon eIcon)
{
	CColourFormatHelper	cFormat;

	mpWindow->GetColourFormat(&cFormat);
	return CreateSculptIcon(eIcon, mpsLook->pcTheme->GetColour(TC_Icon), &cFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// The page's commands and its views' (CSceneViews::AddCommands) are added
// to pCommands: Edit's Delete, Select All, Select None, Select Invert,
// Selection Lock and Isolate Selection have Max's keys over the view.
// Bind the set's keys after, in a component input with the view's
// contexts (CSceneView::AddContexts).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCommands(Ptr<CCommandSet> pCommands)
{
	static const SSculptCommand	asCommands[] =
	{
		{ SCC_View,         "Edit.Delete",           "Delete",               "Delete",    &CSculptPage::DeleteCommand,          &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_PostedInView, "Edit.Clone",            "Clone...",             "Control+V", &CSculptPage::CloneCommand,           &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.MakeUnique",       "Make Unique",          NULL,        &CSculptPage::MakeUniqueCommand,      &CSculptPage::HasInstances,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.Unlink",           "Unlink Selection",     NULL,        &CSculptPage::UnlinkCommand,          &CSculptPage::HasLinked,          NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.MakeCompound",     "Make Compound",        NULL,        &CSculptPage::CompoundCommand,        &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.Scatter",          "Scatter",              NULL,        &CSculptPage::ScatterCommand,         &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.ExtractOperand",   "Extract Operand",      NULL,        &CSculptPage::ExtractCommand,         &CSculptPage::HasOperand,         NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.CollapseTo",       "Collapse To",          NULL,        &CSculptPage::CollapseToCommand,      &CSculptPage::CanCollapseTo,      NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.CollapseAll",      "Collapse All",         NULL,        &CSculptPage::CollapseAllCommand,     &CSculptPage::CanCollapseAll,     NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.Mirror",           "Mirror...",            NULL,        &CSculptPage::MirrorCommand,          &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.Array",            "Array...",             NULL,        &CSculptPage::ArrayCommand,           &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.Align",            "Align",                "Alt+A",     &CSculptPage::AlignCommand,           &CSculptPage::HasSelection,       &CSculptPage::IsAligning,        SIC_Count },
		{ SCC_Posted,       "Edit.ResetXForm",       "Reset XForm",          NULL,        &CSculptPage::ResetXFormCommand,      &CSculptPage::CanResetXForm,      NULL,                            SIC_Count },
		{ SCC_View,         "Edit.SelectAll",        "Select All",           "Control+A", &CSculptPage::SelectAll,              &CSculptPage::HasObjects,         NULL,                            SIC_Count },
		{ SCC_View,         "Edit.SelectNone",       "Select None",          "Control+D", &CSculptPage::SelectNone,             &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.SelectInvert",     "Select Invert",        "Control+I", &CSculptPage::SelectInvert,           &CSculptPage::HasObjects,         NULL,                            SIC_Count },
		{ SCC_View,         "Edit.SelectObject",     "Select Object",        "Q",         &CSculptPage::SelectCommand,          NULL,                             &CSculptPage::IsSelecting,       SIC_Select },
		{ SCC_View,         "Edit.Move",             "Move",                 "W",         &CSculptPage::MoveCommand,            NULL,                             &CSculptPage::IsMoving,          SIC_Move },
		{ SCC_View,         "Edit.Rotate",           "Rotate",               "E",         &CSculptPage::RotateCommand,          NULL,                             &CSculptPage::IsRotating,        SIC_Rotate },
		{ SCC_View,         "Edit.Scale",            "Scale",                "R",         &CSculptPage::ScaleCommand,           NULL,                             &CSculptPage::IsScaling,         SIC_Scale },
		{ SCC_View,         "Edit.SelectionLock",    "Selection Lock",       "Space",     &CSculptPage::LockCommand,            &CSculptPage::HasSelection,       &CSculptPage::IsSelectionLocked, SIC_Count },
		{ SCC_View,         "Edit.Isolate",          "Isolate Selection",    "Alt+Q",     &CSculptPage::IsolateCommand,         &CSculptPage::CanIsolate,         &CSculptPage::IsIsolated,        SIC_Count },
		{ SCC_View,         "Edit.Hide",             "Hide Selection",       NULL,        &CSculptPage::HideCommand,            &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.UnhideAll",        "Unhide All",           NULL,        &CSculptPage::UnhideAllCommand,       &CSculptPage::HasHidden,          NULL,                            SIC_Count },
		{ SCC_View,         "Edit.Freeze",           "Freeze Selection",     NULL,        &CSculptPage::FreezeCommand,          &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_View,         "Edit.UnfreezeAll",      "Unfreeze All",         NULL,        &CSculptPage::UnfreezeAllCommand,     &CSculptPage::HasFrozen,          NULL,                            SIC_Count },
		{ SCC_Posted,       "Edit.ObjectProperties", "Object Properties...", NULL,        &CSculptPage::PropertiesCommand,      &CSculptPage::HasSelection,       NULL,                            SIC_Count },
		{ SCC_Posted,       "Material.Assign",       "Assign to Selection",  NULL,        &CSculptPage::AssignMaterialCommand,  &CSculptPage::CanAssignMaterial,  NULL,                            SIC_Count },
		{ SCC_Posted,       "Material.TakeOff",      "Take Off Selection",   NULL,        &CSculptPage::TakeMaterialOffCommand, &CSculptPage::CanTakeMaterialOff, NULL,                            SIC_Count },
		{ SCC_Plain,        "Material.Copy",         "Copy Material",        NULL,        &CSculptPage::CopyMaterialCommand,    &CSculptPage::HasMaterial,        NULL,                            SIC_Count },
		{ SCC_Plain,        "Material.Delete",       "Delete Material",      NULL,        &CSculptPage::DeleteMaterialCommand,  &CSculptPage::HasMaterial,        NULL,                            SIC_Count },
	};
	Ptr<CCommand>		pCommand;
	Ptr<CMenuContainer>	pMenu;
	size				i;

	//Undo and Redo's keys give the standard commands, which whatever has the keys takes: the page, or a field its own.
	pCommand = pCommands->Add("Edit.Undo", "Undo", "Control+Z", MakeIcon(SIC_Undo), this, &CSculptPage::UndoCommand);
	pCommand->SetStandardCommand(CIC_Undo);
	pCommand->SetGivesStandard(true);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanUndo);
	pCommand = pCommands->Add("Edit.Redo", "Redo", "Control+Shift+Z", MakeIcon(SIC_Redo), this, &CSculptPage::RedoCommand);
	pCommand->SetStandardCommand(CIC_Redo);
	pCommand->SetGivesStandard(true);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanRedo);
	pCommand = pCommands->Add("Edit.UndoStep", "Undo Step", "Control+Alt+Z", Ptr<CImageCel>(), this, &CSculptPage::UndoStepCommand);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanUndoStep);
	pCommand = pCommands->Add("Edit.RedoStep", "Redo Step", "Control+Alt+Shift+Z", Ptr<CImageCel>(), this, &CSculptPage::RedoStepCommand);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanRedoStep);
	mpViews->AddCommands(pCommands);
	AddShowCommands(pCommands);
	for (i = 0; i < sizeof(asCommands) / sizeof(asCommands[0]); i++)
	{
		AddCommand(pCommands, &asCommands[i]);
	}
	mpLayout->AddCommands(pCommands);
	mpExplorer->AddMenu(pCommands);
	mpMaterialList->AddMenu(pCommands);
	pMenu = mpModifiers->CreateListMenu();
	pMenu->AddItem(pCommands->Find("Edit.CollapseTo"));
	pMenu->AddItem(pCommands->Find("Edit.CollapseAll"));
	AddViewMenus(pCommands);
	mwCommands = pCommands;
}


//////////////////////////////////////////////////////////////////////////
//
// The line of help says the keys the commands (AddCommands) have now and
// what the tool's left button does, and so does the view's status while it walks: call it once they're
// bound, and again whenever a keymap changes them.  Without commands it
// says only the mouse.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeysChanged(void)
{
	CChars	szHelp;

	mszPrompt = mpTool->GetPrompt();
	szHelp.Init(mszNotice);
	szHelp.Append(mszPrompt);
	szHelp.Append("  ");
	GetView()->AppendHelp(&szHelp);
	mpStatusBar->GetHelp()->SetText(szHelp.Text());
	szHelp.Kill();
	GetView()->KeysChanged();
}


const char* CSculptPage::GetHelp(void) { return mpStatusBar->GetHelp()->GetText(); }


//////////////////////////////////////////////////////////////////////////
//
// The line of help says szNotice first, until it's told another or "": what
// went wrong with something the user didn't ask for, which no dialog says.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowNotice(const char* szNotice)
{
	CChars	szBefore;

	szBefore.Init(szNotice);
	if (!szBefore.Empty())
	{
		szBefore.Append("  ");
	}
	if (!szBefore.Equals(mszNotice))
	{
		mszNotice.Set(szBefore.Text());
		KeysChanged();
	}
	szBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The home grid's, in every view: Preferences'.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetGridSpacing(float32 fSpacing)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mpViews->GetView(i)->GetDraw()->SetGridSpacing(fSpacing);
	}
}


bool CSculptPage::IsToolPartWay(void) { return mpTool->IsPartWay(); }


//////////////////////////////////////////////////////////////////////////
//
// The tool may be at another step than the line of help says.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowPrompt(void)
{
	if (mpTool->GetPrompt() != mszPrompt)
	{
		KeysChanged();
	}
}

