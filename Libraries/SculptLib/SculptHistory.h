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
#ifndef __SCULPT_HISTORY_H__
#define __SCULPT_HISTORY_H__
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SculptScene.h"


#define SCULPT_UNDO_LEVELS		100		//Steps kept to start with, as Max's Scene Undo Levels: Preferences, General.
#define SCULPT_UNDO_PAUSE		500		//Milliseconds: a setting's edits of one thing closer together than this are one step.


class CSculptPage;


//One thing a step changed, which it puts back (Undo) and puts again (Redo) through the page's Apply functions, which
//change the database objects and what's drawn and record nothing (EditorPlan.txt F5).  A setting dragged is one step:
//Merge takes a later edit's "after" if it's of the same kind and thing, keeping its own "before".
class CSculptEdit : public CObject
{
CONSTRUCTABLE(CSculptEdit);
DESTRUCTABLE(CSculptEdit);
public:
	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;

	virtual void	Undo(CSculptPage* pcPage);
	virtual void	Redo(CSculptPage* pcPage);
	virtual bool	Merge(CSculptEdit* pcLater);
};


//A material's graph, as it was before and after: two copies of that one graph (EditorPlan.txt question E49).  Undone,
//the material is given a copy of the one before, as the node editor's undo gave one.
class CSculptGraphEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptGraphEdit);
DESTRUCTABLE(CSculptGraphEdit);
public:
	Ptr<CSculptMaterial>	mpMaterial;
	Ptr<CSculptGraph>		mpBefore;
	Ptr<CSculptGraph>		mpAfter;

	void	Init(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pBefore, Ptr<CSculptGraph> pAfter);
	void	Class(void) override;
	void	Free(void) override;

	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
	bool	Merge(CSculptEdit* pcLater) override;
};


//A CSculptObject's stack's values before and after (CSculptModifiers), which are never changed once made, so held.
class CSculptStackEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptStackEdit);
DESTRUCTABLE(CSculptStackEdit);
public:
	Ptr<CSculptObject>		mpObject;
	Ptr<CSculptModifiers>	mpBefore;
	Ptr<CSculptModifiers>	mpAfter;

	void	Init(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pBefore, Ptr<CSculptModifiers> pAfter);
	void	Class(void) override;
	void	Free(void) override;

	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
	bool	Merge(CSculptEdit* pcLater) override;
};


//A CSculptObject's base before and after, held: a base is never changed once made.
class CSculptBaseEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptBaseEdit);
DESTRUCTABLE(CSculptBaseEdit);
public:
	Ptr<CSculptObject>	mpObject;
	Ptr<CSculptBase>	mpBefore;
	Ptr<CSculptBase>	mpAfter;

	void	Init(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pBefore, Ptr<CSculptBase> pAfter);
	void	Class(void) override;
	void	Free(void) override;

	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//Some objects' positions, rotations and scales before and after, one edit for all of them: three of each array a
//object, in mapObjects' order.
class CSculptPlaceEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptPlaceEdit);
DESTRUCTABLE(CSculptPlaceEdit);
public:
	CArray<CSculptInstance>	mapObjects;
	CArrayFloat32Vec3			masBefore;
	CArrayFloat32Vec3			masAfter;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale);
	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
	bool	Merge(CSculptEdit* pcLater) override;

protected:
	void	Apply(CSculptPage* pcPage, CArrayFloat32Vec3* pasPlaces);
};


//What an object's properties are: its name, its parent and its flags.
class CSculptProperties : public CObject
{
CONSTRUCTABLE(CSculptProperties);
DESTRUCTABLE(CSculptProperties);
public:
	CChars					mszName;
	Ptr<CSculptInstance>	mpParent;
	bool					mbHidden;
	bool					mbFrozen;
	bool					mbCastShadows;
	bool					mbReceiveShadows;

	void	Init(Ptr<CSculptInstance> pObject);
	void	Class(void) override;
	void	Free(void) override;
};


