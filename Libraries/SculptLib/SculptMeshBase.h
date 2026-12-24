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
#ifndef __SCULPT_MESH_BASE_H__
#define __SCULPT_MESH_BASE_H__
#include "SupportLib/MeshModifier.h"
#include "SculptBase.h"


//The bottom of the stack of an object whose base is a CSculptMeshBase: a copy of the base's mesh each time, as what's above it
//may change what it's given, on a maker's thread.
class CSculptMeshSource : public CMeshModifier
{
CONSTRUCTABLE(CSculptMeshSource);
DESTRUCTABLE(CSculptMeshSource);
public:
	Ptr<CMesh>	mpMesh;  //The base's, never changed.

	void		Init(Ptr<CMesh> pMesh);
	void		Class(void) override;

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;
};


//A plain mesh, 3ds Max's Editable Mesh with nothing yet to edit it: what a stack was collapsed to (CSculptPage::Collapse), its
//modifiers' work and its material's displacement in it.  A file keeps the mesh.  As it isn't meshed from a shape, its material
//doesn't displace it again, but a Displace modifier may, and it can't be a compound's operand.
//
//It has the shape the first base had, if that has an inside, for a weathered material alone, so that dirt and wear stay where they
//were.  A shape is never changed once made, so the makers' threads share it.
//
//Its slots are the mesh's own materials (CMeshMaterials' mapMaterials), of which only the names are used: Collapse gives it one for
//each slot the base had, if it had several (NameSlots).
//Design page: Docs/sculpt/design.md
class CSculptMeshBase : public CSculptBase
{
CONSTRUCTABLE(CSculptMeshBase);
DESTRUCTABLE(CSculptMeshBase);
protected:
	Ptr<CMesh>	mpMesh;
	Ptr<CShape>	mpShape;  //NULL for none.

public:
	void				Init(void);
	void				Init(Ptr<CMesh> pMesh, Ptr<CShape> pShape);  //Both persistent, and the base's from now.
	void				Class(void) override;
	void				Free(void) override;

	bool				MakesMesh(void) override;
	Ptr<CShape>			MakeShape(void) override;
	bool				HasInside(void) override;
	Ptr<CMesh>			GetMesh(void) override;
	bool				CanBeOperand(void) override;
	Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime) override;
	const char*			GetKindName(void) override;
	int32				NumSlots(void) override;
	const char*			GetSlotName(int32 iSlot) override;

	static void			NameSlots(CMesh* pcMesh, CSculptBase* pcFrom);  //As pcFrom's are, whose mesh it was, if it has several.
};


#endif // __SCULPT_MESH_BASE_H__

