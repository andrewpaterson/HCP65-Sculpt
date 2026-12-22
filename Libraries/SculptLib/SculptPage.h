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
#ifndef __SCULPT_PAGE_H__
#define __SCULPT_PAGE_H__
#include "SupportLib/FontColours.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/Scene.h"
#include "SupportLib/Shape.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/TabbedContainer.h"
#include "SceneViewLib/ModifierStackPanel.h"
#include "SceneViewLib/SceneView.h"
#include "SculptBaker.h"
#include "SculptDocument.h"
#include "SculptModifiers.h"
#include "SculptNodes.h"
#include "SculptPanel.h"


#define SCULPT_SPHERE_RADIUS	1.0f	//Of each sphere dropped.
#define SCULPT_BLEND_RADIUS		0.5f	//How far the smooth union fills the seams between spheres.
#define SCULPT_TEXELS_PER_UNIT	128.0f	//The baked texture's density,
#define SCULPT_COARSE_SHARE		0.25f	//and how much of it a change is first shown at: a sixteenth of the texels, one sample each.
#define SCULPT_FINE_PAUSE		330		//Milliseconds after the last change before it's baked at the whole density.
#define SCULPT_BAKED_PAUSE		2		//Milliseconds between looks at whether a baker has made what it was given.
#define SCULPT_MATERIAL_SEED	1		//The material it starts with is marble of this seed.
#define SCULPT_VIEW_SHARE		550		//Of the page's height the view has, out of SPLIT_CONTAINER_WHOLE: the node editor has the rest.
#define SCULPT_OLD_FILE			"Couldn't open it: another version of Sculpt wrote it."


//What else than the graph a step of the page's history had: the spheres dropped and the user's modifiers.  Shapes are
//never changed once made (a sphere dropped makes a new union), nor are a CSculptModifiers' values, so the steps share
//them.  The steps' spheres and modifiers are the page's, transient; the page's document has its own
//(CSculptPage::KeepDocument).
class CSculptStep : public CObject
{
CONSTRUCTABLE(CSculptStep);
DESTRUCTABLE(CSculptStep);
public:
	Ptr<CShape>				mpSculpted;
	int32					miSpheres;
	Ptr<CSculptModifiers>	mpModifiers;

	void	Init(Ptr<CShape> pSculpted, int32 iSpheres, Ptr<CSculptModifiers> pModifiers);
	void	Class(void) override;
	void	Free(void) override;
};