//Some objects' names, parents and flags before and after, for S4's rename and S10's Hide, Freeze and Link.
class CSculptPropertiesEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptPropertiesEdit);
DESTRUCTABLE(CSculptPropertiesEdit);
public:
	CArray<CSculptInstance>		mapObjects;
	CArray<CSculptProperties>	mapBefore;
	CArray<CSculptProperties>	mapAfter;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(Ptr<CSculptInstance> pObject, Ptr<CSculptProperties> pAfter);
	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//An object added to the scene or removed from it, at muiIndex in its list, so S9's Create and S10's Delete and Clone
//need no other kind.
class CSculptObjectEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptObjectEdit);
DESTRUCTABLE(CSculptObjectEdit);
public:
	Ptr<CSculptInstance>	mpObject;
	size					muiIndex;
	bool					mbAdded;

	void	Init(Ptr<CSculptInstance> pObject, size uiIndex, bool bAdded);
	void	Class(void) override;
	void	Free(void) override;

	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//A step of the history: a name, which Edit's Undo and Redo say (Undo Drop Sphere, as Max's Undo Move), and its edits,
//undone last to first and redone first to last.  A setting's step (mbSetting) of one edit takes the place of the last
//if that's of the same kind and thing and close enough in time (CSculptHistory::Add).
class CSculptStep : public CObject
{
CONSTRUCTABLE(CSculptStep);
DESTRUCTABLE(CSculptStep);
public:
	CChars				mszName;
	CArray<CSculptEdit>	mapEdits;
	bool				mbSetting;

	void		Init(const char* szName, bool bSetting = false);
	void		Class(void) override;
	void		Free(void) override;

	void		Add(Ptr<CSculptEdit> pEdit);
	void		Undo(CSculptPage* pcPage);
	void		Redo(CSculptPage* pcPage);
};


//The scene's one history (EditorPlan.txt F5): its steps and how many of them are done, the rest undone.  Undo and Redo;
//a step added after an undo forgets what was undone; past the limit (Max's Scene Undo Levels) the oldest go.  It says
//whether the scene is at the step it was saved at (IsChanged).  It keeps, for each material, its graph as the history
//last has it, which is the "before" of the next change to it.  The view's own undo (Shift+Z) stays apart, as Max's.
//Design page: Docs/sculpt/design.md
class CSculptHistory : public CObject
{
CONSTRUCTABLE(CSculptHistory);
DESTRUCTABLE(CSculptHistory);
protected:
	CArray<CSculptStep>		mapSteps;
	size					muiDone;  //The first muiDone steps are done, the rest undone.
	size					muiLimit;
	int64					miSettingTime;  //When the last step, a setting's, was handled; 0 if it wasn't one.
	Ptr<CSculptStep>		mpSaved;  //The last step done when the scene was saved, NULL for none.
	bool					mbSavedLost;  //The step saved at was forgotten, or changed since: unsaved until the next save.
	CArray<CSculptMaterial>	mapKeptMaterials;
	CArray<CSculptGraph>	mapKeptGraphs;  //Each material's graph as the history last has it.

public:
	void				Init(size uiLimit = SCULPT_UNDO_LEVELS);
	void				Class(void) override;
	void				Free(void) override;

	void				Clear(bool bChanged = false);
	void				Add(Ptr<CSculptStep> pStep);
	void				SettingHandled(void);
	bool				Undo(CSculptPage* pcPage);
	bool				Redo(CSculptPage* pcPage);
	bool				CanUndo(void);
	bool				CanRedo(void);
	const char*			GetUndoName(void);
	const char*			GetRedoName(void);
	size				NumSteps(void);
	size				NumDone(void) const;
	Ptr<CSculptStep>	GetStep(size uiIndex);

	void				Saved(void);
	bool				IsChanged(void);
	void				SetLimit(size uiLimit);
	size				GetLimit(void) const;

	Ptr<CSculptGraph>	GetKept(Ptr<CSculptMaterial> pMaterial);
	void				SetKept(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pGraph);

protected:
	Ptr<CSculptStep>	GetLastDone(void);
	void				Forget(void);
};


#endif // __SCULPT_HISTORY_H__

