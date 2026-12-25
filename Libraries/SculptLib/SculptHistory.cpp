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
bool CSculptEdit::CanMerge(CSculptEdit* pcLater) { return false; }
void CSculptEdit::Merge(CSculptEdit* pcLater) {}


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


//noinspection DuplicatedCode: a class's own list of its fields.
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
bool CSculptGraphEdit::CanMerge(CSculptEdit* pcLater)
{
	CSculptGraphEdit*	pcGraph;

	pcGraph = dynamic_cast<CSculptGraphEdit*>(pcLater);
	return (pcGraph != NULL) && (pcGraph->mpMaterial == mpMaterial);
}
void CSculptGraphEdit::Merge(CSculptEdit* pcLater) { mpAfter = static_cast<CSculptGraphEdit*>(pcLater)->mpAfter; }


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


//noinspection DuplicatedCode: a class's own list of its fields.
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
bool CSculptStackEdit::CanMerge(CSculptEdit* pcLater)
{
	CSculptStackEdit*	pcStack;

	pcStack = dynamic_cast<CSculptStackEdit*>(pcLater);
	return (pcStack != NULL) && (pcStack->mpObject == mpObject);
}
void CSculptStackEdit::Merge(CSculptEdit* pcLater) { mpAfter = static_cast<CSculptStackEdit*>(pcLater)->mpAfter; }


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
// Later changes of a dragged setting, as a primitive's.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBaseEdit::CanMerge(CSculptEdit* pcLater)
{
	CSculptBaseEdit*	pcBase;

	pcBase = dynamic_cast<CSculptBaseEdit*>(pcLater);
	return (pcBase != NULL) && (pcBase->mpObject == mpObject);
}
void CSculptBaseEdit::Merge(CSculptEdit* pcLater) { mpAfter = static_cast<CSculptBaseEdit*>(pcLater)->mpAfter; }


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
	U_Unknown(CArraySculptPlaces, masBefore);
	U_Unknown(CArraySculptPlaces, masAfter);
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
	SSculptPlace	sBefore;
	SSculptPlace	sAfter;

	sBefore.Get(&pObject);
	sAfter = sBefore;
	if (psPosition != NULL)
	{
		sAfter.sPosition = *psPosition;
	}
	if (psRotation != NULL)
	{
		sAfter.sRotation = *psRotation;
	}
	if (psScale != NULL)
	{
		sAfter.sScale = *psScale;
	}
	Add(pObject, &sBefore, &sAfter);
}


void CSculptPlaceEdit::Add(Ptr<CSculptInstance> pObject, SSculptPlace* psBefore, SSculptPlace* psAfter)
{
	mapObjects.Add(pObject);
	masBefore.Add(psBefore);
	masAfter.Add(psAfter);
}


void CSculptPlaceEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyPlaces(&mapObjects, &masBefore); }
void CSculptPlaceEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyPlaces(&mapObjects, &masAfter); }


//////////////////////////////////////////////////////////////////////////
//
// Of the same objects, in the same order: their places after pcLater.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPlaceEdit::CanMerge(CSculptEdit* pcLater)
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
	return true;
}
void CSculptPlaceEdit::Merge(CSculptEdit* pcLater) { masAfter.Copy(&static_cast<CSculptPlaceEdit*>(pcLater)->masAfter); }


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
	muiColour = pObject->muiColour;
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
	U_UInt32(muiColour);
}


void CSculptProperties::Free(void)
{
	mszName.Kill();
}


bool CSculptProperties::IsSame(Ptr<CSculptProperties> pOther)
{
	return mszName.Equals(pOther->mszName.Text()) && (mpParent == pOther->mpParent) && (muiColour == pOther->muiColour) && (mbHidden == pOther->mbHidden) &&
		(mbFrozen == pOther->mbFrozen) && (mbCastShadows == pOther->mbCastShadows) && (mbReceiveShadows == pOther->mbReceiveShadows);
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
// Later changes to the same objects, in the same order: a colour dragged
// in a picker.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPropertiesEdit::CanMerge(CSculptEdit* pcLater)
{
	CSculptPropertiesEdit*	pcProperties;
	size					i;

	pcProperties = dynamic_cast<CSculptPropertiesEdit*>(pcLater);
	if ((pcProperties == NULL) || (pcProperties->mapObjects.NumElements() != mapObjects.NumElements()))
	{
		return false;
	}
	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		if (mapObjects.Get(i) != pcProperties->mapObjects.Get(i))
		{
			return false;
		}
	}
	return true;
}


