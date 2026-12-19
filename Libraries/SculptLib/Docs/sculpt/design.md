# Sculpt Design

Sculpt is one page ([`CSculptPage`]) in a window with a menu bar ([`CSculptApp`]). The page shows a material, a
graph of ProceduralLib's solid textures, three ways at once: baked onto a shape in a 3D view, as nodes in a node
editor under it, and through tabs beside them: the modifier stack of what's looked at, and a panel of what isn't the
material's. A change in any of them bakes the material again.

## The page

The page is laid out as Blender's Shading workspace: the view above and the node editor below, a sash between them
(the view has 550 of 1000 of the height to start), and to their right two tabs, as 3ds Max's command panel has them
(SculptPlan.txt M2): Modify, the modifier stack ([`CModifierStackPanel`], shown first), and Settings, the panel
[`CSculptPanel`]. The column is the stack panel's 280 pixels wide ([`MODIFIER_STACK_PANEL_WIDTH`]), and the tab
shown isn't kept in the file. A line over the view says what is drawn, and a line of help.

The Modify tab's stack is the page's mesh editor's ([`CSculptPage::GetMeshEditor`]). Its bottom row is the shape,
named for it (Sphere, Box, Sphere and Box, Sculpted), standing for the two modifiers that mesh it, as 3ds Max shows a
base object; the unwrap and bake at the top aren't listed ([`CModifierStackPanel::SetFixed`]). What is added from
the Modifier list goes between them and is baked onto as the shape is; its distances are shown as percentages of the
shape's size, half the longest side of its bounds ([`CModifierStackPanel::SetSize`]). "Show end result" off with a
row selected shows the stack up to it, still unwrapped and baked, as the unwrap and bake are always shown
([`CMeshModifierStack::SetAlwaysShown`]). The base row's rollout is the shape's meshing, as 3ds Max shows a base
object's parameters: the isosurface's smallest and largest cells and centre tolerance, as percentages of the
shape's size, and its split angle ([`CMeshShapeEditor`]'s parameters; a sphere or a box alone is its own mesh and
doesn't use them). The smallest cell goes down to a hundredth of the size, where two spheres take half a second to
mesh ([`MESH_SHAPE_LEAST_CELL`]); a displaced shape takes far longer (Speed). A bake carries the meshing to the
baker's stack ([`CSculptBake::CopyMeshing`]), and the displacement is averaged over the smallest cell. The faces line
is off ([`CModifierStackPanel::SetCountsShown`]): it would make the stack's output on
the window's thread. With a baker, a change in the tab keeps the mesh drawn until the baker's is shown
([`CSceneCanvasDraw::KeepMesh`]), as the view would otherwise make the stack's output then and there, bake and all.

