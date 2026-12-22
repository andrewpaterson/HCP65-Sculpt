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
#include "BaseLib/Float4x4.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Instance.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "SculptDocument.h"
#include "SupportLib/Box.h"
#include "SupportLib/ShapeUnion.h"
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
	AddSculptConstructors();  //For Open: they can't be added once objects are shared between threads, as a baker's are.
	SetSculptSchemaIdentity();  //For Open, Save and Export Material: what the page reads and writes is of Sculpt's schema.
	miSpheres = 0;
	mbInScene = false;
	mbCoarse = false;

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
	mpModifiers->SetCountsShown(false);  //They'd make the mesh on this thread, which a baker makes on its own.
	mpTabs = OTMalloc<CTabbedContainer>(pWindow, psLook->pcTheme);
	mpTabs->AddTab("Modify", mpModifiers);
	mpTabs->AddTab("Settings", mpPanel);
	mpTabs->SetDesiredSize(MODIFIER_STACK_PANEL_WIDTH, -1);
	mpTabs->SetAlignment(CSH_Right, CSV_Stretch);

	AddComponent(mpStatus, 0, 0, 2, 1, 1, 0);
	AddComponent(mpHelp, 0, 1, 2, 1, 1, 0);
	AddComponent(mpSplit, 0, 2, 1, 1, 1, 1);
	AddComponent(mpTabs, 1, 2, 1, 1, 0, 1);

	mapBakes.Init();
	mapSteps.Init();
	mpDocument = OPNMalloc<CSculptDocument>(SCULPT_DOCUMENT_NAME);  //One page an object system: the name is the document's.
	ORoot()->Add(mpDocument);
	MakeScene();
	mpModifiers->GetChangeEvent()->Add(this, &CSculptPage::ModifiersChanged);  //After MakeScene gives it the editor, which is a change.
	mpPanel->SetBake(GetBake()->miSamples, GetBake()->mfRelief, &GetBake()->msLight);
	SetMaterial(MakeSolidMarble(LT_Persistent, SCULPT_MATERIAL_SEED));  //The graph's, a database object.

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
	M_Pointer(mpScene);
	M_Pointer(mpMesh);
	M_Pointer(mpSculpted);
	M_Pointer(mpBaker);
	W_Pointer(mwCommands);
	M_Embedded(mapBakes);
	M_Embedded(mapSteps);
	M_Pointer(mpDocument);
	M_Pointer(mpCopied);
	U_Int32(miSpheres);
	U_Bool(mbInScene);
	U_Bool(mbCoarse);
}