void CSculptPropertiesEdit::Merge(CSculptEdit* pcLater)
{
	size	i;

	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		mapAfter.Set(i, static_cast<CSculptPropertiesEdit*>(pcLater)->mapAfter.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's as they are now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialProperties::Init(Ptr<CSculptMaterial> pMaterial)
{
	PreInit();
	mszName.Init(pMaterial->mszName.Text());
	mfTexelsPerUnit = pMaterial->mfTexelsPerUnit;
	miLargestImage = pMaterial->miLargestImage;
	mbTwoSided = pMaterial->mbTwoSided;
	PostInit();
}


void CSculptMaterialProperties::Class(void)
{
	Transient();  //A step of the history's: never saved.
	U_String(mszName);
	U_Float32(mfTexelsPerUnit);
	U_Int32(miLargestImage);
	U_Bool(mbTwoSided);
}


void CSculptMaterialProperties::Free(void) { mszName.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's as they are now before, and pAfter after.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialEdit::Init(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptMaterialProperties> pAfter)
{
	PreInit();
	CSculptEdit::Init();
	mpMaterial = pMaterial;
	mpBefore = OTMalloc<CSculptMaterialProperties>(pMaterial);
	mpAfter = pAfter;
	PostInit();
}


void CSculptMaterialEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpMaterial);
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


void CSculptMaterialEdit::Free(void) { CSculptEdit::Free(); }
void CSculptMaterialEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyMaterial(mpMaterial, mpBefore); }
void CSculptMaterialEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyMaterial(mpMaterial, mpAfter); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptMaterialEdit::CanMerge(CSculptEdit* pcLater)
{
	CSculptMaterialEdit*	pcMaterial;

	pcMaterial = dynamic_cast<CSculptMaterialEdit*>(pcLater);
	return (pcMaterial != NULL) && (pcMaterial->mpMaterial == mpMaterial);
}
void CSculptMaterialEdit::Merge(CSculptEdit* pcLater) { mpAfter = static_cast<CSculptMaterialEdit*>(pcLater)->mpAfter; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptObjectsEdit::Init(void)
{
	PreInit();
	CSculptEdit::Init();
	mapInstances.Init();
	mapBefore.Init();
	mapAfter.Init();
	PostInit();
}


void CSculptObjectsEdit::Class(void)
{
	CSculptEdit::Class();
	M_Embedded(mapInstances);
	M_Embedded(mapBefore);
	M_Embedded(mapAfter);
}


void CSculptObjectsEdit::Free(void) { CSculptEdit::Free(); }
void CSculptObjectsEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyObjects(&mapInstances, &mapBefore); }
void CSculptObjectsEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyObjects(&mapInstances, &mapAfter); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptObjectsEdit::Add(Ptr<CSculptInstance> pInstance, Ptr<CSculptObject> pAfter)
{
	mapInstances.Add(pInstance);
	mapBefore.Add(pInstance->mpObject);
	mapAfter.Add(pAfter);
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
void CSculptMaterialListEdit::Init(Ptr<CSculptMaterial> pMaterial, size uiIndex, bool bAdded)
{
	PreInit();
	CSculptEdit::Init();
	mpMaterial = pMaterial;
	muiIndex = uiIndex;
	mbAdded = bAdded;
	PostInit();
}


void CSculptMaterialListEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpMaterial);
	U_Size(muiIndex);
	U_Bool(mbAdded);
}


void CSculptMaterialListEdit::Free(void) { CSculptEdit::Free(); }


void CSculptMaterialListEdit::Undo(CSculptPage* pcPage)
{
	if (mbAdded)
	{
		pcPage->ApplyMaterialRemove(mpMaterial);
	}
	else
	{
		pcPage->ApplyMaterialAdd(mpMaterial, muiIndex);
	}
}


