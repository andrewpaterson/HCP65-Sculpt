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
#include "BaseLib/Float32Vec3.h"
#include "SupportLib/Shape.h"


#define SCULPT_SPHERE_RADIUS	1.0f	//Of each sphere dropped, and of the Sphere shape.
#define SCULPT_BLEND_RADIUS		0.5f	//How far the smooth union fills the seams between spheres.


//The shapes a CSculptShapeBase is: the Settings tab's Shape.
enum ESculptShape
{
	SS_Sphere,
	SS_Box,
	SS_Both,		//A sphere and a box, met: the box's faces are square to bricks, and where they meet is a hollow.
	SS_Sculpted,	//The spheres dropped by clicking in the view.

	SS_NumShapes,
};


extern const char* gaszSculptShapes[SS_NumShapes];  //Their names, as the Shape box, the Modify tab's bottom row and a new object's name say them.


//What a base reads of another CSculptObject (EditorPlan.txt F6c).
enum ESculptRead
{
	SR_Settings,	//Its settings, its shape, where it is: small, and copied when the job is described (a compound's operands).
	SR_Made,		//What is made of it, its mesh: made first, and read by the job while it's made (a scatter's surface).
};


class CSculptObject;
class CSculptJob;


//What a CSculptObject's stack starts from: Max's base object, at the bottom of its modifier stack.  A base is never
//changed once made: a change makes another, so a step of the history and a bake hold one without copying it.  This
//class is the kind no file holds, of no mesh: a light, a camera or a dummy will be one of its kinds (EditorPlan.txt,
//"The classes when Stage 2 is done").
//
//A base may read other CSculptObjects (NumReads, GetRead, GetReadKind): a change to one makes this base's objects
//again, and a read that would close a ring is refused (CSculptBuilder::WouldRing).  A base that reads what is made
//of another (ReadsMade) makes its shape on a maker's thread, once those are made, from their meshes (MakeShapeFrom,
//CSculptJob::GetMade): what it reads is never changed, only replaced, so the maker reads it without a lock.  It
//mustn't change the meshes, nor keep them past MakeShapeFrom.
//
//One whose mesh is its own and isn't meshed from its shape (a primitive's, CSculptPrimitiveBase) gives the modifier that makes it
//(MakeSource), which is at the bottom of its stacks in place of the one that meshes a shape.  A maker's thread calls it too.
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
	virtual bool			HasInside(void);  //False if its shape is only its normals': it can't be displaced.
	virtual bool			CanBeOperand(void);  //Of a compound (CSculptCompoundBase): its shape has an inside.
	virtual Ptr<CMeshModifier>	MakeSource(ELifetime eLifetime);  //NULL for one meshed from its shape.
	virtual const char*		GetKindName(void);
	virtual void			AddOutline(CArrayFloat32Vec3* pasEnds);  //Adds both ends of each line, in its own space, it's drawn with as an operand.
	virtual size					NumReads(void);
	virtual Ptr<CSculptObject>		GetRead(size uiRead);
	virtual ESculptRead				GetReadKind(size uiRead);
	virtual Ptr<CShape>				MakeShapeFrom(CSculptJob* pcJob);  //On a maker's thread: what it reads is made.
	bool							ReadsMade(void);
	size							NumReadsMade(void);
};


//One of the panel's four shapes: a sphere a unit in radius, a box, the two met as the gallery has them, or the spheres
//dropped (mpSculpted, joined by smooth unions, miSpheres of them; NULL for none).
class CSculptShapeBase : public CSculptBase
{
CONSTRUCTABLE(CSculptShapeBase);
DESTRUCTABLE(CSculptShapeBase);
public:
	int32			miShape;  //An ESculptShape.
	Ptr<CShape>		mpSculpted;
	int32			miSpheres;

	void			Init(void);
	void			Init(ESculptShape eShape, Ptr<CShape> pSculpted, int32 iSpheres);
	void			Class(void) override;
	void			Free(void) override;

	bool			MakesMesh(void) override;
	Ptr<CShape>		MakeShape(void) override;
	const char*		GetKindName(void) override;
	ESculptShape	GetShape(void);
};


#endif // __SCULPT_BASE_H__

