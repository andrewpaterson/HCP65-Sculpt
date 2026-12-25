# HCP65-Sculpt

HCP65-Sculpt is a program for looking at procedural materials on a shape and changing them: a 3D view over a node
editor, as Blender's Shading workspace. A material is ProceduralLib's graph of solid textures; Sculpt shows it as
nodes, bakes it onto a shape meshed as an isosurface, and bakes it again as each number is dragged. It is a
WindowLib application, in its own repository beside CommonLibraries.

It began as the isosurface tab of WindowInputTester (spheres dropped and baked with a checker) and as "a textures
tab" at the end of ProceduralLib's texture generators. On 2026-11-17 it became a program of its own; the tab left
WindowInputTester, which no longer links ProceduralLib, and the view both draw with went to a new CommonLibraries
library, SceneViewLib. Its node editor (the editor, its shortcuts and its widgets) is Blender's; the rest of it
(navigating the 3D view, the command panel, the modifier stack) is 3D Studio Max's, and where both programs have an
answer, Max's is taken.

| Page | Covers |
|---|---|
| [Sculpt Design](design.md) | the page; the graph and its nodes; undo; keys; files; baking on threads and the queue; speed; the plan's steps; what isn't done |

## Its parts

| Part | Where | Is |
|---|---|---|
| The app | `HCP65Sculpt/HCP65Sculpt` | [`CSculptApp`]: the window, its menu bar (File, Edit, Views, Add) over the page, the thread pool and the queue; Windows', X11's and the reference screen's mains |
| SculptEvolver | `HCP65Sculpt/SculptEvolver` | Sculpt's evolver program: brings Sculpt files and exported materials of the version before to Sculpt's ([Evolving a file](design.md#evolving-a-file)) |
| SculptLib | `Libraries/SculptLib` | the page ([`CSculptPage`]) and everything on it: the graph ([`CSculptGraph`]), its nodes ([`CSculptNodes`]), the command panel's tabs ([`CSculptCreatePanel`], [`CSculptModifyPanel`], [`CSculptHierarchyPanel`], [`CSculptMaterialForm`], [`CSculptSettingsPanel`]), the Scene Explorer ([`CSculptExplorer`]), the status bar ([`CSculptStatusBar`]), the view's tools ([`CSculptTool`]) and what moves objects ([`CSculptTransform`]), the bake ([`CSculptBaker`], [`CSculptJob`], [`CSculptQueue`], [`CSculptMaker`]), an object's stack of modifiers ([`CSculptStack`]), the drawn scene ([`CSculptBuilder`], [`CSculptBuilt`], [`CSculptPlaced`]), File's commands ([`CSculptFiles`]), the history ([`CSculptHistory`]) and Preferences' General page ([`CSculptGeneralPage`]), the scene and its files ([`CSculptScene`], [`CSculptInstance`], [`CSculptObject`], [`CSculptBase`], [`CSculptMaterial`]), the user's modifiers as undo and the file keep them ([`CSculptModifiers`]) |
| TestSculptLib | `Tests/TestSculptLib` | the graph, the nodes, the bake and the page, in windows drawn into memory with no screen |

The page is SculptLib's rather than the app's so that it is tested without the app: SculptTestWindow
([`TestSculptLib/SculptTestWindow.h`]) makes a window on WinRefLib's reference screen with Sculpt's font and theme.

Made in CommonLibraries for Sculpt, and used by others since:

| Library | What |
|---|---|
| SceneViewLib | [`CSceneView`] (a canvas with the view's mouse and keys), [`CSceneCanvasDraw`], the scene several views share ([`CViewedScene`]), the four of them and their sashes ([`CSceneViews`]), the turntable [`STurntable`] |
| WindowLib | [`CNodeEditor`] and [`CNodeBox`], [`CNumberField`], [`CColourField`] and [`CColourPicker`], [`CColourRampBar`], [`CCelCanvasDraw`] |
| ProceduralLib | [`CSolidChannel`] and [`CSolidCombine`] (Blender's Separate and Combine), materials as files ([`WriteSolidMaterial`], [`ReadSolidMaterial`]) |
| SupportLib | [`CSolidTexture::Changed`], [`ReadTrueTypeFont`], [`VectorLevelCubic`] (the link's curve, shared with the diff divider), [`ColourRGBToHSV`] |
| StandardLib | [`WriteNamedObjectFile`] and [`ReadNamedObjectFile`]; files holding their schema and [`NamedObjectFileKind`] |

## What it is built on

What is looked at is a stack of mesh modifiers ([`CSculptStack::MakeEditor`]):

- ProceduralLib's [`CMeshShapeEditor`] meshes a [`CShape`]: a sphere or a box alone by its own mesh editor, anything
  else as an isosurface.
- [`CMeshShapeNormals`] gives the mesh the shape's normals ([Isosurfaces](../libraries/procedurallib/isosurface.md)).
- SupportLib's [`CMeshUnwrap`] unwraps it, and [`CMeshBake`] bakes the material into its texels ([Unwrapping and
  Virtual Textures](../libraries/supportlib/unwrapping.md)).

The shapes are SupportLib's ([Shapes](../libraries/supportlib/shapes.md)): a primitive's own, or a compound's, made of
its operands' ([`CShapeUnion`], [`CShapeSmoothUnion`] and the rest).

What's made from settings and a seed, a rock, a tree, a plant or a climber, is a generator of ProceduralLib's
([Generators](../libraries/procedurallib/generators.md)), and so are the places a scatter's copies go
([Scatter](../libraries/procedurallib/scatter.md)).

The Modify tab is SceneViewLib's [`CModifierStackPanel`]. What it adds between the shape and the unwrap is from
SupportLib's Modifier list, is undone with the rest and is kept in the Sculpt file. Its bottom row, the shape, has the
shape's meshing, the isosurface's cells.

The material's Output node has a Displacement, how many times the material's height moves the shape before it's
meshed ([`CShapeDisplaced`]): 0 is the bump alone, and tens show the materials' relief in the mesh itself. A mesh with
no inside, a plane's say, is moved by a Displace modifier ([`CMeshDisplace`]) in its stack.

The material is ProceduralLib's ([Texture Generators](../libraries/procedurallib/textures.md)): the generators and
operators are the nodes, with a Value and an RGB node to link one number or colour to several inputs. The
menu's New Material has each of its materials ([`MakeSolidMarble`] and the rest), File's Weather is
[`MakeSolidWeathered`], and Export Material writes the file another program reads with [`ReadSolidMaterial`].

The view is SceneViewLib's, drawn by Vulkan or the rasteriser
([Scenes](../libraries/supportlib/scenes.md#viewing-a-scene)). Bakes are made on a thread with an object system of
its own and on a pool of threads ([Objects and Threads](../libraries/standardlib/threads.md#in-the-applications)).

## Building, running and seeing it

It needs CommonLibraries checked out beside it. From the folder both are in:

```text
cmake -S HCP65-Sculpt/HCP65Sculpt -B build/HCP65Sculpt -DCMAKE_BUILD_TYPE=Release
cmake --build build/HCP65Sculpt
cd HCP65-Sculpt/HCP65Sculpt/HCP65Sculpt && ../../../build/HCP65Sculpt/HCP65Sculpt
```

It runs from its sources' folder, where its font (`Resources/InterVariable.ttf`) and WinInputLib's device files are
found. A Sculpt file given as the first argument is opened. Without one it opens with an empty scene. The build is 64-bit only on Linux; Visual Studio's solution is `HCP65Sculpt/HCP65Sculpt.sln`
(built with Visual Studio 2019, Release x64, on 2026-12-06).  Both build with the Vulkan headers in CommonLibraries
(`ThirdParty/Vulkan-Headers`): no Vulkan SDK is needed.

| Set in the environment | Does |
|---|---|
| `HCP65_SCULPT_SNAPSHOT=file` | saves the window as a PNG once it has been drawn |
| `HCP65_SCULPT_EXIT` | with the snapshot, closes the window after saving it |
| `HCP65_SCULPT_NO_BAKER` | bakes on the window's thread, in its frames, with the objects' locking off |
| `HCP65_SCULPT_MAKERS=n` | makes the jobs on n threads, from 1 to 64, in place of 4 |
| `HCP65_SCULPT_KEYMAP=file` | reads and writes the keys there rather than in the user's keymap file |
| `HCP65_SCULPT_RECENT=file` | reads and writes Open Recent's files there rather than in the user's Recent.xml |
| `HCP65_SCULPT_SETTINGS=file` | reads and writes the settings there rather than in the user's Settings.xml |
| `HCP65_SCULPT_LAYOUT=file` | reads and writes the panes' layout there rather than in the user's Layout.xml |
| `HCP65_SCULPT_BACKUP=folder` | writes the backups there rather than in the user's AutoBackup folder |

A Sculpt file or a material's file whose classes have changed since it was saved isn't opened, and Sculpt says why.
SculptEvolver brings one of the major version before to Sculpt's ([Evolving a file](design.md#evolving-a-file)). A file
saved before the versions began can't be brought up to date.

HCP65SculptRef (built beside HCP65Sculpt; with Visual Studio it is the Reference|x64 configuration's
`x64\Reference\HCP65Sculpt.exe`) draws the same window on WinRefLib's reference screen, in memory: with
`HCP65_SCULPT_SNAPSHOT` and `HCP65_SCULPT_EXIT` it is how Sculpt is looked at with no screen. Nothing can press a
key or move the pointer in it.

TestSculptLib builds with CMake as CommonLibraries' tests do. What its tests read from the environment:

| Set in the environment | Does |
|---|---|
| `SCULPT_PAGE_PICTURE=file` | saves the page test's window as a PNG |
| `SCULPT_CREATE_PICTURE=file` | saves the creation test's window, with a box and a sphere made, as a PNG |
| `SCULPT_EXPLORER_PICTURE=file` | saves the Scene Explorer's test's window as a PNG |
| `SCULPT_MODIFY_REPORT` | prints how long selecting 1,000 objects, changing a length of them all and undoing it take |
| `SCULPT_EXPLORER_REPORT` | prints how long the tree of 1,000 objects takes to be made, laid out and all selected |
| `SCULPT_PAGE_FILE=file` | saves the file test's page as a Sculpt file |
| `SCULPT_MATERIAL_FILES=folder` | saves a Sculpt file of each starting material on the sphere and on the box, to open in Sculpt |
| `SCULPT_BUILDER_REPORT` | prints, for 1, 100 and 1,000 objects of one CSculptObject and of one each, with each renderer, the time to add them, the time to make them, the view's frame and the bytes of their images and corners |
| `SCULPT_TRIANGLES_REPORT` | prints, for 10,000 to 3,000,000 triangles of leaves in one object and in a hundred, with each renderer, the view's frame; `SCULPT_TRIANGLES_CASE`, 0 to 3, is one of the four alone |
| `SCULPT_GROWN_REPORT` | `trees` or `rocks` prints how long a tree of each species, or a rock at three roughnesses, takes to be made, with its faces and its images' bytes; `frames` the frame of one tree, of a wood of 100 and of 1,000 rocks scattered, with each renderer; `open` how long a file of ten trees takes to open; `drag`, or `dragvulkan`, how long a dragged setting of an oak waits to be shown, and the longest frame, while ten trees are made; `export` how long a wood takes to export, and its size |
| `SCULPT_BAKE_REPORT` | prints every material's bake times on one thread and on the pool, and the page's longest frame with and without the queue's thread, and a displaced job's time whole and stopped |

The node editor on its own is in TestWindowLib (`NODE_EDITOR_PICTURE=file` saves its window).