void CSculptMaterialListEdit::Redo(CSculptPage* pcPage)
{
	if (mbAdded)
	{
		pcPage->ApplyMaterialAdd(mpMaterial, muiIndex);
	}
	else
	{
		pcPage->ApplyMaterialRemove(mpMaterial);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptAssignEdit::Init(Ptr<CSculptObject> pObject, int32 iSlot, Ptr<CSculptMaterial> pAfter)
{
	PreInit();
	CSculptEdit::Init();
	mpObject = pObject;
	miSlot = iSlot;
	mpBefore = pObject->GetMaterial(iSlot);
	mpAfter = pAfter;
	PostInit();
}


void CSculptAssignEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpObject);
	U_Int32(miSlot);
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


void CSculptAssignEdit::Free(void) { CSculptEdit::Free(); }
void CSculptAssignEdit::Undo(CSculptPage* pcPage) { pcPage->ApplyAssign(mpObject, miSlot, mpBefore); }
void CSculptAssignEdit::Redo(CSculptPage* pcPage) { pcPage->ApplyAssign(mpObject, miSlot, mpAfter); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelectEdit::Init(Ptr<CSculptSelection> pBefore, Ptr<CSculptSelection> pAfter)
{
	PreInit();
	CSculptEdit::Init();
	mpBefore = pBefore;
	mpAfter = pAfter;
	PostInit();
}


void CSculptSelectEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpBefore);
	M_Pointer(mpAfter);
}


