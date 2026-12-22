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
#include "BaseLib/ChunkFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/Float4x4.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Instance.h"
#include "SupportLib/SceneFileGeneral.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptScene.h"
#include "SculptStartingMaterials.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/ShapeDisplaced.h"
#include "ProceduralLib/SolidChannel.h"
#include "WindowLib/Window.h"
#include "SculptPage.h"


#define SCULPT_CAMERA_DISTANCE	10.0f	//From the plane z = 0, where the view starts.
#define SCULPT_CAMERA_FOV		(3.14159265f / 3.0f)


//////////////////////////////////////////////////////////////////////////
//
// bVulkan false has the view drawn by the rasteriser without a device
// for Vulkan being looked for: the tests.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, bool bVulkan)
{
	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	AddSculptConstructors();  //For Open: they can't be added once objects are shared between threads, as a queue's are.
	SetSculptSchemaIdentity();  //For Open, Save and Export Material: what the page reads and writes is of Sculpt's schema.
	mbCoarse = false;
	mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;

	mpStatus = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Text)), "No spheres.");
	mpStatus->SetAlignment(CSH_Left, CSV_Center);
	mpHelp = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Icon)), "");  //KeysChanged says it.
	mpHelp->SetAlignment(CSH_Left, CSV_Center);

	mpView = OTMalloc<CSceneView>(pWindow, psLook->pcTheme, &mpStatus, SVB_Max);
	mpView->GetDraw()->UseVulkan(bVulkan);
	mpView->GetClickEvent()->Add(this, &CSculptPage::Clicked);
	KeysChanged();

	mpEditor = OTMalloc<CNodeEditor>(pWindow, psLook->pcTheme);
	mpNodes = OTMalloc<CSculptNodes>(mpEditor);
	mpNodes->GetChangeEvent()->Add(this, &CSculptPage::MaterialChanged);
	mpNodes->GetKeptEvent()->Add(this, &CSculptPage::HistoryKept);
	mpNodes->GetShownEvent()->Add(this, &CSculptPage::HistoryShown);
	AddInputAction(CIC_Undo, &mpNodes, &CSculptNodes::UndoCommand);  //Wherever in the page the focus is; the editor has its own.
	AddInputAction(CIC_Redo, &mpNodes, &CSculptNodes::RedoCommand);
	mpSplit = OTMalloc<CSplitContainer>(pWindow, psLook->pcTheme, false);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpSplit->SetComponents(mpView, mpEditor);
	mpSplit->SetShare(SCULPT_VIEW_SHARE);
	mpPanel = OTMalloc<CSculptPanel>(pWindow, psLook->pcTheme);
	mpPanel->GetChangeEvent()->Add(this, &CSculptPage::PanelChanged);
	mpPanel->GetViewChangeEvent()->Add(this, &CSculptPage::ViewChanged);
	mpView->SetLookSpeed(mpPanel->GetLookSpeed());
	mpModifiers = OTMalloc<CModifierStackPanel>(pWindow, psLook);
	mpModifiers->SetFixed(SCULPT_SHAPE_MODIFIERS, SCULPT_BAKE_MODIFIERS);
	mpModifiers->SetCountsShown(false);  //They'd make the mesh with the page's stack, which the queue makes.
	mpTabs = OTMalloc<CTabbedContainer>(pWindow, psLook->pcTheme);
	mpTabs->AddTab("Modify", mpModifiers);
	mpTabs->AddTab("Settings", mpPanel);
	mpTabs->SetDesiredSize(MODIFIER_STACK_PANEL_WIDTH, -1);
	mpTabs->SetAlignment(CSH_Right, CSV_Stretch);

	AddComponent(mpStatus, 0, 0, 2, 1, 1, 0);
	AddComponent(mpHelp, 0, 1, 2, 1, 1, 0);
	AddComponent(mpSplit, 0, 2, 1, 1, 1, 1);
	AddComponent(mpTabs, 1, 2, 1, 1, 0, 1);

	mpQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
	mapSteps.Init();
	MakeDrawnScene();
	NewScene(0);  //Marble.
	mpModifiers->GetChangeEvent()->Add(this, &CSculptPage::ModifiersChanged);  //After MakeDrawnScene gives it the editor, which is a change.

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpStatus);
	M_Pointer(mpHelp);
	M_Pointer(mpView);
	M_Pointer(mpSplit);
	M_Pointer(mpEditor);
	M_Pointer(mpNodes);
	M_Pointer(mpPanel);
	M_Pointer(mpModifiers);
	M_Pointer(mpTabs);
	M_Pointer(mpBuilder);
	M_Pointer(mpMesh);
	M_Pointer(mpQueue);
	W_Pointer(mwCommands);
	M_Embedded(mapSteps);
	M_Pointer(mpScene);
	M_Pointer(mpCurrent);
	M_Pointer(mpSaved);
	U_Bool(mbCoarse);
	U_Float32(mfTexelsPerUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// The view and the nodes may outlive the page (something else may hold
// them), so it's no longer told of clicks and changes; nor is the whole
// bake still to come.  A started queue finishes what it was given
// without the page: it holds the jobs itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Free(void)
{
	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	if (mpView.IsNotNull())
	{
		mpView->GetClickEvent()->Remove(this);
	}
	if (mpNodes.IsNotNull())
	{
		mpNodes->GetChangeEvent()->Remove(this);
		mpNodes->GetKeptEvent()->Remove(this);
		mpNodes->GetShownEvent()->Remove(this);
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
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// File's New: a scene, held by the root, of one object, Sphere01, a
// sphere with no modifiers, whose material is the starting material
// uiMaterial (SculptStartingMaterials.h), named for it (Marble01).  The
// panel's Show, Samples, Relief and light are as Sculpt starts with (the
// stack's bake's, CMeshBake::Init); the view stays where it is, as Max's
// New leaves the viewports.  The object is the current one, whose editor
// is the page's.  The history starts again, and there's no unsaved work.
// Sculpt starts with the first material.  One page an object system: the
// name is the scene's, so a new scene takes the place of the one there
// was, as one read does (CObjects::AllocateReplacingNamed): the page's
// pointer and the root's are to it then.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NewScene(size uiMaterial)
{
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptObject>		pObject;
	CChars					szName;
	bool					bView;

	bView = mpScene.IsNotNull();
	if (bView)
	{
		mpScene = Ptr<CSculptScene>(dynamic_cast<CSculptScene*>(gcObjects.AllocateReplacingNamed("CSculptScene", SCULPT_SCENE_NAME)));
		mpScene->Init();
	}
	else
	{
		mpScene = OPNMalloc<CSculptScene>(SCULPT_SCENE_NAME);
		ORoot()->Add(mpScene);
	}
	mpScene->NewName(GetStartingMaterialName(uiMaterial), true, &szName);
	pMaterial = AddMaterial(szName.Text(), OPMalloc<CSculptGraph>(MakeStartingMaterial(LT_Persistent, uiMaterial, SCULPT_MATERIAL_SEED)));
	szName.Kill();
	pObject = OPMalloc<CSculptObject>(OPMalloc<CSculptShapeBase>(SS_Sphere, Ptr<CShape>(), 0), OPMalloc<CSculptModifiers>(), pMaterial);
	mpScene->NewName(pObject->mpBase->GetKindName(), false, &szName);
	mpScene->mpObjects->Add(OPMalloc<CSculptInstance>(szName.Text(), pObject, Ptr<CSculptInstance>()));
	szName.Kill();

	mpScene->miShow = SSH_Baked;
	mpScene->miSamples = MESH_BAKE_SAMPLES;
	mpScene->mfRelief = 1.0f;
	mpScene->msLight.Init(MESH_BAKE_LIGHT_X, MESH_BAKE_LIGHT_Y, MESH_BAKE_LIGHT_Z);
	mpScene->msLight.Normalize();
	mpScene->msView = mpView->GetDraw()->GetView();
	ShowScene(bView);
}


//////////////////////////////////////////////////////////////////////////
//
// The scene, new or read, is shown: its first object is the current one,
// its material's graph shown, its base the shape and its modifiers the
// user's, and every object is drawn, once made; the scene's settings
// are the panel's, and with bView its view the view's (a change Shift+Z
// undoes, as any other of the view's).  The history starts again, as
// Blender's does, and there's no unsaved work.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowScene(bool bView)
{
	Ptr<CSculptObject>	pObject;

	mpCurrent = mpScene->GetObjectAt(0);
	pObject = mpCurrent->mpObject;
	mpBuilder->SetCurrent(pObject, mpMesh);
	mpBuilder->Reset(mpScene);
	ShowBaseInPanel();  //First, so that the panel's change events find its Shape the base's.
	mpPanel->SetShow((ESculptShow)mpScene->miShow);
	mpPanel->SetBake(mpScene->miSamples, mpScene->mfRelief, &mpScene->msLight);
	ShowModifiers(pObject->mpModifiers);
	mpNodes->SetGraph(pObject->mpMaterial->mpGraph);
	if (bView)
	{
		mpView->GetDraw()->SetView(&mpScene->msView);
	}
	Rebake(true, SRB_All);
	mpSaved = GetStep();
}


//////////////////////////////////////////////////////////////////////////
//
// The builder's drawn scene, with a camera ten from the origin along z,
// looking back along -z, so the plane of the screen starts as z = 0, and
// the current object's editor, whose stack meshes the shape and bakes
// the material onto it (CSculptJob::MakeEditor; SetMaterial gives it a
// material), which the Modify tab acts on.  Each object's instance goes
// in with its first mesh: until then there's nothing to draw.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeDrawnScene(void)
{
	Ptr<CCamera>				pCamera;
	Ptr<CArray<CMeshEditor>>	pEditors;

	mpBuilder = OTMalloc<CSculptBuilder>(mpView->GetDraw());

	pCamera = OTMalloc<CCamera>();
	pCamera->mfFOV = SCULPT_CAMERA_FOV;
	pCamera->mpConnection = OTMalloc<CConnection>();
	Float4x4Translation(&pCamera->mpConnection->msWorldMatrix, 0.0f, 0.0f, SCULPT_CAMERA_DISTANCE);
	pCamera->mpConnection->msLocalMatrix = pCamera->mpConnection->msWorldMatrix;
	mpBuilder->GetDrawn()->mapCameras.Add(pCamera);

	mpMesh = CSculptJob::MakeEditor();
	pEditors = OTMalloc<CArray<CMeshEditor>>();
	pEditors->Add(mpMesh);
	mpModifiers->SetEditors(&pEditors, SCULPT_SPHERE_RADIUS);
	pEditors = NULL;

	mpView->GetDraw()->SetScene(mpBuilder->GetDrawn(), "Sculpt: no spheres");
}


//////////////////////////////////////////////////////////////////////////
//
// What the material is looked at on: the current object's base's shape
// (CSculptBase::MakeShape), persistent, as WeatherMaterial's graph may
// keep it.  NULL for no spheres yet, or a base of no mesh.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::GetShape(void)
{
	if (mpCurrent.IsNull() || mpCurrent->mpObject.IsNull() || mpCurrent->mpObject->mpBase.IsNull())
	{
		return NULL;
	}
	return mpCurrent->mpObject->mpBase->MakeShape();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's base, if it's one of the panel's shapes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptShapeBase> CSculptPage::GetShapeBase(void)
{
	if (mpCurrent.IsNull() || mpCurrent->mpObject.IsNull())
	{
		return NULL;
	}
	return Ptr<CSculptShapeBase>(dynamic_cast<CSculptShapeBase*>(&mpCurrent->mpObject->mpBase));
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's base is pBase from now: not a step of itself, as
// whoever calls this keeps the step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetBase(Ptr<CSculptBase> pBase)
{
	mpCurrent->mpObject->mpBase = pBase;
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's Shape says the current object's base's, if the panel's
// shapes are what it is.  Not a change of the object's: the panel's
// change event finds the two the same.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowBaseInPanel(void)
{
	Ptr<CSculptShapeBase>	pBase;

	pBase = GetShapeBase();
	if (pBase.IsNotNull() && (mpPanel->GetShape() != pBase->GetShape()))
	{
		mpPanel->SetShape(pBase->GetShape());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's baked of pSurface, a material's surface: it, or for one of its
// channels a grey of that channel of it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptPage::GetShown(Ptr<CSolidTexture> pSurface)
{
	switch (mpPanel->GetShow())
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
// pShape moved by pSurface's height, fDisplacement times it
// (CShapeDisplaced), averaged over the smallest cell pEditor's stack
// meshes with, so what's finer is left to the bump; pShape itself with
// none, or if the height moves it nowhere (marble has none): a
// primitive is then its own mesh, not an isosurface a third of a second
// in the making.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::DisplaceShape(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor)
{
	Ptr<CShapeDisplaced>	pDisplaced;

	if (pShape.IsNull() || (fDisplacement == 0.0f))
	{
		return pShape;
	}
	pDisplaced = OTMalloc<CShapeDisplaced>(pShape, pSurface, fDisplacement, CSculptJob::GetShapeEditor(&pEditor)->mfSmallest);
	if (pDisplaced->mfReach == 0.0f)
	{
		return pShape;
	}
	return pDisplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// A bake of pShape, a CSculptObject's base's, displaced by pSurface, its
// material's surface (the page's own or a copy), fDisplacement times its
// height, and pSurface baked as the panel says at the coarse density or
// the whole one.  Only the baked show has relief, as a channel's greys
// and the colour alone are the texture's own.  A light of no length
// leaves the bake's as it was.  The shape is meshed as pEditor's base row
// says, the CSculptObject's editor's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptPage::DescribeBake(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor, bool bCoarse)
{
	SFloat32Vec3	sLight;
	Ptr<CSculptJob>	pBake;

	if (!mpPanel->GetUnitLight(&sLight))
	{
		sLight = GetBake()->msLight;
	}
	pBake = OTMalloc<CSculptJob>(DisplaceShape(pShape, pSurface, fDisplacement, pEditor), GetShown(pSurface),
			mfTexelsPerUnit * (bCoarse ? SCULPT_COARSE_SHARE : 1.0f),
			bCoarse ? 1 : mpPanel->GetSamples(),  //A coarse bake is to see a change as it's made: one sample a texel.
			(mpPanel->GetShow() == SSH_Baked) ? mpPanel->GetRelief() : 0.0f, &sLight, bCoarse,
			(mpPanel->GetShow() == SSH_LitBumps) ? SBN_Bumps : ((mpPanel->GetShow() == SSH_Normals) ? SBN_Colours : SBN_None));
	pBake->CopyMeshing(&pEditor);
	return pBake;
}


//////////////////////////////////////////////////////////////////////////
//
// The CSculptObjects eWhich says are baked again, as they are now: the
// queue is asked for a job for each (AskFor), and what it has made is
// shown.  A coarse bake posts the whole ones for SCULPT_FINE_PAUSE from
// now, in place of any already posted, for every object asked for
// coarsely meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Rebake(bool bCoarse, ESculptRebake eWhich, Ptr<CSculptBuilt> pOnly)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CSculptGraph>	pCopied;
	Ptr<CSculptGraph>	pCopy;
	size				i;

	mpWindow->CancelPosted(this);
	mbCoarse = bCoarse;
	if (mbCoarse)
	{
		mpWindow->PostAfter(SCULPT_FINE_PAUSE, this, &CSculptPage::BakeFine);
	}

	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		if (IsRebaked(pBuilt, eWhich, pOnly))
		{
			AskFor(pBuilt, bCoarse, pCopied, pCopy);
		}
	}
	ShowBaked();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsRebaked(Ptr<CSculptBuilt> pBuilt, ESculptRebake eWhich, Ptr<CSculptBuilt> pOnly)
{
	Ptr<CSculptObject>	pCurrent;

	pCurrent = mpCurrent->mpObject;
	switch (eWhich)
	{
	case SRB_Current:	return pBuilt->mpObject == pCurrent;
	case SRB_Material:	return (pBuilt->mpObject == pCurrent) || (pBuilt->mpObject->mpMaterial == pCurrent->mpMaterial);
	case SRB_Coarse:	return pBuilt->mbCoarseAsked;
	case SRB_One:		return pBuilt == pOnly;
	default:			return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's material's graph: the node editor's for the current object's
// material, which the material is given only when the history keeps a
// step.  NULL for none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptGraph> CSculptPage::GetGraph(Ptr<CSculptObject> pObject)
{
	if (pObject->mpMaterial == mpCurrent->mpObject->mpMaterial)
	{
		return mpNodes->GetGraph();
	}
	if (pObject->mpMaterial.IsNull())
	{
		return NULL;
	}
	return pObject->mpMaterial->mpGraph;
}


//////////////////////////////////////////////////////////////////////////
//
// The queue is asked for a job for pBuilt's CSculptObject as it is now,
// with a copy of its modifiers, and its editor is given the job's
// settings (Apply).  With a started queue the job has a copy of the
// material's graph too, which nothing changes while it's read there:
// pCopied and pCopy are the graph last copied and its copy, as the
// objects of one material share one.  The current object's editor's
// bottom row is named for its base.  With no shape, or no material,
// there's nothing to make, and nothing asked for earlier is shown.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AskFor(Ptr<CSculptBuilt> pBuilt, bool bCoarse, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CShape>			pShape;
	Ptr<CSculptGraph>	pGraph;
	Ptr<CSolidTexture>	pSurface;
	Ptr<CSculptJob>		pJob;
	bool				bCurrent;

	pObject = pBuilt->mpObject;
	bCurrent = (pObject == mpCurrent->mpObject);
	mpBuilder->Sync(pBuilt);
	pShape = pObject->mpBase->MakeShape();
	pGraph = GetGraph(pObject);
	if (pGraph.IsNull())
	{
		mpBuilder->NothingToMake(pBuilt);
		return;
	}
	pSurface = pGraph->GetSurface();
	if (mpQueue->IsStarted() && pShape.IsNotNull())
	{
		if (pCopied != pGraph)
		{
			pCopied = pGraph;
			pCopy = pGraph->Copy(Lifetime());
		}
		pSurface = pCopy->GetSurface();
	}
	pJob = DescribeBake(pShape, pSurface, pGraph->GetOutput()->mfDisplacement, pBuilt->mpEditor, bCoarse);
	pJob->Apply(&pBuilt->mpEditor);
	if (bCurrent)
	{
		ShowShapeInStack(pShape);
	}

	if (pShape.IsNull())
	{
		mpBuilder->NothingToMake(pBuilt);
		if (bCurrent)
		{
			ShowStatus(true);
		}
		return;
	}
	pJob->CopyModifiers(&pBuilt->mpEditor);
	mpBuilder->Asked(pBuilt, pJob);
	mpQueue->Ask(pJob);
}


//////////////////////////////////////////////////////////////////////////
//
// What the queue has made is shown (CSculptBuilder::ShowMade), and the
// status says it.  While there are jobs still to be made this is posted
// again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowBaked(void)
{
	if (mpBuilder->ShowMade())
	{
		ShowStatus(false);
	}
	if (IsBaking())
	{
		mpWindow->PostAfter(SCULPT_BAKED_PAUSE, this, &CSculptPage::ShowBaked);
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
// the last asked for.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowStatus(bool bNothing)
{
	CChars				szName;
	Ptr<CSculptBuilt>	pBuilt;
	bool				bCoarse;

	pBuilt = mpBuilder->FindBuilt(mpCurrent->mpObject);
	bCoarse = bNothing ? mbCoarse : (pBuilt.IsNotNull() && pBuilt->mbCoarseShown);
	szName.Init("Sculpt: ");
	if (GetShapeBase().IsNull() || (GetShapeBase()->GetShape() != SS_Sculpted))
	{
		szName.Append("a material");
	}
	else if (NumSpheres() == 0)
	{
		szName.Append("no spheres");
	}
	else
	{
		szName.Append(NumSpheres());
		szName.Append((NumSpheres() == 1) ? " sphere" : " spheres");
	}
	if (bCoarse)
	{
		szName.Append(", coarse");
	}
	mpView->GetDraw()->SceneChanged(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSceneView> CSculptPage::GetView(void) const
{
	return mpView;
}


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
// The material is the one pSurface is the top of: its graph is in the
// node editor and it's baked onto what's made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetMaterial(Ptr<CSolidTexture> pSurface, float32 fDisplacement)
{
	Ptr<CSculptGraph>	pGraph;

	pGraph = OPMalloc<CSculptGraph>(pSurface);
	pGraph->GetOutput()->mfDisplacement = fDisplacement;
	mpNodes->SetGraph(pGraph);
	MaterialChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The material as it would be after years outside on the shape now
// shown (MakeSolidWeathered): dirt in the shape's hollows, wear along its
// edges and moss on what faces up, round the material there is.  A
// change to undo.  Nothing with no shape to weather.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::WeatherMaterial(void)
{
	Ptr<CShape>		pShape;

	pShape = GetShape();
	if (pShape.IsNotNull())
	{
		mpNodes->ChangeGraph(OPMalloc<CSculptGraph>(MakeSolidWeathered(LT_Persistent, mpNodes->GetGraph()->GetSurface(), pShape, SCULPT_MATERIAL_SEED)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The scene written to szFilename (with the object files' extension,
// given or not): its objects and materials as they are, and the panel's
// settings and the view, set in it now.  Nothing is copied.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Save(const char* szFilename)
{
	KeepSettings();
	if (!WriteNamedObjectFile(&mpScene, szFilename))
	{
		return false;
	}
	mpSaved = GetStep();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's settings and the view are set in the scene, as Save
// writes them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepSettings(void)
{
	mpScene->miShow = mpPanel->GetShow();
	mpScene->miSamples = mpPanel->GetSamples();
	mpScene->mfRelief = mpPanel->GetRelief();
	mpPanel->GetLight(&mpScene->msLight);
	mpScene->msView = mpView->GetDraw()->GetView();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's unsaved work: the history is at another step than it
// was when the scene was saved, opened or made new (so undoing back to
// that step leaves none), or the panel's Show, Samples, Relief or light
// isn't the scene's.  The view isn't work: a file keeps it, written
// whenever it's saved, but one only looked round closes unasked.  The
// editing functions' changes aren't steps until F5, so aren't counted.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsChanged(void)
{
	SFloat32Vec3	sLight;

	if (GetStep() != mpSaved)
	{
		return true;
	}
	mpPanel->GetLight(&sLight);
	return (mpPanel->GetShow() != mpScene->miShow) || (mpPanel->GetSamples() != mpScene->miSamples) || (mpPanel->GetRelief() != mpScene->mfRelief) ||
		   (sLight.x != mpScene->msLight.x) || (sLight.y != mpScene->msLight.y) || (sLight.z != mpScene->msLight.z);
}


//////////////////////////////////////////////////////////////////////////
//
// The step of the history the scene is at.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptStep> CSculptPage::GetStep(void)
{
	return mapSteps.Get(mpNodes->GetHistoryIndex());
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
// (ShowScene), its view too.  *peResult, if given, says what was made of
// the file; false, with nothing changed, but for a Sculpt file.  Open
// reads scenes alone, as Max's does (EditorPlan.txt F4): a material's
// file is refused, as Import Material reads it, and so is a scene file of
// SupportLib's.  So is a file another version of Sculpt wrote: one
// without a schema, written before files held theirs (among them those
// written before y was up, EditorPlan.txt F7), or one its schema refuses:
// another schema name or major version, or a class that isn't as it was
// written with (E28).  Old files fail to open, and nothing in Sculpt
// converts them (E22, E31): Sculpt's evolver does.  A scene with no
// object, or whose first has no material, isn't Sculpt's.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Open(const char* szFilename, ESculptOpen* peResult)
{
	Ptr<CSculptScene>		pScene;
	Ptr<CSculptInstance>	pFirst;
	Ptr<CSculptObject>		pObject;
	ESculptOpen				eResult;
	ENamedObjectFile		eKind;
	bool					bMismatched;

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
		else
		{
			if (pScene.IsNotNull())
			{
				pFirst = pScene->GetObjectAt(0);
			}
			if (pFirst.IsNotNull())
			{
				pObject = pFirst->mpObject;
			}
			if (pObject.IsNotNull() && pObject->mpMaterial.IsNotNull() && pObject->mpMaterial->mpGraph.IsNotNull())
			{
				eResult = SOP_Opened;
			}
			else if (ReadSolidMaterial(szFilename).IsNotNull())
			{
				eResult = SOP_Material;
			}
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

	mpScene = pScene;  //It is already: what was read took the place of the page's scene.
	if (pObject->mpBase.IsNull())
	{
		pObject->mpBase = OPMalloc<CSculptShapeBase>();
	}
	if (pObject->mpModifiers.IsNull())
	{
		pObject->mpModifiers = OPMalloc<CSculptModifiers>();
	}
	ShowScene(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// File's Import Material: the current object's material is given the
// graph of a material's file (WriteSolidMaterial's, as Export Material
// writes), arranged, as a step that is undone (EditorPlan.txt question
// E50), so nothing is asked about unsaved work.  False, with nothing
// changed, if the file isn't a material's, or another version of Sculpt
// wrote it, which *pbOld says (ReadSolidMaterial).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ImportMaterial(const char* szFilename, bool* pbOld)
{
	Ptr<CSolidTexture>	pSurface;
	Ptr<CSculptGraph>	pGraph;
	float32				fDisplacement;

	pSurface = ReadSolidMaterial(szFilename, pbOld, &fDisplacement);
	if (pSurface.IsNull())
	{
		return false;
	}
	pGraph = OPMalloc<CSculptGraph>(pSurface);
	pGraph->GetOutput()->mfDisplacement = fDisplacement;
	mpNodes->ChangeGraph(pGraph);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The material alone, as another program reads it, with its
// displacement.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ExportMaterial(const char* szFilename)
{
	return WriteSolidMaterial(mpNodes->GetGraph()->GetSurface(), szFilename, mpNodes->GetDisplacement());
}


//////////////////////////////////////////////////////////////////////////
//
// The graph's surface, which may be another texture now, is baked again
// onto every CSculptObject of its material.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MaterialChanged(void)
{
	Rebake(true, SRB_Material);
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's shape, show or bake settings were changed.  A Shape other
// than the current object's base's makes it another base, the spheres
// dropped kept in it, and is a step of the history: that object is made
// again.  The show or bake settings are every object's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PanelChanged(void)
{
	Ptr<CSculptShapeBase>	pBase;

	pBase = GetShapeBase();
	if (pBase.IsNotNull() && (mpPanel->GetShape() != pBase->GetShape()))
	{
		SetBase(OPMalloc<CSculptShapeBase>(mpPanel->GetShape(), pBase->mpSculpted, pBase->miSpheres));
		mpNodes->KeepChange();
		Rebake(true, SRB_Current);
		return;
	}
	Rebake(true, SRB_All);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab changed the stack, which is baked again.  A change of
// what's made, not of "Show end result", is a step of the history, a
// parameter's as a setting is, so one dragged is one step.  The mesh
// drawn is kept until the queue's is shown, as the view would otherwise
// make the stack's output now, bake and all, seeing it changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ModifiersChanged(void)
{
	Ptr<CSculptStep>	pStep;
	bool				bSameKinds;
	size				uiIndex;

	uiIndex = mpNodes->GetHistoryIndex();
	if (uiIndex < mapSteps.NumElements())
	{
		pStep = mapSteps.Get(uiIndex);
		if (!pStep->mpModifiers->Same(&mpMesh, &bSameKinds))
		{
			mpNodes->KeepChange(bSameKinds);
		}
	}

	mpView->GetDraw()->KeepMesh(mpMesh);
	Rebake(true, SRB_Current);
	mpNodes->SettingHandled();
}


//////////////////////////////////////////////////////////////////////////
//
// The stack's bottom row is named for the current object's base, and its
// distances are shares of the shape's size, half the longest side of its
// bounds.  No shape (no spheres yet) leaves the size as it was.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowShapeInStack(Ptr<CShape> pShape)
{
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sSize;
	float32			fLongest;
	const char*		szName;

	szName = mpCurrent->mpObject->mpBase->GetKindName();
	if (StringCompare(szName, mpModifiers->GetBaseName()) != 0)
	{
		mpModifiers->SetBaseName(szName);
	}
	if (pShape.IsNotNull())
	{
		pShape->GetBounds(&sBounds);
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
	mpView->SetLookSpeed(mpPanel->GetLookSpeed());
}


Ptr<CSculptPanel> CSculptPage::GetPanel(void) const { return mpPanel; }
Ptr<CModifierStackPanel> CSculptPage::GetModifierPanel(void) const { return mpModifiers; }
Ptr<CTabbedContainer> CSculptPage::GetTabs(void) const { return mpTabs; }
Ptr<CMeshEditor> CSculptPage::GetMeshEditor(void) const { return mpMesh; }
Ptr<CSculptScene> CSculptPage::GetScene(void) const { return mpScene; }
Ptr<CSculptInstance> CSculptPage::GetCurrent(void) const { return mpCurrent; }
Ptr<CSculptBuilder> CSculptPage::GetBuilder(void) const { return mpBuilder; }
void CSculptPage::SetTexelsPerUnit(float32 fTexelsPerUnit) { mfTexelsPerUnit = fTexelsPerUnit; }
Ptr<CMeshBake> CSculptPage::GetBake(void) { return CSculptJob::GetBake(&mpMesh); }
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
// A sphere where the view's point x, y is on the plane of the screen,
// joined to the others by a smooth union: the current object's base is
// another, of them.  False if the point isn't on the plane (the view
// hasn't been drawn yet), or the shape shown isn't the sculpted one.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DropSphere(int32 x, int32 y)
{
	SFloat32Vec3			sCentre;
	Ptr<CShape>				pSculpted;
	Ptr<CSculptShapeBase>	pBase;

	pBase = GetShapeBase();
	if (pBase.IsNull() || (pBase->GetShape() != SS_Sculpted) || !mpView->GetDraw()->ScreenToPlane(x, y, &sCentre))
	{
		return false;
	}

	pSculpted = OPMalloc<CSphere>(&sCentre, SCULPT_SPHERE_RADIUS);
	if (pBase->mpSculpted.IsNotNull())
	{
		pSculpted = OPMalloc<CShapeSmoothUnion>(pBase->mpSculpted, pSculpted, SCULPT_BLEND_RADIUS);
	}
	SetBase(OPMalloc<CSculptShapeBase>(SS_Sculpted, pSculpted, pBase->miSpheres + 1));
	mpNodes->KeepChange();
	Rebake(true, SRB_Current);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Clear(void)
{
	Ptr<CSculptShapeBase>	pBase;

	pBase = GetShapeBase();
	if (pBase.IsNull() || pBase->mpSculpted.IsNull())
	{
		return;
	}
	SetBase(OPMalloc<CSculptShapeBase>(pBase->GetShape(), Ptr<CShape>(), 0));
	mpNodes->KeepChange();
	Rebake(true, SRB_Current);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptPage::NumSpheres(void)
{
	Ptr<CSculptShapeBase>	pBase;

	pBase = GetShapeBase();
	return pBase.IsNull() ? 0 : pBase->miSpheres;
}


//////////////////////////////////////////////////////////////////////////
//
// A material of the scene, named szName (NULL for Material01 and on),
// whose graph is pGraph, persistent.  Not a step: F5 makes the editing
// functions' changes steps.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::AddMaterial(const char* szName, Ptr<CSculptGraph> pGraph)
{
	Ptr<CSculptMaterial>	pMaterial;
	CChars					szNew;

	if (szName == NULL)
	{
		mpScene->NewName("Material", true, &szNew);
		pMaterial = OPMalloc<CSculptMaterial>(szNew.Text(), pGraph);
		szNew.Kill();
	}
	else
	{
		pMaterial = OPMalloc<CSculptMaterial>(szName, pGraph);
	}
	mpScene->mpMaterials->Add(pMaterial);
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// An object of the scene, the last, of pObject, which other objects may
// share, hung from pParent (NULL for the world), named szName (NULL for
// its base's kind and the next two digits, as Max names a new object).
// At the origin, unturned, at scale 1, shown, not frozen, casting and
// receiving shadows.  Drawn once made: the queue is asked for its
// CSculptObject if no other object has it yet.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::AddObject(const char* szName, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pInstance;
	Ptr<CSculptBuilt>		pBuilt;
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
	mpScene->mpObjects->Add(pInstance);
	mpBuilder->Added(pInstance);
	pBuilt = mpBuilder->FindBuilt(pObject);
	if (pBuilt.IsNotNull() && (pBuilt->muiAsked == 0))
	{
		Rebake(true, SRB_One, pBuilt);
	}
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Where pObject is, from its parent: its position, its rotation (three
// angles in radians, Max's Euler XYZ) and its scale; NULL leaves one as
// it was.  Drawn there, its children with it.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PlaceObject(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale)
{
	if (psPosition != NULL)
	{
		pObject->msPosition = *psPosition;
	}
	if (psRotation != NULL)
	{
		pObject->msRotation = *psRotation;
	}
	if (psScale != NULL)
	{
		pObject->msScale = *psScale;
	}
	mpBuilder->Placed(pObject);
	mpView->GetDraw()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden object isn't drawn.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetObjectFlags(Ptr<CSculptInstance> pObject, bool bHidden, bool bFrozen, bool bCastShadows, bool bReceiveShadows)
{
	pObject->mbHidden = bHidden;
	pObject->mbFrozen = bFrozen;
	pObject->mbCastShadows = bCastShadows;
	pObject->mbReceiveShadows = bReceiveShadows;
	mpBuilder->FlagsChanged(pObject);
	mpView->GetDraw()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject taken out of the scene, and out of what's drawn; its
// CSculptObject goes from the builder if no other object has it.  Its
// children stay where they are, linked to the world, as Max's Unlink
// leaves them (EditorPlan.txt E54): each one's position, rotation and
// scale are its matrix in the world's (CSculptBuilder::SetPlace).  False,
// with nothing changed, for the current object, which is the first until
// S2's selection, or one not in the scene.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::RemoveObject(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptInstance>	pChild;
	SFloat4x4				sWorld;
	size					uiIndex;
	size					i;

	if (pObject.IsNull() || (pObject == mpCurrent))
	{
		return false;
	}
	uiIndex = ARRAY_ELEMENT_NOT_FOUND;
	for (i = 0; (i < mpScene->NumObjects()) && (uiIndex == ARRAY_ELEMENT_NOT_FOUND); i++)
	{
		if (mpScene->GetObjectAt(i) == pObject)
		{
			uiIndex = i;
		}
	}
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}

	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pChild = mpScene->GetObjectAt(i);
		if (pChild->mpParent == pObject)
		{
			CSculptBuilder::WorldMatrix(&pChild, &sWorld);
			CSculptBuilder::SetPlace(&pChild, &sWorld);
			pChild->mpParent = NULL;
			mpBuilder->Placed(pChild);
		}
	}
	mpScene->mpObjects->RemoveAt(uiIndex);
	mpBuilder->Removed(pObject);
	mpView->GetDraw()->SceneChanged(NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The object drawn at the view's point x, y (CSceneCanvasDraw::PickAt);
// NULL for none, or before the view has been drawn.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptPage::PickObject(int32 x, int32 y)
{
	return mpBuilder->FindObject(mpView->GetDraw()->PickAt(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// The graph's history kept a step: the current object's base and the
// user's modifiers as they are now are kept beside it, and those of any
// step it forgot are forgotten.  The modifiers are the object's: the
// last step's, or its own, if the stack's are the same, else made anew.
// The object's material has the graph shown.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::HistoryKept(void)
{
	size					uiIndex;
	Ptr<CSculptModifiers>	pModifiers;
	Ptr<CSculptStep>		pStep;
	Ptr<CSculptObject>		pObject;

	uiIndex = mpNodes->GetHistoryIndex();
	while (mapSteps.NumElements() > uiIndex)
	{
		mapSteps.RemoveAt(mapSteps.NumElements() - 1);
	}
	pObject = mpCurrent->mpObject;
	if ((uiIndex > 0) && mapSteps.Get(uiIndex - 1)->mpModifiers->Same(&mpMesh))
	{
		pModifiers = mapSteps.Get(uiIndex - 1)->mpModifiers;
	}
	else if (pObject->mpModifiers.IsNotNull() && pObject->mpModifiers->Same(&mpMesh))
	{
		pModifiers = pObject->mpModifiers;
	}
	else
	{
		pModifiers = OPMalloc<CSculptModifiers>(&mpMesh);
	}
	pObject->mpModifiers = pModifiers;
	pObject->mpMaterial->mpGraph = mpNodes->GetGraph();
	pStep = OLMalloc<CSculptStep>(Lifetime(), pObject->mpBase, pModifiers);
	mapSteps.Add(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// An undo or a redo shows a step of the graph's history: the current
// object's base and modifiers are as they were then, and its material
// has the graph shown.  The change event, after, bakes them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::HistoryShown(void)
{
	Ptr<CSculptStep>	pStep;

	pStep = mapSteps.Get(mpNodes->GetHistoryIndex());
	if (pStep.IsNotNull())
	{
		SetBase(pStep->mpBase);
		mpCurrent->mpObject->mpModifiers = pStep->mpModifiers;
		mpCurrent->mpObject->mpMaterial->mpGraph = mpNodes->GetGraph();
		ShowBaseInPanel();
		ShowModifiers(pStep->mpModifiers);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The user's modifiers are pModifiers', unless they're the same already,
// and the Modify tab shows them.  Not a change of the tab's, so not a
// step: whoever calls this bakes them.  The mesh drawn is kept until the
// queue makes the next, as for a change in the tab.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifiers(Ptr<CSculptModifiers> pModifiers)
{
	if (pModifiers->Same(&mpMesh))
	{
		return;
	}
	mpView->GetDraw()->KeepMesh(mpMesh);
	pModifiers->Give(&mpMesh);
	mpModifiers->StacksChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStep::Init(Ptr<CSculptBase> pBase, Ptr<CSculptModifiers> pModifiers)
{
	PreInit();
	mpBase = pBase;
	mpModifiers = pModifiers;
	PostInit();
}


void CSculptStep::Class(void)
{
	Transient();  //A step of the page's history: never saved.
	M_Pointer(mpBase);
	M_Pointer(mpModifiers);
}


void CSculptStep::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// The view was clicked: a sphere is dropped where.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Clicked(CSceneView* pcView)
{
	SInt32Vec2	sWhere;

	sWhere = pcView->GetClick();
	DropSphere(sWhere.x, sWhere.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The page's commands and its view's (CSceneView::AddCommands) are added
// to pCommands: Shape.Clear takes the spheres away (Delete or X, as
// Blender's, over the view).  Bind the set's keys after, in a component
// input with the view's contexts (CSceneView::AddContexts).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>	pClear;

	mpView->AddCommands(pCommands);
	pClear = pCommands->Add("Shape.Clear", "Clear Spheres", NULL, Ptr<CImageCel>(), this, &CSculptPage::Clear);
	pClear->SetContext(SCENE_VIEW_CONTEXT);
	pClear->AddDefaultKeys("Delete");
	pClear->AddDefaultKeys("X");
	mwCommands = pCommands;
}


//////////////////////////////////////////////////////////////////////////
//
// The line of help says the keys the commands (AddCommands) have now,
// and so does the view's status while it walks: call it once they're
// bound, and again whenever a keymap changes them.  Without commands it
// says only the mouse.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeysChanged(void)
{
	CChars				szHelp;
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pClear;

	szHelp.Init();
	mpView->AppendHelp(&szHelp);
	szHelp.Append("  Sculpted: click drops a sphere");
	if (mwCommands.IsNotNull())
	{
		pCommands = mwCommands.Get();
		pClear = pCommands->Find("Shape.Clear");
		if (pClear.IsNotNull())
		{
			szHelp.Append(", ");
			if (pClear->AppendAllKeysText(&szHelp, " or "))
			{
				szHelp.Append(" clears");
			}
			else
			{
				szHelp.RemoveFromEnd(2);
			}
		}
	}
	szHelp.Append('.');
	mpHelp->SetText(szHelp.Text());
	szHelp.Kill();
	mpView->KeysChanged();
}


const char* CSculptPage::GetHelp(void) { return mpHelp->GetText(); }

