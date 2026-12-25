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
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TabbedContainer.h"
#include "SceneViewLib/ModifierStackPanel.h"
#include "SceneViewLib/SceneViews.h"
#include "SculptBuilder.h"
#include "SculptHistory.h"
#include "SculptQueue.h"
#include "SculptScene.h"
#include "SculptModifiers.h"
#include "SculptNodes.h"
#include "SculptPanel.h"
#include "SculptShow.h"
#include "SculptCloneDialog.h"
#include "SculptClones.h"
#include "SculptCompound.h"
#include "SculptExport.h"
#include "SculptLayout.h"
#include "SculptOperandForm.h"
#include "SculptPresetForm.h"
#include "SculptScatterForm.h"
#include "SculptTileForm.h"
#include "SculptMaterialForm.h"
#include "SculptSurroundingsForm.h"
#include "SculptCreatePanel.h"
#include "SculptNameRow.h"
#include "SculptExplorer.h"
#include "SculptMaps.h"
#include "SculptMaterialList.h"
#include "SculptGenerator.h"
#include "SculptIcons.h"
#include "SculptSlotList.h"
#include "SculptStatusBar.h"
#include "SculptTool.h"
#include "SculptToolDialogs.h"
#include "SculptTransform.h"
#include "SculptTransformTool.h"


class CMeshXForm;


#define SCULPT_COARSE_SHARE		0.25f	//How much of a material's density a change is first shown at: a sixteenth of the texels, one sample each.
#define SCULPT_FINE_PAUSE		330		//Milliseconds after the last change before it's baked at the whole density.
#define SCULPT_BAKED_PAUSE		2		//Milliseconds between looks at whether the queue has made what it was given.
#define SCULPT_MATERIAL_SEED	1		//New Material's and Weather's.


//Which CSculptObjects a change has the page ask the queue to make again (CSculptPage::Rebake).
enum ESculptRebake
{
	SRB_Modified,	//Those the Modify tab shows, the selected objects': their bases or their modifiers changed.
	SRB_Material,	//Every one that has the material the node editor shows: its graph changed.
	SRB_All,		//Every one: the panel's show or bake settings, the scene or the queue changed.
	SRB_Coarse,		//Every one whose last job asked for was coarse: the whole ones, once nothing has changed for a while.
	SRB_One,		//The one given: an object new to the scene.
	SRB_Applied,	//Those an undo or a redo changed, at its end.
};


//What CSculptPage::Open made of a file.
enum ESculptOpen
{
	SOP_Opened,		//A Sculpt file: it's the scene now.
	SOP_None,		//No such file, or none Sculpt knows.
	SOP_Old,		//Another version of Sculpt wrote it (SCULPT_OLD_FILE).
	SOP_Material,	//A material's file, which Import Material reads.
	SOP_Scene,		//A scene file of SupportLib's (CScene::WriteFile's), which Sculpt doesn't read yet.
};




//One of an object's flags, set for several at once (CSculptPage::SetObjectsFlag).
enum ESculptObjectFlag
{
	SOF_Hidden,
	SOF_Frozen,
};


//What's done when only some of an object's instances are given a material, or collapsed (CSculptPage::AskInstances).
enum ESculptAssign
{
	SAS_Copy,  //Those given it are of a copy, which has it.
	SAS_All,  //All of them have it.
	SAS_Cancel,
};


typedef CHashMapPrimitiveTemplate<CSculptObject*, int32>	CHashMapSculptUses;  //How many of a scene's objects are of each CSculptObject.