void CSculptSelectEdit::Free(void) { CSculptEdit::Free(); }
void CSculptSelectEdit::Undo(CSculptPage* pcPage) { pcPage->ApplySelection(mpBefore); }
void CSculptSelectEdit::Redo(CSculptPage* pcPage) { pcPage->ApplySelection(mpAfter); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptStep::Init(const char* szName, bool bSetting, bool bSelectionOnly)
{
	PreInit();
	mszName.Init(szName);
	mapEdits.Init();
	mbSetting = bSetting;
	mbSelectionOnly = bSelectionOnly;
	PostInit();
}


void CSculptStep::Class(void)
{
	Transient();  //The history's: never saved.
	U_String(mszName);
	M_Embedded(mapEdits);
	U_Bool(mbSetting);
	U_Bool(mbSelectionOnly);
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
// Each edit takes the "after" of pcLater's, if both are a setting's and
// the edits are all of the same things.  False, and nothing's changed, if
// not.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptStep::Merge(CSculptStep* pcLater)
{
	size	i;

	if (!mbSetting || !pcLater->mbSetting || !mszName.Equals(pcLater->mszName) || (mapEdits.NumElements() != pcLater->mapEdits.NumElements()))
	{
		return false;
	}
	for (i = 0; i < mapEdits.NumElements(); i++)
	{
		if (!mapEdits.Get(i)->CanMerge(&pcLater->mapEdits.Get(i)))
		{
			return false;
		}
	}
	for (i = 0; i < mapEdits.NumElements(); i++)
	{
		mapEdits.Get(i)->Merge(&pcLater->mapEdits.Get(i));
	}
	return true;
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
	miChanges = 0;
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
	U_Int64(miChanges);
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
	miChanges++;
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
// thing (CSculptStep::Merge), so a drag is one step.  Past the limit the
// oldest changes go, and past theirs the oldest steps that only select.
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
	if (pLast.IsNotNull() && (miSettingTime != 0) && (iNow - miSettingTime < SCULPT_UNDO_PAUSE))
	{
		bMerged = pLast->Merge(&pStep);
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
	miChanges += pStep->mbSelectionOnly ? 0 : 1;
	miSettingTime = pStep->mbSetting ? iNow : 0;
	Forget();
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest steps go until no more than the limit are changes: the steps
// that only select, before the oldest of those left, go with them.  Then
// the oldest that only select, one by one, past SCULPT_SELECT_STEPS: each
// says all that was selected before and after it, so one can go from
// between two others.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Forget(void)
{
	Ptr<CSculptStep>	pStep;
	size				uiNum;
	size				i;

	for (uiNum = NumOf(false); uiNum > muiLimit; uiNum -= pStep->mbSelectionOnly ? 0 : 1)
	{
		pStep = mapSteps.Get(0);
		if (!pStep->mbSelectionOnly && (mpSaved.IsNull() || (pStep == mpSaved)))
		{
			mbSavedLost = true;
		}
		mapSteps.RemoveAt(0);
		if (muiDone > 0)
		{
			muiDone--;
		}
	}

	uiNum = NumOf(true);
	for (i = 0; (uiNum > SCULPT_SELECT_STEPS) && (i < mapSteps.NumElements());)
	{
		if (!mapSteps.Get(i)->mbSelectionOnly)
		{
			i++;
			continue;
		}
		mapSteps.RemoveAt(i);
		uiNum--;
		if (i < muiDone)
		{
			muiDone--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps only select, or how many are changes.
//
//////////////////////////////////////////////////////////////////////////
size CSculptHistory::NumOf(bool bSelectionOnly)
{
	size	i;
	size	uiNum;

	uiNum = 0;
	for (i = 0; i < mapSteps.NumElements(); i++)
	{
		uiNum += (mapSteps.Get(i)->mbSelectionOnly == bSelectionOnly) ? 1 : 0;
	}
	return uiNum;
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
// How many steps are done once it's undone, ARRAY_ELEMENT_NOT_FOUND if
// there's nothing to: one fewer with bStep, else those before the last
// change done.
//
//////////////////////////////////////////////////////////////////////////
size CSculptHistory::FindUndo(bool bStep)
{
	size	i;

	for (i = muiDone; i > 0; i--)
	{
		if (bStep || !mapSteps.Get(i - 1)->mbSelectionOnly)
		{
			return i - 1;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps are done once it's redone, ARRAY_ELEMENT_NOT_FOUND if
// there's nothing to: one more with bStep, else those up to the next
// change undone, or all of them if there's none.
//
//////////////////////////////////////////////////////////////////////////
size CSculptHistory::FindRedo(bool bStep)
{
	size	i;

	if (muiDone >= mapSteps.NumElements())
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	for (i = muiDone; i < mapSteps.NumElements(); i++)
	{
		if (bStep || !mapSteps.Get(i)->mbSelectionOnly)
		{
			return i + 1;
		}
	}
	return mapSteps.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Undone as far as FindUndo says.  False if there's nothing to undo.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptHistory::Undo(CSculptPage* pcPage, bool bStep)
{
	Ptr<CSculptStep>	pStep;
	size				uiDone;

	uiDone = FindUndo(bStep);
	if (uiDone == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	miSettingTime = 0;
	while (muiDone > uiDone)
	{
		muiDone--;
		pStep = mapSteps.Get(muiDone);
		pStep->Undo(pcPage);
		miChanges += pStep->mbSelectionOnly ? 0 : 1;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was undone is done again as far as FindRedo says.  False if nothing
// was undone since the last step.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptHistory::Redo(CSculptPage* pcPage, bool bStep)
{
	Ptr<CSculptStep>	pStep;
	size				uiDone;

	uiDone = FindRedo(bStep);
	if (uiDone == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	miSettingTime = 0;
	while (muiDone < uiDone)
	{
		pStep = mapSteps.Get(muiDone);
		muiDone++;
		pStep->Redo(pcPage);
		miChanges += pStep->mbSelectionOnly ? 0 : 1;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The scene is as it's saved now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Saved(void)
{
	mpSaved = GetLastChange();
	mbSavedLost = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the changes done aren't those the scene was saved, opened or
// made new at: undoing back to them leaves none.  Selecting isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptHistory::IsChanged(void)
{
	return mbSavedLost || (GetLastChange() != mpSaved);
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
// The names Edit's Undo and Redo say, NULL for none to undo or redo: the
// change's, or with bStep the step's.
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptHistory::GetUndoName(bool bStep)
{
	size	uiDone;

	uiDone = FindUndo(bStep);
	return (uiDone == ARRAY_ELEMENT_NOT_FOUND) ? NULL : mapSteps.Get(uiDone)->mszName.Text();
}


const char* CSculptHistory::GetRedoName(bool bStep)
{
	size	uiDone;

	uiDone = FindRedo(bStep);
	return (uiDone == ARRAY_ELEMENT_NOT_FOUND) ? NULL : mapSteps.Get(uiDone - 1)->mszName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The last step done that isn't only selecting, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptStep> CSculptHistory::GetLastChange(void)
{
	size	uiDone;

	uiDone = FindUndo(false);
	return (uiDone == ARRAY_ELEMENT_NOT_FOUND) ? Ptr<CSculptStep>() : mapSteps.Get(uiDone);
}


Ptr<CSculptStep> CSculptHistory::GetLastDone(void) { return (muiDone > 0) ? mapSteps.Get(muiDone - 1) : Ptr<CSculptStep>(); }
bool CSculptHistory::CanUndo(bool bStep) { return FindUndo(bStep) != ARRAY_ELEMENT_NOT_FOUND; }
bool CSculptHistory::CanRedo(bool bStep) { return FindRedo(bStep) != ARRAY_ELEMENT_NOT_FOUND; }
size CSculptHistory::NumSteps(void) { return mapSteps.NumElements(); }
size CSculptHistory::NumDone(void) const { return muiDone; }
Ptr<CSculptStep> CSculptHistory::GetStep(size uiIndex) { return mapSteps.Get(uiIndex); }
size CSculptHistory::GetLimit(void) const { return muiLimit; }
int64 CSculptHistory::GetChanges(void) const { return miChanges; }