//Sculpt's page, as Blender's Shading workspace is laid out: what's looked at in a view above (SceneViewLib's CSceneView,
//with 3D Studio Max's buttons and keys, SVB_Max: the middle button's drag pans, with Alt turns the view, with Control+Alt
//zooms, the wheel zooms about the pointer, Z fits the shape to the view, Shift+Z and Shift+Y undo and redo the view, the
//up arrow walks (Max's Walkthrough), R switches between Vulkan and the rasteriser and Home puts the view back), under
//a line saying what's drawn and a line of help; and its material's graph in a node editor below (CSculptNodes), a sash
//between the two.  To their right are tabs, as 3ds Max's command panel has them: Modify, the modifier stack of what's
//looked at (SceneViewLib's CModifierStackPanel), shown first, and Settings, a panel (CSculptPanel) of what isn't the
//material's: the shape, what's shown, and the bake's settings.  Which tab is shown isn't kept in a file.
//
//The stack's bottom row is the shape, named for it (Sphere, Box, Sphere and Box, Sculpted), standing for the two
//modifiers that mesh it, and the unwrap and bake at its top aren't listed (CModifierStackPanel::SetFixed): what the
//user adds goes between them, and is baked onto as the shape is (CSculptBake::CopyModifiers).  Distances in the
//rollout are shares of the shape's size, half its bounds' longest side.  "Show end result" off still unwraps and
//bakes what it shows.
//
//What's looked at is a shape meshed as an isosurface, unwrapped and the material baked onto it (a CSculptBake says
//what of, and its MakeEditor is the stack of modifiers that makes it): the graph's surface, or one channel of it as
//greys (the panel's Show), baked again whenever the graph or the panel changes it.  Lit Bumps bakes the height as
//normals (the material's bump image) for the renderer to light each pixel by, with the view's light, which turns with
//it, where Baked shades the colour by the panel's light and relief.  Normals bakes them as the colour, x, y and z in the
//shape's space as red, green and blue, drawn unlit so they look the same as the view turns.  The material starts as
//marble and the shape as a sphere.
//
//The material's Output node has a Displacement (CSculptNode), how many times the material's height the shape is moved
//before it's meshed (CShapeDisplaced, averaged over the smallest cell), so its relief is in the mesh, and the bake's
//relief and Lit Bumps still shade what's finer: Blender's "Displacement and Bump".  0, as a material starts, is the bump
//alone and meshes as before.
//
//The shape is a sphere, a box, the two met, or sculpted: spheres dropped by clicking the left button where the pointer
//is onto the plane of the screen, through what the view turns about.  The spheres are joined by a smooth union, so they
//blend where they meet.  Delete, or X, takes them away (Shape.Clear, a command: AddCommands).  The line of help
//says the commands' keys as they are (KeysChanged).  Clicks drop nothing while another shape is shown.
//
//y is up, in the materials, the shape and the view, as in scenes and games (EditorPlan.txt F7): the view turns about y and
//the shape's front, +z, faces it at the start.
//
//A bake at the whole density is a quarter of a second to a second for a sphere (SculptPlan.txt, step 12), too long to
//follow a number being dragged.  So a change, of the shape, the material or the panel, is baked at once at a quarter of
//the density, which is a sixteenth of the work, and at the whole density once nothing has changed for a third of a
//second (the window's PostAfter).
//
//Who bakes: without a baker, the page's own stack, when the view next asks for its mesh, which is while the window is
//drawn.  With one (SetBaker) each bake is given to the baker's thread, with a copy of the material so that the page
//may go on changing its own, and the window is drawn as it was until the mesh is made: the page looks for it every
//SCULPT_BAKED_PAUSE and gives it to its stack as the stack's output (CMeshEditor::SetOutput).  A bake made after a
//newer one has been shown is not.
//
//The material's changes, the spheres' and the stack's are undone together (Control+Z, Control+Shift+Z), as Blender has
//one history: the graph's history is the page's (CSculptNodes), and beside each of its steps the page keeps the spheres
//and the user's modifiers as they were then (CSculptStep).  Dropping a sphere and clearing them are steps, and so is
//weathering the material; so is each change in the Modify tab (a modifier added, removed, moved, turned off or on, a
//parameter changed), a parameter dragged being one step as a setting of the graph's is.  "Show end result" isn't a
//step, as it changes what's looked at rather than what's made.  The view's changes are undone on their own (Shift+Z),
//as Max's are.
//
//Save writes all of it, the user's modifiers and the view too, to one file (a CSculptDocument), and Open reads one, or
//a file of a material alone.  The page keeps the document, the material's database object, from Init on, and the root
//holds it, as it holds every program's database objects: the page's own objects are transient, and never saved.  The
//document holds the graph (its Displacement with it), the spheres and the user's modifiers as each step of the history
//is kept or shown (KeepDocument), and Save sets the panel's settings and the view in it and writes it.  Open reads a Sculpt
//file's in its place: what's read takes the place of the object of its name, the page's and the root's pointers with
//it.  ExportMaterial writes the material alone, as another program reads it (ProceduralLib's ReadSolidMaterial).
//Opening a file, and New, start the history again: as Blender's, they aren't undone.
//Design page: Docs/sculpt/design.md
class CSculptPage : public CGridContainer
{
CONSTRUCTABLE(CSculptPage);
DESTRUCTABLE(CSculptPage);
protected:
	Ptr<CLabel>					mpStatus;
	Ptr<CLabel>					mpHelp;
	Ptr<CSceneView>				mpView;
	Ptr<CSplitContainer>		mpSplit;  //The view over the node editor.
	Ptr<CNodeEditor>			mpEditor;
	Ptr<CSculptNodes>			mpNodes;  //The material's graph, in mpEditor.
	Ptr<CSculptPanel>			mpPanel;  //The Settings tab,
	Ptr<CModifierStackPanel>	mpModifiers;  //the Modify tab,
	Ptr<CTabbedContainer>		mpTabs;  //and the tabs they're in.
	Ptr<CScene>					mpScene;
	Ptr<CMeshEditor>			mpMesh;  //Whose stack meshes the shape and bakes the material on it (CSculptBake::MakeEditor).
	Ptr<CShape>					mpSculpted;  //The spheres dropped so far, NULL for none: transient, as the history's steps sharing them are.
	Ptr<CSculptBaker>			mpBaker;  //Whose thread bakes; NULL for the stack itself, on this thread.
	Weak<CCommandSet>			mwCommands;  //The set AddCommands put the page's commands in, whose keys the help says.
	CArray<CSculptBake>			mapBakes;  //Given to the baker and not yet shown or dropped, the oldest first.
	CArray<CSculptStep>			mapSteps;  //The spheres and modifiers at each step of mpNodes' history, by its index.
	Ptr<CSculptDocument>		mpDocument;  //What Save writes, persistent and held by the root too: the step shown.
	Ptr<CShape>					mpCopied;  //The page's spheres the document's are a persistent copy of.
	int32						miSpheres;
	bool						mbInScene;  //The editor's instance is in the scene: it is while there's a shape.
	bool						mbCoarse;  //The last bake asked for is at the coarse density, and the whole one is posted.

public:
	void						Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, bool bVulkan = true);
	void						Class(void) override;
	void						Free(void) override;

	Ptr<CSceneView>				GetView(void) const;
	Ptr<CSculptNodes>			GetNodes(void) const;
	Ptr<CSculptPanel>			GetPanel(void) const;
	Ptr<CModifierStackPanel>	GetModifierPanel(void) const;
	Ptr<CTabbedContainer>		GetTabs(void) const;
	Ptr<CMeshEditor>			GetMeshEditor(void) const;
	Ptr<CSculptDocument>		GetDocument(void) const;
	Ptr<CMeshBake>				GetBake(void);  //The stack's, which has the last bake's settings.
	void						SetJobs(CJobs* pcJobs);  //Threads to bake on (CMeshBake::SetJobs).  They outlive the page.
	void						SetBaker(Ptr<CSculptBaker> pBaker);  //A thread to bake on, in place of this one.
	bool						IsBaking(void);  //A baker has bakes of the page's still to make or to show.
	void						ShowBaked(void);
	Ptr<CShape>					GetShape(void);
	Ptr<CShape>					GetSculpted(void) const;
	void						PanelChanged(void);
	void						ViewChanged(void);
	void						ModifiersChanged(void);
	void						SetMaterial(Ptr<CSolidTexture> pSurface, float32 fDisplacement = 0.0f);
	void						WeatherMaterial(void);
	bool						Save(const char* szFilename);
	bool						Open(const char* szFilename, bool* pbMaterial = NULL, bool* pbOld = NULL);
	bool						ExportMaterial(const char* szFilename);
	void						MaterialChanged(void);
	bool						IsCoarse(void) const;
	void						BakeFine(void);
	bool						DropSphere(int32 x, int32 y);
	void						Clear(void);
	int32						NumSpheres(void) const;
	void						HistoryKept(void);
	void						HistoryShown(void);

	void						Clicked(CSceneView* pcView);
	void						AddCommands(Ptr<CCommandSet> pCommands);
	void						KeysChanged(void);
	const char*					GetHelp(void);

protected:
	void						MakeScene(void);
	void						Rebake(bool bCoarse);
	Ptr<CSculptBake>			DescribeBake(Ptr<CShape> pShape, bool bCoarse);
	Ptr<CShape>					DisplaceShape(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface);
	Ptr<CSolidTexture>			GetShown(Ptr<CSolidTexture> pSurface);
	void						Show(bool bShape, bool bCoarse);
	void						ShowShapeInStack(Ptr<CShape> pShape);
	void						ShowModifiers(Ptr<CSculptModifiers> pModifiers);
	void						KeepDocument(Ptr<CSculptStep> pStep);
	Ptr<CShape>					CopySculpted(ELifetime eLifetime, Ptr<CShape> pShape);
};


#endif // __SCULPT_PAGE_H__

