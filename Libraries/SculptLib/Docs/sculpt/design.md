# Sculpt Design

Sculpt is one page ([`CSculptPage`]) in a window with a menu bar and a [toolbar](#toolbar) ([`CSculptApp`]). The page
shows a material, a graph of ProceduralLib's solid textures, three ways at once: baked onto a shape in a 3D view, as
nodes in a node editor, and through tabs: the modifier stack of what's looked at, and a panel of what isn't the
material's. A change in any of them bakes the material again.

Sculpt is a program of its own, in its own repository, HCP65-Sculpt, with WindowInputTester as its inspiration: its
isosurface page was a tab there.  The view both draw with is SceneViewLib's, its turntable a plain struct so it is
tested without a window.  Two repositories can't share a source file, so what both want is in CommonLibraries, and
the rest (the app's start, about 500 lines) is written again.

## Page

The four views are in the middle, with panels docked about them ([Panels](#panels)). At the bottom is the [status
bar](#status-bar). The command panel has five tabs, as 3ds Max's does:

- Create ([`CSculptCreatePanel`], shown first): what can be made with the mouse ([Creating](#creating)).
- Modify ([`CSculptModifyPanel`]): the current object's name and colour ([`CSculptNameRow`]) and its modifier stack
  ([`CModifierStackPanel`]).
- Hierarchy ([`CSculptHierarchyPanel`]): moving the pivots ([Pivots](#pivots)).
- Material: the current object's material as rollouts ([Material tab](#material-tab)).
- Settings ([`CSculptSettingsPanel`]): how materials are baked, and how fast walking looks about.

The tab shown isn't kept in the file.

The page holds what is shown and the scene, and what a step of the history changes goes through its Apply functions. The
rest of the work is other classes':

| Class | Has |
|---|---|
| [`CSculptBaker`] | the queue, and what is asked of it and when ([Baking](#baking)) |
| [`CSculptBuilder`] | the drawn scene ([Drawn scene](#drawn-scene)) |
| [`CSculptHistory`] | the steps, undone and redone ([Undo](#undo)) |
| [`CSculptClones`] | the clones being made, until they are kept ([Clones and instances](#clones-and-instances)) |
| [`CSculptTransform`] | the objects being moved, turned or scaled ([Moving, rotating and scaling](#moving-rotating-and-scaling)) |
| [`CSculptExport`] | the export that waits for everything to be made ([Export](#export)) |

The page and the builder are each one class in several source files, one for each subject.

### Panels

The panels are WindowLib's docking panes ([Docking](../libraries/windowlib/docking.md)), which [`CSculptLayout`] adds:

| Panel | Where it starts |
|---|---|
| [Scene Explorer](#scene-explorer) | at the left, 320 pixels wide ([`SCULPT_EXPLORER_WIDTH`]) |
| [Materials](#materials) | under the Scene Explorer, 230 high ([`SCULPT_MATERIALS_HEIGHT`]) |
| Command Panel | at the right, 350 wide ([`SCULPT_PANEL_WIDTH`]), so that the five titles fit |
| Node Editor | under the views and as wide as them, 300 high ([`SCULPT_NODES_HEIGHT`]) |

- Each can be dragged elsewhere, made a tab of another, floated in a window of its own, hidden at the window's edge or
  closed. The keys work in a floating one as they do in the window.
- The Views menu has each of them, ticked while it's shown, and Reset Layout, which puts them all back.
- The views stay in the middle. They're the dock area's one document, with no tab to drag them by, and can't be closed
  ([`CSculptLayout::PaneClosing`]).
- The Scene Explorer and the materials don't follow the scene while they're hidden, and catch up when they're shown,
  however that came about ([`CSculptLayout::GetShownEvent`]).
- A panel's contents are in another window once it's floated. What is made for it later has to be made in that one
  ([`CSculptNodeRows`]), and a row the page keeps while it isn't in its tab is moved there as it's put back
  ([`CSculptModifyPanel::ShowRow`]).

The layout is kept beside the settings, in Layout.xml ([`SUF_Layout`]), written as the window closes and read
as Sculpt starts; HCP65_SCULPT_LAYOUT names another.

### Modify tab

The Modify tab's stack is the current object's mesh editor's ([`CSculptPage::GetMeshEditor`]):

- Its bottom row is the base, named for its kind (Sphere, Box, Compound). It stands for the two modifiers that mesh
  the base's shape, as 3ds Max shows a base object.
- The unwrap and the bake at the top aren't listed ([`CModifierStackPanel::SetFixed`]).
- What is added from the Modifier list goes between them, and is baked onto as the shape is.

The tab shows distances as percentages of the shape's size, which is half the longest side of its bounds
([`CModifierStackPanel::SetSize`]). With "Show end result" off and a row selected, the tab shows the stack up to that
row, still unwrapped and baked, as the unwrap and the bake are always shown ([`CMeshModifierStack::SetAlwaysShown`]).

With several objects selected the tab changes them all ([`CSculptPage::ShowStacks`]):

- It shows the modifiers all of their stacks have, in the same order, as Max does, with the current object's values
  ([`CModifierStackPanel::SetEditors`]). A value changed is set in each; the others of their settings stay as they are.
- A modifier added is one of each object's own ([`CModifierStackPanel::SetInstanced`]), as each keeps its own stack.
- The base row is named for their kind if they're all of one, and says how many objects there are if not. It has
  settings if they're all primitives or generators of one kind, or all shapes.
- Objects that are instances of one CSculptObject have one stack between them.

Each change is one step, and is undone in them all. An undo or a redo asks for what it changed once, at its end
([`CSculptPage::Applied`]). With 1,000 boxes selected, showing them takes about 0.1 s, and changing a length of
them all or undoing it about half a second, their meshes included (Release x64, 2026-12-23, the machine busy).

The base row's rollout is the shape's meshing, as 3ds Max shows a base object's parameters ([`CMeshShapeEditor`]'s
parameters): the isosurface's smallest and largest cells and its centre tolerance, as percentages of the shape's
size, and its split angle. A sphere or a box alone is its own mesh and doesn't use them. The smallest cell goes down
to a hundredth of the size, where two spheres take half a second to mesh ([`MESH_SHAPE_LEAST_CELL`]); a displaced
shape takes far longer (see [Speed](#speed)). A job carries the meshing to the stack it is made with
([`CSculptJob::CopyMeshing`]), and the displacement is averaged over the smallest cell.

The faces line is off ([`CModifierStackPanel::SetCountsShown`]): it would make the stack's output on the window's
thread. A change in the tab keeps the mesh drawn until the queue's mesh is shown ([`CViewedScene::KeepMesh`]), as
the view would otherwise make the stack's output then and there, bake and all.

The command panel, the modifier stack and the view follow 3ds Max.  The node editor and what goes with it follow
Blender: the page's layout, nodes, links, unlinked inputs as fields, Shift+A, X, Shift+D, number fields, the colour
ramp, the picker, undo keys, node titles and one file.

Each view is SceneViewLib's [`CSceneView`] with 3D Studio Max's buttons and keys (SVB_Max):

- The middle button's drag pans. With Alt it turns the view about its target, and with Shift as well it turns only
  the way it first moved. With Control+Alt it zooms, up nearer.
- The wheel zooms towards the point under the pointer ([`STurntable::ZoomAbout`]).
- Z fits what is selected to the view the way it looks, or every object with nothing selected, as Max's Zoom Extents
  does ([`CSceneCanvasDraw::ZoomExtents`]). Turning is about the middle of what is selected too
  ([`CSculptPage::GetFocus`]). And
  Home puts the view back where it started.
- Each drag, run of the wheel, Z and Home can be undone with Shift+Z and redone with Shift+Y, apart from the
  material's undo ([`CSceneCanvasDraw::KeepView`]).
- Views > Switch Renderer switches between Vulkan and the rasteriser. It has no key, as R is for scaling.

The up arrow starts walking, as Max's Walkthrough does:

- W, A, S and D (or the arrows) walk level.
- Space (or Shift+up) rises, and the right button (or C, or Shift+down) falls.
- Q rolls left and E right ([`STurntable::Roll`]).
- The view takes a step every frame while a key or the right button is held.
- The left button's drag looks about from the eye ([`STurntable::Look`]), and Shift+Space looks level and unrolled.
- Z turns a slower walk on and off; ] and [ double and halve the step, and Alt+[ puts it back.
- Esc ends the walk, and the whole walk is one change for undoing.

These keys are the view's commands, read in its contexts, "3D View" and "Walking". So they reach the view while it
has the focus, or while the pointer is over it and what has the focus doesn't take typing. The right button is one
of Fall's keys while walking, so it too can be moved or taken away. The keys can be changed (see [Keys](#keys)).

Otherwise the left button is for what is being worked on, not for the view. What it does is a tool's
([`CSculptTool`]), and the page has one at a time ([`CSculptPage::SetTool`]). The view tells it of the button's press,
movement and release ([`CSceneView::GetLeftEvent`]), and it can draw lines over the scene. The line of help says what
it does. A right click drops what it's part way through ([`CSculptTool::Cancel`]). With nothing part way it ends the
tool, and the page goes back to selecting, but for the tools that stay ([`CSculptTool::Stays`]). With one of those it
opens the view's menu.

- Selecting ([`CSculptSelectTool`]) is the tool when no other is chosen ([What is selected](#what-is-selected)).
- Moving, rotating and scaling ([`CSculptTransformTool`]) are W, E and R, and Q goes back to selecting ([Moving,
  rotating and scaling](#moving-rotating-and-scaling)).
- Creating ([`CSculptCreateTool`]) is a button in the Create tab for each kind of object ([Creating](#creating)).
- Adding operands ([`CSculptPickTool`]) is a button in the Modify tab, while a compound is selected
  ([Compounds](#compounds)).

The Settings panel chooses how the materials are baked:

| Setting | Choices |
|---|---|
| Bake | the most samples each way in a texel, how strongly the height shades it, and the light's direction |
| View | the look speed: how fast the left button's drag looks about while walking, 0.1 to 4 times what orbiting turns (1 to start); it bakes nothing and isn't kept in the file |

What of the materials is shown is chosen in the Show menu, which is in Views and in the menu of each view's caption
([`CSculptPage::SetShow`]):

- the bake: the colour shaded by its height's relief;
- the colour alone, with no relief;
- the height, shine, gloss or glow, as greys;
- Lit Bumps: the colour, its height's bumps lit by the renderer;
- Normals: the height's normals as colours.

It is one choice for the four views, as every object is made again for it.

A channel is shown by baking a [`CSolidChannel`] of the material; the colour alone is the material baked with no
relief.

Lit Bumps bakes the height's tilted normals, in the mesh's space, as the material's bump image (CMeshBake's mbNormals,
which [`CSculptJob`]'s meNormals asks for), and puts no relief in the colour. The renderer lights each pixel by
them, as Blender's Material Preview does. The scene has no lights, so it is lit by the renderers' default light, over
the camera's shoulder, which moves as the view turns.

Normals bakes the same normals as the colour instead (CMeshBake's mbNormalColours): x, y and z as red, green and
blue, -1 at 0 to 1 at 255. So a sphere's top is (128, 255, 128) and its front, +z, is (128, 128, 255). Its
material is unlit (mbUnlit), so both renderers draw the colours as they are, whatever the light, as the view turns.

y is up in the materials (bricks' courses, wood's grain, moss on what faces up), in the shape and in the view, as in
scenes and games (since 2026-12-19; before then the materials were z up and the shape was stood up in the view). The
view turns about y, and the shape's front, +z, faces it at the start.

A box's top and bottom are kept off the tenths of a unit, where bricks' courses meet, as a face lying in the mortar
between two courses is all mortar.

## Graph

[`CSculptGraph`] is a material as nodes: a [`CSculptNode`] for the output (no texture; its one input is what the
material is) and one for each texture, each with where its box is in the editor. The textures are the material; the
graph is how they are looked at. ProceduralLib's [`CSolidTexture`] knows nothing of editors, so where a node is
lives in Sculpt.

A texture's inputs are found from its Class(): its texture pointers, less any SolidShow's table hides. A link from a
node to an input is that input pointing at the node's texture. An input is never NULL: with no link it points at a
flat texture of its own ([`CSolidFlat`]), which is the input's value and not a node ([`CSculptGraph::IsValue`]),
rather than a new field on every operator.  So a saved material is nothing but textures, and a program reading one
needn't know of values. When a graph is made, inputs that point at nothing, or share one flat, are each given their
own.

A node can't be linked to an input of itself or of anything it is made from, however far down, and the output feeds
nothing. Nodes not linked through to the output are kept and do nothing, as Blender's.

[`CSculptGraph::Copy`] is another graph of copied textures, linked as this one's, its nodes in the same order and
places: what undo keeps. Textures are copied by [`SolidCopy`]: the class's new texture given the old one's plain
fields, its inputs, a cavity's shape and, of a ramp, its keys.

### Cavities

A Cavity node ([`CSolidCavity`]) says how hollowed or edged a surface is, which it asks a shape. In a material it has
no shape of its own, which means the shape of whatever the material is on, so one weathered material suits every
object it's given to:

- An object is baked from a copy of its material's graph whose cavities are given its base's shape
  ([`CSculptGraph::NeedsShape`], [`CSculptGraph::GiveShape`]). The copy is that object's alone; the objects of a
  material with no such cavity share one. The base changed, the object is baked again from another copy.
- The shape is the base's as it was made, before the material displaces it and the modifiers move it.
- A base with no inside (a plane, a disc, a ring) gives none, and the cavity is a half everywhere, as on something
  flat.

An exported material's cavities have none either: a program that reads one gives them what it bakes.

## Nodes

[`CSculptNodes`] shows the graph in WindowLib's [`CNodeEditor`] and is the editor's [`CNodeEditorListener`]: a link
made, taken off or refused, and nodes moved, deleted, copied or added, are the graph's. The editor holds its boxes
and links itself, as a tree holds its rows, and knows nothing of textures.

The editor pans and has Home, but doesn't zoom: a node's settings are WindowLib components, drawn at one size, and
zoom would mean fonts at several sizes and every component's measurements scaled.  It stays so unless a material
doesn't fit.  Shift and the left button reach a component as [`CIC_StartDragSelect`], not a press, so the node editor
takes that too ([`CNodeEditor::StartDragSelect`]).

A node's rows come from its texture's Class(), so a new operator needs nothing written in Sculpt. Each field a node
can show is a [`CSculptField`] (a [`CSculptRow`], as an input's value and a ramp are), whose component is a number field for a number, three for a vector (or one colour
field for a vector the table says is a colour), a tick for a bool and a combo box for an enum
([`CSculptField::Kind`]). A setting changed is put in the texture, the texture is
told ([`CSolidTexture::Changed`], which remakes a placement's axes, a slope's direction and a ramp's key order) and
the material is baked. What Class() doesn't say is SolidShow's table ([`SolidShow.h`]), by class and
field:

| Table | Says |
|---|---|
| [`SSolidNodeShow`] | a class's title (Blender's where it has the same thing: Value, RGB, Noise Texture, Voronoi Texture, Gradient Texture, Brick Texture, Color Ramp, Mix, Hue/Saturation/Value, Separate, Combine), its kind (Input, Texture, Color, Converter, Vector) and how a new one is made |
| [`SSolidFieldShow`] | a field's label, whether it is hidden, a number's range, an enum's names, which vectors are a colour, and which inputs are a number from 0 to 1 |

An input with nothing linked shows its own value beside its socket ([`CSculptValue`]): a colour field, or for a
factor (a ramp's, a mask's, a warp's) a number from 0 to 1, which is a grey. A ramp's keys are a colour ramp bar
([`CSculptRamp`] over [`CColourRampBar`]): a stop for each key, and under the bar the chosen key's height, shine,
gloss and glow, which a colour doesn't say. Each key keeps the rest of its sample wherever its stop is dragged, and
a stop added is the ramp's whole sample there.

A linked input has no value of its own to change (Blender's way). A number or a colour to link to inputs is a node of
the Input kind, first in the Add menu as Blender's: Value, a number from 0 to 1 that is a grey raised by it as an
input's own number is ([`CSolidValue`]), and RGB, one colour ([`CSolidColour`]), its row a colour field. One feeds any
number of inputs, so one number can drive several. They aren't flat textures, which the graph takes for inputs' own
values ([`CSculptGraph::IsValue`]), so they stay nodes when the graph is copied, undone, saved and exported, and come
back as nodes from both files.

Nodes are added from an Add menu ([`CSculptNodes::MakeAddMenu`]): the menu bar's, and the editor's own at Shift+A
or the right button, under the pointer. X or Delete removes the selected nodes (never the output), each input they
fed having its own value again; Shift+D copies them. After either, the editor's boxes are made again from the graph
([`CSculptNodes::Rebuild`]), keeping where they were. Adding a node bakes nothing: the material is the same until
it is linked in. Nodes not yet placed are arranged by SupportLib's layered graph layout ([`CGraphLayout`],
[Graph Layout](../libraries/supportlib/graph-layout.md)): in columns by their longest path to the output, the output on
the right, each column ordered to cross fewer links and its nodes level with what they feed
([`CSculptNodes::Arrange`]).

The rows themselves are made by [`CSculptNodeRows`], which the boxes and the [Material tab](#material-tab) each have one
of. When a row is changed its [`CSculptNodeRows::RowChanged`] says so, and every other row of the same texture, in
either place, shows what the texture has now ([`CSculptNodeRows::ShowValues`]). The Output node's own settings are
[`CSculptOutputRows`], which each has one of too, and are the nodes' to hold.

Every socket is one colour: Blender's link carries one thing and a texture node has a socket for each, but ours
carries a whole sample (colour, height, shine, gloss, glow) and an operator reads the lot. Taking one channel out,
or putting channels from several textures together, is [`CSolidChannel`] and [`CSolidCombine`].

## Undo

The scene has one history ([`CSculptHistory`]), as Max's Edit menu undoes every kind of change. Each step holds only
what it changed, so a move of one object in a scene of a thousand holds that object's two placements. A step
([`CSculptStep`]) has a name and its edits, undone last to first and redone first to last. Edit's Undo and Redo say
the step's name, as Max's do: Undo Move, Undo Displacement.

Selecting is a step too, marked as one that only selects ([`CSculptStep::mbSelectionOnly`]), and there are two undos, as
LogiCim has:

- Undo goes back to before the last change, passing over the steps that only select, which are undone on the way. It
  has nothing to undo when only those are left. Redo goes on to the next change.
- Undo Step and Redo Step (Control+Alt+Z, Control+Alt+Shift+Z) go one step, whatever it was, so what was selected can
  be stepped back through.

A step made after an undo forgets what was undone, though it only selects. Selecting is never unsaved work
([`CSculptHistory::IsChanged`]).

An edit ([`CSculptEdit`]) is one thing changed, which it puts back and puts again through the page's Apply functions
([`CSculptPage::ApplyGraph`] and the rest). They change the database objects and what's drawn, and record nothing.
The kinds:

- a material's graph, before and after ([`CSculptGraphEdit`]): two copies of that one graph;
- a CSculptObject's stack, before and after ([`CSculptStackEdit`]): its modifiers' values ([`CSculptModifiers`]);
- a CSculptObject's base, before and after ([`CSculptBaseEdit`]);
- some objects' positions, rotations and scales, before and after, one edit for all of them ([`CSculptPlaceEdit`]);
- some objects' names, parents and flags, before and after ([`CSculptPropertiesEdit`]);
- objects linked to others, or unlinked: their placements and their parents, as each is where it was in the world
  ([`CSculptLinkEdit`]);
- which CSculptObjects some objects are of, before and after ([`CSculptObjectsEdit`]);
- a material's name, how large its image is and 2-Sided, before and after ([`CSculptMaterialEdit`]);
- an object added or removed, with where it was in the scene's list ([`CSculptObjectEdit`]);
- what was selected, before and after ([`CSculptSelectEdit`]).

A base is never changed once made, nor are the modifiers' values: a drop, a clear or a Shape makes another base, a
change in the Modify tab new values. So an edit holds them rather than copying them. The bases, their spheres and the
modifiers are database objects, persistent, as the object holding them is.

### Graph edits

The node editor ([`CSculptNodes`]) keeps no history. It says when it edited the graph, with the edit's name and
whether it was a setting's ([`CSculptNodes::GetEditEvent`]). The page then records a graph edit
([`CSculptPage::NodesEdited`]). Its "before" is the graph as the history last had it, which the history keeps for
each material ([`CSculptHistory::GetKept`]), and its "after" a copy of the graph now, which is the next edit's
"before". So one copy is made a step, as before.

The first "before" is a copy made when the scene is shown, opened or made new. An undo gives the material a copy of
the graph kept, which the node editor shows ([`CSculptNodes::ShowGraph`]); its boxes are made again, so the nodes
that were selected aren't after it. Weather gives the editor another graph as an edit
([`CSculptNodes::ChangeGraph`]).

### Steps

- The node editor's edits: a setting, a link made or taken off, nodes moved, added, deleted or copied, the
  Displacement and Weather.
- A material made, imported, copied, renamed or deleted, and one given to objects or taken off them
  ([Materials](#materials)).
- A base's change: a primitive's dimensions and segments, and a compound's operands and what each does
  ([Compounds](#compounds)).
- Each change in the Modify tab: a modifier added, removed, moved, turned off or on, or a parameter changed, and the
  base row's meshing.
- The editing functions: Create ([`CSculptPage::AddObject`]), Move, Rotate, Scale or Transform
  ([`CSculptPage::PlaceObject`], and [`CSculptPage::PlaceObjects`] for many objects in one step), Object Properties
  ([`CSculptPage::SetProperties`]), Link and Unlink ([`CSculptPage::Link`]) and Delete
  ([`CSculptPage::RemoveObject`]). Delete's step places the children in
  the world and links them to it, then removes the object, so its undo puts all three back.
- Clone ([`CSculptPage::KeepClones`]), every clone and what is selected after it, and Make Unique
  ([`CSculptPage::MakeUnique`]).
- Mirror, Array and Align ([Mirror, Array and Align](#mirror-array-and-align)), and Reset XForm
  ([Reset XForm](#reset-xform)).

A setting dragged is one step. A setting's step takes the last one's place if that was a setting's too, its edits of
the same kinds and things ([`CSculptStep::Merge`]), and handled less than half a second ago
([`SCULPT_UNDO_PAUSE`]). It keeps the first "before". A setting is a field of a node, a ramp's key, the Displacement
or a modifier's parameter.

These aren't steps:

- "Show end result", which says what's looked at, not what's made, and isn't kept in the file;
- the panel's other settings;
- the view's changes, which are undone on their own with Shift+Z, as Max's are;
- adding a material ([`CSculptPage::AddMaterial`]): no edit of Stage 2's is of the materials' list.

Opening a file and New start the history again, and aren't undone, as Max's Reset isn't.

### Keys and levels

Undo and Redo are Control+Z and Control+Shift+Z, and the Edit menu. The keys give the standard Undo and Redo, so a
field being typed in undoes its own typing. A real Control+Z arrives only as the window's undo command
([`CWindow::InputCommand`]), never as a Z key, so undo is bound to the command; a test calling the action itself
hides this. The page, the node editor in it, or the window's content when nothing is focussed, undoes the scene's
history ([`CSculptPage::UndoCommand`]). The Edit menu's items are greyed with nothing to undo or redo.

How many steps are kept is Preferences' General page, Scene Undo's Levels, as Max's: 100 to start with
([`SCULPT_UNDO_LEVELS`]), from 1 to [`SCULPT_UNDO_LEVELS_MOST`] ([`CSculptGeneralPage`]). The number counts changes
only, so selecting never pushes an edit out; of the steps that only select [`SCULPT_SELECT_STEPS`] are kept. Past them
the oldest go, and a number made smaller forgets the oldest at once ([`CSculptHistory::SetLimit`]). OK writes it to the
settings file.

## Settings

What is the user's rather than a scene's is kept in Sculpt's settings file beside the keymap, Settings.xml
([`SSculptSettings`], [`WriteSculptSettings`]); HCP65_SCULPT_SETTINGS names another. It is read as Sculpt starts
([`ReadSculptSettings`]), and anything it doesn't say, or says wrongly, is what Sculpt starts with:

- the undo levels, 100;
- the home grid's spacing, 1 unit, which is every view's ([`CSculptPage::SetGridSpacing`]);
- whether unsaved work is [backed up](#auto-backup), in how many files and how often: yes, 3 and every 5 minutes;
- whether the Scene Explorer is shown, for a user with no layout file yet ([Panels](#panels)). It's only read.

Preferences' OK changes the others ([`CSculptGeneralPage`]) and writes the file.

## Keys

Every key is a command in the window's command set ([`CSculptApp::MakeCommands`]), and the menus are made from them,
so the menus show the user's keys. The commands are:

- File's New, Open, Save, Save As, Import Material, Export Material, Export, Export Selected, Export Maps, Weather and
  Exit (Control+N, Control+O, Control+S, Control+Shift+S and Control+Q, as Blender's);
- Edit's Preferences, and the page's Undo, Redo, Undo Step and Redo Step;
- the page's Select Object, Move, Rotate and Scale (Q, W, E and R, as Max's, over the view alone);
- its Select All, Select None, Select Invert, Selection Lock and Isolate Selection (Control+A, Control+D,
  Control+I, Space and Alt+Q, as Max's, over the view alone);
- its Clone (Control+V, as Max's, over the view alone), Make Unique and Unlink Selection;
- its Mirror, Array, Align (Alt+A, as Max's, over the view alone), Reset XForm and Object Properties;
- its Assign to Selection, Take Off Selection, Copy Material and Delete Material, which have no keys;
- the view's (View.* and Walk.*, SceneViewLib's).

Open Recent's, New Material's and Add's menu items aren't commands. Isolate Selection, what hides and freezes,
Mirror, Array, Align, Scatter and Reset XForm are in the Tools menu.

A command of the page's with nothing to act on is greyed, and its keys do nothing: Unlink Selection when nothing
selected has a parent, Make Unique when nothing selected is an instance, Unhide All when nothing is hidden.

Edit > Preferences... opens a settings dialog with the General page ([Settings](#settings)) and WindowLib's Keymap
page, the HCP65 IDE's ([`CKeymapPage`]). The Keymap's groups are File, Edit, View (3D View), Show, Walk (Walking) and
Material ([`CSculptApp::PreferencesCommand`]).

Its OK binds the keys, and writes the commands whose keys differ from their defaults to Sculpt's own keymap file, not
the IDE's: %APPDATA%\HCP65Sculpt\Keymap.xml on Windows, or ~/.config/HCP65Sculpt/Keymap.xml on Linux.
HCP65_SCULPT_KEYMAP names another file. The file is read as Sculpt starts ([`CSculptApp::BindKeys`]); one that can't
be read is logged and the defaults are kept. The groups and the file's place are SculptLib's
([`GetSculptKeymapGroups`], [`SUF_Keymap`]), so the tests reach them.

The line of help in the status bar says the keys the commands have now. It is made again at start and after
Preferences' OK ([`CSculptPage::KeysChanged`], from [`CSceneView::AppendHelp`]), and the status says them too while
walking.

A game controller's buttons and sticks can be given to any command on the Keymap page too ("Gamepad A", "Gamepad Left
Stick Up"; [`CComponentInput::AddGamepads`]); none has one by default. A stick given to a way of walking walks as
fast as it's pushed. On Linux a controller is read from the kernel's event device, so the user must be able to open
it (the `input` group).

With a graph kept for every edit of one there are too many objects to validate them all at each change, so the tests'
window turns the objects' validation off while it is there and validates once at the end. The app does the same
while it runs (its own reason is the text's glyphs).

## View

There are four views of the scene, laid out as 3ds Max's: Top and Front over Left and Perspective, rounded
and with gaps between them that are dragged, as the docked panes are ([`CSceneViews`]). They share the drawn scene and
its meshes ([`CViewedScene`]).

- One is active, with a frame round it, and the view's keys and the Views menu act on that one
  ([`CSculptPage::GetView`]). A press of any button in a view makes it active first.
- A right click that made a view active does nothing more, so it neither ends the tool nor loses what is selected.
- Any other right click opens the view's menu, unless it ended a tool or put back what one was part way through
  ([`CSculptPage::RightClicked`]). The menu is 3ds Max's quad menu as one plain menu: Select Object and the transform
  tools; what isolates, hides and freezes; Clone and Object Properties; and how the view is drawn
  ([`CSculptPage::AddViewMenus`]). It acts on what is selected, which a right click doesn't change.
- What a tool was part way through, a cylinder yet to be given its height, is dropped when another view becomes the
  active one ([`CSculptPage::ViewActivated`]).
- Every tool works in every view: a drag stays the view's it began in. The gizmo and the brackets are drawn in all four,
  and the selection rectangle in the active one alone.
- Alt+W has the active view fill the room, and puts the others back. Alt+Z is Zoom Extents in all four, which in Max is
  Control+Shift+Z, Sculpt's Redo.

A new page's Perspective looks at the origin from ten units away, 25 degrees above and 30 to one side
([`CSculptPage::MakeDrawnScene`]), as Max's does. The scene keeps the four, which is active and whether it fills the
room ([`CSculptPage::KeepViews`]), so an opened scene's are as it was saved with ([`CSculptPage::ShowViews`]).

Each may be flat or in perspective ([Viewing a scene](../libraries/supportlib/scenes.md#viewing-a-scene)): T, F, L and B
make the active one Top, Front, Left and Bottom, U flat the way it looks, and P puts it in perspective again. A right click
on a view's name, drawn over its corner, opens a menu of them, and a double click there is Alt+W. What the active view sees is made first ([`SSculptSeen`]).

The home grid is the ground, a line each unit for 20 units each way from the origin, every tenth heavier; a named flat
view's is on its own plane. G shows the active view's and hides it, as does Views > Show Home Grid, and the scene keeps
that too. The axis tripod is always shown, in a view's bottom left corner. Both are the view's own lines, no part of the
scene. The Views menu has the view's commands, but of walking's only Walk Through ([`CSculptApp::MakeMenus`]).

How a view draws the objects is its own too ([Wireframes and
edges](../libraries/supportlib/scenes.md#wireframes-and-edges)): F3 makes it a wireframe and back, F4 draws the edges
over the faces, and Unlit draws the faces with no lighting. They are in the Views menu and in the menu of each view's
caption, which says what isn't the usual, and the scene keeps them.

An object's edges are its own colour, and white while it is selected ([`CSculptPage::EdgeColour`]). They are found as
its mesh is made ([`CSculptJob`]), so a view becomes a wireframe at once however many objects there are. A click selects
by faces in a wireframe too.

## Scene

What's edited is the scene ([`CSculptScene`]), the database objects themselves, which the root holds from the page's
start ([`CSculptPage::NewScene`]). Its classes are 3ds Max's:

- [`CSculptInstance`] is an object of the scene, what Max calls a node: a name, which two may share, its
  CSculptObject, its parent (none for the world), its position, rotation (three angles, Max's Euler XYZ) and scale,
  kept as typed rather than as a matrix, its flags (hidden, frozen, Cast Shadows and Receive Shadows), its colour and
  its pivot. A new object's colour is the next of twelve ([`SculptObjectColour`]), where Max picks one at random, so a
  scene made the same way twice is the same.
- [`CSculptObject`] is what objects share, Max's object to its node: a base, the user's modifiers stacked on it and a
  material for each of the base's [slots](#material-slots). Two objects of one CSculptObject are Max's instances.
- [`CSculptBase`] is what the stack starts from. The base class makes no mesh, for the lights, cameras and dummies to
  come. There are three kinds that do:
  - [`CSculptPrimitiveBase`] is one of 3ds Max's Standard Primitives ([Primitives](#primitives)).
  - [`CSculptGeneratorBase`] is something made from settings and a seed ([Generators](#generators)).
  - [`CSculptCompoundBase`] is made of other objects' shapes ([Compounds](#compounds)).
- [`CSculptMaterial`] is a name, a graph, and how large the image baked of it is: a density and a largest size.
- The scene holds the objects, in the order they were made, the materials, Show, and the panel's Samples, Relief and
  light, until they have homes of their own.
- [`CSculptView`] is one of the scene's four views, as Max's Top, Front, Left and Perspective: where it is, its kind and
  how it's drawn. The scene says which is active, and whether that one fills the room ([View](#view)).

### What is selected

Any of the scene's objects can be selected, as in Max, but for a hidden or a frozen one ([`CSculptPage::IsSelectable`]).
The selection ([`CSculptSelection`]) is the page's and not the scene's: a scene opens with nothing selected, and a new
one of a material starts with its object selected. It has a level, of which only the object level is built.

A selection the page has been given isn't changed after. Another takes its place, as a step ([`CSculptPage::Select`]),
so the step's edit holds the one before and the one after rather than copying them.

In the view, as in Max:

- A click selects the object under it, alone, or nothing if there's none ([`CSculptPage::SelectAt`]). It goes through a
  frozen object to what is behind.
- A rectangle dragged selects every object it meets, those partly in it too, as Max's Crossing does
  ([`CSculptPage::SelectInside`]). It goes by the rectangle round each object's box as the eye sees it
  ([`CSculptBuilder::FindInside`]), so one near an object's outline can take it.
- With Control held either adds to what's selected, and a click on a selected object takes it out. With Alt held either
  takes out.

Each selected object in the view has white lines at the corners of its box ([`CSculptBuilder::AddBrackets`]), made
again for each frame. The box is of the object's shape, before its modifiers. With 1,024 objects in the view and all of
them selected a frame takes 56 ms with the rasteriser, against 52 with none, and 19 ms with Vulkan, against 16
(Release x64, 2026-12-24).

Two of Max's commands are for working on what is selected. Neither is a step or is kept in the file, and neither can
be turned on with nothing selected:

- Selection Lock (Space): clicks and rectangles in the view select nothing else until it is given again
  ([`CSculptPage::SetSelectionLocked`]). Edit's commands still select, and it ends once nothing is selected.
- Isolate Selection (Alt+Q): every other object is hidden until it is given again, or there is another scene
  ([`CSculptBuilder::Isolate`]). The objects' own hidden flags aren't touched. What isn't shown isn't picked, nor
  selected by Select All. An object made meanwhile is shown.

An object that is deleted, hidden or frozen isn't selected any more. That is part of the same step, so undoing it
selects the object again.

The page works on one object, the current one ([`CSculptPage::GetCurrent`]), which is the one selected last:

- a change in the Modify tab puts the stack's new values in it, or gives it another base;
- the node editor changes its material's graph.

With nothing selected there is no current object: the Modify tab and the node editor are empty, and what would change
the object does nothing.

An object may have no material ([Objects with no material](#objects-with-no-material)). The node editor is empty while
it's current.

A page starts with an empty scene ([`CSculptPage::NewScene`]), as Max does. A new object is named for its kind with two
digits, one more than the most of its kind, as Max names them ([`CSculptScene::NewObjectName`]).

The page's editing functions ([`CSculptPage::AddObject`], [`CSculptPage::AddMaterial`], [`CSculptPage::PlaceObject`],
[`CSculptPage::SetObjectFlags`], [`CSculptPage::Rename`], [`CSculptPage::SetSelectedColour`], [`CSculptPage::Link`],
[`CSculptPage::RemoveObjects`]) change the scene's objects. Their changes are steps of the history, all but adding a
material. These are given by the user:

- Delete, Edit's entry and the Delete key over the view, takes what is selected away as one step
  ([`CSculptPage::DeleteCommand`]).
- The name and the colour, in the Create and the Modify tab, as in Max. A name typed is the current object's, and one
  with no letters isn't taken. A colour is every selected object's. Typing a name, or dragging a colour, is one step.
- Hiding, freezing and linking, in the [Scene Explorer](#scene-explorer).
- Placing, by the [tools](#moving-rotating-and-scaling) and the [status bar](#status-bar).

[`CSculptPage::Link`] hangs an object from another, as Max's Select and Link, or from the world, as its Unlink. The
object stays where it is in the world: its position, rotation and scale become its world matrix from its new parent's.
A link that would close a ring, to the object itself or to one below it, is refused.

### Moving, rotating and scaling

The three tools draw Max's gizmo at what is selected and drag it ([`CSculptTransformTool`], SceneViewLib's
[`STransformGizmo`]). They are selecting as well: a click, or a drag from where nothing is, does what it does with no
tool.

- The part of the gizmo under the pointer is yellow. Dragging it moves along an axis or two, turns about one, or scales
  along one, two or all three.
- An object dragged is selected if it isn't and goes with the pointer, by the part of the gizmo used last. Before any
  has been that is over the ground, about y, or all three axes alike. While the view looks along the ground, it is over
  the two axes that face it.
- With the selection locked, a drag that starts anywhere is of what is selected.
- A drag is one step. A right click part way puts everything back, and so does an undo or a redo.
- Of an object and one it hangs from, both selected, only the one above is moved, and takes the other with it.

What they do is a [`CSculptTransform`]'s. It works out where each object is from where it was when the drag began, so
nothing builds up over a drag, and the page shows the objects there ([`CSculptPage::ApplyPlace`]). When the drag ends,
from there to here becomes the step ([`CSculptPage::KeepTransform`]). It goes by the pivot, and finds the object's
position from it.

An object's rotation is kept as three angles and its scale along its own axes, which sets two limits:

- A turned object scaled along the world's axes can't be sheared, so each of its own axes is made as long as it would
  be.
- Under a parent that is scaled more one way than another, a turn is the nearest there is with no shear. Under any other
  parent, one that mirrors too, it is exact.

An angle goes on past half a turn as it is dragged, and isn't put back to within one.

1,000 objects selected are moved in about a millisecond at each movement of the pointer (Release x64, 2026-12-23), as
the drawn scene finds each by a hash map ([`CSculptBuilder::FindPlaced`]).

### Clones and instances

A clone is another object like the one selected. As in Max there are two kinds:

- A Copy has a CSculptObject of its own ([`CSculptObject::Copy`]). It starts with the same base and modifiers, and a
  change to either object's leaves the other's as they were. Its material is the same one, so a change made to that in
  the node editor shows on both.
- An Instance is of the same CSculptObject, so a change to either's base, modifiers or material is to both. A compound
  is never one, nor a tree with [surroundings](#surroundings), nor a [scatter](#scatter), whichever was asked for.

Everything else is each object's own: its place, its pivot, its flags and its colour, which start as its original's.

There are two ways to make them:

- Shift with a drag of the Move, Rotate or Scale tool. The originals stay, and a set of clones is dragged. Let go, Clone
  Options asks for Copy or Instance, how many and, of one object, a name.
- Edit's Clone. The clones are where the originals are, and it doesn't ask how many.

Of several copies each is as much further along as the first was: twice as far, twice the turn, or the scale twice over.
A right click part way through the drag, or the dialog's Cancel, leaves nothing. Moving pivots alone, Shift does
nothing.

The clones are all selected, and each has the next name of its original's kind ([`CSculptScene::NewObjectNameLike`]). The
clone of an object that hangs from another being cloned hangs from that one's clone, and any other from its original's
parent.

While they are dragged the clones are instances that only the builder has ([`CSculptClones`]). The scene and the
history have nothing of them until the dialog is answered. It is asked by the window's next tick, as a dialog can't be
shown from input.

A copy isn't meshed and baked again. It has what its original has, until either is changed
([`CSculptBuilder::TakeMade`]). If the original's is still being made, or is only the coarse one, the copy's is asked
for as any object's is.

Make Unique gives each selected instance a CSculptObject of its own ([`CSculptPage::MakeUnique`]). It is in Edit's menu
and the Scene Explorer's, and is a button of the Modify tab, there only while something selected is an instance. When
all of an object's instances are selected, the last keeps the CSculptObject there was.

1,000 copies of an object already made are made, drawn and selected in 0.4 seconds, and undone in 0.3 (Release x64,
2026-12-23).

### Mirror, Array and Align

The Tools menu has three more of Max's tools. Each asks with a dialog, and is one step. Mirror and Array go along the
[toolbar's](#toolbar) axes and about its centre, as the tools that drag do.

Mirror ([`CSculptPage::Mirror`]) turns the selected objects the other way round along an axis, or along two, which is
half a turn, and moves them on by an offset. No Clone does it to the objects themselves; Copy and Instance leave them,
and mirror clones of them.

- A mirrored object is one whose scale is below nothing on one of its own axes, the nearest to the way it's mirrored,
  with the least turn that goes with it ([`CSculptTransform::Mirror`]). One in line with the axes isn't turned.
- Both renderers draw it the right way out.

Array ([`CSculptPage::Array`]) makes clones in a row, in rows of that and in layers of those (1D, 2D and 3D Count). The
counts have the objects themselves in them, as Max's do, so a count of 4 makes three.

- Each in the row is a move, a turn and a scale further on than the last ([`SSculptArrayOptions::Describe`]). A row
  and a layer are only moved.
- With the pivot moved out of the object the turn makes a ring, and a move as well a spiral.
- Without Re-Orient what's turned about the selection's centre is moved round it and keeps its own turn.
- At most 1,000 sets of clones are made ([`SCULPT_CLONES_MOST`]); OK does nothing with more, or with none.

Align (Alt+A, as Max's) waits for a click on another object ([`CSculptAlignTool`]), and then asks which of the world's
axes, and by which point of each: the lowest, the centre or the highest of the box round it, or its pivot
([`ESculptAlignPoint`]).

- The box is the one round the object's own box as it stands, so for a turned object it's larger than its shape.
- Each selected object goes there on its own ([`CSculptPage::Align`]). With several, Move as One moves them all alike
  instead, by the box round them all or the pivot of the one selected last, and they keep their places to each other.
- With Affect Pivot Only it's the pivots that go, and the objects stay.
- An object that's selected, or hangs from one that is, isn't picked, as it would be moved itself.

### Toolbar

The toolbar ([`CSculptToolbar`]) is under the menu bar, as 3ds Max's main toolbar is:

- Undo and Redo, greyed with nothing to undo or redo;
- Select Object, Move, Rotate and Scale, with the tool in hand's shown on;
- a list of the axes, the world's or each object's own, for all three tools ([`CSculptPage::SetTransformAxes`]);
- a list of what is turned and scaled about: each object's pivot, or the middle of the box round them all
  ([`CSculptPage::SetTransformCentre`]). One object and several have a choice each, to begin with the pivot for one and
  the middle for several, as in Max.

Its buttons are the menus' commands, so each has its key in its tool tip. The icons are drawn from lines, in the theme's
colour ([`CreateSculptIcon`]), and the menus show them too. It is made to agree with the page as the window ticks
([`CSculptToolbar::ShowState`]). In a window too narrow for it, the buttons that don't fit are in a menu at its
end ([`CToolbar::OpenMoreMenu`]).

### Status bar

The status bar ([`CSculptStatusBar`]) has what the page says, the line of help, how far apart the grid's lines are and
three numbers.

The line of help starts with the tool's prompt ([`CSculptTool::GetPrompt`]): what the user is to do next with it, as 3ds
Max's prompt line says. Making a cone it says to drag, then to let go, then to move to the height and click, then to the
top's radius. The mouse's and the keys' part of the line follows ([`CSceneView::AppendHelp`]).

The grid's spacing is the active view's. A flat view's lines are ten times further apart, or a hundred, when it is
zoomed out so far that they would be too close ([`CSceneCanvasDraw::GetGridShown`]).

The numbers are the object selected last's: its position, its rotation in degrees or its scale in percent, as the tool
is one that moves, turns or scales, and its position with any other ([`CSculptTool::GetNumbers`]). They can be typed or
dragged:

- Along the world's axes they are where the object is, and one that is set is set in every object selected.
- Along an object's own axes the position and the rotation are 0, and one that is set is how much further each goes.
- The scale is the object's own whatever the axes. It is never nothing, as a flat object couldn't be scaled back.
- Changes made one after another are one step, as any setting's are.

The bar is shown again once before the next frame, however much has changed. A number being typed or dragged is left
alone ([`CSculptStatusBar::Refresh`]).

While an [export](#export) waits, a Cancel is at the end of the bar's second line.

### Pivots

An object's pivot is a position and a rotation in its own space. It is what the object is turned and scaled about, and
its axes are the object's own. Nothing drawn depends on it, so moving it moves nothing: not the object, those that hang
from it, its box or what a pick finds.

The Hierarchy tab has Max's two buttons for it:

- Affect Pivot Only: the tools and the numbers move and turn the selected objects' pivots, and the objects stay
  ([`CSculptPage::SetPivotOnly`]). Scaling does nothing. Showing another tab ends it.
- Reset Pivot puts it back where the object was made with it ([`CSculptPage::ResetPivot`]).

Each is a step: Move Pivot, Rotate Pivot or Reset Pivot. A place's edit holds the pivot with the rest
([`SSculptPlace`], [`CSculptPlaceEdit`]).

### Reset XForm

The Hierarchy tab's Reset XForm is Max's ([`CSculptPage::ResetXForm`]). Each selected object's turn and scale go into
its mesh, and its own are plain after: no turn, and a scale of 1. A base is made of settings and has no mesh to keep
them in, so they're an XForm ([`CMeshXForm`]) on top of the object's modifiers, whose numbers can still be changed.

- The object looks as it did, and so does its material: above an XForm a texture goes with the mesh
  ([`CSculptPlacedTexture`]), for the bake and for a Displace alike. So the pattern stays on the relief its
  Displacement made, and dirt and wear stay where they were.
- Its pivot stays where it is, with the parent's axes.
- The objects under it stay where they are, turned and scaled themselves instead. If the scale differs along the
  axes, one that's turned was sheared by it, which a place can't hold, and it's put as near as there is.
- An object under another is reset after it, with both selected, so both end plain.
- An operand is passed over, as its modifiers do nothing to its compound. A compound's operands stay as they are in it,
  so their outlines are no longer on the shape, as Max's are when an operand under an XForm is edited.

It's one step. If something it's to be done to has instances, it asks to make each a copy
([`CSculptPage::AskResetCopies`]): instances share their modifiers but not their places.

### Object Properties

Object Properties, last in the Scene Explorer's menu and in Edit's, has the name, the object colour, Hide, Freeze,
Receive Shadows and Cast Shadows ([`CSculptPropertiesDialog`]). The two for shadows are nowhere else.

With several objects selected it has no name, and shows the rest of the one selected last. Only what's changed from that
is changed, for all of them ([`CSculptPage::SetProperties`]). It's one step.

### Scene Explorer

The Scene Explorer ([`CSculptExplorer`]) is a tree of the scene's objects, each under its parent, in the order they were
made, as Max's is by hierarchy.

- The rows selected are the page's selection, and selecting in either is the same step. A hidden or a frozen object
  can't be selected here either.
- Enter or a double click on a name types another in its place.
- A tick under Hide or Freeze is the object's, or every selected object's if it's one of those
  ([`CSculptPage::SetObjectsFlag`]).
- A row dragged onto another is linked to it, and under the last row to the world, staying where it is in the world.
  Several selected go together as one step, and one that hangs from another of them stays with it. A drop that would
  close a ring does nothing.
- Delete deletes what is selected. The right button's menu has it, Clone, Make Unique, Unlink Selection, Make
  Compound, Extract Operand, Hide Selection, Unhide All, Freeze Selection, Unfreeze All and
  [Object Properties](#object-properties).
- A compound's operands are under it, before its children, each with what it does in the Operation column. One dragged
  onto another of the same compound takes its place in the order. No drag makes an operand or ends one.

Each of these is a step of the history. The page says when the scene or the selection has changed
([`CSculptPaneList::Changed`]), and the tree is made again once before the next frame, however many objects changed. A
node that was closed stays closed. The tree of 1,000 objects is made in about a millisecond (Release x64, 2026-12-23),
and only the rows in view have components.

### Materials

The scene's materials ([`CSculptMaterial`]) are listed under the Scene Explorer, in the order they were made
([`CSculptMaterialList`]), a sash between the two. An object has one of them or none, and any number of objects may have
the same one.

The node editor shows one material ([`CSculptPage::GetMaterial`]): the current object's, or the one whose row was
chosen ([`CSculptPage::ChooseMaterial`]), whichever was last. Its row is the one selected. With nothing selected the one
chosen stays; with neither the node editor is empty. Choosing isn't a step.

The menu bar's Materials and the right button's menu have:

- New Material, of the eight Sculpt has ([`CSculptPage::NewMaterial`]). It's named for its kind (Marble01), and no
  object has it yet.
- Copy Material, the one shown with a graph of its own ([`CSculptPage::CopyMaterial`]).
- Delete Material, or the Delete key ([`CSculptPage::DeleteMaterial`]). What had it is left with none, in its colour,
  all one step.
- Assign to Selection, the one shown given to every selected object, and Take Off Selection
  ([`CSculptPage::AssignMaterial`]). An object given one is unwrapped and baked.

Enter or a double click types a name in place ([`CSculptPage::RenameMaterial`]).

Instances share their material. When only some of an object's instances are selected, assigning or taking off asks first
([`ESculptAssign`]):

- Make a Copy: those selected are of a copy, instances of each other still, and the rest are as they were.
- All Instances: every instance has it, selected or not.

#### Material tab

The Material tab ([`CSculptMaterialForm`]) shows the material the node editor shows as rollouts, as Blender's Material
tab does. Under the material's name, from the top down, it has:

- The object's slots, while it has several: the same list as the Modify tab's ([Material slots](#material-slots)).
- The Surface: the node linked to the output, in a section titled with its name, open to begin with. In it are the rows
  the node's box has, then its inputs.
- An input with nothing linked is its own value. One that a node feeds is a section titled with both ("Fac: Warp"),
  which opens to that node's rows and inputs, and so on down.
- Material Output: the Displacement and the image's size, as the Output node has them.

The tab keeps no graph of its own. It listens to the node editor's nodes ([`CSculptNodes`]): the rows are made again
when the graph is another or is linked otherwise ([`CSculptNodes::GetGraphShownEvent`]), and show their values again
when one is changed ([`CSculptNodes::GetValuesShownEvent`]). What the tab changes goes through the nodes
([`CSculptNodes::FieldChanged`]), so it is baked, and is a step to undo, as a box's setting is.

A section's rows are made when it is first opened. A node that feeds several inputs is under each of them, and with
every section filled from the start a graph that shares its nodes would have far more rows than nodes.

A section is known by the inputs followed from the output to it. So the sections left open are still open after an undo,
whose graph is another copy, and are closed when another material is shown ([`CSculptMaterialForm::CloseAll`]).

#### Material slots

A base may have several material slots, as a tree has bark, leaves and petals ([`CSculptBase::NumSlots`],
[`CSculptBase::GetSlotName`]). It makes one mesh, each face of one slot ([`CMeshMaterials`]), and its CSculptObject has
a material for each ([`CSculptObject::GetMaterial`]). Most bases have one slot, and an object of one looks as it always
did. The primitives, the rock and a compound each have one.

An object of several lists them in the Modify tab, over the modifiers, and in the [Material tab](#material-tab): each
slot's name and the material it has ([`CSculptSlotList`]). The row selected is the page's slot
([`CSculptPage::ChooseSlot`]):

- The node editor shows its material.
- Assign to Selection and Take Off Selection are of it, for every selected object that has as many slots, and of the
  first slot for the others.
- It stays when another object is selected. Choosing one isn't a step.

A material deleted goes from every slot that has it. The list of materials is kept as it is when the base is given
fewer slots.

Each slot's faces are unwrapped and baked by themselves once the modifiers have run, with its own material's texels to a
unit and largest image ([`CSculptJob::BakeSlots`]). So each has an image of its own, and the mesh a material for each
slot. A slot with no material is drawn in the object's colour, as [an object with none](#objects-with-no-material) is.

Every modifier in the list keeps each face's slot (SupportLib's tests check each one). A
[Displace modifier](#displace-modifier) moves each slot's faces by its own material's height.

An object of several slots can't be a compound's operand, as a compound's faces are all of one, nor is it moved by the
Output node's Displacement, which the node says.

### Primitives

A primitive's mesh is its own, and isn't meshed from a shape: SupportLib's modifier for the kind makes it, as
[`CMeshBoxEditor`] does a Box, with the segments it's given. Each kind is a row of a table ([`GetSculptPrimitive`]):
its name, that modifier with its defaults, and its distance shape. They are Box, Sphere, GeoSphere, Cylinder, Cone,
Tube, Torus, Capsule, Plane, Disc and Ring.

- The base holds the kind and the modifier's parameters as numbers. A setting changed is another base, as any base's
  change is, and the changes of one drag are one step ([`CSculptValueEdit::Merge`]).
- Its pivot is where Max puts it: the middle of a box's base, and a sphere's centre. A box's length is along z, its
  width along x and its height along y, which is up here.
- The modifier is at the bottom of the object's stack, where the one that meshes a shape is otherwise
  ([`CSculptStack::GiveBase`]). So the Modify tab's base row shows its settings, as it shows any modifier's.
- Its normals come from its distance shape, as every mesh's here do.
- With a material it's unwrapped and baked as it is. With one that displaces it, its shape is meshed in its place, as
  its own mesh has no vertices for the bumps. With the displacement back at 0 it's its own mesh again.
- While it's displaced, its segments aren't used, so the base row has the meshing's settings under its own and a note
  that says why. They're kept beside its modifier ([`CSculptShapeNormals`]) and with the stack's values, so they're as
  they were when it's displaced again.
- A plane, a disc and a ring have no inside ([`CSculptBase::HasInside`]), so the Output node's Displacement doesn't
  move them: their shapes only give their normals. A [Displace modifier](#displace-modifier) does. A ring is an open
  wall, round or sloping, and a disc is a full one.

### Generators

A generator is ProceduralLib's ([Generators](../libraries/procedurallib/generators.md)): a table of settings with a
seed among them, and a mesh made from them. Sculpt has five: a rock, a tree
([Wood](../libraries/procedurallib/wood.md)), a plant that isn't a tree
([Plants](../libraries/procedurallib/plants.md)), a climber
([Climbers](../libraries/procedurallib/climbers.md)) and a [tile](#tile). A generator is an object's base as a
primitive is, and most of what's said of a primitive holds:

- The base holds which generator it is and its settings as numbers, and a setting changed is another base.
- Its modifier is at the bottom of the object's stack, so the Modify tab's base row shows its settings.
- One that has a solid can be a compound's operand, be weathered, and be displaced by its material.

What differs:

- The same settings and seed make the same bytes on every maker's thread, and a file keeps only the settings, so it's
  made again when the file is opened.
- A New button beside the seed takes the next number, as one step ([`CModifierParameterRows`]).
- It takes longer than a primitive. While a setting is dragged it's made coarsely, even with no material, and whole
  once the drag stops ([`CSculptJob::Make`]). A job that's dropped stops it part way.
- A file whose base has fewer numbers than the generator has settings gives the rest their defaults
  ([`CSculptGeneratorBase`]). So a setting added at the end of a generator's table needs no new version of the schema.

Settings its table says are advanced are in a section of the rollout that folds away, and is closed to begin with
([`CModifierParameterRows`]). A tree has fourteen above it and the rest inside.

#### Presets

A tree has a list of species to start from, and a plant and a climber each a list of kinds, their generators' presets
([Generators](../libraries/procedurallib/generators.md#presets)). The list is in the Create tab's rollout and in the
Modify tab, for any generator that has one ([`CSculptPresetForm`]).

Choosing one is something done to the object, not something it is from then on. So the list goes back to showing
nothing, and every setting can be changed afterwards. What it does is one step ([`CSculptPage::UsePreset`]):

- The object's settings are the preset's. A tree keeps its age, its seed, how many trees it is and the sun.
- Each of its slots has the preset's material for it, named for both: Oak Bark, Oak Leaf. One that isn't in the scene
  is made. One that is is used as it is now, so every oak shares one bark, however it's been changed since. A slot the
  preset has no material for, an oak's petals, is left as it was.

In the Modify tab it's done to every selected object of the current one's kind, and to an object's instances with it, as
a setting is. In the Create tab it's what the next is made with ([`CSculptPage::GiveCreatePreset`]), and what was made
last too while that's current. What's typed there under Keyboard Entry has the preset's lengths.

#### Sheets

A tree's twigs are too many to have a part of an image each, and so are its leaves and petals. Each sort shares one, a
sheet ([Generators](../libraries/procedurallib/generators.md#sheets)). So a mesh may have more materials than its object
has slots: its slots', then its sheets', each of some slot's material ([`CSculptBase::NumMeshSlots`],
[`CSculptBase::GetMeshSlot`]). The user sees the slots alone.

- A sheet's faces aren't unwrapped, as their generator gave them UVs in the sheet's image.
- The image is baked from the sheet's own mesh with its slot's texture ([`CSculptJob::BakeSheet`]). Its relief is in its
  colour, whatever Show says, because one bump image can't suit faces that lie every way.
- An Unwrap in the stack lays every face out again. The twigs then have parts of their own in the bark's image, as the
  rest of the mesh does, and the leaves in the leaf's.
- Leaves and petals have their faces once and are drawn from both sides ([`CSculptBase::IsMeshSlotTwoSided`]): with no
  material, after an Unwrap, collapsed, and in a scene file. An OBJ can't say it, so another program shows them as it
  shows any face.
- In an export the sheet's material has the slot's material's name; an OBJ, whose materials are told apart by name, puts
  a number after it.

A slot's texture is read through where its generator puts it on the mesh, so bark runs along each branch
([`CSculptJob::PlaceTexture`]).

#### Surroundings

A tree can grow by what's about it ([Growth](../libraries/procedurallib/growth.md#surroundings)): other objects shade
it, and its branches go round them. A climber holds on to them, and is along the ground until it's given one. The user
picks which. The Modify tab lists them for an object whose generator has a
use for them ([`CSculptSurroundingsForm`]):

- Add Object is down while each object clicked is added to the list ([`CSculptPickTool`]). A right click ends it.
- Remove takes the selected row off.

An object that can't be one is refused, and a dialog says why ([`CSculptPage::AddSurrounding`]): the tree itself, one
with no mesh, one already in the list, or one that itself grows by the tree, as neither could then be made first. A tree
that has an instance is refused any until it's made unique.

The list is the base's, a class of its own ([`CSculptSurroundedBase`]). A tree with none has the base Create gives it,
and so has one whose last is taken off.

Where a tree is, against what it grows by, is part of what it's made of:

- Moving either grows it again. That waits for the step to be done, so it isn't while something is dragged, as a tree
  takes longer to grow than a frame ([`CSculptBuilder::MarkMoved`]). Both moved together, nothing is made again.
- A clone is always a copy, as a compound's is. It has the same surroundings, and grows by them where it's put. Cloned
  with some of them, it has the clones of those ([`CSculptBase::MakeWith`]).
- What it grows by being deleted, or made an operand, is taken off its list in the same step. So undo brings back both.

A hidden object is still in the way, as a compound's hidden operand is still part of it. An object of which nothing is
made is passed over.

The sun is a direction in the tree's own space, so turning the tree turns its sun.

#### Scatter

A scatter is copies of some objects over the surface of another: rocks on a hill, or a wood. It's an object of its own
([`CSculptScatterBase`]), with the settings of ProceduralLib's scatter
([Scatter](../libraries/procedurallib/scatter.md)).

It's made as Max's is. The objects to copy are selected, then Scatter is pressed, under Compound Objects in the Create
tab, and the surface is clicked ([`CSculptPage::MakeScatter`]). It's linked to the surface, so it goes where that goes.
Unlink frees it, and then moving either finds the places again.

The Modify tab has its settings, and under them ([`CSculptScatterForm`]):

- Pick Surface, which says which surface it has. The next object clicked takes its place ([`CSculptPickTool`]).
- The objects copied, with Add Object and Remove as a tree's surroundings have.

An operand can't be copied or be the surface, nor can another scatter, as neither has a mesh of its own.

What's drawn is the objects copied, as they are:

- Every copy of one is its mesh and its look, so a thousand trees are one mesh in memory.
- Each stands at its place by its pivot, with the turn and scale it has in the world. Where the object itself is, and
  whether it's hidden, are nothing to its copies.
- Its shape, scale or colour changed, the copies change at once. The places aren't found again, as they don't depend
  on it.

Changing the surface's shape does find them again.

A material thins the copies out: there are as many as it's bright, and none where it's black. It's assigned as any
other is, but is read at the surface's points and never seen or baked ([`CSculptJob::ScatterCopies`]). It lies on the
surface as the surface's own material would.

It has no mesh of its own:

- It has no modifiers, isn't collapsed, and is no operand and no surrounding.
- A click on any copy selects it.
- A clone is always a copy. Cloned with its surface or with what it copies, it has the clones of those.
- Its surface deleted, it shows nothing. An object it copies deleted, it does without. Undo brings back both.
- A scene file has a mesh and a connection for each copy, all of one object. An OBJ has every copy written out. The
  objects copied needn't be exported themselves.

A job finds the places on a maker's thread, and the builder keeps the copies as they should be after each change to any
object ([`CSculptBuilder::FindCopies`]).

What it takes, Release x64, a ball of radius 1 with copies of one object over it, the view 1,000 by 700:

| Copies | Made | Boxes, a frame, rasteriser | Vulkan | Rocks of 4,164 faces, rasteriser | Vulkan |
|---|---|---|---|---|---|
| 100 | 1 ms | 11 ms | 10 ms | 19 ms | 11 ms |
| 1,000 | 4 ms | 13 ms | 13 ms | 95 ms | 13 ms |
| 10,000 | 31 ms | 60 ms | 50 ms | 874 ms | 55 ms |

#### Tile

A tile is a flat square slice of its material, for an image to be laid side by side
([Tiles](../libraries/procedurallib/tiles.md)). Its settings are its size, which way it faces, how far into the material
the slice is and how wide its edges are blended. It's dragged from its middle to its edge.

Its material is made to repeat after the tile's size as it's baked, as far as it can be:

- A copy of the material's graph is baked in place of the graph ([`CSculptRepeater`]). Each noise in it that can repeat
  is wrapped, and what reads one is copied to read that.
- The material itself isn't changed, so the same material on a rock beside the tile is as it was, and nothing about the
  tile is kept in the material's file.
- What can't repeat is blended at the tile's edges: rings round an axis, a node turned between the axes, or one whose
  scale doesn't go into the tile's size.

The Modify tab says which it is, under the object's name ([`CSculptTileForm`]): Repeats with no seam, Edges blended, or,
with the blend at 0, Its seam shows. Under that it names the nodes that don't repeat. It follows a change to the tile or
to its material as it's made.

What's seen of the tile in the view is what its image will be.

#### Kinds

What the Create tab makes, primitives and generators, is a kind: a number, the primitives' and then the generators'
([`GetSculptKind`], [`SculptGeneratorKind`]). A kind says its name, its modifier with its defaults, and the mouse's
steps. The number isn't in a file, which keeps the primitive or the generator, so either list may grow.

### Creating

A primitive is made with the mouse, as Max's Create makes one, and a generator the same way. Its button in the Create
tab chooses the tool ([`CSculptCreateTool`]), which makes one after another until a right click, the button again, or
another tab.

- Its kind's row of the table has the steps ([`SSculptCreateStep`]), each saying which settings it sets and along what.
  The one tool plays them all, so a new kind is a row and not a routine.
- The first step is a drag on the view's grid's plane, which is the ground but in a named flat view
  ([`CSculptCreateTool::FindGridPlane`]): one made in Front stands out of the picture. It's a box's base from corner to
  corner (with Control a square), or a sphere from its middle. A tree has no setting for how far its branches reach, so
  its drag sets how long its joints are, a share of the drag ([`SCA_Share`]), and so does a climber's. A plant's drag is
  its size.
- Each step after it follows the pointer with the button up, and a click ends it: a box's height. The height is where
  the upright line through the pointer's place on the ground passes nearest the line of sight. Looked at from above,
  that line is a point, and the height is how far the pointer has gone up the picture.
- What a later step sets is a share of the first's size until that step, so there's something to see.
- A right click part way drops what's being made and leaves the tool. So does letting go of the first drag before it
  has any size.

What's being made is drawn, and isn't the scene's: only the builder has it ([`CSculptPage::DrawMaking`]). At the last
click it's added to the scene and selected, as one step, Create ([`CSculptPage::KeepMaking`]).

The Create tab has the kind's settings throughout. They follow the mouse, and what the mouse doesn't set, the
segments, is what the next one is made with. While the one made last is current they're its own: a change to one is a
step of that object, and undoing it changes the tab back.

With AutoGrid ticked, a drag begun on an object is on the face there instead of the ground
([`CSculptPage::FindSurface`]): what's made stands on that face, its y out of it, on the side it's seen from. One begun
on nothing is on the ground.

Keyboard Entry, a button of the tab, opens fields for a place and the kind's dimensions. Its Create makes one there, of
those and the settings' segments, as one step ([`CSculptPage::CreateTyped`]). The tab scrolls when it's taller than its
space.

A box pulled below the ground is moved down and its height kept above nothing. Max makes its height negative, and leaves
its pivot on the ground.

### Collapsing

The right button's menu on the Modify tab's stack has Collapse To and Collapse All, as 3ds Max's has
([`CSculptPage::Collapse`]). Either makes the object's base a plain mesh ([`CSculptMeshBase`]), what the stack makes:

- Collapse All takes every modifier. Collapse To takes the selected one and those under it, and those above stay. From
  the base row it's the base alone.
- A modifier that's off does nothing and goes too. "Show end result" makes no difference.
- Faces that share an image still do ([Sheets](#sheets)). A tree's twigs and leaves keep their sheets and their UVs in
  them, in a base of its own class ([`CSculptSheetsBase`]). Without them each would be unwrapped by itself, which took
  91 s for a tree of 20 years without its leaves. It takes 5 s with them (Release x64, 64 texels to a unit).
- The mesh forgets which of its triangles were one face, as BaseLib can't write that list to a file
  ([`MakeSculptMeshBase`]).
- The material's displacement is in the mesh. Its image isn't: the mesh is unwrapped and baked as before, to the same
  bytes.

The mesh is made at the command, on the window's thread, by the job last asked of the queue for the object
([`CSculptJob::MakeMesh`]), so a shape that takes long to mesh holds the window up once. A coarse job's mesh is the
whole one's, as only its image is coarse. A generator's is made again whole.

A plain mesh differs from other bases:

- A file keeps the mesh. Every other base is kept as its settings.
- Its base row has no settings, only how many faces it has.
- The Output node's Displacement doesn't move it, as it has been moved already, and the node says so. A Displace
  modifier does.
- It keeps the shape it was collapsed from, if that has an inside, for a weathered material: dirt and wear stay where
  they were.
- It can't be a compound's operand, which gives its shape alone. A compound can be collapsed, and its operands go.
- It has the slots its base had, by the same names ([`MakeSculptMeshBase`]). They are the mesh's own materials,
  which are white and only named.

An XForm among what's collapsed moves the shape kept with it ([`CShapeTransform`]).

It's one step, which is undone whole. With several objects selected each is collapsed. If one has an instance that isn't
selected, it's asked whether those that are become a copy ([`CSculptPage::ChooseInstances`]), as giving it another
material asks.

### Compounds

A compound is 3ds Max's Boolean: one shape made of other objects' shapes, its operands ([`CSculptCompoundBase`]). Each
operand is done in turn to what those before it made ([`ESculptOperation`]):

- Union, Subtraction and Intersection.
- Smooth Union: a union whose seam is rounded off over the operand's blend radius.

The first operand is what the rest are done to, so its own operation isn't used.

An operand is a CSculptInstance that belongs to its compound and isn't in the scene's list. It is placed in the
compound's space, so it moves, turns and scales with it, and is deleted and cloned with it. It gives a shape and
nothing else: only the compound is meshed, with its own meshing settings, modifiers and material.

What can be an operand ([`CSculptPage::AddToCompound`]):

- An object whose base can be one ([`CSculptBase::CanBeOperand`]), another compound included.
- Not one with modifiers, nor with a material that displaces it. Any other material is dropped.
- Not the compound itself, nor one it is in.
- An instance is given a CSculptObject of its own first.

A half space, everything below a plane, is made only here ([`CSculptHalfSpaceBase`]). It has no ends to mesh, so it
can't be an object of the scene. It starts as an intersection, which cuts away what is above its plane.

There are four ways to make and add to one:

- Compound, in the Create tab's Compound Objects, and Edit's Make Compound: what is selected becomes the operands of a
  new compound ([`CSculptPage::MakeCompound`]).
- Add Operand, in the Modify tab: each object clicked from then on is made an operand, until a right click or the
  button again ([`CSculptPickTool`]).
- Half Space, beside it.
- AutoGrid begun on the selected compound: what is made is its operand, standing on the face.

The Modify tab has a compound's two buttons, and an operand's operation, its blend radius and Extract Operand
([`CSculptOperandForm`]). Extract Operand makes it an object of the scene again, where it was. What can't be done is
said in a dialog.

A click on a compound selects it. A click on one that is selected already selects the operand whose surface is under
the mouse ([`CSculptPage::FindOperandAt`]), and in a compound in a compound each click goes one further in.

While a compound or one of its operands is selected, its operands are drawn as outlines over everything, the selected
one white ([`CSculptBase::AddOutline`]): a primitive's edges and circles, and a square of a half space's plane with a
line towards what it cuts away. Hiding an operand hides its outline, and it still cuts. A frozen one isn't picked.

A compound is only ever copied, as an instance's operands would each be in two places. Clone Options offers Instance
only if something being cloned can be one.

Each change to the operands, their order or what they do gives the compound another base, as any base's change does.
Moving an operand is a placement, and changing its settings is a change of its own base. Either makes the compound
again ([Reading other objects](#reading-other-objects)).

### Objects with no material

An object with no material is neither unwrapped nor baked, so there's no coarse bake of it either. It's drawn in its
own colour ([`CSculptInstance`]), as Max draws one:

- The mesh made has one plain material ([`CSculptJob::MakePlainMaterial`]).
- Each object in the drawn scene has a plain material of its own colour in that one's place
  ([`CSculptBuilder::ColourChanged`]), so two instances of a CSculptObject can be of two colours.
- A colour changed is a properties edit, and makes no mesh.

### Drawn scene

The builder ([`CSculptBuilder`]) keeps SupportLib's scene, what the view draws, in step with Sculpt's. The page tells it
of each change its editing functions make. It keeps two lists:

- For each object, a [`CInstance`] with one connection, hung from its parent's ([`CSculptPlaced`]). The connection's
  matrix is made from the object's scale, then its turns about x, then y, then z (Max's Euler XYZ), then its position
  ([`CSculptInstance::GetLocalMatrix`]); the drawn scene makes the world matrices from the connections each frame. A turn
  of 0 is left out, so an object unturned at scale 1 is exactly where it was: with floats compiled fast, `cosf(0)` is
  a little under 1. A hidden object's CInstance stays in the scene, hidden, so the renderers keep what they made of it.
- For each CSculptObject whose base makes a mesh, a mesh editor ([`CSculptBuilt`]), which its objects share, as Max's
  [instances](#clones-and-instances) share their object. It is made by [`CSculptStack::MakeEditor`], transient, as nothing
  saves it, and given its CSculptObject's modifiers before a job is described from it ([`CSculptBuilder::Sync`]). The
  Modify tab works on the current object's.

An object's CInstance goes into the drawn scene with its CSculptObject's first mesh made. Until then nothing in the
drawn scene has an editor without a mesh, which the renderer would make on the window's thread.

An object removed takes its CInstance out, and its CSculptObject's editor goes with its last object. Its children stay
where they are, linked to the world, as Max's Unlink leaves them. An object linked has its position, rotation and scale
taken from its matrix ([`CSculptInstance::SetPlace`]), which loses a shear a parent scaled unevenly gave it. The
turn about y is found with `#!text atan2`, as `#!text asin` near a quarter turn is out by a thousandth of a radian.

A pick finds the object of the CInstance drawn at a point ([`CSculptPage::PickObject`], through
[`CSceneCanvasDraw::PickAt`]), or the nearest there that may be selected, for a click. A pick, Zoom Extents and walking
never ask a drawn object's stack for its mesh, which the window's thread would have to make again, bake and all. Nor
does the renderer: the view lets a mesh go once it's drawn, so the builder gives it the maker's again when an object's
colour changes and when the renderer is switched ([`CSculptBuilder::GiveMeshes`]). The maker makes each mesh's tree of
faces and its bounds with the mesh ([`CScenePickMade`], [`CSculptJob`]'s mpPick), and the builder gives them to the view
when it gives it the mesh ([`CViewedScene::SetMade`]). So what is picked is what is drawn, a mesh about to be
replaced included.

## Files

A Sculpt file is the scene, [`CSculptScene`]. It holds:

- the objects, each with its CSculptObject, base, modifiers and materials, shared as they are in the scene;
- the user's modifiers and the shape's meshing ([`CSculptModifiers`]: each modifier's class, flags and parameters, and
  the base row's parameters, written by its own Save so the file holds no modifier objects);
- the materials, each graph with its nodes where they were and its Displacement on its Output node;
- the panel's settings;
- the view.

A file holds what an object is made from, not what is made from it: the mesh and the bake are made again when it
opens.

A material is data, not code: the graph itself, each node naming its operator and holding its settings, which may be
written to disk.  Sculpt writes no C++ to paste in; ProceduralLib's material functions stay as a help to programmers.

Objects with enums saved before 2026-11-17 don't load, and nothing reads them: StandardLib registered an enum field as
16 bytes where it is 4, so saving read and loading wrote 12 bytes past it.  It passes the enum's size now.

The page keeps its scene from the start, persistent and held by the root, as a program's database objects are,
while the page and everything else on it are transient. Save sets the panel's settings and the view in it and writes
it. A file opened takes the scene's place, in the root and the page, as a named object read takes the place of the one
of its name, and nothing in it is selected.

The scene is written as the named object of a chunk file of objects, which holds its schema
([`WriteNamedObjectFile`]; DRG, as every object file; StandardLib's objects.md, "Files hold their schema"). Its two
lists are objects it points to, not embedded in it, so a scene the evolver makes from an older file has them made as
any scene's are. A scene saved again after it's opened makes a file as long, but not the same bytes, as the objects
read have other indexes, which the file holds.

The schema a file is written with is Sculpt's: its name is "Sculpt" ([`SCULPT_SCHEMA_NAME`]) and its version 10.0
([`SCULPT_SCHEMA_MAJOR`], [`SCULPT_SCHEMA_MINOR`]). It was 1.0 until the Displacement moved onto the Output node, and
2.0 until the scene's classes, 3.0 until objects had colours and pivots, 4.0 until a cavity had no shape of its own, 5.0
until every base was a primitive or a compound, 6.0 until an object had a material for each slot, 7.0 until a material
could be two sided, 8.0 until a scene had four views, and 9.0 until StandardLib's collections lost a flag. The page's
Init gives them to the object system ([`SetSculptSchemaIdentity`]), so Save and Export Material write them and Open
asks for them.

- The major version is the classes'. It is raised by hand with any change to a class a file may hold, and the
  database evolver's rule for the change is written with it ([Evolver](../libraries/standardlib/evolver.md)).
- The minor version is Sculpt's own, raised when Sculpt does something else with the same classes. A file of
  another minor version still opens.

A material's file that Export Material writes is of Sculpt's schema too, so a program that reads one
([`ReadSolidMaterial`]) calls [`SetSculptSchemaIdentity`] first, and has every class the file may hold.

A file another version of Sculpt wrote isn't opened, and the app says so ([`SCULPT_OLD_FILE`]). Such a file is
either:

- one without a schema, written before files held theirs (among them those written before y was up), which
  [`CSculptPage::Open`] asks [`NamedObjectFileKind`] about before anything is read; or
- one its schema refuses: of another schema name (none, as Sculpt wrote until 2026-12-22, when it named its own) or
  another major version, or holding a class that isn't as it was written with (a field gained, lost, moved or
  changed, or its Save's version another), which fails the whole read with nothing read.

Nothing in Sculpt itself converts an old file. No file an older Sculpt wrote is kept: the tests write the old files
they refuse and evolve.

### Evolving a file

SculptEvolver ([`HCP65Sculpt/SculptEvolver/SculptEvolver.cpp`]) is Sculpt's evolver program (StandardLib's
[Evolver](../libraries/standardlib/evolver.md#making-an-evolver-program)).  It is given files, Sculpt files and
exported materials alike, and evolves each from the major version before Sculpt's to Sculpt's, in place
([`EvolveSculptFile`]).

- It copies the file first, beside it, as its name and `.v` and the major version it was (`Mine.DRG.v9`), so a rule
  found wrong later loses nothing.  Where that copy is already there, the file isn't evolved: the message says so.
- It makes an object system of Sculpt's schema and classes over the file ([`CEvolverFile`]), and runs the evolver's
  check first.  A file it can't evolve (another version, not a file of objects) is left as it was, and the message
  says why.
- Its rows are SculptLib's ([`AddSculptEvolverRows`]), so the tests run the same ones.  An evolver program knows the
  classes only as they are now, so it takes a file one major version on.  Each raise replaces the rows; the program
  for a raise before is built from the commit that made it.
- An exported material holds none of Sculpt's own classes, but the rows are for the classes it does hold too.

The rows from 9 to 10: StandardLib's collections saved a flag that nothing read, and don't now
([Codabase](../libraries/baselib/codabase.md#writing-an-object)). So every collection in a file changed, and with it
each class that has one as a field of its own: a graph, a compound, what a climber grows on, a scatter, a union, a mesh
and a mesh's material. Each of them is read as it was, without the flag ([`CEvolver::EvolveLoadBlock`]). No class of
Sculpt's own changed, but a collection is one of the classes a file holds.

(The rows before them are in HCP65-Sculpt's history: that from 8 to 9, which made a scene's one view its Perspective
and gave it Max's other three, at 9c2b8da; those from 7 to 8, which made no material two sided and halved the leaf and
flower faces of a tree, plant or climber, at a69bfa0; that from 6 to 7, which made an object's one material the first
of its list, at b04e5f2; those from 5 to 6, which made the four shapes there were primitives and compounds, at
49759ba; that from 4 to 5, which took the shape out of every cavity, at 4a43520; those from 3 to 4, which gave objects
colours and pivots and materials an image's size, at 8303f30; those from 2 to 3, which made the scene of a
CSculptDocument, at 7af94a0; and those from 1 to 2, which moved the Displacement onto the Output node, at 2265cd7.)

Each view opened is a change Shift+Z undoes ([`CSceneCanvasDraw::SetView`]). The history for undo isn't kept. The
classes a file may hold are added as the page is made ([`AddSculptConstructors`]): with the queue's thread running,
objects are shared between threads and no constructor may be added.

### File's commands

File's commands are [`CSculptFiles`]: the app makes one and posts each command to it, as each may show a dialog, which
reads the input itself ([`CSculptFiles::AddCommands`]). It asks through functions a test's class answers in place of the
dialogs:

- a file chooser ([`CSculptFiles::ChooseFile`]);
- Save, Don't Save or Cancel ([`CSculptFiles::AskToSave`]);
- whether to replace files that are there ([`CSculptFiles::AskReplace`]), and what to export
  ([`CSculptFiles::AskExport`], [`CSculptFiles::AskMaps`]);
- and what went wrong ([`CSculptFiles::Report`]).

- New makes an empty scene, with the panel's settings as Sculpt starts with ([`CSculptPage::NewScene`]). The views stay
  as they are, as Max's New leaves the viewports. The new
  scene takes the old one's place by its name, as a scene read does.
- Open reads Sculpt files alone, as Max's does ([`CSculptPage::Open`], [`ESculptOpen`]). It refuses a material's
  file, saying Import Material reads it; a scene file of SupportLib's, saying Sculpt doesn't read those yet; and an old
  file ([`SCULPT_OLD_FILE`]). Nothing changes when it refuses.
- Import Material adds the material of a material's file to the scene's [materials](#materials), as a step that is
  undone ([`CSculptPage::ImportMaterial`]), so it asks nothing about unsaved work. It's named for the file, and chosen.
- Export Material ([`CSculptPage::ExportMaterial`]) writes the material shown alone with ProceduralLib's
  [`WriteSolidMaterial`], which another program reads back with one call, the displacement with it
  ([`ReadSolidMaterial`]'s `pfDisplacement`); nodes not linked through to the output aren't in it.
- Weather ([`CSculptPage::WeatherMaterial`]) weathers the material shown: dirt in the hollows and wear along the
  edges of whatever it's on ([Cavities](#cavities)), and moss on what faces up.

A Sculpt file and a material's are both DRG files, so neither is let to be written over by the other without being
chosen. Save As starts at the Sculpt file, or else beside the material last imported or exported, as untitled.DRG, as
Blender names a file not yet saved. Import and Export Material start at the material file last exported to or
imported, or else beside the Sculpt file as its name and " Material" ([`SculptExportFilename`]), never at the Sculpt
file itself; the chooser asks before replacing any file.

### Export

File's Export writes the scene, and Export Selected what is selected, for a game to load ([`CSculptFiles::ExportScene`],
[`CSculptFiles::ExportSelected`], [`CSculptPage::Export`]). What is written is what the objects are made into, not what they are made from, so it can't be
edited again. The file is a scene file of SupportLib's, or an OBJ if its name ends in .OBJ. The Sculpt file itself is
refused.

Export waits until every object is made whole, hidden ones too. The status says how many are left. The scene can be
worked on while it waits, and what is written is the scene as it is when everything is made. Cancel, New or Open ends it
with nothing written.

A scene file ([`CSculptSceneExport`]) has an instance for each object:

- Its first connection is at the object's pivot, turned as the pivot is, and hangs from its parent's. A door whose pivot
  is at its hinge is opened by turning that one connection.
- Its mesh is what the view draws, after the whole stack. Objects that are instances share one mesh. As each may have a
  pivot of its own, an object whose pivot was moved has a second connection, which the mesh is on, that takes it back
  from the pivot.
- An object with a material has its baked images. One without has a plain material of its own in its object colour. One
  of several slots has a material for each, whichever of the two it is.
- An object of which nothing is made is its connection alone, so what hangs from it stays where it is.
- A compound is one mesh, and its operands aren't written.
- Hidden objects are written, and are shown when the file is read: a scene file doesn't say what is hidden. To keep an
  object out, leave it out of what is selected.
- An object whose parent isn't written stands where it is in the world.

Which images it has is asked once the file is chosen ([`CSculptExportDialog`]):

- the colour with its bumps shaded in, as Show's Baked;
- the colour alone;
- the colour and its normals, as Show's Lit Bumps, which a game lights for itself. An OBJ can't have them.

What the views' Show has is suggested first, if it's one of these, and then what was last chosen. If Show is
another, every object is made with the images asked for before the file is written, and again after it as Show has them.
The view draws what is made meanwhile. Show itself doesn't change.

An OBJ has no instances, parents or pivots, so each object is a mesh of its own where it is in the world. Its materials
are in an MTL file beside it, and each colour image in a PNG ([`SaveOBJ`]). It has no normals images.

### Export Maps

File's Export Maps writes the current object's materials as images, for another program to make the material of
([`CSculptFiles::ExportMaps`], [`CSculptPage::ExportMaps`]). It asks for a name, and then which maps and how many texels
their longer side has, 256 to 4,096 ([`CSculptMapsDialog`]). An object with no material, a scatter and an operand have
none to write.

Each map is a PNG, named for what was chosen and then for the map: `Rock_Colour.png`.

- **Colour** is the material's alone, with no bumps shaded in.
- **Height** has 16 bits, black for the lowest there is and white for the highest. `Rock_Height.txt` beside it says how
  high those are, in the material's units, as a PNG can't.
- **Normals** are the bumps' alone, x, y and z as red, green and blue. An object's are in its own space, as Lit Bumps'
  are. A tile's are in the image's, green up it, as other programs want them.
- **Shine**, **Gloss** and **Glow** are greys from 0 to 1.

An object of several slots has a set for each slot that has a material and faces, with the slot's name before the map's:
`Oak_Bark_Colour.png`. A tree's leaves are in their sheet, which is a set of its own: `Oak_LeafSheet_Colour.png`.

The images are laid out by the object's own UVs, so they fit its mesh in an exported scene
([`CSculptJob::DescribeMaps`]). A [tile](#tile)'s cover the whole image, to be laid side by side. They're baked afresh
at the size asked for, with four samples a texel, and are what the material is, whatever Show has.

It waits for everything to be made and can be cancelled, as Export is. If any of the files is there already, it asks
once whether to replace them.

### Unsaved work

There is unsaved work when the scene isn't as it was when it was saved, opened or made new
([`CSculptPage::IsChanged`]):

- the history isn't at the step it was at ([`CSculptHistory::IsChanged`]): undoing back to it leaves none, and a
  step made after an undo is another even at the same place in the history. If the step saved at is forgotten, past
  the undo levels, there is unsaved work until the next save;
- or Show or the panel's Samples, Relief or light isn't the scene's, which Save sets in it and Open and New set from it.

Turning the view isn't work: a file keeps the view, written whenever it is saved, but one only looked round closes
unasked.

Before unsaved work is lost, at New, Open, a recent file, Exit and the window's close button
([`CWindow::SetCloseApprover`]), it asks Max's question ([`SCULPT_ASK_TO_SAVE`]) with Save, Don't Save and Cancel:

- Save saves to the file, or shows Save As with none, and cancelling that cancels what was asked for;
- Don't Save goes on;
- Cancel leaves everything as it was.

Open asks before its chooser, as Max's does. The close button can't show a dialog from its input, so with unsaved
work it posts the question and closes the window after, unless cancelled.

The window's title names the file without its folder, Untitled with none, with an asterisk before it while there is
unsaved work: `*Marble.DRG - HCP65 Sculpt` ([`CSculptFiles::GetTitle`]). The app sets it at each tick if it changed.

### Auto backup

Unsaved work is backed up, as Max's Auto Backup does ([`CSculptAutoBackup`]). A copy of the scene is written five minutes
after the first change since the last copy, and the newest three are kept. Preferences has whether, how many and how
often.

- They are AutoBackup01.DRG, the newest, to AutoBackup03.DRG, in the AutoBackup folder beside the settings file.
  HCP65_SCULPT_BACKUP names another folder.
- Each is written under a name of its own first, and then the others move along one. So the newest is known after a
  restart, and a copy that can't be written loses none of those there are.
- A copy is what Save would write ([`CSculptPage::WriteCopy`]), but the scene's own file is left alone and the scene
  stays unsaved.
- With nothing changed since the last copy none is written ([`CSculptHistory::GetChanges`]). One waits while a tool is
  part way through something ([`CSculptTool::IsPartWay`]).
- One that can't be written is said at the start of the line of help ([`CSculptPage::ShowNotice`]), not in a dialog, and
  tried again at the next interval.

A backup is opened with Open, as any Sculpt file is. Save it as another file before going on: under its own name it is
one of those that move along and go.

### Recent files

File's Open Recent, as Max's, lists the ten files opened or saved last, the latest first, each once (BaseLib's
[`CRecentFiles`]). They are kept in Recent.xml beside the keymap, in %APPDATA%\HCP65Sculpt or ~/.config/HCP65Sculpt
([`SUF_Recent`]), or where `HCP65_SCULPT_RECENT` says, written after every change. One that is no longer
there says so when it's chosen, and leaves the list.

## Baking

What the view shows is a mesh editor whose stack meshes the shape, gives it the shape's normals, runs the user's
modifiers, unwraps it and bakes the material onto it ([`CSculptStack::MakeEditor`]). A [`CSculptJob`] describes one
bake of a [`CSculptObject`] (the shape, the texture, the density, the samples, the relief, the light, the user's
modifiers) and gives a stack its settings ([`CSculptJob::Apply`]). Sculpt's own four modifiers are found in a stack by
where they are, two at the bottom ([`SCULPT_SHAPE_MODIFIERS`]) and two at the top ([`SCULPT_BAKE_MODIFIERS`]), not by
their classes, as the user may add an unwrap of their own; the user's are between them
([`CSculptStack::UserModifierIndex`]).

The material's Output node has a Displacement, as Blender's material has "Displacement and Bump" (Blender's Material
Output node takes a displacement; 3ds Max's Displace modifier is a mesh's). The Displacement is how many times the
material's height moves the shape out along its normal before the shape is meshed.

The bake is given ProceduralLib's [`CShapeDisplaced`] over the object's shape ([`CSculptJob::Displace`]). It
samples the height over the smallest cell, so the octree makes the relief and the shape's normals follow it. The
bake's relief and Lit Bumps still shade what's finer.

A Displacement of 0, as a material starts, is the bump alone, and the shape itself is
meshed. So is a shape that the material's height moves nowhere (marble), so a primitive is still its own mesh.

The heights are in world units, and the materials' heights are a thousandth or so, so the field runs from 0 to
[`SCULPT_DISPLACEMENT_MAX`].

The Displacement is the material's: a field of the graph's Output node ([`CSculptNode`]'s `mfDisplacement`, 0 in
every other node).  So a copy of the graph carries it, each step of the history has it, and a change of it is a
setting of the graph's, undone as any other ([`CSculptNodes::SetDisplacement`]).  It is in the Sculpt file with the
graph and in Export Material's file.  It was kept beside the graph until 2026-12-22, from when files without
descriptions held the graph's classes.

With the queue's thread, the shape is displaced by the copy of the graph the job is given, so the thread samples its
own textures.

The material is baked into the mesh's texels on the processor, not worked out a pixel at a time on the graphics card
as Blender does.  A whole bake's size needn't be a power of two: its mip levels halve rounding down, as a GPU's do
([`CTextureLevels::Init`]); rounding up, Vulkan lost the device.

2-Sided, a tick on the Output node, draws the backs of what the material is on as well, lit as they face
([Two sided materials](../libraries/supportlib/scenes.md#two-sided-materials)). It's off in a new material, and named as
Max's is. It's for cloth, paper and a plane seen from below. A tree's leaves are drawn from both sides whatever their
material says ([Sheets](#sheets)). Ticking it is a step, and makes what the material is on again.

How large an image is, is the material's, two numbers on its Output node under the Displacement:

- Texels per Unit is its density, 128 in a new material, so a material is as sharp on everything it's on.
- Largest Image is the most texels a side, 2,048 in a new one. An object too large for it at that density has as many
  texels a unit as fit ([`CMeshUnwrap::SetLargestLayout`]), so one 100 units across isn't baked 12,800 a side.

They are no part of the graph ([`CSculptMaterial`] has them), so the node editor is told them and says when one is set
([`CSculptNodes::ShowImageSize`], [`CSculptNodes::GetOutputSetEvent`]). Its smaller sizes included, an image is
22 MB at 2,048 a side and 358 MB at 8,192, the most that can be set, and as much again with a bump image. No sphere,
box or panel's shape of a unit or so comes to 2,048 at 128 texels a unit: the largest of the baseline's images is 1,680
by 1,800, rust displaced on the sculpted shape, and most are 840 by 960.

A change of the shape, the material or the panel is baked at once at a quarter of the density (32 texels a unit, a
sixteenth of the texels) with one sample a texel, and at the whole density (the material's, with the panel's samples)
once nothing has changed for 330 ms ([`CSculptBaker::BakeFine`], posted with [`CWindow::PostAfter`]; a new change
cancels the post). The status line says "coarse" while the coarse bake is shown.  The coarse and whole densities
follow from the bake times under [Speed](#speed).

What makes each bake is a queue ([`CSculptQueue`]), given it as a job for a CSculptObject by the page's
baker ([`CSculptBaker::AskFor`]).
No editor's stack is ever meshed: each holds its CSculptObject's modifiers and the last bake's settings, and is given
each mesh made as its output ([`CMeshEditor::SetOutput`]), which the view draws. There is one way of making a mesh,
[`CSculptJob::Make`], whether the queue has a thread or not.

What a change makes again is marked ([`CSculptBuilt::mbToAsk`]) and asked for together ([`CSculptBaker::BakeMarked`]), a
step's at its end:

- A base or the modifiers changed: the current object's alone.
- The graph or the image's size changed: every CSculptObject of the current object's material.
- Show or the panel's bake settings changed, a file was opened, or the queue was given: all of them.
- An object added whose CSculptObject is new: that one.
- And every CSculptObject that reads one of those, and theirs ([Reading other objects](#reading-other-objects)).

The whole bakes, once nothing has changed for 330 ms, are of every CSculptObject last asked for coarsely meanwhile.
Each job's revision is one more than the last asked for of any CSculptObject, and a job asked for before the mesh
shown is never shown ([`CSculptBuilder::ShowMade`]). With the queue's thread, each job has a copy of its material's
graph; the objects of one material asked for together share one.

Two kinds of threads make a bake, and both are the app's:

- **The pool.** A bake's rows are shared among a [`CWorkerThreadJobs`] ([`CSculptQueue::SetJobs`],
  [`CMeshBake::SetJobs`]) of as many threads as the hardware runs at once, less the makers'
  ([`NumSculptBakeThreads()`]). The makers share it, each through a [`CJobsGroup`] of its own: [`CJobs`]' Wait returns
  once every job given it so far has finished, so without the groups two bakes would each wait for the other's rows. The
  image is the same byte for byte whatever threads make it. The pool's threads aren't registered with the object system,
  so a texture's [`CSolidTexture::TextureSample`] and a shape's [`CShape::Distance`] must not copy, assign or let go of
  a [`Ptr`]: a Debug build reports one that does, and TestSculptJobRows bakes every starting material that way. How this
  is safe is on [Objects and Threads](../libraries/standardlib/threads.md#using-objects-from-threads).
- **The makers.** Started ([`CSculptQueue::Start`]), the queue has makers ([`CSculptMaker`]), 4 to start with
  ([`SCULPT_QUEUE_MAKERS`]; `HCP65_SCULPT_MAKERS` sets another number), each a thread with an object system of its own
  ([`ObjectsWorkerInit()`]) that makes a job's mesh behind the window. The page gives it the job with a copy of the
  graph and of the user's modifiers that are on and shown ([`CSculptJob::CopyModifiers`]: each made again of its class
  from SupportLib's Modifier list and given its parameters, [`CopyListedMeshModifier`]), so the page may go on
  changing its own, and leaves the view showing the last mesh. The maker copies the modifiers again, into its own
  object system, so the stack it makes the mesh with, which a modifier may write to as it runs, is all its own. It
  makes the mesh, cooks it as the renderer wants it ([`CCookedMesh`]) and makes it ready to pick
  ([`CScenePickMade`]); all three are adopted by the main object system
  ([`ObjectsAdopt`]) before the job is said to be made. The page looks every 2 ms ([`CSculptBaker::ShowBaked`]), as
  WindowLib has no way for another thread to wake a window, and none is to be built for this; it makes the newest
  mesh made its stack's output and gives the view the cooked mesh ([`CViewedScene::SetCooked`]); with Vulkan only
  the copy to the graphics card is left to the window's thread. Once it has given one, it gives no more after a
  quarter of the time since it last looked, from 4 to 50 ms, and the rest wait for the next look, so a thousand made
  at once don't hold one frame ([Makers](#makers)).

The queue keeps one job waiting for each [`CSculptObject`], or a coarse one and its whole one
([`CSculptQueue::Ask`]):

- A newer job for an object takes the place of what waits for it, which is dropped, as it is already out of date.
- The whole job asked for when the 330 ms pause ends is of the same change as the coarse one before it. If that still
  waits for a maker it is left waiting, and is made and shown first ([`CSculptBuilt`]'s `mpBefore`). So a change that
  has had to wait is still seen coarsely, and an opened scene has everything in it coarse, but what is hidden,
  before any is made whole.
- An object's whole job being made is stopped for a newer one of its own ([`CSculptJob::Stop`]); a coarse one is
  finished, so something shows while changes keep coming. A job for one object never drops or stops another's.
- The jobs of objects shown are made before any of a CSculptObject whose objects are all hidden, which are still
  made, as an object may be exported or read by another though hidden.
- Then every coarse job before any whole one.
- Then the higher priority first ([`CSculptJob::miPriority`]): a CSculptObject with an object in the view gains
  [`SCULPT_JOB_IN_VIEW`], and a selected object's [`SCULPT_JOB_CURRENT`] ([`CSculptBaker::GetPriority`]). Then the order
  asked.
- A coarse job asked while every maker is making a whole job stops the one begun last, which waits again, first of
  the whole ones, and is made from the start once no coarse job waits ([`CSculptJob::Restart`]). Otherwise a setting
  dragged while a scene is still being made would show nothing until a whole job of up to seconds ended.

An object is in view when its shape's bounds, placed, are inside the four sides the active view sees between and not
behind the eye ([`CSculptPlaced::IsInView`]); the bounds are kept from the shape the last job was asked with, and a
CSculptObject with none known is taken to be in view. When the view moves while jobs wait, the page finds their
priorities again at its next look ([`CSculptBaker::Prioritise`], [`CSculptQueue::SetPriority`]).

While more than one CSculptObject is still to be made, the status line says how many, of how many ("making 37 of
100", [`CSculptPage::MakeStatus`]). New and Open drop the jobs that wait and stop those being made
([`CSculptQueue::DropAll`]), as they are of the scene that was; Open then asks for every CSculptObject coarsely, and
whole once the coarse are made, as any change does.

A stop reaches the mesher as well as the bake ([`CMeshShapeEditor::SetStop`], [`CMeshBake::SetStop`]): a displaced
shape is up to 8 s in the meshing, and a whole job of one, 5.5 s, is stopped in 15 ms (TestSculptQueueStopped,
Release x64). A job's state ([`ESculptJobState`]) and its stop are the only things both threads write, and its
priority, which only the queue writes once the job is asked for, under its lock.

The objects' locking ([`ObjectsLocking`]) is on while the app runs with the queue's thread: a pointer's copy on the
window's thread takes about 25 ns against 12. [`CSculptQueue::Stop`] drops the jobs that wait, stops those being
made and waits for the makers; it must not be called from a Free, as a maker may be waiting for the objects' lock a
Free holds, so the app stops it when the window closes. `HCP65_SCULPT_NO_BAKER` leaves the queue unstarted, and the
locking off: each job is then made at once on the window's thread, as it is asked for, as most tests have it.

The history makes settings changed within half a second of each other one step (a drag), timed from when the last
change was shown, not from when it was made ([`CSculptHistory::SettingHandled`]): without the queue's thread a change
is meshed and baked before the next one is read, which can take longer than that.

A new scene's light is a unit already, and [`CSculptSettingsPanel::GetUnitLight`] leaves such a light as it is. Made a unit a
second time it may move by its last bit, or not: floats are compiled fast (`/fp:fast`, CommonLibraries' `Common.props`),
so the squared length comes to 1 or to one bit under it as the compiler orders the sums, which changes with the code
around them. A light moved by one bit changes 1 texel in 28,800 of a coarse marble sphere's image by one level.

### Displace modifier

A mesh with no distance shape is displaced by SupportLib's Displace modifier ([`CMeshDisplace`]), added by hand, as 3ds
Max's is. It moves the vertices the mesh has along their normals and adds none, so a Tessellate ([`CMeshTessellate`])
goes under it to divide the faces first.

- Its one number is an amount. The height is the object's own material's: a job gives its copy of the modifier the
  surface of its copy of the graph ([`CSculptJob::Make`]), whatever the panel shows of the material. An object of
  several slots gives it each one's ([`CMeshDisplace::AddSlotTexture`]). A corner between two slots moves by the
  first of them's, so the mesh doesn't open there.
- The Output node's Displacement does nothing to such an object, and a note under the field says that the modifier
  does ([`CSculptNodes::ShowNote`]), while the node editor shows the object's material.
- On an object with an inside it moves the mesh made, over what the Output node's Displacement has done.

### Reading other objects

A base may read other CSculptObjects ([`CSculptBase::NumReads`], [`CSculptBase::GetRead`]), in one of three ways
([`ESculptRead`]):

- Its settings ([`SR_Settings`]): its shape and where it is, which are small and copied when the job is described, as
  a compound reads its operands ([Compounds](#compounds)). The shape is made then, on the window's thread, as any
  base's is.
- What is made of it ([`SR_Made`]): its mesh. The shape is made on the maker's thread once that mesh is made
  ([`CSculptBase::MakeShapeFrom`]). Only the tests' base reads so: a sphere about what it reads (TestSculptReads).
- What is made of it, where it stands from the reader ([`SR_Placed`]), as a tree reads its [surroundings](#surroundings)
  and a [scatter](#scatter) its surface. The meshes are its generator's, given before it makes anything
  ([`CSculptJob::GiveSurroundings`]). One of which nothing is made is passed over, where an [`SR_Made`] one would leave
  the reader with nothing.

The builder keeps who reads whom, found again each time the baker asks for every base changed since
([`CSculptBuilder::FindReads`]):

- A read that would close a ring is refused. It is logged, and nothing is made of that object, nor of what reads it
  ([`CSculptBuilt`]'s `mbRing`). [`CSculptBuilder::WouldRing`] says so beforehand, for whatever makes a read.
- A change to an object makes its readers again, and theirs ([`CSculptBuilder::MarkReaders`]).
- Each object has a depth, 0 for one that reads nothing, so the baker asks for what is read before what reads it
  ([`CSculptBaker::AskForMarked`]). Without the queue's threads each job is made as it is asked for, so that order is enough.

A reader's job is given the jobs it reads ([`CSculptRead`]): the newest asked for of each, or else the one shown
([`CSculptBuilder::GiveReads`]). A result is never changed, only replaced, so a maker reads one without a lock.

The queue passes a job over until what it reads is made ([`CSculptQueue::FindReady`]). It drops the job if one of
those was dropped, which happens only when a newer one was asked for, and then a newer reader is asked for after it.

A coarse result read makes its reader coarse too, and the whole ones read the whole. The job holds what it read until
its asker lets go of it, once it is shown or dropped ([`CSculptJob::LetGoOfReads`]), so a result replaced meanwhile
goes then. A reader's bounds aren't known until it is made, so it is taken to be in view.

ThreadSanitizer runs TestSculptReads, with readers made on four makers while what they read is replaced, with no
reports.

## Speed

Measured by TestSculptLib with `SCULPT_BAKE_REPORT` (Release x64, 2026-11-17, before the pool): a sphere of radius
1 meshed, unwrapped and baked on one thread, in milliseconds, at 128, 64, 32 and 16 texels a unit:

| Material | 128 | 64 | 32 | 16 |
|---|---|---|---|---|
| Marble | 627 | 161 | 43 | 12 |
| Wood | 579 | 147 | 39 | 11 |
| Stone | 946 | 247 | 64 | 18 |
| Rust | 412 | 105 | 29 | 9 |
| Bricks | 276 | 69 | 17 | 6 |
| Tiles | 264 | 68 | 18 | 6 |

All but a few milliseconds of each is the bake: meshing and unwrapping cost next to nothing, so nothing is gained
by keeping the mesh between bakes. A quarter of the density is a sixteenth of the time, 17 to 64 ms, which follows
a drag: so the coarse density and the pause above.

On 2026-11-17 Sculpt was extremely slow in use. Measured in the running app (the starting marble, a 1080 by 400 view,
a GTX 1050 Ti, 24 hardware threads; the build not recorded), and what was done:

| Found | Done | After |
|---|---|---|
| The node editor repainted its whole back at every layout of the window: half the time of turning the view | repaints only when a link's ends or its size change ([`CNodeEditor::GetPaintedState`]) | turning the view about 10 ms a frame |
| Vulkan's frame was read back from write-combined memory: 8.4 ms | host-cached memory | 0.4 ms |
| A coarse bake took the panel's samples | one sample a texel | |
| Every change baked coarsely on the window's thread, about 100 ms (9 changes a second while dragging), and the whole bake held the window for about 1.7 s | the bake's rows on the pool (with the machine busy with other work) | coarse 124 to 13 ms, whole 2.3 s to 0.18 s |

Left then, the whole bake still held the window for under a fifth of a second. On 2026-11-19 the baker took every
bake off the window's thread: the window's longest frame while marble is changed and baked went from about 70 ms to
13 ms (TestSculptLib's page test with `SCULPT_BAKE_REPORT`), the 13 ms being the new mesh cooked and given to the
renderer. Cooking on the baker's thread followed (the baker was a thread for the page's one object, which the queue,
[`CSculptQueue`], replaced on 2026-12-22); a sphere's mesh is too small for it to show, and the longest
frame stayed 14 to 16 ms.

The status line's "ms a frame" is the last frame's drawing time ([`CSceneCanvasDraw`]), shown half a second after
it is drawn. The frame that first shows a newly baked mesh is left out, as it makes and copies the mesh, so the number
is the time to turn the view. It was once a smoothed average (0.9 of the last plus 0.1 of this frame) with the bakes'
frames in it, which read high; it was changed on 2026-12-06.

Displacement costs the meshing (TestSculptLib with `SCULPT_BAKE_REPORT`, Release x64, 2026-12-19, one thread): a
sphere of radius 1 meshed with its normals, in milliseconds and faces, plain and displaced 1, 10 and 40 times its
height:

| Material | plain | ×1 | ×10 | ×40 |
|---|---|---|---|---|
| Marble | 1 ms, 960 faces | 1 ms, 960 | 0 ms, 960 | 1 ms, 960 |
| Wood | 0 ms, 960 | 428 ms, 5,370 | 1,073 ms, 14,578 | 1,732 ms, 24,828 |
| Stone | 0 ms, 960 | 1,420 ms, 9,904 | 4,151 ms, 30,408 | 7,999 ms, 68,088 |
| Rust | 1 ms, 960 | 740 ms, 11,538 | 1,734 ms, 28,130 | 2,836 ms, 54,850 |
| Bricks | 0 ms, 960 | 275 ms, 10,324 | 631 ms, 23,556 | 1,157 ms, 44,732 |
| Tiles | 0 ms, 960 | 174 ms, 5,532 | 460 ms, 17,628 | 441 ms, 16,908 |

A plain sphere is its own mesh; displaced, it's an isosurface (a sphere's as an isosurface took 321 ms before marble,
with no height, was left plain), and a rough height splits the octree to its smallest cells. Stone's three layers of
noise are the slowest to sample. So a change with displacement on takes seconds on the queue's thread, the coarse
bake too, as the coarse density is the bake's, not the meshing's; the window stays live, showing the last mesh. The
base row's rollout, the shape's cells, is where detail is traded for speed.

A scene's file and the time to save and open it (TestSculptLib with `SCULPT_SCENE_REPORT`, Release x64, at the end
of Stage 2, 2026-12-23, on a quiet machine; a second run was within a few milliseconds): objects sharing a
CSculptObject in sevens and three materials, each placed and flagged.

| Objects | Bytes | Save | Open |
|---|---|---|---|
| 1 | 22,225 | 9 ms | 29 ms |
| 100 | 57,467 | 11 ms | 40 ms |
| 1,000 | 363,492 | 55 ms | 193 ms |

Each object adds about 340 bytes; the scene of one is mostly its three graphs. Open includes giving the page the first
object's material and stack, and asking a started queue for every CSculptObject (143 of them in the scene of 1,000),
as the app's is: each job is described and given a copy of its material's graph, which is most of the time. Open of
1,000 took 160 ms in the first record, 2026-12-22; what the 33 ms since went on isn't looked into.

Many objects drawn (TestSculptLib with `SCULPT_BUILDER_REPORT`, Release x64, at the end of Stage 3, 2026-12-24, on a
quiet machine; a second run's frames were within 0.6 ms): spheres in a grid in view, made at 4 texels a unit on the
test's thread, coarsely then whole, and the view drawn twenty times. The images and the corners are what grows with the
CSculptObjects.

| Drawn by | Objects | CSculptObjects | Made | Frame | Longest frame | Image bytes | Corners |
|---|---|---|---|---|---|---|---|
| rasteriser | 1 | 1 | 9 ms | 10.8 ms | 12.8 ms | 43,200 | 482 |
| rasteriser | 100 | 1 | 18 ms | 14.6 ms | 14.8 ms | 43,200 | 482 |
| rasteriser | 1,000 | 1 | 447 ms | 77.1 ms | 78.1 ms | 43,200 | 482 |
| rasteriser | 100 | 100 | 1.64 s | 14.9 ms | 16.8 ms | 4,320,000 | 48,200 |
| rasteriser | 1,000 | 1,000 | 18.6 s | 79.1 ms | 81.0 ms | 43,200,000 | 482,000 |
| Vulkan | 1 | 1 | 11 ms | 11.2 ms | 11.4 ms | 43,200 | 482 |
| Vulkan | 100 | 1 | 21 ms | 11.6 ms | 12.6 ms | 43,200 | 482 |
| Vulkan | 1,000 | 1 | 452 ms | 16.9 ms | 17.3 ms | 43,200 | 482 |
| Vulkan | 100 | 100 | 1.64 s | 14.0 ms | 14.2 ms | 4,320,000 | 48,200 |
| Vulkan | 1,000 | 1,000 | 18.6 s | 33.1 ms | 43.7 ms | 43,200,000 | 482,000 |

A frame is the window's tick. A thousand objects of one CSculptObject each draw in 33 ms with Vulkan and 79 ms with
the rasteriser, against 31 ms and 77 ms at the end of Stage 2, and 156 ms and 200 ms in the first record, 2026-12-22.
That was before the renderers' CRenderScene found each editor's mesh by a hash map (CommonLibraries cfdd56733): it
walked every mesh for each editor, twice a frame. What selecting them all adds is under What is selected.

Making is about 18 ms a CSculptObject at this density, a sphere being a mesh of its own: 18.6 s for a thousand, against
16.5 s at the end of Stage 2.

A thousand objects of one CSculptObject take about 130 ms to add (2026-12-24, on a busy machine), each added and placed
by two undo steps of its own, which no command does to so many. Each add walks every object, to find the number in the
new one's name ([`CSculptScene::NewObjectName`]), whether what's selected is an instance ([`CSculptPage::HasInstances`]) and
whether any object hangs from it ([`CSculptBuilder::Added`]). The walks look at the objects through plain pointers
([`CSculptScene::GetPlainAt`]), as holding each one with a Ptr made the thousand take 450 ms.

Many triangles drawn (TestSculptLib with `SCULPT_TRIANGLES_REPORT`, Release x64, 2026-12-24, on a busy machine): leaf
shaped pairs of faces turned every way through a ball, with no material, in one object's mesh and in a hundred objects
of one mesh. The frame in ms:

| Triangles | rasteriser, 1 object | rasteriser, 100 | Vulkan, 1 object | Vulkan, 100 |
|---|---|---|---|---|
| 10,000 | 10 | 12 | 15 | 25 |
| 100,000 | 19 | 17 | 12 | 23 |
| 300,000 | 36 | 30 | 15 | 29 |
| 1,000,000 | 98 | 79 | 29 | 54 |
| 3,000,000 | 273 | 331 | 104 | 143 |

So in a frame of 33 ms Vulkan draws about a million triangles of one mesh and the rasteriser about 280,000.

An image at 4 texels a unit is nearly all the space between its charts, so one at Sculpt's 128 isn't 1,024 times
larger: a sphere of radius 1 has an image of 600 texels a side, 1.4 MB with its levels (`SCULPT_EXPORT_REPORT`). A
thousand of them are 1.4 GB, which a material's largest image and G3's virtual texture are for.

Exporting 100 marble spheres, a CSculptObject each, at 16 texels a unit once they're made (TestSculptLib with
`SCULPT_EXPORT_REPORT`, Release x64, 2026-12-23), 960 faces and an image each:

| Written as | Time | Files | Bytes |
|---|---|---|---|
| a scene file | 0.1 s | 1 | 10,489,252 |
| an OBJ | 0.2 s | 102, with the MTL and the images | 10,444,276 |

Export Maps of one marble sphere, all six maps, with every thread baking (the same report, 2026-12-24), takes 1.2 s at
1,024, 4.5 s at 2,048 and 17 s at 4,096. Nearly all of it is the marble's noise.

In a scene of 1,024 objects a click selects one in 2 ms, and a rectangle round them all selects them in 6 ms
(`SCULPT_SELECT_REPORT`, the same day).

The memory objects take besides their images and meshes (the scene's objects, the builder's records, the drawn
scene's instances) isn't measured by itself.

### Grown things

What trees and rocks take (TestSculptLib with `SCULPT_GROWN_REPORT`, Release x64, at the end of Stage 4, 2026-12-24, on
a quiet machine, with [`NumSculptBakeThreads()`] threads baking, 12). A tree of each species as it's made in Create,
with its own materials at 128 texels a unit:

| Species | Grown | Meshed too | Made coarse | Made whole | Faces | Images | Memory |
|---|---|---|---|---|---|---|---|
| Oak | 0.04 s | 0.1 s | 0.2 s | 1.7 s | 102,342 | 4.3 MB | 46 MB |
| Birch | 0.02 s | 0.1 s | 0.1 s | 3.1 s | 94,932 | 4.5 MB | 34 MB |
| Fir | 0.10 s | 0.5 s | 0.5 s | 1.6 s | 249,311 | 4.5 MB | 83 MB |
| Willow | 0.05 s | 0.2 s | 0.2 s | 1.7 s | 110,950 | 3.5 MB | 38 MB |
| Bush | 0.03 s | 0.1 s | 0.1 s | 0.3 s | 84,402 | 0.9 MB | 25 MB |
| Cherry | 0.02 s | 0.2 s | 0.2 s | 2.1 s | 171,078 | 4.7 MB | 58 MB |

Each column of times is a making of its own, not added to the last: Grown is the stems alone, and Meshed too is with no
material. Coarse and whole are with the materials. So most of a whole tree's time is its bake, and the coarse one that
follows a drag is little more than its mesh. The memory is what the program has more of with the tree made.

A rock of stone at three roughnesses:

| Roughness | Meshed | Made coarse | Made whole | Faces | Images |
|---|---|---|---|---|---|
| 0 | 0.01 s | 0.04 s | 0.6 s | 4,134 | 0.9 MB |
| 0.5 | 0.04 s | 0.09 s | 0.5 s | 4,164 | 0.9 MB |
| 1 | 0.05 s | 0.16 s | 0.8 s | 5,332 | 1.4 MB |

A frame of the view, all of it in view, in a window of 1,350 by 900:

| In view | Rasteriser | Vulkan |
|---|---|---|
| one oak | 44 ms | 21 ms |
| 100 trees, ten of each of ten meshes, 13.7 million triangles | 650 ms | 177 ms |
| 1,000 rocks of one mesh scattered, 4.2 million triangles | 216 ms | 20 ms |

With leaves' faces twice, before they were two sided, the wood had 19 million triangles and took 780 ms and 255 ms. A
wood of a hundred is too slow to turn smoothly with either renderer: nothing is drawn with less detail for being far
off.

Opening a file of ten trees with the app's makers takes 0.1 s to read, 0.9 s until every tree is shown coarse and 9 s
until every one is whole. The file is 88,916 bytes, as it keeps settings alone. It took 21 s before the makers shared
the pool's threads and the unwrap's packing was made faster ([Many objects at once](#many-objects-at-once)).

Exporting the wood of 100 as a scene file takes 0.4 s and 118 MB, as its trees share ten meshes. Ten trees as an OBJ
take 5.9 s and 171 MB in 32 files.

### One view and four

The frame of the active view while the scene changes at each one, as while an object is dragged, with the active view
filling the room and with all four shown. A round is every view shown drawn once. (`SCULPT_GROWN_REPORT`'s `views`,
Release x64, 2026-12-25, a quiet machine, a window of 1,350 by 900, the average of two runs.)

| In view | Drawn by | One: a round | One: a frame | Four: a round | Four: a frame | Longest |
|---|---|---|---|---|---|---|
| 1 sphere | rasteriser | 2 ms | 21 ms | 3 ms | 21 ms | 21 ms |
| 100 spheres | rasteriser | 7 ms | 26 ms | 19 ms | 37 ms | 41 ms |
| 1,000 spheres | rasteriser | 61 ms | 82 ms | 204 ms | 83 ms | 150 ms |
| 100 trees | rasteriser | 652 ms | 674 ms | 2,164 ms | 842 ms | 1,270 ms |
| 1 sphere | Vulkan | 1 ms | 20 ms | 2 ms | 19 ms | 22 ms |
| 100 spheres | Vulkan | 2 ms | 21 ms | 5 ms | 24 ms | 28 ms |
| 1,000 spheres | Vulkan | 38 ms | 55 ms | 138 ms | 47 ms | 82 ms |
| 100 trees | Vulkan | 162 ms | 174 ms | 612 ms | 221 ms | 324 ms |

A window paints no more than sixty times a second, so about 20 ms is the least a frame can be. The spheres are of one
mesh. With four views the active one is smaller, which is why a thousand spheres take no longer.

The other three take turns ([`CSceneViews::GiveTurnsAt`]), so a heavy scene costs the active view a third more at most
and not three times as much. They catch up a tenth of a second after the last change.

### Many objects at once

A tree's bake is mostly its rows, which take 5 to 8 times as long on one thread as on 16, and its unwrap, which is on
one thread: 3.6 s of a birch's 4.7 before [`CBitmapPacker`] passed over rows with no clear run long enough. Growing is
0.02 to 0.10 s, so it is on one thread.

Ten trees were made whole while a setting of an oak was dragged (`SCULPT_GROWN_REPORT`'s `dragvulkan`, Release x64,
2026-12-24, an i9-9900K with 16 hardware threads, four makers, the view drawn by Vulkan). Each row is of one to three
runs, and the longest of anything varies by half from one to the next:

| Rows baked on | Change shown, on average | Longest | Frame, on average | Longest | All whole |
|---|---|---|---|---|---|
| the pool for an object made alone, else its maker | 0.37 s | 0.43 s | 38 ms | 69 ms | 18.8 s |
| a pool of 16 shared | 0.34 s | 0.68 s | 60 ms | 258 ms | 9.0 s |
| a pool of 12 shared | 0.35 s | 0.55 s | 46 ms | 122 ms | 9.4 s |

So the pool has the hardware's threads less the makers': the window's thread waits less for one, and ten trees open as
fast. Frames are a little longer than when most rows were the makers' own, for half as long.

Two other ways were tried. With the pool's threads at a lower priority than the window's the frames were as with 12, but
it would need a call of its own for each system. With that, and coarse jobs' rows on their makers' own threads, a change
took 0.5 s to be shown, from 0.36.

### Makers

How many makers ([`SCULPT_QUEUE_MAKERS`]) was chosen from this (TestSculptLib with `SCULPT_MAKERS_CASE`, Release x64,
2026-12-22, an i9-9900K: 8 cores, 16 hardware threads): spheres in view, one CSculptObject each, at 4 texels a unit,
drawn by the rasteriser. Each is the time from asking for every object coarsely until all are shown, then whole, and
the window's longest frame meanwhile.

| Objects | Makers | Coarse | Longest frame | Whole | Longest frame |
|---|---|---|---|---|---|
| 1 | 1 to 15 | 13 ms | 13 ms | 13 ms | 13 ms |
| 100 | 1 | 724 ms | 21 ms | 751 ms | 22 ms |
| 100 | 2 | 319 ms | 24 ms | 433 ms | 19 ms |
| 100 | 4 | 172 ms | 19 ms | 221 ms | 19 ms |
| 100 | 8 | 114 ms | 28 ms | 145 ms | 31 ms |
| 100 | 15 | 88 ms | 47 ms | 120 ms | 53 ms |
| 1,000 | 1 | 7.4 s | 183 ms | 7.7 s | 177 ms |
| 1,000 | 2 | 3.3 s | 182 ms | 4.4 s | 178 ms |
| 1,000 | 4 | 1.8 s | 225 ms | 2.3 s | 217 ms |
| 1,000 | 8 | 1.1 s | 480 ms | 1.3 s | 428 ms |
| 1,000 | 15 | 3.9 s | 1.08 s | 5.9 s | 1.40 s |

Four makers make a scene of a thousand four times as fast as one, the frame barely longer than the drawing's own
(about 180 ms, the rasteriser's for a thousand objects); eight are faster again but double the frame, as they and the
pool share the machine's 8 cores with the window's thread, and fifteen are slower than four. So Sculpt starts four. The
table was taken before the makers shared the pool.

Two things were found on the way, each first in the table's thousand: CRenderScene's walk took 58% of the window's
thread (frames of 1.2 s, and 87 s to make the scene with four makers, the makers waiting on it), and showing the made
meshes at most 4 ms a tick left them waiting for frames of 180 ms (5.5 s with any number of makers from two). Showing
takes a quarter of the time since the last look now, from 4 to 50 ms ([`CSculptBuilder::ShowMade`]).

ThreadSanitizer (GCC, 64-bit, on Linux) runs the queue's and the builder's tests with no reports. Its first run found
one race: CImage::Changed, in CommonLibraries' SupportLib, took each image's change stamp with a plain `++` on a
global, and the makers make their images at once. It takes the stamp by one atomic add now. The tests wait
`TEST_SCULPT_WAIT_SCALE` times longer under the sanitizer, which runs the makers many times slower.

## Plan's steps

SculptPlan.txt's 24 steps were built on 2026-11-17, each with a note of where it differs from what was proposed;
the baker and cooking on its thread followed on 2026-11-19.  Its later steps, the modifier stack (the bake carrying
the user's modifiers, the Modify tab, its undo and file, the Displacement, the base row's meshing) and the Value and
RGB nodes, were built on 2026-12-20, with three of `EditorPlan.txt`'s steps: files holding their schema, y up, and
the files of the time brought over to both.

| Steps | Built |
|---|---|
| 1-4: the project | SceneViewLib ([`STurntable`], [`CSceneCanvasDraw`], [`CSceneView`]) and TestSceneViewLib; the app with three mains; the isosurface page moved to SculptLib as [`CSculptPage`]; the tab out of WindowInputTester |
| 5-7: the node editor | [`CNumberField`]; [`CNodeEditor`] and [`CNodeBox`], links, selecting, moving, panning, Home. No zoom |
| 8-9: unlinked inputs, Changed | every operator already gave something with an input missing (TestSolidOperatorsUnlinked holds them to it); an input's value is a [`CSolidFlat`]; [`CSolidTexture::Changed`] |
| 10-11: the graph in Sculpt | [`CSculptGraph`], [`CSculptNodes`], SolidShow's table, [`CSculptField`] |
| 12: bake times | coarse at once, whole after 330 ms (above) |
| 13-15: enums, colours, ramps | combo boxes; [`CColourField`] and [`CColourPicker`], [`CSculptValue`]; [`CColourRampBar`], [`CSculptRamp`] |
| 16-18: add, remove, copy; Separate and Combine; undo | the Add menu, [`SolidCopy`]; [`CSolidChannel`], [`CSolidCombine`]; graph copies |
| 19: the panel | shape, show and bake settings. Not the normals |
| 20-22: materials and files | New Material and Weather; the file (now the scene's, [`CSculptScene`]); [`WriteSolidMaterial`] and [`ReadSolidMaterial`] |
| 23: tune the materials | not done as written: each was looked at in Sculpt, which found the view looking from above and the all-mortar box, both mended; the numbers are unchanged |
| 24: clean up | done |

## Not done

- A whole job stopped for a coarse one gives up its maker only once it has finished its unwrap, which isn't stopped part
  way, so a change made while trees are being made whole may wait for that before it's shown.
- A compound of one box that has been moved, or two that don't meet, is meshed as an isosurface, thousands of faces
  where a box's own mesh has twelve: [`CMeshShapeEditor`] knows a box alone by its own mesh and not one placed by a
  [`CShapeTransform`]. The surface is right, only denser.
- A half space has no bounds, so a compound cut by one is meshed in the bounds of what it was before the cut.
- An object whose base reads what is made of others isn't weathered by its own shape but as something flat: the shape
  is made on the maker's thread, where the material's copy can't be given it. No base with an inside reads so yet.
- A displaced primitive's segments aren't greyed in the base row, only said not to be used.
- A rock that its material displaces is meshed by the row's cells, which start at 0.05 whatever its size: too large
  for a small rock until they're made smaller.
- A base whose shape is made from the meshes made of others ([`SR_Made`]) can't be collapsed. No base Sculpt has is one
  yet.
- A tree's leaves may pass into what it grows by, as only its stems go round, and so may a limb that thickens beside
  a wall.
- The trees of a stand all stand at their object's height, and aren't dropped onto uneven ground.
- The Create tab remembers a species' materials apart from its settings. So a species undone, or another chosen in the
  Modify tab, changes the settings the next tree is made with but not the materials it's given.
- A kind of plant chosen while the plant just made is current gives that one the kind's size, in place of the size it
  was dragged to.
- A climber made beside something doesn't climb it until it's added to its surroundings by hand.
- A scatter's places are on its surface's faces. So a change to the surface's mesh, its detail or its being coarse for
  a moment, moves the copies about.
- A material of a scatter that depends on a shape, dirt or wear, is read as it would be on something flat.
- Where a scatter's copies go can't be painted by hand.
- A tile that's collapsed is a plain square: its material is no longer blended or made to repeat, and is read where the
  square lies.
- Export Maps writes on the window's thread, so at 4,096 Sculpt doesn't answer for some seconds, and it can't be
  cancelled once it's writing.
- An object's normals map can't be in tangent space, which most other programs want of a mesh's. Only a tile's is.
- A tree that's collapsed has its bark's grain upright everywhere on its trunk and limbs, as a plain mesh keeps no place
  for its material.
- A Displace over a tree with a material grows the tree before the job can be stopped.
- Until the mesh of an object that's been reset (Reset XForm) is made, the mesh it had is drawn without its turn and
  scale.
- An XForm that's collapsed leaves the shape of what was under it in its place, so dirt and wear stay, but the pattern
  is of the mesh as it is then: a plain mesh keeps no place for its material. A stretched pattern is no longer
  stretched.
- Mirror, Array and Align show nothing until OK, where Max's show what they'd do as their numbers change. Array has no
  Totals side, only each from the last, and Align doesn't turn or scale.
- An export is written on the window's thread, which waits for it.
- An OBJ's images are the colours alone.
- AutoGrid shows nothing on the face under the pointer until the drag begins.
- Displacement re-meshes for every change, even one that leaves the height as it was (a colour), and at the whole
  smallest cell while a setting is dragged.
- The materials aren't tuned: they are to be tried in Sculpt, and what comes of that becomes the starting materials
  in ProceduralLib's SolidMaterials.cpp, with the gallery made again.  Tuning is by eye on a
  screen.
- The node editor doesn't zoom (for now: [Nodes](#nodes)).
- A node can't be linked, added or taken off in the Material tab, as it can from an input's menu in Blender's, and a
  node that feeds nothing isn't in it. Both are done in the node editor.
- A game controller has been tried only through the tests' programmatic devices and recorded events: none was on
  the machine it was built on.  One plugged in while Sculpt runs isn't found until it starts again.
- None of these is in Sculpt: groups of nodes, frames and reroutes, a colour wheel, muting and collapsing nodes, and
  any sculpting with brushes.
- What the title marks as unsaved, an asterisk before the file's name, is taken from Windows programs such as
  Notepad; neither Max's nor Blender's help that was read says how theirs marks it.
- Open refuses a scene file of SupportLib's: File's Import, Stage 3's R4, is to read one.
- The steps' names are Max's where Max has a name for the same edit (Move, Rotate, Scale, Create, Delete, Object
  Properties); the rest are Sculpt's own and not yet confirmed: Setting, Link, Unlink, Move Nodes, Add Node, Delete
  Nodes, Duplicate Nodes, Displacement, Parameter Change, Modifier Stack, Create Compound, Add Operand,
  Extract Operand, Operation, Blend Radius, Order of Operands, Add Surrounding, Remove Surrounding, Create Scatter,
  Pick Surface, Add Copied Object, Remove Copied Object, Species, Rename, Object Colour, Hide, Unhide, Freeze and
  Unfreeze.
- A graph's edit holds the whole graph before and after. An edit for each thing done to a graph (a setting, a link, a
  node added) can take its place later, a kind at a time, the history unchanged.
- What becomes of a reader of an [`SR_Made`] read when that is deleted is left to the first base that has one: it
  keeps showing what it last made, and asks for nothing until it is changed.
