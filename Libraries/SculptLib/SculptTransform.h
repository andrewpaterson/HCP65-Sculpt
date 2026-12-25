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
#ifndef __SCULPT_TRANSFORM_H__
#define __SCULPT_TRANSFORM_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float4x4.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SceneViewLib/TransformGizmo.h"
#include "SculptScene.h"
#include "SculptSelection.h"


extern const char* const	gaszSculptAxes[3];  //X, Y and Z.


class CSculptPage;
class CSculptPlaceEdit;


//The axes the transform tools go along, and the numbers of the status bar are of: the world's, or each object's own, its pivot's.
enum ESculptAxes
{
	SA_World,
	SA_Local,
};


//What they turn and scale about: each object's own pivot, or the middle of the box round what's selected.
enum ESculptCentre
{
	SC_Pivot,
	SC_Selection,
};


//How a transform finds what it's to do, the page's settings (CSculptPage::MakeTransform).
struct SSculptTransformBy
{
	ESculptAxes		eAxes;
	ESculptCentre	eCentre;
	SFloat32Vec3	sMiddle;  //For SC_Selection.
	bool			bPivot;  //It moves and turns the pivots alone, the objects staying (Max's Affect Pivot Only).
};


//What a drag of the gizmo has come to: how far along each axis it moves, how many times as large it is along each, or how far round it
//turns, about one of the axes (iAxis), or with that below 0 about sAmount.
struct SSculptTransformAmount
{
	ETransformGizmo	eKind;
	SFloat32Vec3	sAmount;
	int32			iAxis;
	float32			fRadians;

	void	Init(void);
	void	Times(int32 iTimes, SSculptTransformAmount* psDest);
};


//What's done to one of an array's clones, from where its original is: Max's steps, as many times over as it's along.
struct SSculptRepeat
{
	SFloat32Vec3	sMove;
	SFloat32Vec3	sTurn;  //In radians, about x, then y, then z.
	SFloat32Vec3	sScale;
	bool			bReorient;  //What's turned about a centre is turned itself, not only moved round it.

	void	Init(void);
};


//The point of an object that's aligned, or aligned to: of the box round it in the world, or its pivot.
enum ESculptAlignPoint
{
	SAP_Minimum,
	SAP_Centre,
	SAP_Pivot,
	SAP_Maximum,
};


//An object being transformed: its place as it was and as it is, and what of it doesn't change while it is.  Its turns, its parent's and
//its pivot's, are matrices with no scale in them, the parent's of any size and with no shear, mirrored or not.
struct SSculptMoved
{
	SSculptPlace	sWas;
	SSculptPlace	sNow;
	SFloat4x4		sFromWorld;  //To the space its pivot is moved in: its parent's, or with bPivot its own.
	SFloat4x4		sDrawn;  //Its own matrix in the world, whose rows are its axes as they're drawn.
	SFloat4x4		sParentTurn;
	SFloat4x4		sTurn;  //Its own in the world,
	SFloat4x4		sAxes;  //and its pivot's: its own axes.
	SFloat32Vec3	sPivot;  //In the world.
	bool			bMirrored;  //By its parent.
	bool			bCan;  //False for one whose parent, or itself, is flat: it's left as it is.
};


typedef CArrayTemplate<SSculptMoved>	CArraySculptMoved;


//Moves, turns and scales the selected objects, or their pivots: what a drag of the gizmo and a number typed do.  Of an object and one
//it's under, both selected, only the one above is moved, as Max, and takes the other with it; their pivots are both moved.
//
//Each function works out where the objects are from where they were when it was made, and shows them there on the page.  Keep makes the
//whole of it one step of the page's history, and Restore puts them back as if there had been none.
//
//Everything goes by the pivot, which is kept in the object's own space: a turn about it leaves it where it is, and the object's position
//is found from it.  A turn is right under a parent scaled the same each way, mirrored or not; under one that isn't it's the nearest there
//is with no shear, which an object can't keep.  For the same reason a scale along axes that aren't the object's own is each of its own
//axes made as long as it'd be.
//Design page: Docs/sculpt/design.md
class CSculptTransform : public CObject
{
CONSTRUCTABLE(CSculptTransform);
DESTRUCTABLE(CSculptTransform);
protected:
	CArray<CSculptInstance>	mapObjects;
	CArraySculptMoved		masMoved;  //One for each.
	SSculptTransformBy		msBy;

public:
	void					Init(Ptr<CSculptSelection> pSelection, SSculptTransformBy* psBy);
	void					Class(void) override;
	void					Free(void) override;

