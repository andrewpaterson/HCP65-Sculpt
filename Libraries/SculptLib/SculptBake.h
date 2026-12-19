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
#ifndef __SCULPT_BAKE_H__
#define __SCULPT_BAKE_H__
#include "BaseLib/Jobs.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/Shape.h"
#include "SupportLib/SolidTexture.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "RenderLib/CookedMesh.h"


#define SCULPT_SMALLEST_CELL	0.05f	//The isosurface octree's cells, smallest
#define SCULPT_LARGEST_CELL		0.8f	//and largest.
#define SCULPT_SHAPE_MODIFIERS	2		//At the bottom of the stack MakeEditor makes: CMeshShapeEditor and CMeshShapeNormals.
#define SCULPT_BAKE_MODIFIERS	2		//At its top: CMeshUnwrap and CMeshBake.  The user's modifiers are between them.


//Where a bake is, between the thread that described it and a baker's.
enum ESculptBakeState
{
	SBS_Described,	//Nobody has been asked to make it.
	SBS_Waiting,	//A baker has it, and hasn't started.
	SBS_Baking,
	SBS_Baked,		//Its mesh is made.
	SBS_Dropped,	//A baker was given another before this one was made, and didn't start it or stopped it: it has no mesh.
};


//What a bake makes of the material's height, beside its colour.
enum ESculptBakeNormals
{
	SBN_None,		//Nothing: the height shades the colour by the bake's relief, if it has any.
	SBN_Bumps,		//The tilted normals as the material's bump image, which the renderer lights each pixel by; no relief.
	SBN_Colours,	//The tilted normals as the colour, -1 to 1 as 0 to 255, drawn unlit; no bump image and no relief.
};


//What Sculpt's page shows, described: a shape meshed as an isosurface (ProceduralLib's CMeshShapeEditor) with the
//shape's normals (CMeshShapeNormals), the user's modifiers, unwrapped (CMeshUnwrap) and a texture baked onto it
//(CMeshBake).  MakeEditor is an editor whose stack of those modifiers makes it, the user's none, and Apply gives such a
//stack this bake's settings.  Sculpt's own modifiers are found in a stack by where they are, SCULPT_SHAPE_MODIFIERS at
//the bottom and SCULPT_BAKE_MODIFIERS at the top, not by class: the user may add an Unwrap of their own.
//
//CopyMeshing copies the shape's meshing (CMeshShapeEditor's cells, split angle and centre tolerance, the Modify tab's base
//row: SculptPlan.txt M5) from the page's stack, and Apply gives it to the stack the mesh is made with.  It's MakeEditor's
//(DefaultMeshing) until then.
//
//CopyModifiers copies the user's modifiers from the page's stack into mapModifiers, those that are on and shown, as
//modifiers of their classes from SupportLib's Modifier list given their parameters (CopyListedMeshModifier), so the
//page may go on changing its own while this is made; Make copies them again, into the thread's own object system, and
//puts them in the stack it makes the mesh with.
//
//Make makes its mesh on the thread that calls it, in that thread's object system: a worker's (StandardLib's
//ObjectsWorker.h), whose mesh the main object system then adopts, is how a CSculptBaker makes one without the page's
//thread waiting.  For that the shape and the texture must be ones nothing changes while it's made: the page gives a
//copy of its material's graph.  mpMesh is the mesh once the state is SBS_Baked, and mpCooked the mesh cooked as a
//renderer wants it (RenderLib's CCookedMesh), which a baker's thread does too so that the thread which draws needn't
//(CRenderScene::SetCooked).
//
//Stop, from another thread while it's made, has Make give up as soon as the bake notices (CMeshBake::SetStop, which
//is most of a bake at the whole density): it is then SBS_Dropped, with no mesh.
//
//The state and the stop are read and written by both threads (atomically); everything else is set before a baker is
//given it, and mpMesh by the baker before it says SBS_Baked.
class CSculptBake : public CObject
{
CONSTRUCTABLE(CSculptBake);
DESTRUCTABLE(CSculptBake);
public:
	Ptr<CShape>				mpShape;
	Ptr<CSolidTexture>		mpTexture;
	float32					mfTexelsPerUnit;
	int						miSamples;  //CMeshBake's: the most each way in a texel.
	float32					mfRelief;
	SFloat32Vec3			msLight;  //A unit.
	bool					mbCoarse;  //At less than the whole density, to show a change as it's made: the page's to know.
	ESculptBakeNormals		meNormals;
	CArray<CMeshModifier>	mapModifiers;  //The user's, copied, those on and shown, in the stack's order.
	float32					mfSmallest;  //The shape's meshing: CMeshShapeEditor's.
	float32					mfLargest;
	float32					mfSplitAngle;  //Radians.
	float32					mfCentreTolerance;
	Ptr<CMesh>				mpMesh;
	Ptr<CCookedMesh>		mpCooked;

protected:
	int32					miState;
	int32					miStop;  //Not zero once Stop is called.

public:
	void	Init(Ptr<CShape> pShape, Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, int iSamples, float32 fRelief, SFloat32Vec3* psLight, bool bCoarse, ESculptBakeNormals eNormals = SBN_None);
	void	Class(void) override;
	void	Free(void) override;

	static Ptr<CMeshEditor>	MakeEditor(void);
	static int32			NumUserModifiers(CMeshEditor* pcEditor);
	static int32			UserModifierIndex(int32 iModifier);  //The stack's index of the user's iModifier'th.
	static Ptr<CMeshBake>	GetBake(CMeshEditor* pcEditor);
	static Ptr<CMeshUnwrap>	GetUnwrap(CMeshEditor* pcEditor);
	static Ptr<CMeshShapeEditor>	GetShapeEditor(CMeshEditor* pcEditor);
	static void				DefaultMeshing(CMeshEditor* pcEditor);
	static bool				IsDefaultMeshing(CMeshEditor* pcEditor);
	void					CopyMeshing(CMeshEditor* pcEditor);
	void					CopyModifiers(CMeshEditor* pcEditor);
	void					Apply(CMeshEditor* pcEditor);
	void					Make(CJobs* pcJobs);  //On pcJobs' threads too, if it isn't NULL (CMeshBake::SetJobs).
	void					Stop(void);

	ESculptBakeState	GetState(void);
	void				SetState(ESculptBakeState eState);
	bool				IsBaked(void);
	bool				IsDropped(void);
};


#endif // __SCULPT_BAKE_H__
