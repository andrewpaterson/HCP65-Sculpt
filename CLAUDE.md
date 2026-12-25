# HCP65-Sculpt

A program for looking at and changing procedural materials on a shape: a 3D view over a node editor, as
Blender's Shading workspace.  It needs CommonLibraries checked out beside it (`../CommonLibraries`).

## Layout

- Design pages: `Libraries/SculptLib/Docs/sculpt` (`index.md`: what it is and how to build, run and see it;
  `design.md`: how it works, its speed, decisions and what isn't done); the website gathers them.  Read them first.
- A design page's main classes name it in their headers, one line above the class, `//Design page: Docs/...`
  (`DocsPlan.txt` G1); a new design page adds it to its own.
- A page names a file of its own folder, the one its `Docs` folder is in, by its path in that folder: on
  ProceduralLib's pages [`SolidFlat.h`] and `TexturePlan.txt`, never [`ProceduralLib/SolidFlat.h`].  The site build
  fails on a reference that names a file of the page's own folder with more than that, and a name that files in
  several folders end with is the page's own folder's.
- A class's description, `Name.md` beside `Name.h` (a `##` section a class, a `###` section a member), is made into
  its class page on the website; `../HCP65/Website/DocsPlan.txt` J8 is their standard, and only the classes the user
  names as stable are described.  Before writing or changing a member's description, read its body, then ask the index
  for the uses of what it touches, the fields it writes and the members it calls or is called by (`hcp65index -usages
  <members> <solution.sln>`; `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding what a member's
  description depends on"), and read those bodies too, as far as the effect the text will describe.  Each verb says
  what the member's own body does (sets, adds, returns, frees); an effect elsewhere is named as the code that has it
  ("CMaps::Blit draws it").  A claim the code doesn't settle is marked as unsettled, not written as fact.  Write each
  section as sentences a reader new to the class can follow: a function's starts with a verb saying what its body does
  ("Initialises the map and marks it active", never "The map, active"), though one that only answers a question may
  start with what it returns ("Whether ...", "How many ..."), and no section leaves its reader to work out what a word
  stands for from another section (J9).
- A design page is written as a class's description is (J9): plain sentences a reader new to its subject can follow,
  each verb saying what the code it names does, and a claim the code doesn't settle marked as unsettled.  Its
  paragraphs are short, one idea each and at most about eight lines; things alike (modifiers, checks, cases) go in a
  list, and a subject with several ideas gets a heading of its own.
  It has no Decisions section: a decision is said where its subject is, as what the code does and why (the user:
  "it reads really strangely", 2026-12-20).  Nor does it say who chose what or when ("I asked for", "my ruling",
  "the user's choice", "(decided 2026-12-04)"); something chosen but not yet confirmed is listed in Not done.
- `SculptPlan.txt`: the plan, still being built from; its "Questions for the user" are kept as they come up, and work
  carries on with the answer assumed in brackets.
- `EditorPlan.txt`: the plan for Sculpt as a 3D editor for procedural content, in the style of 3ds Max (approved by the
  user 2026-12-19, built only when the user says).  Its first stage is `SculptPlan.txt`'s modifier stack and Value
  nodes; its questions are E1 to E23, then E24 to E36 found while building Stage 1 (all answered by the user
  2026-12-20), then E37 to E46 found on reading it again, E47 to E51 on planning Stage 2 and E52 to E55 from building it
  (all from 2026-12-22), E56 to E66 on planning Stage 3 and E67 to E75 from building it, and E76 to E83 on planning
  Stage 4, E84 to E87 from building it, and E88 on from Stage 5 (its status lines say which are answered),
  `SculptPlan.txt` having its own.
- `HCP65Sculpt/`: the app.  `Libraries/SculptLib`: its library.  `Tests/TestSculptLib`.
- The texture generators and isosurfaces it shows are CommonLibraries' ProceduralLib
  (`Libraries/ProceduralLib/TexturePlan.txt`, `Isosurface.txt`); shapes and drawing are SupportLib.
- The editor's shell is 3ds Max's (the viewports and navigating them, the command panel, the modifier stack, the
  transform tools, the Scene Explorer, toolbars, menus and keys); node editors are Blender's (the node editor, its
  shortcuts and widgets); where both have an answer, Max's is taken (the user, 2026-12-19, `EditorPlan.txt`'s question
  E1; before that it was Blender's wherever unambiguous, with Max's navigation, 2026-12-06).  What either answers
  unambiguously is done without asking and recorded in the plan as "taken from Max" or "taken from Blender".  Ask only
  where neither has an answer or Sculpt genuinely differs (materials are C++ code, not files).  Explain Blender's
  terms plainly; the user knows 3ds Max, not Blender.
- Old files fail to open (the user, 2026-12-19 and 2026-12-20, `EditorPlan.txt`'s questions E22, E28 and E31): a
  file whose classes aren't as it was written with (a field gained, lost, moved or changed, or a Save's version
  another) fails the whole read, and nothing in Sculpt converts one.  Bringing files to a new version is the job of a
  separate database evolver, CommonLibraries' `CEvolver` (StandardLib's `Docs/libraries/standardlib/evolver.md`; built
  from `SchemaPlan.txt`, deleted 2026-12-22 by CommonLibraries 33310cf00, its last text in 5b9474fdb).
- Sculpt's schema is "Sculpt", at version 8.0 since `EditorPlan.txt`'s E86 (`SculptScene.h`'s `SCULPT_SCHEMA_MAJOR`
  and `SCULPT_SCHEMA_MINOR`; the user, 2026-12-22, `EditorPlan.txt`'s question E38).  Its evolver program is
  `HCP65Sculpt/SculptEvolver`; the rows are SculptLib's `AddSculptEvolverRows`, replaced at each raise.  A change to a
  class a file may hold (a field gained, lost, moved or changed, a Save's version, or what a field means) raises the
  major version in the same commit and comes with the evolver's rule for it; a change to what Sculpt does with the same
  classes raises the minor version.  No file that can't be loaded is kept: a test that needs an old file writes it.

## Building and testing

- `cmake -S HCP65Sculpt -B ../build/HCP65Sculpt -DCMAKE_BUILD_TYPE=Release`, then `cmake --build`
  (`RelWithDebInfo` in `../build/HCP65SculptRelDbg` for profiling).
- Tests build with CMake as in CommonLibraries (`cmake -S Tests/TestSculptLib -B ../build/TestSculptLib64
  -DBASELIB_64=ON`, then `cmake --build` and `ctest --test-dir`).

## Recipes

- Before searching the text for where a C++ symbol is defined, what uses, calls or overrides it, a class's bases and
  derived classes, or the pages that name it, ask the running IDE's index with the `hcp65` tools (`find_symbol`,
  `find_definition`, `find_usages`, `find_pages`, `find_hierarchy`, `find_callers`;
  `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/claude-tab.md`, "Asking the index").  It has unsaved edits, and tells one
  class's `Init` from another's.  A search is still right for what isn't a name: comments, strings, build files,
  assembly, code an `#if` leaves out.  With no IDE open on the code, or no such tools in the session, run `hcp65index
  -usages` or search.
- Before declaring a class or struct that holds other things (a list, a pool, a cache, a buffer kept) or hands out
  memory, look for one that exists: read the facilities page
  (`../CommonLibraries/Libraries/BaseLib/Docs/libraries/facilities.md`) and Collection Choice
  (`baselib/choosing.md` beside it), and run `hcp65index -classes <words> [-holds pointer,count,self] <solution.sln>`
  (HCP65-IDE's `hcp65index`; `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding a class that already
  exists").  If a new one is written all the same, its commit message says what was looked for and why what was found
  wouldn't do (CommonLibraries' `ExistingFacilitiesPlan.txt` step 3).
- Profiling: `perf` and attaching gdb don't work on this machine (`perf_event_paranoid` 4, `ptrace_scope` 1).  Sample
  with an `LD_PRELOAD` library instead: a `SIGALRM` interval timer whose handler writes `backtrace()` to a file,
  symbolised with `addr2line` against the base address in `/proc/<pid>/maps`.  The app sometimes fails to start
  under it: try again.
- Real input: a Xephyr window is allowed for Sculpt (the user, 2026-11-17), driven as HCP65-IDE's `CLAUDE.md` says;
  space XTest events at least about 120 ms apart or they are lost.  If the user closes the window, don't reopen it.
- A private copy of a test folder links its inputs file by file: never symlink a repository folder into it (a
  runner once followed the link into the real repository).

## Working in these repositories

<!-- This section is the same in every Codaphela repository's CLAUDE.md: change them together. -->

- Several Claude sessions work in these checkouts at once, on the main branch (no private branches or worktrees).
  Run `git status` before touching a file and leave other sessions' uncommitted work alone.  Stage and commit only
  your own files, by path: `git add <paths>` and `git commit -m "..." -- <paths>`; never `git add -u`/`-A` or
  `commit -a`, and not `repos.py commit` (it stages everything).  Check `git show --stat HEAD` after.
- Commit messages have no Co-Authored-By line.  Make commits logical: one change each, its tests with it.
- Bring work from a copy into the main checkout with a 3-way merge (`git merge-file`, or `diff -u base mine |
  patch`), never by copying files over it: another session may have changed the target since.
- Before building a step of a shared plan, `git fetch` and read `git log HEAD..origin/<branch>` for the plan's
  files: a session on another machine may have done it.
- Every plan starts with its status lines, before its title: `Status: <state> <date> — <what is done, or why>`, the
  state one of in progress, not started, parked, finished, won't do or reference (a record or rulings), then
  `Next:` and `Waiting on the user:` lines when there are any.  A new plan is written with them, and the commit that
  builds a step of a plan, or parks or ends it, updates them (a finished plan kept as a record has the Status line
  only).  `python3 ../CommonLibraries/plans.py` lists every repository's plans from them (the plan of plans; `-all` adds the finished
  ones).
