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
#include "ProceduralLib/MeshGenerator.h"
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


//The bottom of the stack of an object whose base is a CSculptSheetsBase: a copy of its mesh, and what sheets it has, which a job asks
//of whatever generator made its mesh.
class CSculptSheetsSource : public CMeshGenerator
{
CONSTRUCTABLE(CSculptSheetsSource);
DESTRUCTABLE(CSculptSheetsSource);
protected:
	Ptr<CMesh>					mpMesh;  //The base's, and so are its sheets.  Neither is changed.
	Ptr<CArray<CMeshSheet>>		mpSheets;
	int32						miNumSlots;

public:
	void				Init(void);
	void				Init(Ptr<CMesh> pMesh, Ptr<CArray<CMeshSheet>> pSheets, int32 iNumSlots);
	void				Class(void) override;
	void				Free(void) override;

	void				Generate(CMeshEditor* pcMeshEditor) override;
	Ptr<CMesh>			Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;
	int32				NumSlots(void) override;
	int32				NumSheets(void) override;
	int32				GetSheetSlot(int32 iSheet) override;
	bool				IsSheetTwoSided(int32 iSheet) override;
	Ptr<CMeshSheet>		MakeSheet(ELifetime eLifetime, int32 iSheet) override;
	bool				Take(CSculptSheetsSource* pcOther);

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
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


//A plain mesh some of whose faces share images, a collapsed tree's twigs and leaves: it keeps the sheets those are baked from
//(CMeshSheet), and its faces their UVs in them.  Without them each twig and leaf would be unwrapped by itself, which takes minutes.
//
//Its own class, and not a list in CSculptMeshBase, so files with a plain mesh are as they were.
//Design page: Docs/sculpt/design.md
class CSculptSheetsBase : public CSculptMeshBase
{
CONSTRUCTABLE(CSculptSheetsBase);
DESTRUCTABLE(CSculptSheetsBase);
protected:
	Ptr<CArray<CMeshSheet>>	mpSheets;

public:
	void				Init(void);
	void				Init(Ptr<CMesh> pMesh, Ptr<CShape> pShape, Ptr<CArray<CMeshSheet>> pSheets);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime) override;
	int32				NumSheets(void) override;
	int32				GetSheetSlot(int32 iSheet) override;
	bool				IsSheetTwoSided(int32 iSheet) override;
};


//The base for a mesh pcFrom's stack made, with the slots' names pcFrom has, and its sheets if any face is still of one or any is two sided.
Ptr<CSculptBase>	MakeSculptMeshBase(Ptr<CMesh> pMesh, Ptr<CShape> pShape, CSculptBase* pcFrom);
bool				GiveSculptMeshSource(CMeshModifier* pcOld, CMeshModifier* pcNew);


#endif // __SCULPT_MESH_BASE_H__

