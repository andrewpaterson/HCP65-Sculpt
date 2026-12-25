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
#include "StandardLib/ClassDefines.h"
#include "SupportLib/Camera.h"
#include "WindowLib/Window.h"
#include "SculptCreateTool.h"
#include "SculptPage.h"
#include "SculptScene.h"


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
	mbShowing = false;
	mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;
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
	miApplying = 0;
	mbStacksApplied = false;
	mbLocked = false;
	meShow = SSH_Baked;
	mpTool = OTMalloc<CSculptSelectTool>();
	mszPrompt = NULL;
	mszNotice.Init();
	KeysChanged();

	MakeNodeEditor();
	mpPanel = OTMalloc<CSculptSettingsPanel>(pWindow, psLook->pcTheme);
	mpPanel->GetChangeEvent()->Add(this, &CSculptPage::PanelChanged);
	mpPanel->GetViewChangeEvent()->Add(this, &CSculptPage::ViewChanged);
	ViewChanged();
	MakeCreateTab();
	mpModify = OTMalloc<CSculptModifyPanel>(pWindow, psLook, this);
	mpModify->GetNameRow()->GetNameEvent()->Add(this, &CSculptPage::NameEdited);
	mpModify->GetNameRow()->GetColourEvent()->Add(this, &CSculptPage::ColourEdited);
	mpModify->GetUniqueButton()->GetClickEvent()->Add(this, &CSculptPage::MakeUniqueCommand);
	mpModify->GetPresetForm()->GetChosenEvent()->Add(this, &CSculptPage::PresetChosen);
	mpModify->GetStack()->GetChangeEvent()->Add(this, &CSculptPage::ModifiersChanged);
	mpHierarchy = OTMalloc<CSculptHierarchyPanel>(pWindow, psLook);
	mpHierarchy->GetPivotOnlyButton()->GetClickEvent()->Add(this, &CSculptPage::PivotOnlyClicked);
	mpHierarchy->GetResetPivotButton()->GetClickEvent()->Add(this, &CSculptPage::ResetPivot);
	mpHierarchy->GetResetXFormButton()->GetClickEvent()->Add(this, &CSculptPage::ResetXFormClicked);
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

	mpHistory = OTMalloc<CSculptHistory>(SCULPT_UNDO_LEVELS);
	MakeDrawnScene();
	mpBaker = OTMalloc<CSculptBaker>(this, mpBuilder);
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
	M_Pointer(mpPanel);
	M_Pointer(mpModify);
	M_Pointer(mpHierarchy);
	M_Pointer(mpMaterialForm);
	M_Pointer(mpClones);
	U_Bool(mbCloneInstances);
	U_Pointer(mpsLook);
	M_Pointer(mpTabs);
	M_Pointer(mpBuilder);
	M_Pointer(mpBaker);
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
	M_Pointer(mpBrackets);
	M_Pointer(mpToolLines);
	U_Bool(mbShowing);
	U_Int32(miApplying);
	U_Bool(mbStacksApplied);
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
		if (mpBaker.IsNotNull())
		{
			mpBaker->CancelPosted();
		}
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
	if (mpModify.IsNotNull())
	{
		mpModify->GetNameRow()->GetNameEvent()->Remove(this);
		mpModify->GetNameRow()->GetColourEvent()->Remove(this);
		mpModify->GetUniqueButton()->GetClickEvent()->Remove(this);
		mpModify->GetPresetForm()->GetChosenEvent()->Remove(this);
		mpModify->GetStack()->GetChangeEvent()->Remove(this);
	}
	if (mpHierarchy.IsNotNull())
	{
		mpHierarchy->GetPivotOnlyButton()->GetClickEvent()->Remove(this);
		mpHierarchy->GetResetPivotButton()->GetClickEvent()->Remove(this);
		mpHierarchy->GetResetXFormButton()->GetClickEvent()->Remove(this);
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
// The view is told the drawn scene changed, and the status says what the
// current object is, and whether its mesh shown is at the coarse
// density.  With more than one CSculptObject, how many are still to make,
// of how many ("making 37 of 100").  With no current object, how many
// objects there are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowStatus(void)
{
	CChars	szName;

	muiMakingShown = mpBuilder->NumMaking();
	szName.Init();
	MakeStatus(&szName);
	mpViews->GetViewed()->SceneChanged(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The baker has looked at what the queue has made, and bAny, shown some:
// the status says so, and how many are still to make, and an export that
// waits for them all goes on, posted, as this may be from input.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::BakesShown(bool bAny)
{
	if (bAny || (mpBuilder->NumMaking() != muiMakingShown))
	{
		ShowStatus();
	}
	if (IsExporting() && !mpBuilder->IsMaking() && !mpBuilder->IsCoarse())
	{
		mpWindow->PostAfter(SCULPT_BAKED_PAUSE, this, &CSculptPage::FinishExport);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What ShowStatus says, appended to pszName.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeStatus(CChars* pszName)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				uiMaking;
	size				uiCopies;

	pBuilt = mpBuilder->FindBuilt(GetCurrentObject());
	pszName->Append("Sculpt: ");
	if (GetCurrentObject().IsNull())
	{
		pszName->Append(mpScene->NumObjects());
		pszName->Append((mpScene->NumObjects() == 1) ? " object" : " objects");
	}
	else
	{
		pszName->Append(mpCurrent->mszName.Text());
	}
	if (pBuilt.IsNotNull() && pBuilt->mpObject->mpBase->MakesCopies())
	{
		uiCopies = mpBuilder->FindPlaced(mpCurrent)->NumCopies();
		pszName->Append(", ");
		pszName->Append(uiCopies);
		pszName->Append((uiCopies == 1) ? " copy" : " copies");
	}
	if (pBuilt.IsNotNull() && pBuilt->mbCoarseShown)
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
// The panel's bake settings were changed: they're every object's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PanelChanged(void)
{
	mpBaker->BakeAll(true);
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


Ptr<CSculptSettingsPanel> CSculptPage::GetPanel(void) const { return mpPanel; }
Ptr<CSculptCreatePanel> CSculptPage::GetCreatePanel(void) const { return mpCreate; }
Ptr<CSculptModifyPanel> CSculptPage::GetModifyPanel(void) const { return mpModify; }
Ptr<CSculptHierarchyPanel> CSculptPage::GetHierarchyPanel(void) const { return mpHierarchy; }
Ptr<CSculptExplorer> CSculptPage::GetExplorer(void) const { return mpExplorer; }
Ptr<CSculptMaterialList> CSculptPage::GetMaterialList(void) const { return mpMaterialList; }
Ptr<CSculptLayout> CSculptPage::GetLayout(void) const { return mpLayout; }
Ptr<CTabbedContainer> CSculptPage::GetTabs(void) const { return mpTabs; }
Ptr<CSculptStatusBar> CSculptPage::GetStatusBar(void) const { return mpStatusBar; }
Ptr<CSculptScene> CSculptPage::GetScene(void) const { return mpScene; }
Ptr<CSculptInstance> CSculptPage::GetCurrent(void) const { return mpCurrent; }
Ptr<CSculptBuilder> CSculptPage::GetBuilder(void) const { return mpBuilder; }
Ptr<CSculptBaker> CSculptPage::GetBaker(void) const { return mpBaker; }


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

