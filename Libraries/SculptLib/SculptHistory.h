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
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SculptScene.h"
#include "SculptSelection.h"


#define SCULPT_UNDO_LEVELS		100		//Steps kept to start with, as Max's Scene Undo Levels: Preferences, General.
#define SCULPT_SELECT_STEPS		1000	//The most steps kept that only select: past them the oldest goes, wherever it is.
#define SCULPT_UNDO_PAUSE		500		//Milliseconds: a setting's edits of one thing closer together than this are one step.


class CSculptPage;


//One thing a step changed, which it puts back (Undo) and puts again (Redo) through the page's Apply functions, which
//change the database objects and what's drawn and record nothing.  A setting dragged is one step:
//Merge takes a later edit's "after", keeping its own "before", if it's of the same kind and thing (CanMerge).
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
	virtual bool	CanMerge(CSculptEdit* pcLater);
	virtual void	Merge(CSculptEdit* pcLater);
};


//An edit of the one value a thing has of some kind, before and after: both are held, as neither is changed once made.
template<class THING, class VALUE>
class CSculptValueEdit : public CSculptEdit
{
public:
	Ptr<THING>	mpOf;
	Ptr<VALUE>	mpBefore;
	Ptr<VALUE>	mpAfter;

	void			Init(Ptr<THING> pOf, Ptr<VALUE> pBefore, Ptr<VALUE> pAfter);
	void			Class(void) override;

	void			Undo(CSculptPage* pcPage) override;
	void			Redo(CSculptPage* pcPage) override;
	bool			CanMerge(CSculptEdit* pcLater) override;
	void			Merge(CSculptEdit* pcLater) override;

protected:
	virtual void	Apply(CSculptPage* pcPage, Ptr<VALUE> pValue) =0;
};


//A material's graph: two copies of that one graph.  Undone, the material is given a copy of the one before, as the node
//editor's undo gave one.
class CSculptGraphEdit : public CSculptValueEdit<CSculptMaterial, CSculptGraph>
{
CONSTRUCTABLE(CSculptGraphEdit);
DESTRUCTABLE(CSculptGraphEdit);
protected:
	void	Apply(CSculptPage* pcPage, Ptr<CSculptGraph> pGraph) override;
};


//A CSculptObject's stack's values (CSculptModifiers), from those it has.
class CSculptStackEdit : public CSculptValueEdit<CSculptObject, CSculptModifiers>
{
CONSTRUCTABLE(CSculptStackEdit);
DESTRUCTABLE(CSculptStackEdit);
public:
	void	Init(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pAfter);

protected:
	void	Apply(CSculptPage* pcPage, Ptr<CSculptModifiers> pModifiers) override;
};


//A CSculptObject's base, from the one it has.
class CSculptBaseEdit : public CSculptValueEdit<CSculptObject, CSculptBase>
{
CONSTRUCTABLE(CSculptBaseEdit);
DESTRUCTABLE(CSculptBaseEdit);
public:
	void	Init(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pAfter);

protected:
	void	Apply(CSculptPage* pcPage, Ptr<CSculptBase> pBase) override;
};


typedef CArrayTemplate<SSculptPlace>	CArraySculptPlaces;


//Where some objects are, and their pivots, before and after, one edit for all of them, in mapObjects' order.
class CSculptPlaceEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptPlaceEdit);
DESTRUCTABLE(CSculptPlaceEdit);
public:
	CArray<CSculptInstance>	mapObjects;
	CArraySculptPlaces			masBefore;
	CArraySculptPlaces			masAfter;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale);
	void	Add(Ptr<CSculptInstance> pObject, SSculptPlace* psBefore, SSculptPlace* psAfter);
	size	NumObjects(void);
	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
	bool	CanMerge(CSculptEdit* pcLater) override;
	void	Merge(CSculptEdit* pcLater) override;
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
	ARGB32					muiColour;

	void	Init(Ptr<CSculptInstance> pObject);
	void	Class(void) override;
	void	Free(void) override;

	bool	IsSame(Ptr<CSculptProperties> pOther);
	void	Give(Ptr<CSculptInstance> pObject);
	void	TakeChanged(Ptr<CSculptProperties> pWas, Ptr<CSculptProperties> pNow);  //What pNow has otherwise than pWas is this one's too, but for a parent.
};


//Some objects' names, parents and flags before and after, for renaming, hiding, freezing and linking them.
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
	size	NumObjects(void);
	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
	bool	CanMerge(CSculptEdit* pcLater) override;
	void	Merge(CSculptEdit* pcLater) override;
};


