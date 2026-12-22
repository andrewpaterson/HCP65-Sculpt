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
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptPage.h"
#include "SculptHistory.h"


//////////////////////////////////////////////////////////////////////////
//
// An edit of nothing: each kind changes what it holds.
//
//////////////////////////////////////////////////////////////////////////
void CSculptEdit::Init(void) { PreInit(); PostInit(); }
void CSculptEdit::Class(void) { Transient(); }  //A step of the history's: never saved.
void CSculptEdit::Free(void) {}
void CSculptEdit::Undo(CSculptPage* pcPage) {}
void CSculptEdit::Redo(CSculptPage* pcPage) {}
bool CSculptEdit::Merge(CSculptEdit* pcLater) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptGraphEdit::Init(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pBefore, Ptr<CSculptGraph> pAfter)
{
	PreInit();
	mpMaterial = pMaterial;
	mpBefore = pBefore;
	mpAfter = pAfter;
	PostInit();
}


void CSculptGraphEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpMaterial);
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


void CSculptGraphEdit::Free(void) {}
void CSculptGraphEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyGraph(mpMaterial, mpBefore); }
void CSculptGraphEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyGraph(mpMaterial, mpAfter); }


//////////////////////////////////////////////////////////////////////////
//
// Of the same material: the graph after pcLater.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptGraphEdit::Merge(CSculptEdit* pcLater)
{
	CSculptGraphEdit*	pcGraph;

	pcGraph = dynamic_cast<CSculptGraphEdit*>(pcLater);
	if ((pcGraph == NULL) || (pcGraph->mpMaterial != mpMaterial))
	{
		return false;
	}
	mpAfter = pcGraph->mpAfter;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStackEdit::Init(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pBefore, Ptr<CSculptModifiers> pAfter)
{
	PreInit();
	mpObject = pObject;
	mpBefore = pBefore;
	mpAfter = pAfter;
	PostInit();
}


void CSculptStackEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpObject);
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


void CSculptStackEdit::Free(void) {}
void CSculptStackEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyModifiers(mpObject, mpBefore); }
void CSculptStackEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyModifiers(mpObject, mpAfter); }


//////////////////////////////////////////////////////////////////////////
//
// Of the same CSculptObject: the stack after pcLater.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptStackEdit::Merge(CSculptEdit* pcLater)
{
	CSculptStackEdit*	pcStack;

	pcStack = dynamic_cast<CSculptStackEdit*>(pcLater);
	if ((pcStack == NULL) || (pcStack->mpObject != mpObject))
	{
		return false;
	}
	mpAfter = pcStack->mpAfter;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaseEdit::Init(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pBefore, Ptr<CSculptBase> pAfter)
{
	PreInit();
	mpObject = pObject;
	mpBefore = pBefore;
	mpAfter = pAfter;
	PostInit();
}


void CSculptBaseEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpObject);
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


void CSculptBaseEdit::Free(void) {}
void CSculptBaseEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyBase(mpObject, mpBefore); }
void CSculptBaseEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyBase(mpObject, mpAfter); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaceEdit::Init(void)
{
	PreInit();
	mapObjects.Init();
	masBefore.Init();
	masAfter.Init();
	PostInit();
}


void CSculptPlaceEdit::Class(void)
{
	CSculptEdit::Class();
	M_Embedded(mapObjects);
	U_Unknown(CArrayFloat32Vec3, masBefore);
	U_Unknown(CArrayFloat32Vec3, masAfter);
}