//Sculpt's page, as Blender's Shading workspace is laid out: what's looked at in four views above (SceneViewLib's CSceneViews,
//with 3D Studio Max's buttons and keys, SVB_Max: the middle button's drag pans, with Alt turns the view, with Control+Alt
//zooms, the wheel zooms about the pointer, Z fits the shape to the view, Shift+Z and Shift+Y undo and redo the view, the
//up arrow walks (Max's Walkthrough) and Home puts the view back); and its material's graph in a node editor below
//(CSculptNodes), a sash between the two.  Under them all is the status bar (CSculptStatusBar).  To their right are
//tabs, as 3ds Max's command panel has them: Create (CSculptCreatePanel), shown first; Modify, the current object's name
//and colour (CSculptNameRow) and its modifier stack (SceneViewLib's CModifierStackPanel); Material, its material as rollouts
//(CSculptMaterialForm); Hierarchy, the buttons for the pivots and Reset XForm; and Settings, a panel (CSculptPanel) of what
//isn't the materials': what's shown, and the bake's settings.  Which tab is shown isn't kept in a file.
//
//The stack's bottom row is the base, named for its kind (Sphere, Compound), standing for the modifiers that make its
//mesh, and the unwrap and bake at its top aren't listed (CModifierStackPanel::SetFixed): what the
//user adds goes between them, and is baked onto as the shape is (CSculptJob::CopyModifiers).  Distances in the
//rollout are shares of the shape's size, half its bounds' longest side.  "Show end result" off still unwraps and
//bakes what it shows.
//
//What's looked at is a shape meshed as an isosurface, unwrapped and the material baked onto it (a CSculptJob says
//what of, and its MakeEditor is the stack of modifiers that makes it): the graph's surface, or one channel of it as
//greys (the panel's Show), baked again whenever the graph or the panel changes it.  Lit Bumps bakes the height as
//normals (the material's bump image) for the renderer to light each pixel by, with the view's light, which turns with
//it, where Baked shades the colour by the panel's light and relief.  Normals bakes them as the colour, x, y and z in the
//shape's space as red, green and blue, drawn unlit so they look the same as the view turns.
//
//The material's Output node has a Displacement (CSculptNode), how many times the material's height the shape is moved
//before it's meshed (CShapeDisplaced, averaged over the smallest cell), so its relief is in the mesh, and the bake's
//relief and Lit Bumps still shade what's finer: Blender's "Displacement and Bump".  0, as a material starts, is the bump
//alone and meshes as before.
//
//The line of help says what the left button does and the commands' keys as they are (KeysChanged).
//
//y is up, in the materials, the shape and the view, as in scenes and games: the view turns about y and
//the shape's front, +z, faces it at the start.
//
//A bake at the whole density is a quarter of a second to a second for a sphere, too long to
//follow a number being dragged.  So a change, of the shape, the material or the panel, is baked at once at a quarter of
//the density, which is a sixteenth of the work, and at the whole density once nothing has changed for a third of a
//second (the window's PostAfter), for every CSculptObject that changed meanwhile.
//
//Who bakes: a queue (CSculptQueue), given each bake as a job (CSculptJob) for a CSculptObject, with a copy of its
//modifiers.  Which CSculptObjects a change makes again is the change's (ESculptRebake): the current object's for its
//base or its modifiers, those of its material for the graph, and all of them for the panel's show or bake settings.
//The builder (CSculptBuilder) keeps the drawn scene: a CInstance for each object, and a mesh editor for each
//CSculptObject, the current object's being the one the Modify tab works on.  No editor's stack is ever meshed: each
//holds its CSculptObject's modifiers and its last bake's settings, and is given each mesh made as its output
//(CMeshEditor::SetOutput), which the view draws.  Not started, the queue makes a job at once, on the window's thread.
//Started (SetQueue), it makes it on its own thread, given a copy of the material too so that the page may go on
//changing its own, and the window is drawn as it was until the mesh is made (CRenderScene::KeepMesh): the page looks
//for what was made every SCULPT_BAKED_PAUSE (CSculptBuilder::ShowMade).  A job asked for before the mesh shown is
//not shown.  The queue makes what the active view sees first, then the current object's, and hidden objects last
//(GetPriority): when the view moves while jobs wait their priorities are found again (Prioritise).  The status says how
//many CSculptObjects are still to make, of how many.  New and Open drop the jobs that wait and stop those being made.
//
//What's edited is undone in one history (CSculptHistory; Control+Z, Control+Shift+Z), as Max's Edit, Undo: each step
//holds only what it changed.  The node editor's edits are steps (NodesEdited), and so are the
//current object's base (dropping a sphere, clearing them and the Shape) and each change in the Modify tab (a modifier
//added, removed, moved, turned off or on, a parameter changed), a parameter or a setting of the graph's dragged being
//one step; and the editing functions' changes (AddObject, PlaceObject, SetObjectFlags, RemoveObject).  A step is done
//(Do) and undone through the Apply functions, which change the scene and what's drawn and record nothing.  "Show end
//result" isn't a step, as it changes what's looked at rather than what's made, nor are the panel's other settings.
//The views' changes are undone on their own (Shift+Z), as Max's are.
//
//What's edited is the scene (CSculptScene), the database objects themselves: the page keeps it from Init on, and the
//root holds it, as it holds every program's database objects; the page's own objects are transient, and never saved.
//Some of the scene's objects are selected (CSculptSelection), as in Max, and the page works on the one selected last, the current
//one.  A scene opens with nothing selected.  Selecting is a step of the history that
//only selects (Select, SelectAll, SelectNone, SelectInvert), which Undo passes over and Undo Step doesn't; a hidden or a frozen
//object can't be selected.  An object deleted, hidden or frozen isn't selected any more, and is again once that's undone.
//Create's buttons choose the tool that makes a primitive or a generator with the mouse (CSculptCreateTool): it's drawn while it's made (DrawMaking) and
//is the scene's at the end, selected, as one step (KeepMaking).
//At the left, if it's shown, is the Scene Explorer (CSculptExplorer), a tree of the scene's objects, over a list of its
//materials (CSculptMaterialList).  The material in the node editor (GetMaterial) is the current object's, or the one chosen
//in that list (ChooseMaterial), whichever was last.  A material is made, copied, renamed, deleted, and given to objects or
//taken off them, by AddMaterial and those after it, each a step.
//
//A compound (CSculptCompoundBase) is made of what's selected (MakeCompound), or an object is added to one (AddOperand).  Its operands
//aren't the scene's objects: they're selected, placed, named, hidden, deleted and cloned as those are, but have no material, no
//modifiers and no children.  What's done to them is in SculptPageOperands.cpp.
//
//SetCurrent selects one object and is no step.  With none current the Modify tab and the node editor are empty,
//and with one that has no material the node editor is (GetCurrentObject and GetCurrentMaterial are NULL).  A scene may
//have no object at all.  A primitive's setting changed gives its CSculptObject another base, a change in the Modify tab puts the
//stack's new values in it, and the node editor changes its material's graph.  The other objects, which only the editing functions
//make (AddObject, PlaceObject, SetObjectFlags, Link, RemoveObject), are drawn where they are placed.
//The scene is seen in four views (CSceneViews), as Max's, which the scene keeps (KeepViews, ShowViews).  GetView is the active one, and
//the view's commands act on that.  A tool works in whichever is pressed in, which is made active first.
//SetShow says what of the materials is shown, their bake or one of their channels, in all of them, as every object is made again for it;
//whether a view is a wireframe, unlit or has edges is its own (CSceneCanvasDraw::SetShading).  An object's edges are its colour, or
//white while it's selected, as Max's.
//PickObject is the object drawn at a point of the view, or with bSelectable the nearest there that may be selected.  What the
//left button does in the view is a tool's (SetTool): selecting (SelectAt, SelectInside), unless another is chosen.  NewScene makes an empty scene, as
//Sculpt starts.  Save sets the panel's settings and the views in the scene and writes it, and Open reads a
//Sculpt file's in its place: what's read takes the place of the object of its name, the page's and the root's pointers
//with it.  Open reads scenes alone: ImportMaterial adds a material's file's
//material to the scene's, as a step undone, and ExportMaterial writes the one shown alone, as another program reads it
//(ProceduralLib's ReadSolidMaterial).  Export writes what the objects are made into, for a game, once it's all made.  Opening a file, and New, start the history again: as Max's Reset, they aren't
//undone.  IsChanged says whether there's unsaved work: the history isn't at the step the scene was saved, opened or
//made new at, or the panel's settings aren't the scene's.
//Design page: Docs/sculpt/design.md
//The Modify tab's rows, from its top.  Those between the name and the stack are there only for an object that has them.
enum ESculptModifyRow
{
	SMR_Name,
	SMR_NameGap,
	SMR_Unique,
	SMR_Operand,
	SMR_Slots,
	SMR_Surroundings,
	SMR_Presets,
	SMR_Scatter,
	SMR_Tile,
	SMR_Stack,
};