//Some objects linked to others, or to none, each staying where it is in the world.
class CSculptLinkEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptLinkEdit);
DESTRUCTABLE(CSculptLinkEdit);
public:
	Ptr<CSculptPlaceEdit>		mpPlaces;  //Of those that can be placed from their new parents.
	Ptr<CSculptPropertiesEdit>	mpParents;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(Ptr<CSculptInstance> pChild, Ptr<CSculptInstance> pParent);
	size	NumObjects(void);
	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//What a material is besides its graph: its name, how large its image is and whether it's two sided.
class CSculptMaterialProperties : public CObject
{
CONSTRUCTABLE(CSculptMaterialProperties);
DESTRUCTABLE(CSculptMaterialProperties);
public:
	CChars		mszName;
	float32		mfTexelsPerUnit;
	int32		miLargestImage;
	bool		mbTwoSided;

	void	Init(Ptr<CSculptMaterial> pMaterial);
	void	Class(void) override;
	void	Free(void) override;

	bool	IsImageAs(Ptr<CSculptMaterial> pMaterial);  //Whether all but the name is.
	void	GiveImage(Ptr<CSculptMaterial> pMaterial);
};


//A material's, from those it has.
class CSculptMaterialEdit : public CSculptValueEdit<CSculptMaterial, CSculptMaterialProperties>
{
CONSTRUCTABLE(CSculptMaterialEdit);
DESTRUCTABLE(CSculptMaterialEdit);
public:
	void	Init(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptMaterialProperties> pAfter);

protected:
	void	Apply(CSculptPage* pcPage, Ptr<CSculptMaterialProperties> pProperties) override;
};


//Which CSculptObjects some objects are of, before and after: Make Unique's.
class CSculptObjectsEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptObjectsEdit);
DESTRUCTABLE(CSculptObjectsEdit);
public:
	CArray<CSculptInstance>	mapInstances;
	CArray<CSculptObject>	mapBefore;
	CArray<CSculptObject>	mapAfter;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(Ptr<CSculptInstance> pInstance, Ptr<CSculptObject> pAfter);
	size	NumObjects(void);
	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//Something added to one of the scene's lists or taken from it, at muiIndex.
class CSculptListEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptListEdit);
DESTRUCTABLE(CSculptListEdit);
public:
	size	muiIndex;
	bool	mbAdded;

	void			Init(size uiIndex, bool bAdded);
	void			Class(void) override;

	void			Undo(CSculptPage* pcPage) override;
	void			Redo(CSculptPage* pcPage) override;

protected:
	virtual void	Apply(CSculptPage* pcPage, bool bAdd);  //Added, or taken away.
};


//An object: Create, Delete and Clone need no other kind.
class CSculptObjectEdit : public CSculptListEdit
{
CONSTRUCTABLE(CSculptObjectEdit);
DESTRUCTABLE(CSculptObjectEdit);
public:
	Ptr<CSculptInstance>	mpObject;

	void	Init(Ptr<CSculptInstance> pObject, size uiIndex, bool bAdded);
	void	Class(void) override;

protected:
	void	Apply(CSculptPage* pcPage, bool bAdd) override;
};


//A material.
class CSculptMaterialListEdit : public CSculptListEdit
{
CONSTRUCTABLE(CSculptMaterialListEdit);
DESTRUCTABLE(CSculptMaterialListEdit);
public:
	Ptr<CSculptMaterial>	mpMaterial;

	void	Init(Ptr<CSculptMaterial> pMaterial, size uiIndex, bool bAdded);
	void	Class(void) override;

protected:
	void	Apply(CSculptPage* pcPage, bool bAdd) override;
};


//The material a CSculptObject has in one of its slots, before and after: NULL for none.
class CSculptAssignEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptAssignEdit);
DESTRUCTABLE(CSculptAssignEdit);
public:
	Ptr<CSculptObject>		mpObject;
	int32					miSlot;
	Ptr<CSculptMaterial>	mpBefore;
	Ptr<CSculptMaterial>	mpAfter;

	void	Init(Ptr<CSculptObject> pObject, int32 iSlot, Ptr<CSculptMaterial> pAfter);
	void	Class(void) override;
	void	Free(void) override;

	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//What was selected before and after, held: a selection is never changed once the page has it.  A step that only selects has this
//edit alone, and one that takes a selected object away, or hides it, has it beside its others.
class CSculptSelectEdit : public CSculptEdit
{
CONSTRUCTABLE(CSculptSelectEdit);
DESTRUCTABLE(CSculptSelectEdit);
public:
	Ptr<CSculptSelection>	mpBefore;
	Ptr<CSculptSelection>	mpAfter;

	void	Init(Ptr<CSculptSelection> pBefore, Ptr<CSculptSelection> pAfter);
	void	Class(void) override;
	void	Free(void) override;

	void	Undo(CSculptPage* pcPage) override;
	void	Redo(CSculptPage* pcPage) override;
};