void CSculptPlaceEdit::Free(void)
{
	masAfter.Kill();
	masBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pObject, placed as it is now before, and after at psPosition,
// psRotation and psScale, NULL for one as it is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaceEdit::Add(Ptr<CSculptInstance> pObject, SFloat32Vec3* psPosition, SFloat32Vec3* psRotation, SFloat32Vec3* psScale)
{
	mapObjects.Add(pObject);
	masBefore.Add(&pObject->msPosition);
	masBefore.Add(&pObject->msRotation);
	masBefore.Add(&pObject->msScale);
	masAfter.Add((psPosition != NULL) ? psPosition : &pObject->msPosition);
	masAfter.Add((psRotation != NULL) ? psRotation : &pObject->msRotation);
	masAfter.Add((psScale != NULL) ? psScale : &pObject->msScale);
}


void CSculptPlaceEdit::Undo(CSculptPage* pcPage) { Apply(pcPage, &masBefore); }
void CSculptPlaceEdit::Redo(CSculptPage* pcPage) { Apply(pcPage, &masAfter); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaceEdit::Apply(CSculptPage* pcPage, CArrayFloat32Vec3* pasPlaces)
{
	size	i;

	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		pcPage->ApplyPlace(mapObjects.Get(i), pasPlaces->Get(i * 3), pasPlaces->Get(i * 3 + 1), pasPlaces->Get(i * 3 + 2));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the same objects, in the same order: their places after pcLater.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPlaceEdit::Merge(CSculptEdit* pcLater)
{
	CSculptPlaceEdit*	pcPlace;
	size				i;

	pcPlace = dynamic_cast<CSculptPlaceEdit*>(pcLater);
	if ((pcPlace == NULL) || (pcPlace->mapObjects.NumElements() != mapObjects.NumElements()))
	{
		return false;
	}
	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		if (pcPlace->mapObjects.Get(i) != mapObjects.Get(i))
		{
			return false;
		}
	}
	masAfter.Copy(&pcPlace->masAfter);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's properties as they are now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptProperties::Init(Ptr<CSculptInstance> pObject)
{
	PreInit();
	mszName.Init(pObject->mszName.Text());
	mpParent = pObject->mpParent;
	mbHidden = pObject->mbHidden;
	mbFrozen = pObject->mbFrozen;
	mbCastShadows = pObject->mbCastShadows;
	mbReceiveShadows = pObject->mbReceiveShadows;
	PostInit();
}


void CSculptProperties::Class(void)
{
	Transient();  //A step of the history's: never saved.
	U_String(mszName);
	M_Pointer(mpParent);
	U_Bool(mbHidden);
	U_Bool(mbFrozen);
	U_Bool(mbCastShadows);
	U_Bool(mbReceiveShadows);
}


void CSculptProperties::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPropertiesEdit::Init(void)
{
	PreInit();
	mapObjects.Init();
	mapBefore.Init();
	mapAfter.Init();
	PostInit();
}


void CSculptPropertiesEdit::Class(void)
{
	CSculptEdit::Class();
	M_Embedded(mapObjects);
	M_Embedded(mapBefore);
	M_Embedded(mapAfter);
}


void CSculptPropertiesEdit::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// pObject, its properties as they are now before, and pAfter after.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPropertiesEdit::Add(Ptr<CSculptInstance> pObject, Ptr<CSculptProperties> pAfter)
{
	mapObjects.Add(pObject);
	mapBefore.Add(OTMalloc<CSculptProperties>(pObject));
	mapAfter.Add(pAfter);
}


void CSculptPropertiesEdit::Undo(CSculptPage* pcPage)
{
	size	i;

	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		pcPage->ApplyProperties(mapObjects.Get(i), mapBefore.Get(i));
	}
}


void CSculptPropertiesEdit::Redo(CSculptPage* pcPage)
{
	size	i;

	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		pcPage->ApplyProperties(mapObjects.Get(i), mapAfter.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptObjectEdit::Init(Ptr<CSculptInstance> pObject, size uiIndex, bool bAdded)
{
	PreInit();
	mpObject = pObject;
	muiIndex = uiIndex;
	mbAdded = bAdded;
	PostInit();
}


void CSculptObjectEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpObject);
	U_Size(muiIndex);
	U_Bool(mbAdded);
}


void CSculptObjectEdit::Free(void) {}


void CSculptObjectEdit::Undo(CSculptPage* pcPage)
{
	if (mbAdded)
	{
		pcPage->ApplyRemove(mpObject);
	}
	else
	{
		pcPage->ApplyAdd(mpObject, muiIndex);
	}
}


void CSculptObjectEdit::Redo(CSculptPage* pcPage)
{
	if (mbAdded)
	{
		pcPage->ApplyAdd(mpObject, muiIndex);
	}
	else
	{
		pcPage->ApplyRemove(mpObject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStep::Init(const char* szName, bool bSetting)
{
	PreInit();
	mszName.Init(szName);
	mapEdits.Init();
	mbSetting = bSetting;
	PostInit();
}


void CSculptStep::Class(void)
{
	Transient();  //The history's: never saved.
	U_String(mszName);
	M_Embedded(mapEdits);
	U_Bool(mbSetting);
}


void CSculptStep::Free(void)
{
	mszName.Kill();
}


void CSculptStep::Add(Ptr<CSculptEdit> pEdit)
{
	mapEdits.Add(pEdit);
}


//////////////////////////////////////////////////////////////////////////
//
// The edits undone last to first, and redone first to last.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStep::Undo(CSculptPage* pcPage)
{
	size	i;

	for (i = mapEdits.NumElements(); i > 0; i--)
	{
		mapEdits.Get(i - 1)->Undo(pcPage);
	}
}


void CSculptStep::Redo(CSculptPage* pcPage)
{
	size	i;

	for (i = 0; i < mapEdits.NumElements(); i++)
	{
		mapEdits.Get(i)->Redo(pcPage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Init(size uiLimit)
{
	PreInit();
	mapSteps.Init();
	muiDone = 0;
	muiLimit = uiLimit;
	miSettingTime = 0;
	mbSavedLost = false;
	mapKeptMaterials.Init();
	mapKeptGraphs.Init();
	PostInit();
}


void CSculptHistory::Class(void)
{
	Transient();  //The page's: never saved.
	M_Embedded(mapSteps);
	U_Size(muiDone);
	U_Size(muiLimit);
	U_Int64(miSettingTime);
	M_Pointer(mpSaved);
	U_Bool(mbSavedLost);
	M_Embedded(mapKeptMaterials);
	M_Embedded(mapKeptGraphs);
}


void CSculptHistory::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// No steps, as a scene opened or made new has: as Max's Reset, these
// aren't undone.  The scene is as it was saved, unless bChanged, and no
// graphs are kept.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Clear(bool bChanged)
{
	mapSteps.RemoveAll();
	muiDone = 0;
	miSettingTime = 0;
	mpSaved = NULL;
	mbSavedLost = bChanged;
	mapKeptMaterials.RemoveAll();
	mapKeptGraphs.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// pStep, done: what was undone is forgotten.  A setting's step of one
// edit takes the place of the last, if that's a setting's handled less
// than SCULPT_UNDO_PAUSE ago and its one edit is of the same kind and
// thing (CSculptEdit::Merge), so a drag is one step.  Past the limit the
// oldest steps go.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Add(Ptr<CSculptStep> pStep)
{
	Ptr<CSculptStep>	pLast;
	int64				iNow;
	bool				bMerged;

	iNow = GetDebugTickCount();
	while (mapSteps.NumElements() > muiDone)
	{
		if (mapSteps.Get(mapSteps.NumElements() - 1) == mpSaved)
		{
			mbSavedLost = true;
		}
		mapSteps.RemoveAt(mapSteps.NumElements() - 1);
	}

	bMerged = false;
	pLast = GetLastDone();
	if (pStep->mbSetting && pLast.IsNotNull() && pLast->mbSetting && (miSettingTime != 0) && (iNow - miSettingTime < SCULPT_UNDO_PAUSE) &&
		(pStep->mapEdits.NumElements() == 1) && (pLast->mapEdits.NumElements() == 1))
	{
		bMerged = pLast->mapEdits.Get(0)->Merge(&pStep->mapEdits.Get(0));
		if (bMerged && (pLast == mpSaved))
		{
			mbSavedLost = true;
		}
	}
	if (!bMerged)
	{
		mapSteps.Add(pStep);
		muiDone = mapSteps.NumElements();
	}
	miSettingTime = pStep->mbSetting ? iNow : 0;
	Forget();
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest steps past the limit are forgotten.  If the scene was saved
// at one, or before them, it can't be got back to by undoing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Forget(void)
{
	while ((mapSteps.NumElements() > muiLimit) && (mapSteps.NumElements() > 0))
	{
		if (mpSaved.IsNull() || (mapSteps.Get(0) == mpSaved))
		{
			mbSavedLost = true;
		}
		mapSteps.RemoveAt(0);
		if (muiDone > 0)
		{
			muiDone--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The setting's step added last has been shown: the next is timed from
// now, so that it's the same step if it comes within SCULPT_UNDO_PAUSE
// of this, however long showing it took (without a queue's thread a
// change is meshed and baked before the next comes, up to seconds).
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::SettingHandled(void)
{
	if (miSettingTime != 0)
	{
		miSettingTime = GetDebugTickCount();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last step done, undone.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptHistory::Undo(CSculptPage* pcPage)
{
	Ptr<CSculptStep>	pStep;

	if (!CanUndo())
	{
		return false;
	}
	miSettingTime = 0;
	muiDone--;
	pStep = mapSteps.Get(muiDone);
	pStep->Undo(pcPage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The step last undone, again.  False if nothing was undone since the
// last step.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptHistory::Redo(CSculptPage* pcPage)
{
	Ptr<CSculptStep>	pStep;

	if (!CanRedo())
	{
		return false;
	}
	miSettingTime = 0;
	pStep = mapSteps.Get(muiDone);
	muiDone++;
	pStep->Redo(pcPage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The scene is as it's saved now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Saved(void)
{
	mpSaved = GetLastDone();
	mbSavedLost = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the steps done aren't those the scene was saved, opened or
// made new at: undoing back to them leaves none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptHistory::IsChanged(void)
{
	return mbSavedLost || (GetLastDone() != mpSaved);
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps are kept: made smaller, the oldest are forgotten now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::SetLimit(size uiLimit)
{
	muiLimit = uiLimit;
	Forget();
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's graph as the history last has it, NULL if it has none yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptGraph> CSculptHistory::GetKept(Ptr<CSculptMaterial> pMaterial)
{
	size	i;

	for (i = 0; i < mapKeptMaterials.NumElements(); i++)
	{
		if (mapKeptMaterials.Get(i) == pMaterial)
		{
			return mapKeptGraphs.Get(i);
		}
	}
	return Ptr<CSculptGraph>();
}


void CSculptHistory::SetKept(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptGraph> pGraph)
{
	size	i;

	for (i = 0; i < mapKeptMaterials.NumElements(); i++)
	{
		if (mapKeptMaterials.Get(i) == pMaterial)
		{
			mapKeptGraphs.Set(i, pGraph);
			return;
		}
	}
	mapKeptMaterials.Add(pMaterial);
	mapKeptGraphs.Add(pGraph);
}


//////////////////////////////////////////////////////////////////////////
//
// The names Edit's Undo and Redo say, NULL for none to undo or redo.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptHistory::GetUndoName(void)
{
	return CanUndo() ? mapSteps.Get(muiDone - 1)->mszName.Text() : NULL;
}


const char* CSculptHistory::GetRedoName(void)
{
	return CanRedo() ? mapSteps.Get(muiDone)->mszName.Text() : NULL;
}


Ptr<CSculptStep> CSculptHistory::GetLastDone(void) { return (muiDone > 0) ? mapSteps.Get(muiDone - 1) : Ptr<CSculptStep>(); }
bool CSculptHistory::CanUndo(void) { return muiDone > 0; }
bool CSculptHistory::CanRedo(void) { return muiDone < mapSteps.NumElements(); }
size CSculptHistory::NumSteps(void) { return mapSteps.NumElements(); }
size CSculptHistory::NumDone(void) const { return muiDone; }
Ptr<CSculptStep> CSculptHistory::GetStep(size uiIndex) { return mapSteps.Get(uiIndex); }
size CSculptHistory::GetLimit(void) const { return muiLimit; }

