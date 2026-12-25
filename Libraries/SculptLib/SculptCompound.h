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
#ifndef __SCULPT_COMPOUND_H__
#define __SCULPT_COMPOUND_H__
#include "StandardLib/Array.h"
#include "SculptScene.h"
#include "SculptBase.h"


#define SCULPT_OPERAND_BLEND	0.25f	//A smooth union's until it's given another.


//What an operand does to the shape made of those before it.  A file holds the number: a new one goes at the end.
enum ESculptOperation
{
	SOO_Union,
	SOO_Subtraction,
	SOO_Intersection,
	SOO_SmoothUnion,  //A union whose seam is rounded off over the operand's blend radius.

	SOO_NumOperations,
};


extern const char* gaszSculptOperations[SOO_NumOperations];


//One of a compound's operands: the object whose shape it is, placed in the compound's space, and what it does.  Never changed once
//made, as a base isn't: another operation makes another.  The object is changed as any object is.
class CSculptOperand : public CObject
{
CONSTRUCTABLE(CSculptOperand);
DESTRUCTABLE(CSculptOperand);
public:
	Ptr<CSculptInstance>	mpInstance;
	int32					miOperation;  //An ESculptOperation.
	float32					mfBlend;  //A smooth union's radius.

	void				Init(void);
	void				Init(Ptr<CSculptInstance> pInstance, ESculptOperation eOperation, float32 fBlend);
	void				Class(void) override;
	void				Free(void) override;

	ESculptOperation	GetOperation(void);
};


//3ds Max's Boolean: a shape made of other objects' shapes, its operands, each done in turn to what those before it made.  The first is
//what the rest are done to, whatever its operation says.
//
//An operand is a CSculptInstance that isn't in the scene's list: it's its compound's, whose space it's placed in (mpParent is the
//compound's CSculptInstance), so it moves with it, and it gives it a shape and nothing else.  So a CSculptObject whose base this is
//has one CSculptInstance alone.  Anything may be one whose base can be (CSculptBase::CanBeOperand), another compound included.
//
//The base is another when its operands, their order or what they do is.  Where an operand is and its settings are the operand's own.
//Its reads (CSculptBase::NumReads) are its operands' CSculptObjects, so a change to one makes it again.
//Design page: Docs/sculpt/design.md
class CSculptCompoundBase : public CSculptBase
{
CONSTRUCTABLE(CSculptCompoundBase);
DESTRUCTABLE(CSculptCompoundBase);
protected:
	CArray<CSculptOperand>	mapOperands;

public:
	void						Init(void);
	void						Class(void) override;
	void						Free(void) override;

	bool						MakesMesh(void) override;
	Ptr<CShape>					MakeShape(void) override;
	const char*					GetKindName(void) override;
	void						AddOutline(CArrayFloat32Vec3* pasEnds) override;
	size						NumReads(void) override;
	Ptr<CSculptObject>			GetRead(size uiRead) override;

	size						NumOperands(void);
	Ptr<CSculptOperand>			GetOperand(size uiIndex);
	Ptr<CSculptInstance>		FindNearest(SFloat32Vec3* psPoint, bool (*fMayBe)(CSculptInstance* pcOperand, void* pvData), void* pvData);
	size						FindOperand(CSculptInstance* pcInstance);  //ARRAY_ELEMENT_NOT_FOUND for one that isn't its.

	//While it's being made, before it's any object's.
	Ptr<CSculptCompoundBase>	Copy(void);  //Of the same operands.
	Ptr<CSculptCompoundBase>	CopyFor(Ptr<CSculptInstance> pCompound);  //Of copies of them, pCompound's.
	void						Add(Ptr<CSculptInstance> pInstance, ESculptOperation eOperation = SOO_Union, float32 fBlend = SCULPT_OPERAND_BLEND);
	void						Remove(size uiIndex);
	void						Move(size uiFrom, size uiTo);
	void						SetOperation(size uiIndex, ESculptOperation eOperation, float32 fBlend);

	static CSculptCompoundBase*		From(CSculptInstance* pcInstance);  //pcInstance's own base, if it's a compound; else NULL.
	static Ptr<CSculptCompoundBase>	Of(CSculptInstance* pcInstance);  //The compound pcInstance is an operand of; NULL for none.
	static bool						IsOperand(CSculptInstance* pcInstance);
	static Ptr<CSculptInstance>		HolderOf(Ptr<CSculptInstance> pInstance);  //The object of that compound; NULL for none.
	static Ptr<CSculptInstance>		TopOf(Ptr<CSculptInstance> pInstance);  //The object of the scene it's an operand in, however deep; itself if it's no operand.
};


//Everything below a plane, y = 0 in its own space: a cut through a compound.  Only an operand can be one, as it has no ends to mesh.
class CSculptHalfSpaceBase : public CSculptBase
{
CONSTRUCTABLE(CSculptHalfSpaceBase);
DESTRUCTABLE(CSculptHalfSpaceBase);
public:
	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;

	Ptr<CShape>		MakeShape(void) override;
	const char*		GetKindName(void) override;
	void			AddOutline(CArrayFloat32Vec3* pasEnds) override;
	bool			CanBeOperand(void) override;
};


bool	HasSculptEnds(CShape* pcShape);  //False for one with no end some way, a half space's, which can't be meshed.


//An object like pcOriginal, its name with it, of pObject and under pParent.
Ptr<CSculptInstance>	CopySculptInstance(CSculptInstance* pcOriginal, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent);


#endif // __SCULPT_COMPOUND_H__

