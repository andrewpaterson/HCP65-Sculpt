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
#ifndef __SCULPT_STACK_H__
#define __SCULPT_STACK_H__
#include "BaseLib/Float4x4.h"
#include "StandardLib/Array.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "ProceduralLib/MeshGenerator.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "SculptBase.h"


class CSculptShapeNormals;


#define SCULPT_SMALLEST_CELL	0.05f	//The isosurface octree's cells, smallest
#define SCULPT_LARGEST_CELL		0.8f	//and largest.
#define SCULPT_SHAPE_MODIFIERS	2		//At the bottom of the stack MakeEditor makes: CMeshShapeEditor and CSculptShapeNormals.
#define SCULPT_BAKE_MODIFIERS	2		//At its top: CMeshUnwrap and CMeshBake.  The user's modifiers are between them.


//How a shape is meshed: CMeshShapeEditor's settings.
struct SSculptMeshing
{
	float32	fSmallest;
	float32	fLargest;
	float32	fSplitAngle;  //Radians.
	float32	fCentreTolerance;

	void	Init(void);  //As MakeEditor meshes one.
	void	Read(CMeshShapeEditor* pcFrom);
	void	Give(CMeshShapeEditor* pcTo);
	bool	Same(SSculptMeshing* psOther);
};


//The stack of modifiers Sculpt makes a CSculptObject's mesh with, in an editor MakeEditor made: the one that meshes its shape, or its base's own in
//that one's place (GiveBase), the shape's normals, the user's modifiers, an unwrap and a bake.  Sculpt's own are found by where they are,
//SCULPT_SHAPE_MODIFIERS at the bottom and SCULPT_BAKE_MODIFIERS at the top, not by class: the user may add an Unwrap of their own.
//
//A stack with a base's own modifier in the mesher's place has a meshing too (GetMeshing), for when the material displaces it, which the
//Modify tab's base row shows only then (SetDisplaced).
//Design page: Docs/sculpt/design.md
class CSculptStack
{
public:
	static Ptr<CMeshEditor>			MakeEditor(ELifetime eLifetime = LT_Persistent, CSculptBase* pcBase = NULL);
	static bool						GiveBase(CMeshEditor* pcEditor, CSculptBase* pcBase);

	static int32					NumUserModifiers(CMeshEditor* pcEditor);
	static int32					UserModifierIndex(int32 iModifier);  //The stack's index of the user's iModifier'th.
	static int32					GetShownTop(CMeshEditor* pcEditor);
	static void						CopyModifiers(ELifetime eLifetime, CMeshEditor* pcEditor, int32 iBelow, CArray<CMeshModifier>* papDest);
	static void						AddXForm(CMeshModifier* pcModifier, SFloat4x4* psXForm);
	static void						GetXForms(CArray<CMeshModifier>* papModifiers, SFloat4x4* psDest);
	static void						GetXForms(CMeshEditor* pcEditor, SFloat4x4* psDest);

	static CMeshGenerator*			GetGenerator(CMeshEditor* pcEditor);  //What makes the mesh, NULL if none does.
	static Ptr<CMeshShapeEditor>	GetShapeEditor(CMeshEditor* pcEditor);  //NULL if a base's own modifier is there.
	static Ptr<CSculptShapeNormals>	GetShapeNormals(CMeshEditor* pcEditor);
	static Ptr<CMeshUnwrap>			GetUnwrap(CMeshEditor* pcEditor);
	static Ptr<CMeshBake>			GetBake(CMeshEditor* pcEditor);

	static Ptr<CMeshShapeEditor>	GetMeshing(CMeshEditor* pcEditor);  //How the shape is meshed: GetShapeEditor's, or what's kept beside a base's own.
	static void						DefaultMeshing(CMeshEditor* pcEditor);
	static bool						IsDefaultMeshing(CMeshEditor* pcEditor);
	static bool						SetDisplaced(CMeshEditor* pcEditor, bool bDisplaced);
	static bool						IsDisplaced(CMeshEditor* pcEditor);
};


#endif // __SCULPT_STACK_H__