	size					NumObjects(void);

	void					Apply(CSculptPage* pcPage, SSculptTransformAmount* psAmount);
	void					Move(CSculptPage* pcPage, SFloat32Vec3* psDistances);
	void					Turn(CSculptPage* pcPage, int32 iAxis, SFloat32Vec3* psAxis, float32 fRadians);
	void					Scale(CSculptPage* pcPage, SFloat32Vec3* psFactors);
	void					SetPosition(CSculptPage* pcPage, int32 iAxis, float32 fPosition);
	void					SetRotation(CSculptPage* pcPage, int32 iAxis, float32 fRadians);
	void					SetScale(CSculptPage* pcPage, int32 iAxis, float32 fScale);
	void					Mirror(CSculptPage* pcPage, int32 iAxes, float32 fOffset);
	void					Repeat(CSculptPage* pcPage, SSculptRepeat* psRepeat);
	void					Align(CSculptPage* pcPage, bool* abAxes, ESculptAlignPoint ePoint, SFloat32Vec3* psTo, SFloat32Vec3* psFrom);
	void					Restore(CSculptPage* pcPage);
	Ptr<CSculptPlaceEdit>	MakeEdit(void);

	//Where the last one is, the one the gizmo is at and the numbers are of.
	bool					GetPivot(SFloat32Vec3* psPosition, SFloat32Vec3* asAxes);
	bool					GetRotation(SFloat32Vec3* psRotation);
	bool					GetScale(SFloat32Vec3* psScale);

	static Ptr<CSculptInstance>	FindLastMoved(Ptr<CSculptSelection> pSelection);
	static void				FindAlignPoint(CSculptPage* pcPage, Ptr<CSculptInstance> pObject, ESculptAlignPoint ePoint, SFloat32Vec3* psDest);
	static void				FindAlignPoint(CSculptPage* pcPage, Ptr<CSculptSelection> pSelection, ESculptAlignPoint ePoint, bool bPivot, SFloat32Vec3* psDest);

protected:
	static void				BoundsPoint(SFloat32Bounds* psBounds, ESculptAlignPoint ePoint, SFloat32Vec3* psDest);
	void					Describe(CSculptInstance* pcObject, SSculptMoved* psMoved);
	void					SetPivot(SSculptMoved* psMoved, SFloat32Vec3* psOffset);
	void					SetAxes(SSculptMoved* psMoved, SFloat4x4* psAxes);
	void					SetTurn(SSculptMoved* psMoved, SFloat32Vec3* psRotation);
	void					KeepPivot(SSculptMoved* psMoved);
	SSculptMoved*			Begin(size uiIndex);
	void					Change(SSculptMoved* psMoved, SFloat32Vec3* psFactors, SFloat4x4* psTurn, bool bReorient, SFloat32Vec3* psMove);
	SFloat4x4				GetWays(SSculptMoved* psMoved);
	void					Lengthen(SSculptMoved* psMoved, SFloat4x4* psWays, SFloat32Vec3* psFactors);
	void					FromCentre(SSculptMoved* psMoved, SFloat32Vec3* psDest);
	void					GetAxesTurn(SSculptMoved* psMoved, SFloat32Vec3* psRotation);
	void					Show(CSculptPage* pcPage);
	SSculptMoved*			GetLast(void);
};


#endif // __SCULPT_TRANSFORM_H__