//How one of the page's commands is given.
enum ESculptCommand
{
	SCC_Plain,			//Wherever the focus is, at once.
	SCC_Posted,			//The same, once what gave it is done with, as it shows a dialog or changes the menu's own.
	SCC_View,			//At once, its keys where a view has the focus.
	SCC_PostedInView,
};


class CSculptPage;


//One of the page's commands (CSculptPage::AddCommands).
struct SSculptCommand
{
	ESculptCommand	eKind;
	const char*		szName;
	const char*		szText;
	const char*		szKeys;  //NULL for none, as the next two.
	void			(CSculptPage::*fRun)(void);
	bool			(CSculptPage::*fIsEnabled)(void);
	bool			(CSculptPage::*fIsChecked)(void);
	ESculptIcon		eIcon;  //SIC_Count for none.
};


class CSculptPage : public CGridContainer
{
CONSTRUCTABLE(CSculptPage);
DESTRUCTABLE(CSculptPage);
protected:
	Ptr<CSculptStatusBar>		mpStatusBar;  //At the bottom.
	Ptr<CSceneViews>			mpViews;
	Ptr<CSculptLayout>			mpLayout;  //Where the views and the panels about them are.
	Ptr<CNodeEditor>			mpEditor;
	Ptr<CSculptNodes>			mpNodes;  //The material's graph, in mpEditor.
	Ptr<CSculptExplorer>		mpExplorer;
	Ptr<CSculptMaterialList>	mpMaterialList;
	Ptr<CSculptCreatePanel>		mpCreate;  //The Create tab,
	Ptr<CSculptNameRow>			mpNameRow;  //the current object's name and colour, over the stack in the Modify tab,
	Ptr<CSculptPanel>			mpPanel;  //the Settings tab,
	Ptr<CModifierStackPanel>	mpModifiers;  //the Modify tab's stack,
	Ptr<CScrollPane>			mpCreatePane;  //the Create tab, mpCreate in it,
	Ptr<CGridContainer>			mpModify;  //the Modify tab,
	Ptr<CGridContainer>			mpHierarchy;  //the Hierarchy tab,
	Ptr<CTabbedContainer>		mpTabs;  //and the tabs they're in.
	Ptr<CSculptBuilder>			mpBuilder;  //SupportLib's scene, what the view draws, kept in step with mpScene.
	Ptr<CSculptQueue>			mpQueue;  //What makes the bakes: one of the page's own, not started, until SetQueue.
	Weak<CCommandSet>			mwCommands;  //The set AddCommands put the page's commands in, whose keys the help says.
	Ptr<CSculptHistory>			mpHistory;  //The scene's undo history.
	Ptr<CInputAction>			mpEditorUndo;  //The node editor's undo and redo commands, which are the page's.
	Ptr<CInputAction>			mpEditorRedo;
	Ptr<CSculptScene>			mpScene;  //What Save writes, persistent and held by the root too.
	Ptr<CSculptSelection>		mpSelection;  //Never NULL, and never changed: another takes its place (ApplySelection).
	Ptr<CSculptInstance>		mpCurrent;  //The scene's object the Modify tab and the node editor show, the one selected last; NULL for none.
	Ptr<CSculptMaterial>		mpMaterial;  //The scene's material the node editor shows; NULL for none.
	bool						mbMaterialChosen;  //In the list, since an object was last selected.
	int32						miSlot;  //The material slot chosen, of objects that have it: another's is its first (GetSlotOf).
	Ptr<CSculptInstance>		mpMade;  //What Create made last, while it's current: the Create tab's settings are its.  NULL for none.
	CArray<CSculptBuilt>		mapModified;  //What the selected objects are of, each once, the current one's first: whose stacks the Modify tab shows.
	bool						mbLocked;  //The selection lock: a click or a rectangle selects nothing else.
	ESculptShow					meShow;  //What of the materials is shown, in every view (SetShow).
	Ptr<CSculptTool>			mpTool;  //What the left button does in the view: never NULL.
	CChars						mszNotice;  //What the line of help says before anything else, empty for nothing (ShowNotice).
	const char*					mszPrompt;  //What the line of help says of it: CSculptTool::GetPrompt's, NULL before there's one.
	Ptr<CSculptClones>			mpClones;  //What's being cloned, until its dialog is answered; NULL for nothing.
	bool						mbCloneInstances;  //What that dialog was answered last.
	SDialogLook*				mpsLook;  //Not held: whoever made the page keeps it.
	ESculptAxes					meAxes;  //What the transform tools and the status bar's numbers go along,
	ESculptCentre				meCentreOfOne;  //and what one object is turned and scaled about,
	ESculptCentre				meCentreOfSeveral;  //and several, each as it was chosen while there were that many.
	bool						mbPivotOnly;  //They move and turn the pivots, not the objects.
	Ptr<CButton>				mpPivotOnly;  //In the Hierarchy tab.
	Ptr<CButton>				mpResetPivot;
	Ptr<CButton>				mpResetXForm;
	Ptr<CGridContainer>			mpUniqueRow;  //In the Modify tab while a selected object is an instance:
	Ptr<CButton>				mpUnique;  //Make Unique.
	Ptr<CSculptOperandForm>		mpOperandForm;  //In the Modify tab while the current object is a compound or an operand.
	Ptr<CSculptSlotList>		mpSlots;  //In the Modify tab while the current object has several material slots.
	Ptr<CSculptSurroundingsForm>	mpSurroundings;  //In the Modify tab while the current object grows by what's about it,
	Ptr<CSculptScatterForm>		mpScatterForm;  //and while it's a scatter,
	Ptr<CSculptTileForm>		mpTileForm;  //and a tile with a material.
	Ptr<CSculptMaterialForm>	mpMaterialForm;  //The Material tab.
	Ptr<CSculptPresetForm>		mpPresets;  //In the Modify tab while the current object's generator has presets.
	Ptr<CRenderLines>			mpBrackets;  //Round what's selected,
	Ptr<CRenderLines>			mpToolLines;  //and what the tool draws, over everything: both made before each frame.
	bool						mbShowing;  //The Modify tab is being given the selected objects' editors, which it takes for a change.
	bool						mbApplying;  //An undo or a redo is going on: what it changes is asked for, and the Modify tab told, once at its end.
	bool						mbStacksApplied;  //It changed a stack the Modify tab shows,
	bool						mbBuiltApplied;  //and some CSculptBuilt (mbApplied).
	bool						mbCoarse;  //The last bakes asked for are at the coarse density, and the whole ones are posted.
	STurntable					msPrioritised;  //The view the waiting jobs' priorities were found for.
	size						muiMakingShown;  //How many CSculptObjects the status said were still to make.
	Ptr<CSculptExport>			mpExport;  //What's to be exported once everything is made; NULL for nothing.
	bool						mbExportWritten;  //The last export was.
	CComponentEvent<CSculptPage>	mcExported;
	float32						mfTexelsPerUnit;  //A new material's density: SCULPT_TEXELS_PER_UNIT, less in tests of many objects.

public:
	void						Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, bool bVulkan = true, Ptr<CFont> pTurnedFont = NULL);
	void						Class(void) override;
	void						Free(void) override;

	Ptr<CSceneView>				GetView(void);  //The active one.
	Ptr<CSceneViews>			GetViews(void) const;
	Ptr<CSculptNodes>			GetNodes(void) const;
	Ptr<CSculptPanel>			GetPanel(void) const;
	Ptr<CSculptCreatePanel>		GetCreatePanel(void) const;
	Ptr<CSculptNameRow>			GetNameRow(void) const;
	Ptr<CSculptExplorer>		GetExplorer(void) const;
	Ptr<CSculptMaterialList>	GetMaterialList(void) const;
	Ptr<CSculptLayout>			GetLayout(void) const;
	ESculptShow					GetShow(void) const;
	void						SetShow(ESculptShow eShow);
	void						AddShows(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands);
	Ptr<CModifierStackPanel>	GetModifierPanel(void) const;
	Ptr<CTabbedContainer>		GetTabs(void) const;
	Ptr<CSculptStatusBar>		GetStatusBar(void) const;
	Ptr<CButton>				GetPivotOnlyButton(void) const;
	Ptr<CButton>				GetResetPivotButton(void) const;
	Ptr<CButton>				GetResetXFormButton(void) const;
	Ptr<CButton>				GetMakeUniqueButton(void) const;
	bool						IsMakeUniqueShown(void);
	Ptr<CMeshEditor>			GetMeshEditor(void);  //The current object's, the builder's; NULL for none.
	Ptr<CSculptScene>			GetScene(void) const;
	Ptr<CSculptInstance>		GetCurrent(void) const;
	Ptr<CSculptObject>			GetCurrentObject(void);
	Ptr<CSculptMaterial>		GetCurrentMaterial(void);
	Ptr<CSculptMaterial>		GetMaterial(void) const;
	int32						GetSlotOf(Ptr<CSculptObject> pObject);
	void						ChooseSlot(int32 iSlot);
	Ptr<CSculptSlotList>		GetSlotList(void) const;
	void						SetCurrent(Ptr<CSculptInstance> pObject);
	Ptr<CSculptSelection>		GetSelection(void) const;
	bool						Select(Ptr<CSculptSelection> pSelection);
	bool						IsSelectable(Ptr<CSculptInstance> pObject);
	void						SelectAll(void);
	void						SelectNone(void);
	void						SelectInvert(void);
	void						SelectAt(int32 x, int32 y, bool bAdd, bool bRemove);
	void						SelectInside(SInt32Vec2* psFrom, SInt32Vec2* psTo, bool bAdd, bool bRemove);
	void						SetSelectionLocked(bool bLocked);
	bool						IsSelectionLocked(void);
	void						LockCommand(void);
	void						IsolateCommand(void);
	bool						IsIsolated(void);
	bool						GetFocus(SFloat32Vec3* psCentre, float32* pfRadius);
	void						SetTool(Ptr<CSculptTool> pTool);
	Ptr<CSculptTool>			GetTool(void) const;
	void						SelectCommand(void);
	void						MoveCommand(void);
	void						RotateCommand(void);
	void						ScaleCommand(void);
	bool						IsSelecting(void);
	bool						IsMoving(void);
	bool						IsRotating(void);
	bool						IsScaling(void);

	void						SetTransformAxes(ESculptAxes eAxes);
	ESculptAxes					GetTransformAxes(void) const;
	void						SetTransformCentre(ESculptCentre eCentre);  //For as many objects as are selected: one, or several.
	ESculptCentre				GetTransformCentre(void);
	void						SetPivotOnly(bool bPivotOnly);
	bool						IsPivotOnly(void) const;
	void						ResetPivot(void);
	bool						ResetXForm(void);
	void						ResetXFormCommand(void);
	bool						Mirror(SSculptMirrorOptions* psOptions);  //These three are false if nothing came of it.
	void						MirrorCommand(void);
	bool						Array(SSculptArrayOptions* psOptions);
	void						ArrayCommand(void);
	bool						Align(Ptr<CSculptInstance> pTarget, SSculptAlignOptions* psOptions);
	void						AlignCommand(void);
	bool						CanAlignWith(Ptr<CSculptInstance> pTarget);
	void						AskToAlign(Ptr<CSculptInstance> pTarget);
	bool						IsAligning(void);
	bool						GetGizmo(ETransformGizmo eKind, STransformGizmo* psGizmo);
	Ptr<CSculptTransform>		MakeTransform(void);
	bool						KeepTransform(Ptr<CSculptTransform> pTransform, const char* szName, bool bSetting = false);
	bool						GetTransformNumbers(SFloat32Vec3* psNumbers);
	void						SetTransformNumber(int32 iAxis, float32 fNumber);
	bool						AreNumbersFurther(void);
	Ptr<CSculptBuilder>			GetBuilder(void) const;
	void						SetTexelsPerUnit(float32 fTexelsPerUnit);
	Ptr<CMeshBake>				GetBake(void);  //The current object's stack's, which has its last bake's settings; NULL for none.
	void						SetJobs(CJobs* pcJobs);  //Threads to bake rows on (CMeshBake::SetJobs), the queue's.  They outlive the page.
	void						SetQueue(Ptr<CSculptQueue> pQueue);  //What makes the bakes, a thread's, in place of the page's own.
	Ptr<CSculptQueue>			GetQueue(void) const;
	bool						IsBaking(void);  //The queue has jobs of the page's still to make, or the page to show.
	void						ShowBaked(void);
	void						MakeStatus(CChars* pszName, bool bNothing);
	Ptr<CShape>					GetShape(void);
	Ptr<CSculptPrimitiveBase>	GetPrimitiveBase(void);
	Ptr<CSculptBase>			GetMadeBase(void);
	void						PanelChanged(void);
	void						ViewChanged(void);
	void						PaneShown(void);
	void						ViewActivated(void);
	void						ModifiersChanged(void);
	void						SetMaterial(Ptr<CSolidTexture> pSurface, float32 fDisplacement = 0.0f);
	void						WeatherMaterial(void);
	void						NewScene(void);
	bool						Save(const char* szFilename);
	bool						Open(const char* szFilename, ESculptOpen* peResult = NULL);
	bool						ImportMaterial(const char* szFilename, bool* pbOld = NULL);
	bool						ExportMaterial(const char* szFilename);
	bool						Export(const char* szFilename, bool bSelected, ESculptShow eShow);
	bool						CanExport(bool bSelected);
	bool						ExportMaps(const char* szFilename, SSculptMapsOptions* psOptions);
	bool						CanExportMaps(void);
	bool						IsExporting(void) const;
	void						CancelExport(void);
	void						FinishExport(void);
	bool						WasExportWritten(void) const;
	CComponentEvent<CSculptPage>*	GetExportEvent(void);  //An export was written, or couldn't be: WasExportWritten.
	bool						IsChanged(void);
	bool						WriteCopy(const char* szFilename);
	void						GetShown(SSculptShown* psDest);
	bool						IsToolPartWay(void);
	void						SetGridSpacing(float32 fSpacing);
	void						ShowNotice(const char* szNotice);
	void						MaterialChanged(void);
	bool						IsCoarse(void) const;
	void						BakeFine(void);

	Ptr<CSculptMaterial>		AddMaterial(const char* szName, Ptr<CSculptGraph> pGraph, const char* szStep = "New Material");
	Ptr<CSculptMaterial>		NewMaterial(size uiStarting);
	Ptr<CSculptMaterial>		CopyMaterial(Ptr<CSculptMaterial> pMaterial);
	void						RenameMaterial(Ptr<CSculptMaterial> pMaterial, const char* szName);
	bool						DeleteMaterial(Ptr<CSculptMaterial> pMaterial);
	bool						AssignMaterial(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptSelection> pObjects);
	void						ChooseMaterial(Ptr<CSculptMaterial> pMaterial);
	void						CopyMaterialCommand(void);
	void						DeleteMaterialCommand(void);
	void						AssignMaterialCommand(void);
	bool						Collapse(bool bAll);
	void						CollapseToCommand(void);
	void						CollapseAllCommand(void);
	void						TakeMaterialOffCommand(void);

	Ptr<CSculptInstance>		AddObject(const char* szName, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent);
	void						PlaceObject(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale);
	void						SetObjectFlags(Ptr<CSculptInstance> pObject, bool bHidden, bool bFrozen, bool bCastShadows, bool bReceiveShadows);
	bool						SetProperties(Ptr<CSculptSelection> pObjects, Ptr<CSculptProperties> pShown, Ptr<CSculptProperties> pChosen);
	void						PropertiesCommand(void);
	void						Rename(Ptr<CSculptInstance> pObject, const char* szName);
	void						SetSelectedColour(ARGB32 uiColour);
	bool						SetObjectsFlag(Ptr<CSculptSelection> pObjects, ESculptObjectFlag eFlag, bool bSet);
	bool						Link(Ptr<CSculptSelection> pChildren, Ptr<CSculptInstance> pParent);
	bool						Link(Ptr<CSculptInstance> pChild, Ptr<CSculptInstance> pParent);
	void						UnlinkCommand(void);

	void						CloneCommand(void);
	Ptr<CSculptTransform>		BeginClones(void);
	bool						IsCloning(void);
	void						ClonesDragged(SSculptTransformAmount* psAmount);
	bool						DropClones(void);
	void						AskForClones(void);
	void						KeepClones(SSculptCloneOptions* psOptions);
	bool						MakeUnique(Ptr<CSculptSelection> pObjects);
	void						MakeUniqueCommand(void);

	const char*					MakeCompound(void);  //These two return why they can't, NULL if they did.
	const char*					AddOperand(Ptr<CSculptInstance> pCompound, Ptr<CSculptInstance> pObject, ESculptOperation eOperation = SOO_Union);
	Ptr<CSculptInstance>		AddHalfSpace(Ptr<CSculptInstance> pCompound);
	bool						ExtractOperands(Ptr<CSculptSelection> pObjects);
	void						ExtractCommand(void);
	void						CompoundCommand(void);
	void						Pick(ESculptPick ePick);
	bool						IsPicking(ESculptPick ePick);
	void						PickAt(ESculptPick ePick, int32 x, int32 y);
	Ptr<CSculptOperandForm>		GetOperandForm(void) const;
	const char*					AddSurrounding(Ptr<CSculptInstance> pPlant, Ptr<CSculptInstance> pObject);  //Why it can't, NULL if it did.
	bool						RemoveSurrounding(Ptr<CSculptInstance> pPlant, size uiIndex);
	Ptr<CSculptSurroundingsForm>	GetSurroundingsForm(void) const;
	const char*					MakeScatter(Ptr<CSculptInstance> pSurface);  //These three return why they can't, NULL if they did.
	const char*					SetSurface(Ptr<CSculptInstance> pScatter, Ptr<CSculptInstance> pSurface);
	const char*					AddCopied(Ptr<CSculptInstance> pScatter, Ptr<CSculptInstance> pObject);
	bool						RemoveCopied(Ptr<CSculptInstance> pScatter, size uiIndex);
	void						ScatterCommand(void);
	Ptr<CSculptScatterForm>		GetScatterForm(void) const;
	Ptr<CSculptTileForm>		GetTileForm(void) const;
	Ptr<CSculptMaterialForm>	GetMaterialForm(void) const;
	void						UsePreset(CArray<CSculptObject>* papObjects, int32 iKind, int32 iPreset);
	void						PresetChosen(CSculptPresetForm* pcForm);
	Ptr<CSculptPresetForm>		GetPresetForm(void) const;
	bool						SetOperation(Ptr<CSculptInstance> pOperand, ESculptOperation eOperation, float32 fBlend);
	bool						MoveOperand(Ptr<CSculptInstance> pOperand, size uiTo);
	Ptr<CSculptInstance>		FindCompound(Ptr<CSculptInstance> pObject);
	Ptr<CSculptInstance>		FindOperandAt(Ptr<CSculptInstance> pObject, int32 x, int32 y);
	bool						IsSelectedIn(Ptr<CSculptInstance> pObject);
	const char*					WhyNotOperand(Ptr<CSculptInstance> pObject, Ptr<CSculptInstance> pCompound);

	bool						RemoveObject(Ptr<CSculptInstance> pObject);
	bool						RemoveObjects(Ptr<CSculptSelection> pObjects);
	void						DeleteCommand(void);
	Ptr<CSculptInstance>		PickObject(int32 x, int32 y, bool bSelectable = false);
	bool						FindSurface(int32 x, int32 y, SFloat32Vec3* psPoint, SFloat32Vec3* psNormal);
	void						PlaceObjects(Ptr<CSculptPlaceEdit> pEdit, const char* szName);
	void						NodesEdited(void);
	void						OutputSet(void);
	Ptr<CSculptHistory>			GetHistory(void) const;
	void						Do(Ptr<CSculptStep> pStep);
	void						DoEdit(const char* szName, Ptr<CSculptEdit> pEdit, bool bSetting = false);
	void						SetBase(Ptr<CSculptInstance> pObject, Ptr<CSculptBase> pBase, const char* szStep, bool bSetting = false);
	bool						Undo(bool bStep = false);
	bool						Redo(bool bStep = false);
	void						UndoCommand(void);
	void						RedoCommand(void);
	void						UndoStepCommand(void);
	void						RedoStepCommand(void);
	bool						CanUndo(void);
	bool						CanRedo(void);
	bool						CanUndoStep(void);
	bool						CanRedoStep(void);

	void						ApplySelection(Ptr<CSculptSelection> pSelection);

	void						ApplyGraph(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pGraph);
	void						ApplyModifiers(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pModifiers);
	void						ApplyBase(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pBase);
	void						ApplyPlace(Ptr<CSculptInstance> pObject, SSculptPlace* psPlace);
	void						ApplyPlaces(CArray<CSculptInstance>* papObjects, CArraySculptPlaces* pasPlaces);
	void						ApplyProperties(Ptr<CSculptInstance> pObject, Ptr<CSculptProperties> pProperties);
	void						ApplyMaterial(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptMaterialProperties> pProperties);
	void						ApplyMaterialAdd(Ptr<CSculptMaterial> pMaterial, size uiIndex);
	void						ApplyMaterialRemove(Ptr<CSculptMaterial> pMaterial);
	void						ApplyAssign(Ptr<CSculptObject> pObject, int32 iSlot, Ptr<CSculptMaterial> pMaterial);
	void						ApplyObjects(CArray<CSculptInstance>* papInstances, CArray<CSculptObject>* papObjects);
	void						ApplyAdd(Ptr<CSculptInstance> pObject, size uiIndex);
	void						ApplyRemove(Ptr<CSculptInstance> pObject);

	Ptr<CSculptInstance>		DrawMaking(Ptr<CSculptBase> pBase, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation);
	void						DropMaking(Ptr<CSculptInstance> pObject);
	void						DrawObject(Ptr<CSculptInstance> pObject, Ptr<CSculptObject> pLike = Ptr<CSculptObject>());
	void						KeepMaking(Ptr<CSculptInstance> pObject, Ptr<CSculptInstance> pCompound = Ptr<CSculptInstance>());

	void						LeftButton(CSceneView* pcView);
	void						RightClicked(CSceneView* pcView);
	bool						EndTool(void);
	void						MakeLines(CSceneCanvasDraw* pcDraw);
	void						GiveMeshes(void);
	void						HideCommand(void);
	void						UnhideAllCommand(void);
	void						FreezeCommand(void);
	void						UnfreezeAllCommand(void);
	void						ShowCommand(CCommand* pcCommand);
	template<ESculptShow SHOW>
	bool						IsShow(void) { return meShow == SHOW; }
	void						CreateClicked(CSculptCreatePanel* pcPanel);
	void						CreateSettingChanged(CSculptCreatePanel* pcPanel);
	void						CreatePresetChosen(CSculptCreatePanel* pcPanel);
	void						CreateTyped(CSculptCreatePanel* pcPanel);
	void						NameEdited(CSculptNameRow* pcRow);
	void						ColourEdited(CSculptNameRow* pcRow);
	void						TabChosen(void);
	void						PivotOnlyClicked(void);
	void						ResetXFormClicked(void);
	void						AddCommands(Ptr<CCommandSet> pCommands);
	void						KeysChanged(void);
	const char*					GetHelp(void);
	void						ShowPrompt(void);

	bool						HasObjects(void);
	bool						HasSelection(void);
	bool						HasLinked(void);
	bool						HasInstances(void);
	bool						HasOperand(void);
	bool						HasHidden(void);
	bool						HasFrozen(void);
	bool						CanIsolate(void);
	bool						HasMaterial(void);
	bool						CanAssignMaterial(void);
	bool						CanTakeMaterialOff(void);