The view is SceneViewLib's [`CSceneView`] with 3D Studio Max's buttons and keys (SVB_Max, my decision of
2026-12-06; the rest of Sculpt follows Blender). The middle button's drag pans; with Alt it turns the view about its
target, with Shift too only the way it first moved; with Control+Alt it zooms, up nearer. The wheel zooms towards
the point under the pointer ([`STurntable::ZoomAbout`]). Z fits the shape to the view the way it looks, as Max's
Zoom Extents ([`CSceneCanvasDraw::ZoomExtents`]), and Home puts the view back where it started. Each drag, run of
the wheel, Z and Home can be undone with Shift+Z and redone with Shift+Y, apart from the material's undo
([`CSceneCanvasDraw::KeepView`]). The up arrow starts walking, as Max's Walkthrough: W, A, S, D (or the arrows) walk
level; Space (or Shift+up) rises and the right button (or C, or Shift+down) falls; Q rolls left and E right
([`STurntable::Roll`]); a step every frame while a key or the right button is held. The left button's drag looks
about from the eye ([`STurntable::Look`]) and Shift+Space looks level and unrolled; Z walks slower, ] and [ change
the step; Esc ends it, and the walk is one change for undoing. R switches between Vulkan and the
rasteriser. These keys are the view's commands, read in its contexts, "3D View" and "Walking", so they reach the
view while it has the focus, or while the pointer is over it and what has the focus doesn't take typing; the right
button is one of Fall's keys while walking, so it too can be moved or taken away. They can be changed (see
[Keys](#keys)). Otherwise the left button is for what is being worked on, not for the view: a click drops a sphere a
unit in radius where the pointer is, on the plane of the screen through what the view turns about
([`CSculptPage::Clicked`]). The spheres dropped are joined by a smooth
union ([`CShapeSmoothUnion`], blending half a unit), and Delete or X takes them all away.

The Settings panel chooses what the material is looked at on, what of it is shown and how it is baked:

| Setting | Choices |
|---|---|
| Shape | a sphere (the start), a box, the two met (the box turned so its sides aren't square to the texture's axes), or the spheres dropped; clicks drop nothing on the others |
| Show | the bake (colour shaded by its height's relief); the colour alone (no relief); the height, shine, gloss or glow as greys; Lit Bumps (the colour, its height's bumps lit by the renderer); or Normals (the height's normals as colours) |
| Bake | the most samples each way in a texel, how strongly the height shades it, and the light's direction |
| View | the look speed: how fast the left button's drag looks about while walking, 0.1 to 4 times what orbiting turns (1 to start); it bakes nothing and isn't kept in the file |

A channel is shown by baking a [`CSolidChannel`] of the material; the colour alone is the material baked with no
relief. Lit Bumps bakes the height's tilted normals, in the mesh's space, as the material's bump image (CMeshBake's
mbNormals, which [`CSculptBake`]'s meNormals asks for) and no relief in the colour; the renderer lights each pixel by
them, as Blender's Material Preview does. The scene has no lights, so it's the renderers' default light, over the
camera's shoulder, which moves as the view turns. Normals bakes the same normals as the colour instead (CMeshBake's
mbNormalColours): x, y and z as red, green and blue, -1 at 0 to 1 at 255, so a sphere's top is (128, 255, 128) and
its front, +z, (128, 128, 255); its material is unlit (mbUnlit), so both renderers draw the colours as they are,
whatever the light, as the view turns. y is up, in the materials (bricks' courses, wood's grain, moss on what faces up),
the shape and the view, as in scenes and games (`EditorPlan.txt` F7, 2026-12-19; before then the materials were z up
and the shape was stood up in the view): the view turns about y and the shape's front, +z, faces it at the start. A
box's top and bottom are kept off the tenths of a unit, where bricks' courses meet, as a face lying in the mortar
between two courses is all mortar.

## The graph

[`CSculptGraph`] is a material as nodes: a [`CSculptNode`] for the output (no texture; its one input is what the
material is) and one for each texture, each with where its box is in the editor. The textures are the material; the
graph is how they are looked at. ProceduralLib's [`CSolidTexture`] knows nothing of editors, so where a node is
lives in Sculpt.

A texture's inputs are found from its Class(): its texture pointers, less any SolidShow's table hides. A link from
a node to an input is that input pointing at the node's texture. An input is never NULL: with no link it points at
a flat texture of its own ([`CSolidFlat`]), which is the input's value and not a node ([`CSculptGraph::IsValue`]).
So a saved material is nothing but textures, and a program reading one needn't know of values. When a graph is
made, inputs that point at nothing, or share one flat, are each given their own.

A node can't be linked to an input of itself or of anything it is made from, however far down, and the output feeds
nothing. Nodes not linked through to the output are kept and do nothing, as Blender's.

[`CSculptGraph::Copy`] is another graph of copied textures, linked as this one's, its nodes in the same order and
places: what undo keeps. Textures are copied by [`SolidCopy`]: the class's new texture given the old one's plain
fields, its inputs and, of a ramp, its keys. A cavity ([`CSolidCavity`]) can't be added from a menu (its shape is
one a node can't give it) but is copied with its shape, so Duplicate copies a Cavity node and Undo puts back its
reach.

## The nodes

[`CSculptNodes`] shows the graph in WindowLib's [`CNodeEditor`] and is the editor's [`CNodeEditorListener`]: a link
made, taken off or refused, and nodes moved, deleted, copied or added, are the graph's. The editor holds its boxes
and links itself, as a tree holds its rows, and knows nothing of textures.

A node's rows come from its texture's Class(), so a new operator needs nothing written in Sculpt. Each field a node
can show is a [`CSculptField`], whose component is a number field for a number, three for a vector (or one colour
field for a vector the table says is a colour), a tick for a bool and a combo box for an enum
([`CSculptField::Kind`]). A setting changed is put in the texture, the texture is
told ([`CSolidTexture::Changed`], which remakes a placement's axes, a slope's direction and a ramp's key order) and
the material is baked. What Class() doesn't say is SolidShow's table ([`SculptLib/SolidShow.h`]), by class and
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

A linked input has no value of its own to change (Blender's way, the user's choice of 2026-12-19). A number or a
colour to link to inputs is a node of the Input kind, first in the Add menu as Blender's: Value, a number from 0 to
1 that is a grey raised by it as an input's own number is ([`CSolidValue`]), and RGB, one colour ([`CSolidColour`]),
its row a colour field. One feeds any number of inputs, so one number can drive several. They aren't flat textures,
which the graph takes for inputs' own values ([`CSculptGraph::IsValue`]), so they stay nodes when the graph is
copied, undone, saved and exported, and come back as nodes from both files.

Nodes are added from an Add menu ([`CSculptNodes::MakeAddMenu`]): the menu bar's, and the editor's own at Shift+A
or the right button, under the pointer. X or Delete removes the selected nodes (never the output), each input they
fed having its own value again; Shift+D copies them. After either, the editor's boxes are made again from the graph
([`CSculptNodes::Rebuild`]), keeping where they were. Adding a node bakes nothing: the material is the same until
it is linked in. Nodes not yet placed are arranged by SupportLib's layered graph layout ([`CGraphLayout`],
[Graph Layout](../libraries/supportlib/graph-layout.md)): in columns by their longest path to the output, the output on
the right, each column ordered to cross fewer links and its nodes level with what they feed
([`CSculptNodes::Arrange`]).

Every socket is one colour: Blender's link carries one thing and a texture node has a socket for each, but ours
carries a whole sample (colour, height, shine, gloss, glow) and an operator reads the lot. Taking one channel out,
or putting channels from several textures together, is [`CSolidChannel`] and [`CSolidCombine`].

## Undo

Undo keeps the graph, not the changes: [`CSculptNodes`] keeps a copy ([`CSculptGraph::Copy`]) after every change,
the first the graph as given. Undo shows a copy of the one before, so the graph is then another object; redo the
one after; a change after an undo forgets what was undone. Settings changed within half a second of each other are
one step, so a drag is one. Control+Z and Control+Shift+Z, and the Edit menu: the keys give the standard Undo and
Redo, so a field being typed in undoes its own typing, and the page, or with nothing focussed the window's content,
undoes the graph. Dropping a sphere, clearing them and weathering the material are steps too: the history says
when it keeps a step and when it shows one (the kept and shown events of [`CSculptNodes`]), and the page keeps the
spheres and the user's modifiers as they were beside each step ([`CSculptStep`]; shapes are never changed once made,
nor are the modifiers' values, so the steps share them). Each change in the Modify tab is a step, as in Blender's one
history: a modifier added, removed, moved, turned off or on, or a parameter changed, a parameter dragged being one
step as a setting is ([`CSculptNodes::KeepChange`]), and so is the base row's meshing. The stack is kept as values
([`CSculptModifiers`]: the base row's parameters, then each of the user's modifiers' class, flags and parameters),
and an undo gives the stack new modifiers made from them, so the Modify tab is
told the stacks changed ([`CModifierStackPanel::StacksChanged`]). "Show end result" isn't a step, nor kept in the
file: it says what's looked at, not what's made. Weather gives the editor another graph as a change ([`CSculptNodes::ChangeGraph`]). Opening a file and New
start the history again and aren't undone, as Blender's. The view's changes are undone on their own, with Shift+Z.

## Keys

Every key is a command in the window's command set ([`CSculptApp::MakeCommands`]), and the menus are made from
them, so they show the user's keys: File's Open, Save, Save As, Export Material, Weather and Exit (Control+O,
Control+S, Control+Shift+S and Control+Q, as Blender's); Edit's Undo, Redo and Preferences; the view's (View.* and
Walk.*, SceneViewLib's); and the page's Shape.Clear (Delete and X in the 3D View context,
[`CSculptPage::AddCommands`]). Edit > Preferences... opens a settings dialog with WindowLib's Keymap page, the HCP65 IDE's
([`CKeymapPage`]), its groups File, Edit, View (3D View), Walk (Walking) and Shape
([`CSculptApp::PreferencesCommand`]). Its OK binds the keys and writes those the user changed to
%APPDATA%\HCP65Sculpt\Keymap.xml on Windows or ~/.config/HCP65Sculpt/Keymap.xml on Linux, Sculpt's own, not the
IDE's; HCP65_SCULPT_KEYMAP names another file. The file is read as Sculpt starts ([`CSculptApp::BindKeys`]); one that
can't be read is logged and the defaults kept. The groups and the file's place are SculptLib's
([`GetSculptKeymapGroups`], [`GetSculptKeymapFile`]), so the tests reach them. New's and Add's menu items aren't
commands. The line of help over the view says the keys the commands have now, made again at start and after
Preferences' OK ([`CSculptPage::KeysChanged`], from [`CSceneView::AppendHelp`]), and so does the status while walking.
A game controller's buttons and sticks can be given to any command there too ("Gamepad A", "Gamepad Left Stick Up";
[`CComponentInput::AddGamepads`]), none by default; a stick given to a way of walking walks as fast as it's pushed.
On Linux a controller is read from the kernel's event device, so the user must be able to open it (the `input` group).

With a graph kept for every change there are too many objects to validate them all at each change, so the tests'
window turns the objects' validation off while it is there and validates once at the end. The app does the same
while it runs (its own reason is the text's glyphs).

## Files

A Sculpt file is a [`CSculptDescribedDocument`]: the graph with its nodes where they were, the spheres dropped, the
user's modifiers and the shape's meshing ([`CSculptModifiers`], each modifier's class, flags and parameters and the
base row's parameters, written by its own Save so the file holds no modifier objects; a file written before the
meshing was kept meshes as Sculpt always had), the material's displacement, the panel's settings and the view, written as the named object of a chunk file of objects with field descriptions
([`WriteNamedObjectFile`]; DRG, as every object file), so a file still opens once a class in it gains a field
(StandardLib's objects.md, "Files that describe themselves"). The view is a subclass's, [`CSculptViewDocument`], from
before files had descriptions, and the modifiers are another's, [`CSculptDescribedDocument`], below it: a file
without descriptions is read field by field as its classes name them, and SculptUpgrade reads such files, so the two
classes they hold stay as they were and what Sculpt keeps from now on goes on [`CSculptDescribedDocument`], which
gains fields freely (`EditorPlan.txt`'s E32). A file holding one of the two opens with no modifiers and no
displacement. A file without them was written by an older Sculpt, before y was up, and isn't opened:
[`CSculptPage::Open`] asks [`NamedObjectFileKind`] before anything is read, and the app says to bring it over with
SculptUpgrade ([`SCULPT_OLD_FILE`]; `EditorPlan.txt` F7 and F8). Nothing in Sculpt turns a file. The view opened is a
change Shift+Z undoes ([`CSceneCanvasDraw::SetView`]). Not kept: the history for undo. The classes a file may hold are
added as the page is made ([`AddSculptConstructors`]): with the baker running, objects are shared between threads and
no constructor may be added.

A Sculpt file and a material's are both DRG files, so neither is let to be written over by the other without being
chosen. A material's file opened is imported, as Blender imports: Save doesn't write to it, but asks, starting beside
it as untitled.DRG, as Blender names a file not yet saved. Export Material starts at the material file last exported
to or imported, or else beside the Sculpt file as its name and " Material" ([`SculptExportFilename`]), never at the
Sculpt file itself; the chooser asks before replacing any file. File's Open, Save, Save As and
Export Material each ask for a file from the window's tick, not from the click, as a dialog reads the input itself.

Export Material ([`CSculptPage::ExportMaterial`]) writes the material alone with ProceduralLib's
[`WriteSolidMaterial`], which another program reads back with one call, the displacement with it ([`ReadSolidMaterial`]'s
`pfDisplacement`); nodes not linked through to the output aren't in it. Open ([`CSculptPage::Open`]) reads either kind of file. File's New is a menu of ProceduralLib's six
materials ([`MakeSculptMaterial`]); Weather ([`CSculptPage::WeatherMaterial`]) weathers the material there is, on
the shape shown, giving it Cavity nodes of that shape.

SculptUpgrade (`HCP65Sculpt/SculptUpgrade`, [`SculptUpgradeFile`]) brings a file written before y was up over, run by
hand on the files named to it (`EditorPlan.txt` F8; questions E22 and E31). It reads the file the old way, as the
classes still read a file without descriptions, turns it, keeps the file as it was beside it (its name and
[`SCULPT_UPGRADE_KEPT`]) and writes it again with descriptions. Turning ([`SculptTurnObjectsUp`]) visits every object
the file's named one reaches, once each, and turns none unless all can be: a point or direction (x, y, z) becomes
(x, z, -y), for the sculpted spheres, the boxes and spheres a Cavity is of, and the light; each texture's own space is
turned with the world (its origin by the turn R, its axes as a matrix by R A R^T), and a value in it as a point is (a
slope's direction; a brick's size, its height and depth swapped). With F7's code, which turned a gradient's rings,
a texture then samples at a turned point what it did at the point before (bricks count their layers in depth from the
other side), but a noise or cells: a placement as it starts turns into itself, so a noise stays where it is in space,
the same in kind on the turned shape. A material
made by ProceduralLib's functions turns into what they make now, which the tests check for all six and a weathered
one, everywhere they sample. A shape Sculpt never makes (a half space) isn't guessed at, and a file holding a class
neither file may isn't read.

## Baking

What the view shows is a mesh editor whose stack meshes the shape, gives it the shape's normals, runs the user's
modifiers, unwraps it and bakes the material onto it ([`CSculptBake::MakeEditor`]). A [`CSculptBake`] describes one
bake (the shape, the texture, the density, the samples, the relief, the light, the user's modifiers) and gives a stack
its settings ([`CSculptBake::Apply`]). Sculpt's own four modifiers are found in a stack by where they are, two at the
bottom ([`SCULPT_SHAPE_MODIFIERS`]) and two at the top ([`SCULPT_BAKE_MODIFIERS`]), not by their classes, as the
user may add an unwrap of their own; the user's are between them ([`CSculptBake::UserModifierIndex`]).

The material's Output node has a Displacement, as Blender's material has "Displacement and Bump" (Blender's Material
Output node takes a displacement; 3ds Max's Displace modifier is a mesh's, `SculptPlan.txt` M6). It is how many times
the material's height moves the shape out along its normal before it's meshed: the bake is given ProceduralLib's
[`CShapeDisplaced`] over the panel's shape ([`CSculptPage::DisplaceShape`]), sampling the height over the smallest
cell, so the octree makes the relief and the shape's normals follow it, and the bake's relief and Lit Bumps still
shade what's finer. 0, as a material starts and as File's New gives one, is the bump alone, and meshes the shape
itself; so does a material whose height moves it nowhere (marble), so a primitive is still its own mesh. The
heights are in world units and the materials' are a thousandth or so, so the field runs 0 to
[`SCULPT_DISPLACEMENT_MAX`] (`EditorPlan.txt`'s E33). It's the material's, so it's a setting of the graph's history
([`CSculptNodes::SetDisplacement`], kept beside each step's graph) and is in the Sculpt file and Export Material's file;
it isn't a field of the graph or its Output node, as files without descriptions hold those (E32). With a baker, the
copy of the graph it's given is what the shape is displaced by, so the baker's thread samples its own textures.

A change of the shape, the material or the panel is baked at once at a quarter of the density (32 texels a unit, a
sixteenth of the texels) with one sample a texel, and at the whole density (128 texels a unit, the panel's samples)
once nothing has changed for 330 ms ([`CSculptPage::Rebake`], posted with [`CWindow::PostAfter`]; a new change
cancels the post). The status line says "coarse" while the coarse bake is shown.

Two kinds of threads make a bake, and both are the app's:

- **The pool.** A bake's rows are shared among a [`CWorkerThreadJobs`], one thread for each the hardware runs at
  once ([`CSculptPage::SetJobs`], [`CMeshBake::SetJobs`]). The image is the same byte for byte. Its threads aren't
  registered with the object system, so a texture's [`CSolidTexture::TextureSample`] and a shape's
  [`CShape::Distance`] must not copy, assign or let go of a [`Ptr`]: a Debug build reports one that does, and
  TestSculptBakeJobs bakes every starting material that way. How this is safe is on [Objects and
  Threads](../libraries/standardlib/threads.md#using-objects-from-threads).
- **The baker.** [`CSculptBaker`] is a thread with an object system of its own ([`ObjectsWorkerInit()`]) that
  makes each bake's mesh ([`CSculptBake::Make`]) behind the window. The page gives it the bake with a copy of the
  graph and of the user's modifiers that are on and shown ([`CSculptBake::CopyModifiers`]: each made again of its
  class from SupportLib's Modifier list and given its parameters, [`CopyListedMeshModifier`]), so the page may go on
  changing its own, and leaves the view showing the last mesh. The thread copies the modifiers again, into its own
  object system, so the stack it makes the mesh with, which a modifier may write to as it runs, is all its own. The baker's thread
  makes the mesh and cooks it as the renderer wants it ([`CCookedMesh`]); both are adopted by the main object
  system ([`ObjectsAdopt`]) before the bake is said to be baked. The page looks every 2 ms
  ([`CSculptPage::ShowBaked`]), makes the newest mesh made its stack's output ([`CMeshEditor::SetOutput`]) and
  gives the view the cooked mesh ([`CSceneCanvasDraw::SetCooked`]); with Vulkan only the copy to the graphics card
  is left to the window's thread.

The baker makes one bake at a time and keeps one waiting ([`CSculptBaker::Bake`]). A bake given while another waits
takes its place and that one is dropped, as it is already out of date. One at the whole density being made is
stopped ([`CSculptBake::Stop`], through [`CMeshBake::SetStop`]); a coarse one is finished, so something shows while
changes keep coming. A bake's state ([`ESculptBakeState`]) and its stop are the only things both threads write.

The objects' locking ([`ObjectsLocking`]) is on while the app runs with a baker. [`CSculptBaker::Stop`] waits for
the thread and must not be called from a Free, as the thread may be waiting for the objects' lock a Free holds; the
app stops it when the window closes. `HCP65_SCULPT_NO_BAKER` turns the baker and the locking off: the page's stack
then bakes when the view next asks for its mesh, in the window's frame.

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

On 2026-11-17 I found Sculpt "extremely slow" in use. Measured in the running app (the starting marble, a
1080 by 400 view, a GTX 1050 Ti, 24 hardware threads; the build not recorded), and what was done:

| Found | Done | After |
|---|---|---|
| The node editor repainted its whole back at every layout of the window: half the time of turning the view | repaints only when a link's ends or its size change ([`CNodeEditor::GetPaintedState`]) | turning the view about 10 ms a frame |
| Vulkan's frame was read back from write-combined memory: 8.4 ms | host-cached memory | 0.4 ms |
| A coarse bake took the panel's samples | one sample a texel | |
| Every change baked coarsely on the window's thread, about 100 ms (9 changes a second while dragging), and the whole bake held the window for about 1.7 s | the bake's rows on the pool (with the machine busy with other work) | coarse 124 to 13 ms, whole 2.3 s to 0.18 s |

Left then, the whole bake still held the window for under a fifth of a second. On 2026-11-19 the baker took every
bake off the window's thread: the window's longest frame while marble is changed and baked went from about 70 ms to
13 ms (TestSculptLib's page test with `SCULPT_BAKE_REPORT`), the 13 ms being the new mesh cooked and given to the
renderer. Cooking on the baker's thread followed; a sphere's mesh is too small for it to show, and the longest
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
noise are the slowest to sample. So a change with displacement on takes seconds on the baker's thread, the coarse
bake too, as the coarse density is the bake's, not the meshing's; the window stays live, showing the last mesh
(`EditorPlan.txt`'s E34). M5's rollout, the shape's cells, is where detail is traded for speed.

## The plan's steps

SculptPlan.txt's 24 steps were built on 2026-11-17, each with a note of where it differs from what was proposed;
the baker and cooking on its thread followed on 2026-11-19.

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
| 20-22: materials and files | File's New and Weather; [`CSculptDocument`]; [`WriteSolidMaterial`] and [`ReadSolidMaterial`] |
| 23: tune the materials | not done as written: each was looked at in Sculpt, which found the view looking from above and the all-mortar box, both mended; the numbers are unchanged |
| 24: clean up | done |

## Decisions

- **A program of its own** (my decision, 2026-11-17). Looking at materials isn't a tab in WindowInputTester: it is
  HCP65-Sculpt, its own repository, with WindowInputTester as its inspiration; the isosurface tab comes out of the
  tester. The view both draw with goes to SceneViewLib, its turntable a plain struct so it is tested without a
  window. Two repositories can't share a source file, so what both want went to CommonLibraries and the rest (the
  app's start, about 500 lines) was written again.
- **Blender where it is unambiguous** (my decision, 2026-11-17). Its layout, the view's buttons, nodes, links,
  unlinked inputs as fields, Shift+A, X, Shift+D, number fields, the colour ramp, the picker, undo keys, node
  titles and one file are all taken from Blender without asking; only where Blender has no answer am I asked.
  Blender is followed as the more used now; I know 3D Studio Max.
- **A material is a configuration, not code** (my decision, 2026-11-17). No C++ is written out to paste in: a
  material is data saying what to call with what settings, per node (the graph itself, each node naming its
  operator and holding its settings), which may be written to disk. ProceduralLib's material functions stay as a
  help to programmers.
- **Baked, not drawn live** (2026-11-17). Blender works a procedural texture out per pixel on the graphics card;
  ours is baked into the mesh's texels on the processor, coarse at once and whole after a pause, from the step 12
  times.
- **An input's value is a flat texture** (2026-11-17, step 8). Not a new field on every operator: a saved material
  is only textures.
- **Settings from Class()** (2026-11-17). A node's rows are made from its texture's Class(); only what Class()
  can't say is in SolidShow's table, so a new operator needs nothing in Sculpt.
- **The node editor holds its nodes** (2026-11-17, step 7). Not an interface asked for what nodes there are:
  whoever owns them adds boxes and links and is told of changes through a listener; a node's settings are real
  components.
- **Undo keeps copies of the graph** (2026-11-17, step 18), and settings changed within half a second are one
  step. The spheres are kept beside them (2026-12-06).
- **Opening a file starts the history again** (2026-12-06, taken from Blender), and so does New: neither is undone.
- **No zoom in the node editor for now** (my decision, 2026-11-17). A node's settings are WindowLib components, drawn
  at one size; zoom would mean fonts at several sizes and every component's measurements scaled. Pan and Home only;
  not to be offered again unless a material doesn't fit.
- **No reader for enums saved at the old size** (my decision, 2026-11-17). Step 13 found StandardLib registering an
  enum field as 16 bytes where it is 4, so saving read and loading wrote 12 bytes past it; it passes the enum's
  size now. Objects with enums saved before don't load; I probably have none.
- **The materials are tuned by me** (2026-11-17: "I'll try"). Tuning is by eye on a screen.
- **Trying it by hand in Xephyr** (my decision, 2026-11-17). It found two faults: a real Control+Z arrives only as
  the window's undo command ([`CWindow::InputCommand`]), never as a Z key, so undo is bound to the command, and a
  test calling the action itself hides this; and Vulkan lost the device on a whole bake whose size wasn't a power
  of two, as a GPU halves mip levels rounding down and ours rounded up ([`CTextureLevels::Init`]'s round down).
  Tried again 2026-12-06 (Shift+click and the file choosers), it found two more: Shift and the left button reach a
  component as [`CIC_StartDragSelect`], not a press, so the node editor takes that too
  ([`CNodeEditor::StartDragSelect`]); and no file opened while the baker ran, as Sculpt's constructors were added
  as a file was read, which isn't allowed once objects are shared between threads; the page adds them as it's
  made.
- **The bake on threads** (my decision, 2026-11-17, by asking for the thread safety plan's step 17). The cost is
  threads in SupportLib's bake with no [`Ptr`] copied on them.
- **The baker on by default** (my decision, 2026-11-19), with the objects' locking on while the app runs (a pointer's
  copy on the window's thread about 25 ns against 12); `HCP65_SCULPT_NO_BAKER` turns both off.
- **A cavity is copied with its graph** (my decision, 2026-11-19), so Duplicate copies a Cavity node and Undo puts
  back its reach.
- **The page polls for a finished bake every 2 ms** (my decision, 2026-11-19: "fine as it is"). WindowLib has no way
  for another thread to wake a window, and none is to be built for this.
- **The baker's thread cooks the mesh** (my decision, 2026-11-19), as Sculpt's scenes will get larger.
- **Not in it** (2026-11-17): groups of nodes, frames and reroutes, a colour wheel, muting and collapsing nodes,
  and any sculpting beyond dropping spheres.

## Not done

- Displacement re-meshes for every change, even one that leaves the height as it was (a colour), and at the whole
  smallest cell while a setting is dragged (`EditorPlan.txt`'s E34).
- The materials aren't tuned: mine to try in Sculpt. What I send or name becomes the starting materials
  in ProceduralLib's SolidMaterials.cpp, and the gallery is made again.
- The node editor doesn't zoom (decided above, for now).
- A game controller has been tried only through the tests' programmatic devices and recorded events: none was on
  the machine it was built on.  One plugged in while Sculpt runs isn't found until it starts again.
