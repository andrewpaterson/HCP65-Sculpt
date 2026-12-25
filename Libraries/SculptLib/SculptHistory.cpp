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


void CSculptGraphEdit::Apply(CSculptPage* pcPage, Ptr<CSculptGraph> pGraph) { pcPage->ApplyGraph(mpOf, pGraph); }


void CSculptStackEdit::Init(Ptr<CSculptObject> pObject, Ptr<CSculptModifiers> pAfter) { CSculptValueEdit::Init(pObject, pObject->mpModifiers, pAfter); }
void CSculptStackEdit::Apply(CSculptPage* pcPage, Ptr<CSculptModifiers> pModifiers) { pcPage->ApplyModifiers(mpOf, pModifiers); }


void CSculptBaseEdit::Init(Ptr<CSculptObject> pObject, Ptr<CSculptBase> pAfter) { CSculptValueEdit::Init(pObject, pObject->mpBase, pAfter); }
void CSculptBaseEdit::Apply(CSculptPage* pcPage, Ptr<CSculptBase> pBase) { pcPage->ApplyBase(mpOf, pBase); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaceEdit::Init(void)
{
	PreInit();
	CSculptEdit::Init();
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
	CSculptEdit::Free();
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


size CSculptPlaceEdit::NumObjects(void) { return mapObjects.NumElements(); }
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

	pcPlace = dynamic_cast<CSculptPlaceEdit*>(pcLater);
	return (pcPlace != NULL) && IsSameSculptObjects(&mapObjects, &pcPlace->mapObjects);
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


void CSculptProperties::TakeChanged(Ptr<CSculptProperties> pWas, Ptr<CSculptProperties> pNow)
{
	if (!pNow->mszName.Equals(pWas->mszName.Text()))
	{
		mszName.Set(pNow->mszName.Text());
	}
	muiColour = (pNow->muiColour != pWas->muiColour) ? pNow->muiColour : muiColour;
	mbHidden = (pNow->mbHidden != pWas->mbHidden) ? pNow->mbHidden : mbHidden;
	mbFrozen = (pNow->mbFrozen != pWas->mbFrozen) ? pNow->mbFrozen : mbFrozen;
	mbCastShadows = (pNow->mbCastShadows != pWas->mbCastShadows) ? pNow->mbCastShadows : mbCastShadows;
	mbReceiveShadows = (pNow->mbReceiveShadows != pWas->mbReceiveShadows) ? pNow->mbReceiveShadows : mbReceiveShadows;
}


//pObject has them.
void CSculptProperties::Give(Ptr<CSculptInstance> pObject)
{
	pObject->mszName.Set(mszName.Text());
	pObject->mpParent = mpParent;
	pObject->mbHidden = mbHidden;
	pObject->mbFrozen = mbFrozen;
	pObject->mbCastShadows = mbCastShadows;
	pObject->mbReceiveShadows = mbReceiveShadows;
	pObject->muiColour = muiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPropertiesEdit::Init(void)
{
	PreInit();
	CSculptEdit::Init();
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


void CSculptPropertiesEdit::Free(void) { CSculptEdit::Free(); }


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


size CSculptPropertiesEdit::NumObjects(void) { return mapObjects.NumElements(); }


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

	pcProperties = dynamic_cast<CSculptPropertiesEdit*>(pcLater);
	return (pcProperties != NULL) && IsSameSculptObjects(&mapObjects, &pcProperties->mapObjects);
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
//
//////////////////////////////////////////////////////////////////////////
void CSculptLinkEdit::Init(void)
{
	PreInit();
	CSculptEdit::Init();
	mpPlaces = OLMalloc<CSculptPlaceEdit>(Lifetime());
	mpParents = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	PostInit();
}


void CSculptLinkEdit::Class(void)
{
	CSculptEdit::Class();
	M_Pointer(mpPlaces);
	M_Pointer(mpParents);
}


void CSculptLinkEdit::Free(void) { CSculptEdit::Free(); }


//////////////////////////////////////////////////////////////////////////
//
// pChild under pParent, NULL for the world.  One that can't be placed from
// it (CSculptInstance::PlaceUnder) keeps the place it has from its parent.
//
//////////////////////////////////////////////////////////////////////////
void CSculptLinkEdit::Add(Ptr<CSculptInstance> pChild, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptProperties>	pAfter;
	SSculptPlace			sBefore;
	SSculptPlace			sAfter;

	//Its place from its parent, which PlaceUnder sets in it: it's put back, as the step sets it.
	sBefore.Get(&pChild);
	if (pChild->PlaceUnder(pParent))
	{
		sAfter.Get(&pChild);
		sBefore.Set(&pChild);
		mpPlaces->Add(pChild, &sBefore, &sAfter);
	}
	pAfter = OLMalloc<CSculptProperties>(Lifetime(), pChild);
	pAfter->mpParent = pParent;
	mpParents->Add(pChild, pAfter);
}


size CSculptLinkEdit::NumObjects(void) { return mpParents->NumObjects(); }


void CSculptLinkEdit::Undo(CSculptPage* pcPage)
{
	mpParents->Undo(pcPage);
	mpPlaces->Undo(pcPage);
}


void CSculptLinkEdit::Redo(CSculptPage* pcPage)
{
	mpPlaces->Redo(pcPage);
	mpParents->Redo(pcPage);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's as they are now.  NULL is what has no material: it's baked
// at the usual density, with no largest image.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterialProperties::Init(Ptr<CSculptMaterial> pMaterial)
{
	PreInit();
	if (pMaterial.IsNotNull())
	{
		mszName.Init(pMaterial->mszName.Text());
		mfTexelsPerUnit = pMaterial->mfTexelsPerUnit;
		miLargestImage = pMaterial->miLargestImage;
		mbTwoSided = pMaterial->mbTwoSided;
	}
	else
	{
		mszName.Init();
		mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;
		miLargestImage = 0;
		mbTwoSided = false;
	}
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


bool CSculptMaterialProperties::IsImageAs(Ptr<CSculptMaterial> pMaterial)
{
	return (mfTexelsPerUnit == pMaterial->mfTexelsPerUnit) && (miLargestImage == pMaterial->miLargestImage) && (mbTwoSided == pMaterial->mbTwoSided);
}


void CSculptMaterialProperties::GiveImage(Ptr<CSculptMaterial> pMaterial)
{
	pMaterial->mfTexelsPerUnit = mfTexelsPerUnit;
	pMaterial->miLargestImage = miLargestImage;
	pMaterial->mbTwoSided = mbTwoSided;
}


void CSculptMaterialEdit::Init(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptMaterialProperties> pAfter) { CSculptValueEdit::Init(pMaterial, OTMalloc<CSculptMaterialProperties>(pMaterial), pAfter); }
void CSculptMaterialEdit::Apply(CSculptPage* pcPage, Ptr<CSculptMaterialProperties> pProperties) { pcPage->ApplyMaterial(mpOf, pProperties); }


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
size CSculptObjectsEdit::NumObjects(void) { return mapInstances.NumElements(); }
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
void CSculptListEdit::Init(size uiIndex, bool bAdded)
{
	PreInit();
	CSculptEdit::Init();
	muiIndex = uiIndex;
	mbAdded = bAdded;
	PostInit();
}


void CSculptListEdit::Class(void)
{
	CSculptEdit::Class();
	U_Size(muiIndex);
	U_Bool(mbAdded);
}


void CSculptListEdit::Undo(CSculptPage* pcPage) { Apply(pcPage, !mbAdded); }
void CSculptListEdit::Redo(CSculptPage* pcPage) { Apply(pcPage, mbAdded); }
void CSculptListEdit::Apply(CSculptPage* pcPage, bool bAdd) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptObjectEdit::Init(Ptr<CSculptInstance> pObject, size uiIndex, bool bAdded)
{
	PreInit();
	CSculptListEdit::Init(uiIndex, bAdded);
	mpObject = pObject;
	PostInit();
}


void CSculptObjectEdit::Class(void)
{
	CSculptListEdit::Class();
	M_Pointer(mpObject);
}


void CSculptObjectEdit::Apply(CSculptPage* pcPage, bool bAdd)
{
	if (bAdd)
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
	CSculptListEdit::Init(uiIndex, bAdded);
	mpMaterial = pMaterial;
	PostInit();
}


void CSculptMaterialListEdit::Class(void)
{
	CSculptListEdit::Class();
	M_Pointer(mpMaterial);
}


void CSculptMaterialListEdit::Apply(CSculptPage* pcPage, bool bAdd)
{
	if (bAdd)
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
// pStep, done: what was undone is forgotten.  A setting's step takes the
// place of the last, if that's a setting's handled less than
// SCULPT_UNDO_PAUSE ago and its edits are of the same kinds and things
// (CSculptStep::Merge), so a drag is one step.  Past the limit the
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
		ForgetLast();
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
// The last step goes, which is undone: those before it can still be
// redone.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::ForgetLast(void)
{
	size	uiLast;

	uiLast = mapSteps.NumElements() - 1;
	mbSavedLost = mbSavedLost || (mapSteps.Get(uiLast) == mpSaved);
	mapSteps.RemoveAt(uiLast);
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest steps done go until no more than the limit are changes, with
// the steps that only select before each.  With none done left, as when
// the limit is made smaller, the last undone go, as what's undone is only
// ever redone from its first.  Then the oldest that only select go, one by
// one, past SCULPT_SELECT_STEPS: each says all that was selected before
// and after it, so one can go from between two others.
//
// Saved at a step that goes, the scene is as it was saved once every step
// left is undone.  Saved before one that goes, it never is again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptHistory::Forget(void)
{
	Ptr<CSculptStep>	pStep;
	size				uiNum;
	size				i;

	for (uiNum = NumOf(false); uiNum > muiLimit; uiNum -= pStep->mbSelectionOnly ? 0 : 1)
	{
		if (muiDone == 0)
		{
			pStep = mapSteps.Get(mapSteps.NumElements() - 1);
			ForgetLast();
			continue;
		}
		pStep = mapSteps.Get(0);
		if (pStep == mpSaved)
		{
			mpSaved = NULL;
		}
		else if (!pStep->mbSelectionOnly && mpSaved.IsNull())
		{
			mbSavedLost = true;
		}
		mapSteps.RemoveAt(0);
		muiDone--;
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
size CSculptHistory::GetLimit(void) const { return muiLimit; }
int64 CSculptHistory::GetChanges(void) const { return miChanges; }