protected:
	virtual bool				AskCloneOptions(SSculptCloneOptions* psOptions, bool bCopies, bool bName);
	virtual ESculptAssign		AskInstances(const char* szTitle, const char* szMessage);
	bool						ChooseInstances(Ptr<CSculptSelection> pObjects, CArray<CSculptObject>* papObjects, CArray<CSculptObject>* papGiven, Ptr<CSculptObjectsEdit> pCopies, const char* szTitle, const char* szMessage);
	virtual bool				AskResetCopies(void);
	virtual bool				AskMirrorOptions(SSculptMirrorOptions* psOptions);
	virtual bool				AskArrayOptions(SSculptArrayOptions* psOptions);
	virtual bool				AskAlignOptions(SSculptAlignOptions* psOptions);
	virtual bool				AskProperties(Ptr<CSculptProperties> pProperties, bool bOne);
	Ptr<CSculptClones>			BeginTool(SSculptTransformBy* psBy, bool* pbCanInstance);
	static bool					CanInstance(Ptr<CSculptSelection> pObjects);
	void						AddCloneSet(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pOf, Ptr<CSculptSelection> pSet, const char* szName, int32 iTimes, Ptr<CSculptSelection> pAfter);
	void						AddedClones(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pAfter);
	bool						CanResetXForm(void);
	void						FindXForms(CArray<CSculptInstance>* papObjects, CArray<CMeshModifier>* papXForms, Ptr<CSculptPlaceEdit> pEdit);
	void						ResetPlace(Ptr<CSculptInstance> pObject, CMeshXForm* pcXForm);
	int32						NumToCollapse(size uiModified, bool bAll);
	bool						CanCollapse(bool bAll);
	bool						CanCollapseTo(void);
	bool						CanCollapseAll(void);
	void						CountUses(CHashMapSculptUses* pcUses);
	size						FindMaterial(Ptr<CSculptMaterial> pMaterial);
	void						ShowMaterial(Ptr<CSculptMaterial> pMaterial);
	void						SelectAllBut(Ptr<CSculptSelection> pBut);
	void						MakeClones(void);
	bool						HasFlag(ESculptObjectFlag eFlag);
	void						ShowModifyRow(Ptr<CComponent> pRow, ESculptModifyRow eRow, bool bShown);
	void						ShowModifyRows(void);
	void						MakeViews(bool bVulkan);
	void						MakeNodeEditor(void);
	void						MakeCreateTab(void);
	void						MakeModifyTab(void);
	void						MakeHierarchyTab(void);
	Ptr<CButton>				MakeButton(const char* szCaption, void (CSculptPage::*fClicked)(void));
	void						ShowUnique(void);
	void						ShowOperandForm(void);
	void						ShowSlots(void);
	void						ShowSurroundings(void);
	void						ShowScatter(void);
	void						ShowTile(void);
	const char*					WhyNotScattered(Ptr<CSculptInstance> pObject);
	void						ShowPresets(void);
	Ptr<CSculptMaterial>		MakeMaterial(const char* szName, Ptr<CSculptGraph> pGraph);
	void						AddPresetMaterials(Ptr<CSculptStep> pStep, CArray<CSculptObject>* papObjects, CMeshGenerator* pcGenerator, int32 iPreset);
	void						GiveCreatePreset(Ptr<CSculptStep> pStep, Ptr<CSculptInstance> pObject);
	void						AddCommand(Ptr<CCommandSet> pCommands, const SSculptCommand* psCommand);
	Ptr<CImageCel>				MakeIcon(ESculptIcon eIcon);
	void						MakeDrawnScene(void);
	void						DescribeTransform(SSculptTransformBy* psBy);
	bool						IsTransforming(ETransformGizmo eKind);
	void						ShowScene(bool bView);
	void						ShowViews(bool bPlace);
	void						KeepViews(void);
	void						AddShowCommands(Ptr<CCommandSet> pCommands);
	void						AddViewMenus(Ptr<CCommandSet> pCommands);
	static uint32				EdgeColour(CInstanceMesh* pcInstanceMesh, void* pvPage);
	void						TellHover(void);
	void						ShowCurrent(Ptr<CSculptInstance> pObject);
	void						EndUnusableTool(void);
	void						ShowNames(void);
	void						ShowMade(void);
	void						ClearFlag(ESculptObjectFlag eFlag);
	void						ShowSelection(void);
	void						AddToCompound(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects, Ptr<CSculptInstance> pCompound);
	void						AddBase(Ptr<CSculptStep> pStep, Ptr<CSculptInstance> pCompound, Ptr<CSculptCompoundBase> pBase);
	size						AddWithoutOperands(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects);
	const char*					WhyNotSurrounding(Ptr<CSculptInstance> pPlant, Ptr<CSculptInstance> pObject);
	void						AddWithoutSurroundings(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects);
	void						AskForMoved(void);
	void						KeepOperand(Ptr<CSculptInstance> pCompound, Ptr<CSculptInstance> pOperand, ESculptOperation eOperation);
	Ptr<CSculptSelection>		WithoutInner(Ptr<CSculptSelection> pObjects);
	void						AddOperandClones(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pOf, Ptr<CSculptSelection> pClones, int32 iTimes);
	void						NameOperands(Ptr<CSculptInstance> pCompound);
	void						AddDeselect(Ptr<CSculptStep> pStep, Ptr<CSculptSelection> pObjects);
	void						KeepSettings(void);
	void						ShowStacks(void);
	void						AddModified(Ptr<CSculptInstance> pObject);
	void						RebakeBuilt(Ptr<CSculptBuilt> pBuilt);
	void						ShowStacksApplied(void);
	bool						Applied(bool bDone);
	bool						BeginApplying(void);
	void						EndApplying(bool bWas);
	void						KeepBaseSettings(void);
	size						FindObject(Ptr<CSculptInstance> pObject);
	Ptr<CSculptInstance>		NewInstance(Ptr<CSculptBase> pBase, Ptr<CSculptMaterial> pMaterial, Ptr<CSculptInstance> pParent);
	void						KeepGraph(void);
	void						Rebake(bool bCoarse, ESculptRebake eWhich, Ptr<CSculptBuilt> pOnly = Ptr<CSculptBuilt>());
	bool						IsRebaked(Ptr<CSculptBuilt> pBuilt, ESculptRebake eWhich, Ptr<CSculptBuilt> pOnly);
	void						AskFor(Ptr<CSculptBuilt> pBuilt, bool bCoarse, bool bUnchanged, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy);
	Ptr<CSculptGraph>			GetGraph(Ptr<CSculptMaterial> pMaterial);
	Ptr<CSolidTexture>			GetJobSurface(Ptr<CSculptGraph> pGraph, Ptr<CShape> pInside, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy);
	void						KeepOperandShape(Ptr<CSculptBuilt> pBuilt, bool bCurrent);
	Ptr<CSolidTexture>			MakeRepeat(Ptr<CSculptBase> pBase, Ptr<CSolidTexture> pSurface);
	void						FindBounds(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CShape> pShape);
	void						DescribeSlots(Ptr<CSculptJob> pJob, Ptr<CSculptObject> pObject, int32 iNumSlots, Ptr<CShape> pInside, Ptr<CSculptGraph>& pCopied, Ptr<CSculptGraph>& pCopy);
	void						RebakeMaterial(Ptr<CSculptMaterial> pMaterial);
	Ptr<CSculptJob>				DescribeBake(Ptr<CShape> pShape, Ptr<CSculptMaterial> pMaterial, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor, bool bCoarse);
	void						ShowDisplaced(void);
	Ptr<CShape>					DisplaceShape(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor);
	ESculptShow					GetBakedShow(void);
	Ptr<CSolidTexture>			GetShown(Ptr<CSolidTexture> pSurface);
	bool						EndExport(void);
	void						StartExport(Ptr<CSculptExport> pExport);
	void						ShowStatus(bool bNothing);
	void						ShowShapeInStack(Ptr<CShape> pShape);
	int32						GetPriority(Ptr<CSculptBuilt> pBuilt);
	void						FindInView(void);
	void						Prioritise(bool bShown = false);
	void						PrioritiseJob(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	void						ShowModifiers(Ptr<CSculptBuilt> pBuilt);
};


#endif // __SCULPT_PAGE_H__