- The shared build folders (`../build/*`) can hold binaries linked from another session's half-finished edits.  A
  failure seen only there: build the same sources in a private build folder; if that passes, rebuild the shared one
  clean.  Tests rewrite `Output/` in their project folder: run from a copy of that folder when another session may
  be running the same suite.
- Build, run and measure in Release x64 by default; Debug for full test sweeps or chasing a problem.  Say which build
  a number came from.  A speed claim that feeds a decision needs a like-for-like A/B (same commit but the change, in
  the whole test program) judged by instruction counts (callgrind) with the clock beside them.
- Never add or change a `.inspections` file, which turns the Analyse command's checks off for a folder, unless told to.
  Keep one finding out with a `//noinspection <Check>: <reason>` comment, and say if a check looks wrong for the code.
- A decision the user states while planning settles that question only: plan with them, and wait to be told to
  build.
- Put decisions to the user one at a time, each explained plainly (what changes, what it costs), with the
  recommended option first, especially outside their speciality.
- Show images as full `file://` paths to the real files; don't make enlarged copies.
- Every tracked file says what it is (`HCP65/Website/tools/check_files.py`, in the website's build): an item of its
  project (plans and notes too), test data, or a row of the `README.md` of a folder above it, whose table
  (`| Files | Are | From |`) says source, generated (with the command and its inputs) or third-party (with where from
  and which version).
- Code files are LF.  `.sln`, `.vcxproj` and `.filters` keep their own line endings and BOM: most are CRLF with a BOM,
  but some are LF (WindowLib's, the IDE's, LogiCim's, many of HCP65's) and some `.sln` have no BOM.  Edit them as
  bytes, matching the file (`git ls-files --eol` says which), and check `git diff --stat` shows only your lines.
  Test `Input` files are kept byte for byte.
- A thread object (a `CWorkerThreadJobs` or `CNativeThread` field or global) is marked for the Analyse command's
  ThreadRole check (`BaseLib/ThreadRole.h`; CommonLibraries' `ThreadSafetyPlan.txt` step 26): `THREAD_NAME(Name);`
  beside it declares its thread and `THREAD_ROLE(Name);` goes on the line above it; a function handing a job on to it
  through a function pointer has `THREAD_RUNS(Name);` above its declaration, and one waiting for a thread by other
  means (a condition variable) `THREAD_WAITS(Name);`.  A mark goes before a declaration, never in a function's body.
