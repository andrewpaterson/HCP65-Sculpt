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
#ifndef __SCULPT_BUILDER_H__
#define __SCULPT_BUILDER_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "SceneViewLib/SceneCanvasDraw.h"
#include "SculptJob.h"
#include "SculptScene.h"


//What a CSculptBuilder keeps for one CSculptObject whose base makes a mesh: its editor, whose stack is the object's
//(the Modify tab's, for the current object's), and which of the jobs asked for it was asked last and which is shown.
class CSculptBuilt : public CObject
{
CONSTRUCTABLE(CSculptBuilt);
DESTRUCTABLE(CSculptBuilt);
public:
	Ptr<CSculptObject>	mpObject;
	Ptr<CMeshEditor>	mpEditor;
	size				muiAsked;  //The revision of the last job asked for it; 0 for none.
	size				muiShown;  //The revision of the job whose mesh is its editor's output; 0 for none.
	bool				mbCoarseAsked;  //The last job asked for is coarse: the whole one is still to ask for.
	bool				mbCoarseShown;  //The mesh shown is coarse.
	bool				mbMeshShown;  //Its editor's output is a mesh a job made, which its objects are drawn with.

	void	Init(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor);
	void	Class(void) override;
	void	Free(void) override;
};


//What a CSculptBuilder keeps for one object of the scene: its CInstance in the drawn scene, with one connection, which
//hangs from its parent's, and the CSculptBuilt of its CSculptObject (NULL for a base of no mesh).
class CSculptPlaced : public CObject
{
CONSTRUCTABLE(CSculptPlaced);
DESTRUCTABLE(CSculptPlaced);
public:
	Ptr<CSculptInstance>	mpInstance;
	Ptr<CSculptBuilt>		mpBuilt;
	Ptr<CInstance>			mpDrawn;
	bool					mbInScene;  //mpDrawn is in the drawn scene: from its CSculptBuilt's first mesh shown.

	void				Init(Ptr<CSculptInstance> pInstance, Ptr<CSculptBuilt> pBuilt);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CConnection>	GetConnection(void);
};


//Keeps SupportLib's scene, the drawn scene, in step with Sculpt's (EditorPlan.txt F2b): for each object a CInstance
//(CSculptPlaced), placed where its position, rotation and scale put it from its parent's, hidden when the object is;
//and for each CSculptObject whose base makes a mesh, a mesh editor (CSculptBuilt), which two objects of one
//CSculptObject share, as Max's instances share their object.  The current object's CSculptObject has the page's
//editor, the Modify tab's (SetCurrent); every other one has an editor of its own, made by CSculptJob::MakeEditor,
//transient, as nothing saves it, and given its CSculptObject's modifiers (Sync) before a job is described from it.
//
//The page tells it of every change it makes to the scene (Added, Removed, Placed, FlagsChanged, Reset), describes a
//job for a CSculptBuilt and gives it here (Asked) before the queue: each job's revision is one more than the last
//asked for of any object.  ShowMade, at the window's ticks, shows what the queue has made: a job's mesh is its
//editor's output (CMeshEditor::SetOutput) and the view is given it cooked (CSceneCanvasDraw::SetCooked), if it was
//asked for after the mesh shown; one asked for earlier is let go.  So a coarse mesh shows while the whole one is made,
//and nothing older than what is shown ever shows.  An object's CInstance goes into the drawn scene with its
//CSculptBuilt's first mesh shown, so nothing asks a stack in the drawn scene for a mesh it hasn't been given: the
//renderer would make it on the window's thread (CRenderScene::Update).
//
//A matrix is made from the position, then the rotation as three angles in radians, about x, then y, then z (Max's
//Euler XYZ), then the scale (LocalMatrix); with vectors on the left, as SupportLib's matrices are, the scale is the
//first row of the product.  The drawn scene makes the world matrices from the connections' each frame
//(CScene::UpdateConnections).
//Design page: Docs/sculpt/design.md
class CSculptBuilder : public CObject
{
CONSTRUCTABLE(CSculptBuilder);
DESTRUCTABLE(CSculptBuilder);
protected:
	Ptr<CScene>				mpDrawn;
	Ptr<CSceneCanvasDraw>	mpDraw;  //What draws mpDrawn: given the meshes cooked, and told which to keep.
	CArray<CSculptBuilt>	mapBuilt;
	CArray<CSculptPlaced>	mapPlaced;  //In the scene's order.
	CArray<CSculptJob>		mapJobs;  //Asked for and not yet shown, let go of or dropped, the oldest first.
	Ptr<CSculptObject>		mpCurrent;  //Whose editor is mpCurrentEditor.
	Ptr<CMeshEditor>		mpCurrentEditor;
	size					muiRevision;  //The newest job's revision.

public:
	void					Init(Ptr<CSceneCanvasDraw> pDraw);
	void					Class(void) override;
	void					Free(void) override;

	Ptr<CScene>				GetDrawn(void) const;
	void					SetCurrent(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor);
	void					Reset(Ptr<CSculptScene> pScene);
	Ptr<CSculptBuilt>		Added(Ptr<CSculptInstance> pInstance);  //Its CSculptBuilt if it's new, and so has nothing asked for yet.
	void					Removed(Ptr<CSculptInstance> pInstance);
	void					Placed(Ptr<CSculptInstance> pInstance);
	void					FlagsChanged(Ptr<CSculptInstance> pInstance);

	size					NumBuilt(void);
	Ptr<CSculptBuilt>		GetBuilt(size uiIndex);
	Ptr<CSculptBuilt>		FindBuilt(Ptr<CSculptObject> pObject);
	size					NumPlaced(void);
	Ptr<CSculptPlaced>		GetPlaced(size uiIndex);
	Ptr<CSculptPlaced>		FindPlaced(Ptr<CSculptInstance> pInstance);
	Ptr<CSculptInstance>	FindObject(Ptr<CInstanceMesh> pMesh);  //The object a picked mesh is of; NULL for none.

	void					Sync(Ptr<CSculptBuilt> pBuilt);
	void					Asked(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	void					NothingToMake(Ptr<CSculptBuilt> pBuilt);
	bool					ShowMade(void);
	bool					IsMaking(void);
	void					TakeOutOfScene(void);

	static void				LocalMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest);
	static void				WorldMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest);
	static void				SetPlace(CSculptInstance* pcInstance, SFloat4x4* psLocal);

protected:
	Ptr<CSculptPlaced>		AddPlaced(Ptr<CSculptInstance> pInstance);
	void					Hang(Ptr<CSculptPlaced> pPlaced);
	void					Show(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob);
	void					PutInScene(Ptr<CSculptPlaced> pPlaced);
	void					TakeOutOfScene(Ptr<CSculptPlaced> pPlaced);
	bool					IsUsed(Ptr<CSculptBuilt> pBuilt);
};


#endif // __SCULPT_BUILDER_H__
