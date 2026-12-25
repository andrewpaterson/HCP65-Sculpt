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
#ifndef __SCULPT_BASE_H__
#define __SCULPT_BASE_H__
#include "StandardLib/Object.h"
#include "SupportLib/MeshModifier.h"
#include "BaseLib/Float32Bounds.h"
#include "BaseLib/Float32Vec3.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/Shape.h"
#include "SupportLib/SolidTexture.h"


#define SCULPT_NO_KIND	-1	//None of Create's kinds (GetSculptKind).


//What a base reads of another CSculptObject.
enum ESculptRead
{
	SR_Settings,	//Its settings, its shape, where it is: small, and copied when the job is described (a compound's operands).
	SR_Made,		//What is made of it, its mesh: made first, and read by the job while it's made (no base of Sculpt's own does yet).
	SR_Placed,		//The same, where it stands from the reader (a tree's surroundings): read again when either moves, and passed over if there's none.
};


class CSculptInstance;
class CSculptObject;
class CSculptJob;
class CSculptSelection;


//What a CSculptObject's stack starts from: Max's base object, at the bottom of its modifier stack.  A base is never
//changed once made: a change makes another, so a step of the history and a bake hold one without copying it.  This
//class is of no mesh, and Sculpt gives it to no object: a light, a camera or a dummy will be one of its kinds.
//
//A base may read other CSculptObjects (NumReads, GetRead, GetReadKind): a change to one makes this base's objects
//again, and a read that would close a ring is refused (CSculptBuilder::WouldRing).  A base that reads what is made
//of another (ReadsMade) makes its shape on a maker's thread, once those are made, from their meshes (MakeShapeFrom,
//CSculptJob::GetMade): what it reads is never changed, only replaced, so the maker reads it without a lock.  It
//mustn't change the meshes, nor keep them past MakeShapeFrom.
//
//One that reads where another is as well (SR_Placed) reads an object of the scene (GetReadInstance), and is of one itself: no two objects of
//the scene share it.  Its generator is given those meshes (CMeshGenerator::SetSurroundings) if it has a use for them (UsesSurroundings).
//
//One whose mesh is its own and isn't meshed from its shape (a primitive's, CSculptPrimitiveBase) gives the modifier that makes it
//(MakeSource), which is at the bottom of its stacks in place of the one that meshes a shape.  A maker's thread calls it too.
//One that keeps a mesh made before (CSculptMeshBase) gives that too (GetMesh): its normals are the mesh's own, and its shape,
//if it has one, is only for weathering.
//
//A base may have several material slots (NumSlots, GetSlotName), a tree's bark and leaves: each face of its mesh is of one, and a
//CSculptObject has a material for each.  One that does has no Displacement by its material, nor is it an operand.
//
//Its mesh may have more materials than it has slots, as a generator's faces that share an image are of a sheet (ProceduralLib's
//CMeshSheet): the mesh's (NumMeshSlots) are its slots, then its sheets, each of some slot's material (GetMeshSlot).  A sheet of leaves
//is drawn from behind too, whatever that material says (IsSheetTwoSided).
//
//One may show copies of other objects' meshes in place of one of its own (MakesCopies: CSculptScatterBase): its job finds where they go.  It
//isn't read or copied itself, and has no modifiers, though it has settings and a material as others do.
class CSculptBase : public CObject
{
CONSTRUCTABLE(CSculptBase);
DESTRUCTABLE(CSculptBase);
public:
	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;

	virtual bool			MakesMesh(void);
	virtual Ptr<CShape>		MakeShape(void);
	virtual bool			HasInside(void);  //False if its shape is only its normals': it can't be displaced or weathered.
	virtual Ptr<CMesh>		GetMesh(void);  //The mesh it keeps, NULL for one whose mesh is made of its settings.
	virtual bool			CanBeOperand(void);  //Of a compound (CSculptCompoundBase): its shape has an inside.
	virtual Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime);  //NULL for one meshed from its shape.
	virtual const char*		GetKindName(void);
	virtual int32			GetKind(void);  //Which of Create's kinds (GetSculptKind), whose settings its source has; SCULPT_NO_KIND for one Create doesn't make.
	virtual int32			NumSlots(void);  //How many materials its mesh is of (CMeshMaterials' mcFaces are its slots), at least 1.
	virtual const char*		GetSlotName(int32 iSlot);
	virtual int32			NumSheets(void);
	virtual int32			GetSheetSlot(int32 iSheet);
	virtual bool			IsSheetTwoSided(int32 iSheet);
	int32					NumMeshSlots(void);
	int32					GetMeshSlot(int32 iMeshSlot);  //Which of its slots that one's material is of.
	bool					IsMeshSlotTwoSided(int32 iMeshSlot);  //Whatever its material says.
	bool					IsSame(CMeshModifier* pcSettings);  //pcSettings, a source of its kind, has its settings.
	virtual void			AddOutline(CArrayFloat32Vec3* pasEnds);  //Adds both ends of each line, in its own space, it's drawn with as an operand.
	virtual size					NumReads(void);
	virtual Ptr<CSculptObject>		GetRead(size uiRead);
	virtual ESculptRead				GetReadKind(size uiRead);
	virtual Ptr<CSculptInstance>	GetReadInstance(size uiRead);  //The object an SR_Placed read is of; NULL for another's.
	virtual Ptr<CShape>				MakeShapeFrom(CSculptJob* pcJob);  //On a maker's thread: what it reads is made.
	virtual bool					UsesSurroundings(void);
	virtual Ptr<CSculptBase>		MakeLike(CMeshModifier* pcSettings);  //One the same but for its settings.  Of one of Create's kinds.
	virtual bool					CanBeShared(void);  //By two objects: not one that reads where it stands from others.
	virtual bool					GetTilePeriod(SSolidPeriod* psDest, bool* pbBlended);  //How far on its material is to be the same again.  False for one that isn't a tile.
	virtual bool					MakesCopies(void);
	virtual size					NumCopied(void);
	virtual Ptr<CSculptInstance>	GetCopied(size uiIndex);
	virtual Ptr<CSculptBase>		MakeWithout(Ptr<CSculptSelection> pObjects);  //The same without any of them it reads or copies: NULL if it does none.
	virtual Ptr<CSculptBase>		MakeWith(Ptr<CSculptSelection> pObjects, Ptr<CSculptSelection> pOthers);  //The same with pOthers' in place of pObjects': NULL if it has none.
	bool							ReadsMade(void);  //Or placed.
	bool							ReadsPlaced(void);
	bool							CanBeDisplaced(void);  //By its material's Displacement, which moves a shape before it's meshed.
	bool							GetBounds(CShape* pcShape, SFloat32Bounds* psDest);
};


bool	HasSculptEnds(CShape* pcShape);  //False for one with no end some way, a half space's, which can't be meshed.
void	GetSculptCorners(SFloat32Bounds* psBounds, float32 fGap, SFloat32Vec3* asCorners);  //Its eight, fGap further out.
void	AddSculptBoundsOutline(CArrayFloat32Vec3* pasEnds, SFloat32Bounds* psBounds);  //Adds both ends of each line, as AddOutline does.


#endif // __SCULPT_BASE_H__