//////////////////////////////////////////////////////////////////////////
//
// The view and the nodes may outlive the page (something else may hold
// them), so it's no longer told of clicks and changes; nor is the whole
// bake still to come.  A baker finishes what it was given without the
// page: it holds the bakes itself.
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
// A camera ten from the origin along z, looking back along -z, so the
// plane of the screen starts as z = 0, and an editor whose stack meshes
// the shape and bakes the material onto it (CSculptBake::MakeEditor;
// SetMaterial gives it a material), which the Modify tab acts on.  The
// editor's instance goes in with the first shape: until then there's
// nothing to draw.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MakeScene(void)
{
	Ptr<CCamera>				pCamera;
	Ptr<CArray<CMeshEditor>>	pEditors;

	mpScene = OTMalloc<CScene>();

	pCamera = OTMalloc<CCamera>();
	pCamera->mfFOV = SCULPT_CAMERA_FOV;
	pCamera->mpConnection = OTMalloc<CConnection>();
	Float4x4Translation(&pCamera->mpConnection->msWorldMatrix, 0.0f, 0.0f, SCULPT_CAMERA_DISTANCE);
	pCamera->mpConnection->msLocalMatrix = pCamera->mpConnection->msWorldMatrix;
	mpScene->mapCameras.Add(pCamera);

	mpMesh = CSculptBake::MakeEditor();
	pEditors = OTMalloc<CArray<CMeshEditor>>();
	pEditors->Add(mpMesh);
	mpModifiers->SetEditors(&pEditors, SCULPT_SPHERE_RADIUS);
	pEditors = NULL;

	mpView->GetDraw()->SetScene(mpScene, "Sculpt: no spheres");
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's instance, where the mesh is: y is up in both, as in the
// materials (bricks' courses, wood's grain, moss on what faces up), and
// the mesh's front, +z, faces the view (EditorPlan.txt F7).
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CInstance> SculptInstance(Ptr<CMeshEditor> pEditor)
{
	Ptr<CInstance>		pInstance;
	Ptr<CInstanceMesh>	pInstanceMesh;
	Ptr<CConnection>	pConnection;

	pConnection = OTMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix = pConnection->msWorldMatrix;
	pInstanceMesh = OTMalloc<CInstanceMesh>(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pInstance = OTMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->mapMeshes.Add(pInstanceMesh);
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// What the material is looked at on, as the panel has it: a sphere a
// unit in radius, a box, the two met as the gallery has them (the box
// turned about y, up, so its sides aren't square to the texture's axes), or
// the spheres dropped.  NULL for no spheres yet.  A box's top and bottom
// are kept off the tenths of a unit, where bricks' courses meet: a face
// that lies in the mortar between two courses is all mortar.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::GetShape(void)
{
	Ptr<CShapeUnion>	pUnion;
	SFloat32Box			sBox;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		asAxes[3];
	ESculptShape		eShape;

	eShape = mpPanel->GetShape();
	if (eShape == SS_Sculpted)
	{
		return mpDocument->mpSculpted;  //Persistent, as WeatherMaterial's graph may keep it.
	}
	if (eShape == SS_Sphere)
	{
		sCentre.Init(0, 0, 0);
		return OPMalloc<CSphere>(&sCentre, SCULPT_SPHERE_RADIUS);
	}
	if (eShape == SS_Box)
	{
		sCentre.Init(0, 0, 0);
		asAxes[0].Init(1, 0, 0);
		asAxes[1].Init(0, 1, 0);
		asAxes[2].Init(0, 0, 1);
		sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.75f, &asAxes[2], 0.8f);
		return OPMalloc<CBox>(&sBox);
	}

	pUnion = OPMalloc<CShapeUnion>();
	sCentre.Init(-1.05f, 0.0f, 0.0f);
	pUnion->Add(OPMalloc<CSphere>(&sCentre, SCULPT_SPHERE_RADIUS));
	sCentre.Init(1.0f, -0.25f, 0.0f);
	asAxes[0].Init(0.5f, 0.0f, -0.8660254f);
	asAxes[1].Init(-0.8660254f, 0.0f, -0.5f);
	asAxes[2].Init(0, 1, 0);
	sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.8f, &asAxes[2], 0.8f);
	pUnion->Add(OPMalloc<CBox>(&sBox));
	return pUnion;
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
// pShape moved by pSurface's height as the Output node's Displacement
// says (CShapeDisplaced), averaged over the smallest cell the stack
// meshes with, so what's finer is left to the bump; pShape itself with none, or if the height
// moves it nowhere (marble has none): a primitive is then its own mesh,
// not an isosurface a third of a second in the making.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::DisplaceShape(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface)
{
	Ptr<CShapeDisplaced>	pDisplaced;

	if (pShape.IsNull() || (mpNodes->GetDisplacement() == 0.0f))
	{
		return pShape;
	}
	pDisplaced = OTMalloc<CShapeDisplaced>(pShape, pSurface, mpNodes->GetDisplacement(), CSculptBake::GetShapeEditor(&mpMesh)->mfSmallest);
	if (pDisplaced->mfReach == 0.0f)
	{
		return pShape;
	}
	return pDisplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// What the page shows as it is now: pShape, the panel's, and the
// material's surface, baked as the panel says at the coarse density or
// the whole one.  Only the baked show has relief, as a channel's greys
// and the colour alone are the texture's own.  A light of no length
// leaves the bake's as it was.  The shape is meshed as the Modify tab's
// base row says (the stack's own), and displaced by the page's own
// material only without a baker: with one, the baker's is displaced by
// the copy it's given (Rebake), and the page's stack isn't meshed.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBake> CSculptPage::DescribeBake(Ptr<CShape> pShape, bool bCoarse)
{
	SFloat32Vec3		sLight;
	Ptr<CSculptBake>	pBake;

	mpPanel->GetLight(&sLight);
	if (sLight.Magnitude() > 0.0f)
	{
		sLight.Normalize();
	}
	else
	{
		sLight = GetBake()->msLight;
	}
	pBake = OTMalloc<CSculptBake>(mpBaker.IsNull() ? DisplaceShape(pShape, mpNodes->GetGraph()->GetSurface()) : pShape, GetShown(mpNodes->GetGraph()->GetSurface()),
			SCULPT_TEXELS_PER_UNIT * (bCoarse ? SCULPT_COARSE_SHARE : 1.0f),
			bCoarse ? 1 : mpPanel->GetSamples(),  //A coarse bake is to see a change as it's made: one sample a texel.
			(mpPanel->GetShow() == SSH_Baked) ? mpPanel->GetRelief() : 0.0f, &sLight, bCoarse,
			(mpPanel->GetShow() == SSH_LitBumps) ? SBN_Bumps : ((mpPanel->GetShow() == SSH_Normals) ? SBN_Colours : SBN_None));
	pBake->CopyMeshing(&mpMesh);
	return pBake;
}


//////////////////////////////////////////////////////////////////////////
//
// What the page shows is baked again, as it is now.  The stack is given
// the bake's settings, and either makes its mesh again itself (Touch
// moves its modifier counter, which the render scene makes a new mesh
// for), or, with a baker, is left showing what it does until the baker's
// thread has made the mesh (ShowBaked): the baker is given the bake with
// a copy of the material and of the user's modifiers, which nothing
// changes while they're read there.
// With no shape there's nothing to make, and nothing asked for earlier
// is shown.  A coarse bake posts the whole one for SCULPT_FINE_PAUSE from
// now, in place of any already posted.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Rebake(bool bCoarse)
{
	Ptr<CSculptBake>	pBake;
	Ptr<CShape>			pShape;
	Ptr<CSolidTexture>	pSurface;

	pShape = GetShape();
	pBake = DescribeBake(pShape, bCoarse);
	pBake->Apply(&mpMesh);
	ShowShapeInStack(pShape);

	mpWindow->CancelPosted(this);
	mbCoarse = bCoarse;
	if (mbCoarse)
	{
		mpWindow->PostAfter(SCULPT_FINE_PAUSE, this, &CSculptPage::BakeFine);
	}

	if (mpBaker.IsNotNull() && pBake->mpShape.IsNotNull())
	{
		pSurface = mpNodes->GetGraph()->Copy(Lifetime())->GetSurface();
		pBake->mpTexture = GetShown(pSurface);
		pBake->mpShape = DisplaceShape(pShape, pSurface);
		pBake->CopyModifiers(&mpMesh);
		mapBakes.Add(pBake);
		mpBaker->Bake(pBake);
		mpWindow->PostAfter(SCULPT_BAKED_PAUSE, this, &CSculptPage::ShowBaked);
	}
	else
	{
		mapBakes.RemoveAll();
		mpMesh->mcModifiers.Touch();
		Show(pBake->mpShape.IsNotNull(), bCoarse);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The newest bake the baker has made is shown: its mesh is the stack's
// output, as if the stack had made it, and the view is given it cooked,
// as the baker's thread cooked it.  That bake and those before it are
// done with, as are any the baker dropped.  While there are others still
// to be made this is posted again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowBaked(void)
{
	Ptr<CSculptBake>	pBake;
	size				uiDone;
	size				i;

	uiDone = 0;
	for (i = mapBakes.NumElements(); (i > 0) && (uiDone == 0); i--)
	{
		pBake = mapBakes.Get(i - 1);
		if (pBake->IsBaked())
		{
			if (pBake->mpMesh.IsNotNull())
			{
				mpMesh->SetOutput(pBake->mpMesh);
				mpView->GetDraw()->SetCooked(mpMesh, pBake->mpCooked);
				Show(true, pBake->mbCoarse);
			}
			uiDone = i;
		}
	}
	for (i = 0; i < uiDone; i++)
	{
		mapBakes.RemoveAt(0);
	}
	for (i = mapBakes.NumElements(); i > 0; i--)
	{
		if (mapBakes.Get(i - 1)->IsDropped())
		{
			mapBakes.RemoveAt(i - 1);
		}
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
	return mapBakes.NumElements() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The view is told what it shows now: the editor's instance is in the
// scene while there's a shape, and the status says what of, and whether
// at the coarse density.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Show(bool bShape, bool bCoarse)
{
	CChars	szName;

	if (bShape && !mbInScene)
	{
		mpScene->mapInstances.Add(SculptInstance(mpMesh));
		mbInScene = true;
	}
	else if (!bShape && mbInScene)
	{
		mpScene->mapInstances.RemoveAll();
		mbInScene = false;
	}

	szName.Init("Sculpt: ");
	if (mpPanel->GetShape() != SS_Sculpted)
	{
		szName.Append("a material");
	}
	else if (miSpheres == 0)
	{
		szName.Append("no spheres");
	}
	else
	{
		szName.Append(miSpheres);
		szName.Append((miSpheres == 1) ? " sphere" : " spheres");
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
// The page's document written to szFilename (with the object files'
// extension, given or not): the material's graph with its nodes where
// they are, the spheres dropped and the user's modifiers, as it holds
// them (KeepDocument), and the panel's settings and the view, set in it
// now.  Nothing is copied.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Save(const char* szFilename)
{
	mpDocument->miShape = mpPanel->GetShape();
	mpDocument->miShow = mpPanel->GetShow();
	mpDocument->miSamples = mpPanel->GetSamples();
	mpDocument->mfRelief = mpPanel->GetRelief();
	mpPanel->GetLight(&mpDocument->msLight);
	mpDocument->msView = mpView->GetDraw()->GetView();
	return WriteNamedObjectFile(&mpDocument, szFilename);
}


//////////////////////////////////////////////////////////////////////////
//
// A Sculpt file read, in place of the page's document: its graph is shown, its spheres are the sculpted
// shape, its modifiers the user's, its settings the panel's and its view
// the view's (a change Shift+Z undoes, as any other of the view's).  The history of changes
// starts again, as Blender's does.  A file of a material alone is
// its graph, arranged, and nothing else changes; pbMaterial, if given,
// says which it was.  False, with nothing changed, if the file is
// neither, or if another version of Sculpt wrote it, which *pbOld says:
// one without a schema, written before files held theirs (among them
// those written before y was up, EditorPlan.txt F7), or one its schema
// refuses: another schema name or major version, or a class that isn't
// as it was written with (E28).  Such a file isn't read: old files fail to open,
// and nothing converts them (E22, E31).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Open(const char* szFilename, bool* pbMaterial, bool* pbOld)
{
	Ptr<CSculptDocument>	pDocument;
	Ptr<CSolidTexture>		pSurface;
	ENamedObjectFile		eKind;
	float32					fDisplacement;
	bool					bMismatched;

	eKind = NamedObjectFileKind(szFilename);
	if (pbOld != NULL)
	{
		*pbOld = (eKind == NOF_Plain);
	}
	if (eKind != NOF_Described)
	{
		return false;
	}

	pDocument = Ptr<CSculptDocument>(dynamic_cast<CSculptDocument*>(ReadNamedObjectFile(szFilename, SCULPT_DOCUMENT_NAME, &bMismatched)));
	if (bMismatched)
	{
		if (pbOld != NULL)
		{
			*pbOld = true;
		}
		return false;
	}
	if (pDocument.IsNull() || pDocument->mpGraph.IsNull())
	{
		pSurface = ReadSolidMaterial(szFilename, NULL, &fDisplacement);
		if (pSurface.IsNull())
		{
			return false;
		}
		SetMaterial(pSurface, fDisplacement);
		if (pbMaterial != NULL)
		{
			*pbMaterial = true;
		}
		return true;
	}
	if (pbMaterial != NULL)
	{
		*pbMaterial = false;
	}

	mpSculpted = CopySculpted(Lifetime(), pDocument->mpSculpted);
	mpCopied = mpSculpted;
	miSpheres = pDocument->miSpheres;
	mpPanel->SetShape((ESculptShape)pDocument->miShape);
	mpPanel->SetShow((ESculptShow)pDocument->miShow);
	mpPanel->SetBake(pDocument->miSamples, pDocument->mfRelief, &pDocument->msLight);
	ShowModifiers(pDocument->mpModifiers.IsNotNull() ? pDocument->mpModifiers : OTMalloc<CSculptModifiers>());
	mpNodes->SetGraph(pDocument->mpGraph);
	mpView->GetDraw()->SetView(&pDocument->msView);
	Rebake(true);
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
// The graph's surface, which may be another texture now, is baked again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MaterialChanged(void)
{
	Rebake(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's shape, show or bake settings were changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PanelChanged(void)
{
	Rebake(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab changed the stack, which is baked again.  A change of
// what's made, not of "Show end result", is a step of the history, a
// parameter's as a setting is, so one dragged is one step.  With a
// baker, the mesh drawn is kept until the baker's is shown, as the view
// would otherwise make the stack's output now, bake and all, seeing it
// changed.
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

	if (mpBaker.IsNotNull())
	{
		mpView->GetDraw()->KeepMesh(mpMesh);
	}
	Rebake(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The stack's bottom row is named for the shape the panel shows, and its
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

	szName = gaszSculptShapes[mpPanel->GetShape()];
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
Ptr<CSculptDocument> CSculptPage::GetDocument(void) const { return mpDocument; }
Ptr<CShape> CSculptPage::GetSculpted(void) const { return mpSculpted; }
Ptr<CMeshBake> CSculptPage::GetBake(void) { return CSculptBake::GetBake(&mpMesh); }
void CSculptPage::SetJobs(CJobs* pcJobs) { GetBake()->SetJobs(pcJobs); }


//////////////////////////////////////////////////////////////////////////
//
// Bakes are pBaker's thread's to make from now; with NULL, the stack's
// own again.  What the page shows is asked for again from whichever it
// is.  Given a baker, the editor's instance leaves the scene until the
// baker has made that, so that nothing asks the stack for a mesh it
// hasn't made, which it would make then and there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetBaker(Ptr<CSculptBaker> pBaker)
{
	mpBaker = pBaker;
	if (mpBaker.IsNotNull() && mbInScene)
	{
		mpScene->mapInstances.RemoveAll();
		mbInScene = false;
	}
	Rebake(mbCoarse);
}


//////////////////////////////////////////////////////////////////////////
//
// The last bake asked for is at the coarse density: the whole one is to
// come.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::IsCoarse(void) const
{
	return mbCoarse;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing has changed for a while: what's shown is baked at the whole
// density.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::BakeFine(void)
{
	if (mbCoarse)
	{
		Rebake(false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere where the view's point x, y is on the plane of the screen,
// joined to the others by a smooth union.  False if the point isn't on
// the plane (the view hasn't been drawn yet), or the shape shown isn't
// the sculpted one.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DropSphere(int32 x, int32 y)
{
	SFloat32Vec3	sCentre;
	Ptr<CSphere>	pSphere;

	if ((mpPanel->GetShape() != SS_Sculpted) || !mpView->GetDraw()->ScreenToPlane(x, y, &sCentre))
	{
		return false;
	}

	pSphere = OLMalloc<CSphere>(Lifetime(), &sCentre, SCULPT_SPHERE_RADIUS);
	if (mpSculpted.IsNull())
	{
		mpSculpted = pSphere;
	}
	else
	{
		mpSculpted = OLMalloc<CShapeSmoothUnion>(Lifetime(), mpSculpted, pSphere, SCULPT_BLEND_RADIUS);
	}
	miSpheres++;
	mpNodes->KeepChange();
	Rebake(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Clear(void)
{
	if (mpSculpted.IsNull())
	{
		return;
	}
	mpSculpted = NULL;
	miSpheres = 0;
	mpNodes->KeepChange();
	Rebake(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptPage::NumSpheres(void) const
{
	return miSpheres;
}


//////////////////////////////////////////////////////////////////////////
//
// The graph's history kept a step: the spheres and the user's modifiers
// as they are now are kept beside it, and those of any step it forgot
// are forgotten.  The document holds the step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::HistoryKept(void)
{
	size					uiIndex;
	Ptr<CSculptModifiers>	pModifiers;
	Ptr<CSculptStep>		pStep;

	uiIndex = mpNodes->GetHistoryIndex();
	while (mapSteps.NumElements() > uiIndex)
	{
		mapSteps.RemoveAt(mapSteps.NumElements() - 1);
	}
	if ((uiIndex > 0) && mapSteps.Get(uiIndex - 1)->mpModifiers->Same(&mpMesh))
	{
		pModifiers = mapSteps.Get(uiIndex - 1)->mpModifiers;
	}
	else
	{
		pModifiers = OLMalloc<CSculptModifiers>(Lifetime(), &mpMesh);
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), mpSculpted, miSpheres, pModifiers);
	mapSteps.Add(pStep);
	KeepDocument(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// An undo or a redo shows a step of the graph's history: the spheres and
// the user's modifiers are as they were then, and the document holds
// them.  The change event, after, bakes them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::HistoryShown(void)
{
	Ptr<CSculptStep>	pStep;

	pStep = mapSteps.Get(mpNodes->GetHistoryIndex());
	if (pStep.IsNotNull())
	{
		mpSculpted = pStep->mpSculpted;
		miSpheres = pStep->miSpheres;
		ShowModifiers(pStep->mpModifiers);
		KeepDocument(pStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The document holds pStep, the step of the history shown: the graph
// shown (with its Displacement), pStep's spheres and the user's
// modifiers.
// The spheres and the modifiers are its own, persistent, as pStep's are
// transient.  The spheres are copied when pStep's aren't those copied
// last (mpCopied): only the sphere added when pStep's are those and one
// more, as a drop makes them, else all of them (a clear, an undo or a
// redo).  The modifiers are made again only when the stack's differ from
// them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepDocument(Ptr<CSculptStep> pStep)
{
	CShapeSmoothUnion*	pcUnion;

	mpDocument->mpGraph = mpNodes->GetGraph();
	if (pStep->mpSculpted.Object() != mpCopied.Object())
	{
		pcUnion = dynamic_cast<CShapeSmoothUnion*>(&pStep->mpSculpted);
		if ((pcUnion != NULL) && mpCopied.IsNotNull() && (pcUnion->mpShape1.Object() == mpCopied.Object()))
		{
			mpDocument->mpSculpted = OPMalloc<CShapeSmoothUnion>(mpDocument->mpSculpted, CopySculpted(LT_Persistent, pcUnion->mpShape2), pcUnion->mfRadius);
		}
		else
		{
			mpDocument->mpSculpted = CopySculpted(LT_Persistent, pStep->mpSculpted);
		}
		mpCopied = pStep->mpSculpted;
	}
	mpDocument->miSpheres = pStep->miSpheres;
	if (mpDocument->mpModifiers.IsNull() || !mpDocument->mpModifiers->Same(&mpMesh))
	{
		mpDocument->mpModifiers = OPMalloc<CSculptModifiers>(&mpMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of pShape, spheres dropped, each object of it made with
// eLifetime: its spheres and the smooth unions joining them, which are
// all a drop makes.  NULL for no spheres.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::CopySculpted(ELifetime eLifetime, Ptr<CShape> pShape)
{
	CSphere*			pcSphere;
	CShapeSmoothUnion*	pcUnion;

	pcSphere = dynamic_cast<CSphere*>(&pShape);
	if (pcSphere != NULL)
	{
		return OLMalloc<CSphere>(eLifetime, &pcSphere->msSphere);
	}
	pcUnion = dynamic_cast<CShapeSmoothUnion*>(&pShape);
	if (pcUnion != NULL)
	{
		return OLMalloc<CShapeSmoothUnion>(eLifetime, CopySculpted(eLifetime, pcUnion->mpShape1), CopySculpted(eLifetime, pcUnion->mpShape2), pcUnion->mfRadius);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's modifiers are pModifiers', unless they're the same already,
// and the Modify tab shows them.  Not a change of the tab's, so not a
// step: whoever calls this bakes them.  With a baker the mesh drawn is
// kept, as for a change in the tab.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifiers(Ptr<CSculptModifiers> pModifiers)
{
	if (pModifiers->Same(&mpMesh))
	{
		return;
	}
	if (mpBaker.IsNotNull())
	{
		mpView->GetDraw()->KeepMesh(mpMesh);
	}
	pModifiers->Give(&mpMesh);
	mpModifiers->StacksChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStep::Init(Ptr<CShape> pSculpted, int32 iSpheres, Ptr<CSculptModifiers> pModifiers)
{
	PreInit();
	mpSculpted = pSculpted;
	miSpheres = iSpheres;
	mpModifiers = pModifiers;
	PostInit();
}


void CSculptStep::Class(void)
{
	Transient();  //A step of the page's history: never saved.
	M_Pointer(mpSculpted);
	U_Int32(miSpheres);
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