//A step of the history: a name, which Edit's Undo and Redo say (Undo Move, as Max's), and its edits,
//undone last to first and redone first to last.  A setting's step (mbSetting) takes the place of the last if that
//has the same edits, each of the same kind and thing, and is close enough in time (CSculptHistory::Add).  One that only selects
//(mbSelectionOnly) changes nothing a file has.
class CSculptStep : public CObject
{
CONSTRUCTABLE(CSculptStep);
DESTRUCTABLE(CSculptStep);
public:
	CChars				mszName;
	CArray<CSculptEdit>	mapEdits;
	bool				mbSetting;
	bool				mbSelectionOnly;

	void		Init(const char* szName, bool bSetting = false, bool bSelectionOnly = false);
	void		Class(void) override;
	void		Free(void) override;

	void		Add(Ptr<CSculptEdit> pEdit);
	bool		Merge(CSculptStep* pcLater);
	void		Undo(CSculptPage* pcPage);
	void		Redo(CSculptPage* pcPage);
};


//The scene's one history: its steps and how many of them are done, the rest undone.  Undo and Redo;
//a step added after an undo forgets what was undone; past the limit (Max's Scene Undo Levels) the oldest go.
//
//There are two undos, as LogiCim has (BaseLib's CUndoStack).  Undo goes back to before the last change that wasn't only to what's
//selected, the selecting since undone with it, and there's none when only selecting is left.  Undo Step (bStep) goes back one
//step, whatever it was.  Redo goes on to the next change, or with none to the last step, and Redo Step one step.  The limit
//counts only the changes, so selecting never pushes one out.
//
//It says whether the scene is as it was saved (IsChanged), which selecting never makes it not.  It keeps, for each material, its graph as the history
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
	int64					miChanges;  //How many times what's done has changed, but for selecting: it only goes up.
	int64					miSettingTime;  //When the last step, a setting's, was handled; 0 if it wasn't one.
	Ptr<CSculptStep>		mpSaved;  //The last change done when the scene was saved, NULL for none.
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
	bool				Undo(CSculptPage* pcPage, bool bStep = false);
	bool				Redo(CSculptPage* pcPage, bool bStep = false);
	bool				CanUndo(bool bStep = false);
	bool				CanRedo(bool bStep = false);
	const char*			GetUndoName(bool bStep = false);
	const char*			GetRedoName(bool bStep = false);
	size				NumSteps(void);
	size				NumDone(void) const;

	void				Saved(void);
	bool				IsChanged(void);
	int64				GetChanges(void) const;
	void				SetLimit(size uiLimit);
	size				GetLimit(void) const;

	Ptr<CSculptGraph>	GetKept(Ptr<CSculptMaterial> pMaterial);
	void				SetKept(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pGraph);

protected:
	Ptr<CSculptStep>	GetLastDone(void);
	Ptr<CSculptStep>	GetLastChange(void);
	size				FindUndo(bool bStep);
	size				FindRedo(bool bStep);
	size				NumOf(bool bSelectionOnly);
	void				ForgetLast(void);
	void				Forget(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class THING, class VALUE>
void CSculptValueEdit<THING, VALUE>::Init(Ptr<THING> pOf, Ptr<VALUE> pBefore, Ptr<VALUE> pAfter)
{
	PreInit();
	CSculptEdit::Init();
	mpOf = pOf;
	mpBefore = pBefore;
	mpAfter = pAfter;
	PostInit();
}


template<class THING, class VALUE>
void CSculptValueEdit<THING, VALUE>::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpOf);
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


template<class THING, class VALUE>
void CSculptValueEdit<THING, VALUE>::Undo(CSculptPage* pcPage)
{
	Apply(pcPage, mpBefore);
}


template<class THING, class VALUE>
void CSculptValueEdit<THING, VALUE>::Redo(CSculptPage* pcPage)
{
	Apply(pcPage, mpAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// Of the same thing: its value after pcLater.
//
//////////////////////////////////////////////////////////////////////////
template<class THING, class VALUE>
bool CSculptValueEdit<THING, VALUE>::CanMerge(CSculptEdit* pcLater)
{
	CSculptValueEdit<THING, VALUE>*	pcValue;

	pcValue = dynamic_cast<CSculptValueEdit<THING, VALUE>*>(pcLater);
	return (pcValue != NULL) && (pcValue->mpOf == mpOf);
}


template<class THING, class VALUE>
void CSculptValueEdit<THING, VALUE>::Merge(CSculptEdit* pcLater)
{
	mpAfter = static_cast<CSculptValueEdit<THING, VALUE>*>(pcLater)->mpAfter;
}


#endif // __SCULPT_HISTORY_H__

