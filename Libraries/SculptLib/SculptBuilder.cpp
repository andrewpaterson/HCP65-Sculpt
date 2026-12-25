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
#include <math.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/Timer.h"
#include "BaseLib/Quaternion.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptBuilder.h"
#include "SculptCompound.h"


//An object's CSculptPlaced, by the object.
typedef CHashMapPrimitiveTemplate<CSculptInstance*, CSculptPlaced*>	CHashMapSculptPlaced;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilt::Init(Ptr<CSculptObject> pObject, Ptr<CMeshEditor> pEditor)
{
	PreInit();
	mpObject = pObject;
	mpEditor = pEditor;
	muiAsked = 0;
	muiShown = 0;
	mbCoarseAsked = false;
	mbCoarseShown = false;
	mbMeshShown = false;
	msMinimum.Init(1.0f, 1.0f, 1.0f);
	msMaximum.Init(0.0f, 0.0f, 0.0f);
	mbInView = true;
	mbAllHidden = false;
	mpMade = NULL;
	mapReads.Init();
	mapReaders.Init();
	mpReadsOf = NULL;
	masPlacings.Init();
	miDepth = 0;
	mbRing = false;
	mbToAsk = false;
	mbModified = false;
	mbApplied = false;
	mbOperand = false;
	PostInit();
}


void CSculptBuilt::Class(void)
{
	Transient();  //Made again from the scene each run.
	M_Pointer(mpObject);
	M_Pointer(mpEditor);
	U_Size(muiAsked);
	U_Size(muiShown);
	U_Bool(mbCoarseAsked);
	U_Bool(mbCoarseShown);
	U_Bool(mbMeshShown);
	U_3Float32(msMinimum);
	U_3Float32(msMaximum);
	M_Pointer(mpAsked);
	M_Pointer(mpBefore);
	U_Bool(mbInView);
	U_Bool(mbAllHidden);
	M_Pointer(mpMade);
	M_Embedded(mapReads);
	M_Embedded(mapReaders);
	M_Pointer(mpReadsOf);
	U_Unknown(CArraySculptPlacings, masPlacings);
	U_Int32(miDepth);
	U_Bool(mbRing);
	U_Bool(mbToAsk);
	U_Bool(mbModified);
	U_Bool(mbApplied);
	U_Bool(mbOperand);
}


void CSculptBuilt::Free(void) { masPlacings.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// pInstance's CInstance, with its connection, which holds its matrices,
// and a mesh of pBuilt's editor, if it has one; out of the drawn scene,
// and hidden if pInstance is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::Init(Ptr<CSculptInstance> pInstance, Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CConnection>	pConnection;

	PreInit();
	mpInstance = pInstance;
	mbInScene = false;
	mbSelected = false;
	mbSetAside = false;
	mbOperand = false;
	mpCopiesOf = NULL;
	masCopied.Init();

	pConnection = OTMalloc<CConnection>();
	pConnection->msLocalMatrix.Identity();
	pConnection->msWorldMatrix.Identity();
	mpDrawn = OTMalloc<CInstance>();
	mpDrawn->mapConnections.Add(pConnection);
	SetBuilt(pBuilt);
	if (mpInstance->mbHidden)
	{
		mpDrawn->Hide();
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Its mesh is pBuilt's editor's from now on, or it has none.  One that
// shows copies has theirs, once they're made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::SetBuilt(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CInstanceMesh>	pMesh;

	mpBuilt = pBuilt;
	mpCopiesOf = NULL;
	mpDrawn->mapMeshes.RemoveAll();
	if (mpBuilt.IsNotNull() && !MakesCopies())
	{
		pMesh = OTMalloc<CInstanceMesh>(mpBuilt->mpEditor);
		pMesh->mapConnections.Add(GetConnection());
		mpDrawn->mapMeshes.Add(pMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another material and not another colour in the one there was, as a
// renderer tells one from another by its object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::Dress(void)
{
	if (mpBuilt.IsNotNull() && !MakesCopies())
	{
		mpDrawn->mapMeshes.Get(0)->mapMaterials.RemoveAll();
		DressMesh(&mpDrawn->mapMeshes.Get(0), &mpInstance, "");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcMesh, which has no materials of its own, is given pcInstance's
// colour's, named szName, over each of the mesh's that is of a slot with
// no material.  One the object's kind has two sided stays so.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPlaced::DressMesh(CInstanceMesh* pcMesh, CSculptInstance* pcInstance, const char* szName)
{
	CSculptObject*	pcObject;
	Ptr<CMaterial>	apPlain[2];  //One sided, and two.
	int32			iNumSlots;
	int32			iTwoSided;
	int32			i;

	pcObject = &pcInstance->mpObject;
	iNumSlots = pcObject->mpBase->NumMeshSlots();
	for (i = 0; i < iNumSlots; i++)
	{
		if (pcObject->GetMaterial(pcObject->mpBase->GetMeshSlot(i)).IsNull())
		{
			iTwoSided = pcObject->mpBase->IsMeshSlotTwoSided(i) ? 1 : 0;
			if (apPlain[iTwoSided].IsNull())
			{
				apPlain[iTwoSided] = CSculptJob::MakePlainMaterial(LT_Transient, pcInstance->muiColour);
				apPlain[iTwoSided]->mszName.Set(szName);
				apPlain[iTwoSided]->msProperties.mbTwoSided = (iTwoSided != 0);
			}
			while (pcMesh->mapMaterials.NumElements() < (size)i)
			{
				pcMesh->mapMaterials.Add(Ptr<CMaterial>());  //The mesh's own.
			}
			pcMesh->mapMaterials.Add(apPlain[iTwoSided]);
		}
	}
}


void CSculptPlaced::Class(void)
{
	Transient();
	M_Pointer(mpInstance);
	M_Pointer(mpBuilt);
	M_Pointer(mpDrawn);
	U_Bool(mbInScene);
	U_Bool(mbSelected);
	U_Bool(mbSetAside);
	U_Bool(mbOperand);
	M_Pointer(mpCopiesOf);
	U_Unknown(CArraySculptCopied, masCopied);
}


void CSculptPlaced::Free(void) { masCopied.Kill(); }
Ptr<CConnection> CSculptPlaced::GetConnection(void) { return mpDrawn->mapConnections.Get(0); }
bool CSculptPlaced::IsShown(void) { return !mpInstance->mbHidden && !mbSetAside; }
bool CSculptPlaced::MakesCopies(void) { return mpInstance->mpObject.IsNotNull() && mpInstance->mpObject->mpBase.IsNotNull() && mpInstance->mpObject->mpBase->MakesCopies(); }


//////////////////////////////////////////////////////////////////////////
//
// An empty drawn scene, which pViewed is to be given.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Init(Ptr<CViewedScene> pViewed)
{
	PreInit();
	mpDrawn = OTMalloc<CScene>();
	mpViewed = pViewed;
	mapBuilt.Init();
	mapPlaced.Init();
	mcPlaced.Init();
	mcByConnection.Init();
	mapCopying.Init();
	mapJobs.Init();
	muiRevision = 0;
	miLastShown = 0;
	mbDepthsStale = false;
	mbIsolated = false;
	miDeepest = 0;
	PostInit();
}


void CSculptBuilder::Class(void)
{
	Transient();  //The page's: made again each run.
	M_Pointer(mpDrawn);
	M_Pointer(mpViewed);
	M_Embedded(mapBuilt);
	M_Embedded(mapPlaced);
	U_Unknown(CHashMapSculptPlaced, mcPlaced);
	U_Unknown(CHashMapSculptDrawn, mcByConnection);
	M_Embedded(mapCopying);
	M_Embedded(mapJobs);
	U_Size(muiRevision);
	U_Int64(miLastShown);
	U_Bool(mbDepthsStale);
	U_Int32(miDeepest);
	U_Bool(mbIsolated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Free(void)
{
	mcByConnection.Kill();
	mcPlaced.Kill();
}


Ptr<CScene> CSculptBuilder::GetDrawn(void) const { return mpDrawn; }
size CSculptBuilder::NumBuilt(void) { return mapBuilt.NumElements(); }
Ptr<CSculptBuilt> CSculptBuilder::GetBuilt(size uiIndex) { return mapBuilt.Get(uiIndex); }
size CSculptBuilder::NumPlaced(void) { return mapPlaced.NumElements(); }
Ptr<CSculptPlaced> CSculptBuilder::GetPlaced(size uiIndex) { return mapPlaced.Get(uiIndex); }
bool CSculptBuilder::IsMaking(void) { return mapJobs.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// The drawn scene is pScene's from now: what was kept for another's goes,
// with the jobs asked for it, which the queue makes all the same and are
// let go of; each object has its CInstance, out of the drawn scene until
// its CSculptObject's first job is made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Reset(Ptr<CSculptScene> pScene)
{
	size	i;

	mbIsolated = false;
	TakeOutOfScene();
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		mapBuilt.Get(i)->mapReads.RemoveAll();
		mapBuilt.Get(i)->mapReaders.RemoveAll();
		mpViewed->SetMade(mapBuilt.Get(i)->mpEditor, NULL);
	}
	for (i = 0; i < mapJobs.NumElements(); i++)
	{
		LetGo(mapJobs.Get(i));
	}
	mcPlaced.ReInit();
	mcByConnection.ReInit();
	mapCopying.RemoveAll();
	mapPlaced.RemoveAll();
	mapBuilt.RemoveAll();
	mapJobs.RemoveAll();
	mbDepthsStale = true;
	miDeepest = 0;
	for (i = 0; i < pScene->NumObjects(); i++)
	{
		AddPlaced(pScene->GetObjectAt(i));
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		Hang(mapPlaced.Get(i));  //Once every object has its connection, as a parent may come after its child.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance, an object new to the scene, has its CInstance, placed and
// hung from its parent's, which must already have theirs, and drawn at
// once if its CSculptObject's mesh is made.  Its CSculptBuilt if that's
// new too, for the page to ask a job for.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::Added(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;
	bool				bNew;
	size				i;

	bNew = FindBuilt(pInstance->mpObject).IsNull();
	pPlaced = AddPlaced(pInstance);
	Hang(pPlaced);
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (&mapPlaced.GetPlain(i)->mpInstance->mpParent == &pInstance)
		{
			Hang(mapPlaced.Get(i));  //One put back before its parent was.
		}
	}
	if (bNew)
	{
		return pPlaced->mpBuilt;
	}
	if (pPlaced->mpBuilt.IsNotNull() && pPlaced->mpBuilt->mbMeshShown)
	{
		PutInScene(pPlaced);
	}
	FindCopies();
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's record, its CSculptObject's too if it's the first object
// of it: an editor of the builder's own unless it's the current object's.
// A compound's operands' too.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPlaced> CSculptBuilder::AddPlaced(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = OTMalloc<CSculptPlaced>(pInstance, BuiltFor(pInstance->mpObject));
	mapPlaced.Add(pPlaced);
	*mcPlaced.Put(&pInstance) = &pPlaced;
	*mcByConnection.Put(&pPlaced->mpDrawn->mapConnections.Get(0)) = &pPlaced;
	if (pPlaced->mpBuilt.IsNotNull() && pPlaced->MakesCopies())
	{
		mapCopying.Add(pPlaced);
	}
	Dress(pPlaced);
	pPlaced->mbOperand = CSculptCompoundBase::Of(&pInstance).IsNotNull();
	if (pPlaced->mbOperand && pPlaced->mpBuilt.IsNotNull())
	{
		pPlaced->mpBuilt->mbOperand = true;
		FindOperandBounds(pPlaced->mpBuilt, &pInstance->mpObject->mpBase->MakeShape());
	}
	AddOperands(pInstance);
	return pPlaced;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of pInstance's operands that have no record have one, if it's a
// compound.  False if they all had.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::AddOperands(Ptr<CSculptInstance> pInstance)
{
	CSculptCompoundBase*	pcCompound;
	Ptr<CSculptInstance>	pOperand;
	bool					bAdded;
	size					i;

	bAdded = false;
	pcCompound = pInstance->mpObject.IsNull() ? NULL : dynamic_cast<CSculptCompoundBase*>(&pInstance->mpObject->mpBase);
	for (i = 0; (pcCompound != NULL) && (i < pcCompound->NumOperands()); i++)
	{
		pOperand = pcCompound->GetOperand(i)->mpInstance;
		if (FindPlaced(pOperand).IsNull())
		{
			Hang(AddPlaced(pOperand));
			bAdded = true;
		}
	}
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// pObject was given another base: those that were its operands and aren't
// go, and those that are and weren't have theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::FindOperands(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptPlaced>		pPlaced;
	Ptr<CSculptInstance>	pCompound;
	CArray<CSculptInstance>	apGone;
	bool					bChanged;
	size					i;

	apGone.Init();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (pPlaced->mpInstance->mpObject == pObject)
		{
			pCompound = pPlaced->mpInstance;
		}
		if (pPlaced->mbOperand && (pPlaced->mpInstance->mpParent->mpObject == pObject) && CSculptCompoundBase::Of(&pPlaced->mpInstance).IsNull())
		{
			apGone.Add(pPlaced->mpInstance);
		}
	}
	bChanged = apGone.NumElements() > 0;
	for (i = 0; i < apGone.NumElements(); i++)
	{
		Removed(apGone.Get(i));
	}
	apGone.Kill();
	if (pCompound.IsNotNull())
	{
		bChanged |= AddOperands(pCompound);
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindOperandBounds(Ptr<CSculptBuilt> pBuilt, CShape* pcShape)
{
	SFloat32Bounds	sBounds;

	pBuilt->msMinimum.Init(1.0f, 1.0f, 1.0f);
	pBuilt->msMaximum.Init(0.0f, 0.0f, 0.0f);
	if ((pcShape != NULL) && HasSculptEnds(pcShape))
	{
		pcShape->GetBounds(&sBounds);
		pBuilt->msMinimum = sBounds.sMinimum;
		pBuilt->msMaximum = sBounds.sMaximum;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt, an operand's, is as it's to be, its shape pcShape (NULL for none):
// nothing is made of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::KeepOperand(Ptr<CSculptBuilt> pBuilt, CShape* pcShape)
{
	NothingToMake(pBuilt);
	FindOperandBounds(pBuilt, pcShape);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's CSculptBuilt, made if there's none.  NULL for a base of no
// mesh.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::BuiltFor(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CMeshEditor>	pEditor;

	if (pObject.IsNull() || pObject->mpBase.IsNull() || !pObject->mpBase->MakesMesh())
	{
		return NULL;
	}
	pBuilt = FindBuilt(pObject);
	if (pBuilt.IsNull())
	{
		pEditor = CSculptJob::MakeEditor(LT_Transient, &pObject->mpBase);
		if (pObject->mpModifiers.IsNotNull())
		{
			pObject->mpModifiers->Give(&pEditor);
		}
		FindReadsAgain(pObject);
		pBuilt = OTMalloc<CSculptBuilt>(pObject, pEditor);
		mapBuilt.Add(pBuilt);
	}
	return pBuilt;
}


//////////////////////////////////////////////////////////////////////////
//
// pPlaced's connection hangs from its object's parent's (from the world
// for none) where its object's place puts it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Hang(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CConnection>	pConnection;
	Ptr<CSculptPlaced>	pParent;

	pConnection = pPlaced->GetConnection();
	pParent = FindPlaced(pPlaced->mpInstance->mpParent);
	pConnection->mpParent = pParent.IsNotNull() ? pParent->GetConnection() : Ptr<CConnection>();
	LocalMatrix(&pPlaced->mpInstance, &pConnection->msLocalMatrix);
	WorldMatrix(&pPlaced->mpInstance, &pConnection->msWorldMatrix);
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance has gone from the scene, and its CInstance goes with it; so
// does its CSculptObject's editor if no other object has it, and the jobs
// asked for it, which the queue makes all the same and are let go of.
// Its children are hung again by whoever took it away (Placed); a
// compound's operands go with it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Removed(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>		pPlaced;
	Ptr<CSculptBuilt>		pBuilt;
	CSculptCompoundBase*	pcCompound;
	size					i;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull())
	{
		return;
	}
	pcCompound = pInstance->mpObject.IsNull() ? NULL : dynamic_cast<CSculptCompoundBase*>(&pInstance->mpObject->mpBase);
	for (i = 0; (pcCompound != NULL) && (i < pcCompound->NumOperands()); i++)
	{
		Removed(pcCompound->GetOperand(i)->mpInstance);
	}
	TakeOutOfScene(pPlaced);
	pBuilt = pPlaced->mpBuilt;
	mcPlaced.Remove(&pInstance);
	mcByConnection.Remove(&pPlaced->mpDrawn->mapConnections.Get(0));
	if (pPlaced->MakesCopies())
	{
		mapCopying.Remove(pPlaced);
	}
	mapPlaced.Remove(pPlaced);
	DropUnused(pBuilt);
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt goes, with whatever is being made for it, if no object is of it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::DropUnused(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	if (pBuilt.IsNull() || IsUsed(pBuilt))
	{
		return;
	}
	for (i = mapJobs.NumElements(); i > 0; i--)
	{
		if (mapJobs.Get(i - 1)->mpObject == pBuilt->mpObject)
		{
			LetGo(mapJobs.Get(i - 1));
			mapJobs.RemoveAt(i - 1);
		}
	}
	for (i = 0; i < pBuilt->mapReaders.NumElements(); i++)
	{
		pBuilt->mapReaders.Get(i)->mapReads.Remove(pBuilt);
	}
	Unlink(pBuilt);
	pBuilt->mapReaders.RemoveAll();
	mpViewed->SetMade(pBuilt->mpEditor, NULL);
	mapBuilt.Remove(pBuilt);
	mbDepthsStale = true;
}


//////////////////////////////////////////////////////////////////////////
//
// It keeps its connection, so what hangs from it still does.  It's drawn
// once its new CSculptObject's mesh is, which may be already.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::ObjectGiven(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pWas;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull())
	{
		return;
	}
	TakeOutOfScene(pPlaced);
	pWas = pPlaced->mpBuilt;
	pPlaced->SetBuilt(BuiltFor(pInstance->mpObject));
	FindReadsAgain(pInstance->mpObject);  //What reads pInstance itself reads another from now.
	Dress(pPlaced);
	if (pPlaced->mpBuilt.IsNotNull() && pPlaced->mpBuilt->mbMeshShown)
	{
		PutInScene(pPlaced);
	}
	DropUnused(pWas);
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// A CSculptObject just copied has the mesh of the one it's a copy of, so
// nothing is made again.  False if that one's isn't made yet, or isn't
// what it's to be: pBuilt's is then to be asked for, as any's.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::TakeMade(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptObject> pLike)
{
	Ptr<CSculptBuilt>	pMade;

	pMade = FindBuilt(pLike);
	if (pMade.IsNull() || (pMade == pBuilt) || (pBuilt->muiAsked != 0) || pMade->mpMade.IsNull() || !pMade->mbMeshShown ||
		(pMade->muiShown != pMade->muiAsked) || pMade->mbCoarseShown || pMade->mbApplied || pMade->mbRing)
	{
		return false;
	}
	muiRevision++;
	pBuilt->muiAsked = muiRevision;
	pBuilt->msMinimum = pMade->msMinimum;
	pBuilt->msMaximum = pMade->msMaximum;
	pBuilt->masPlacings.Copy(&pMade->masPlacings);
	pMade->mpMade->Apply(&pBuilt->mpEditor);
	Show(pBuilt, pMade->mpMade);
	pBuilt->muiShown = muiRevision;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's place or parent changed: its connection is hung again.
// Its children's world matrices follow at the next frame.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Placed(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNotNull())
	{
		Hang(pPlaced);
		FindCopies();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pPlaced's plain material is its colour's.  The view has another look of
// the mesh to make then, and lets a mesh go once it's drawn: it's given
// the one the job made again, not left to make it of the editor's stack.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Dress(Ptr<CSculptPlaced> pPlaced)
{
	pPlaced->Dress();
	if (pPlaced->mpBuilt.IsNotNull())
	{
		GiveCooked(pPlaced->mpBuilt);
		FindCopies();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::GiveCooked(Ptr<CSculptBuilt> pBuilt)
{
	if (pBuilt->mbMeshShown && pBuilt->mpMade.IsNotNull() && pBuilt->mpMade->mpCooked.IsNotNull())
	{
		mpViewed->SetCooked(pBuilt->mpEditor, pBuilt->mpMade->mpCooked);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every mesh shown is given to the view again, for a renderer that hasn't
// drawn them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::GiveMeshes(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		GiveCooked(mapBuilt.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::ColourChanged(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNotNull())
	{
		Dress(pPlaced);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of pObject's is in its own colour with no material, and not with
// one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MaterialGiven(Ptr<CSculptObject> pObject)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpInstance->mpObject == pObject)
		{
			Dress(mapPlaced.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject was given another base.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GiveBase(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;

	pBuilt = FindBuilt(pObject);
	if (pBuilt.IsNull() || !CSculptJob::GiveBase(&pBuilt->mpEditor, &pObject->mpBase))
	{
		return false;
	}
	mpViewed->KeepMesh(pBuilt->mpEditor);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden object's CInstance stays in the drawn scene, hidden, so the
// renderers keep what they made of it (CInstance::Hide).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FlagsChanged(Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptPlaced>	pPlaced;

	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull())
	{
		return;
	}
	ShowOrHide(pPlaced);
}


void CSculptBuilder::ShowOrHide(Ptr<CSculptPlaced> pPlaced)
{
	if (pPlaced->IsShown())
	{
		pPlaced->mpDrawn->Show();
	}
	else
	{
		pPlaced->mpDrawn->Hide();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::FindBuilt(Ptr<CSculptObject> pObject)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mpObject == pObject)
		{
			return mapBuilt.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for NULL, the world.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPlaced> CSculptBuilder::FindPlaced(Ptr<CSculptInstance> pInstance)
{
	CSculptPlaced**	ppcPlaced;

	ppcPlaced = pInstance.IsNotNull() ? mcPlaced.Get(&pInstance) : NULL;
	return (ppcPlaced != NULL) ? Ptr<CSculptPlaced>(*ppcPlaced) : Ptr<CSculptPlaced>();
}


//////////////////////////////////////////////////////////////////////////
//
// An object's mesh is on its own connection, and a copy a scatter shows on
// one that hangs from the scatter's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptBuilder::FindObject(Ptr<CInstanceMesh> pMesh)
{
	CSculptPlaced**	ppcPlaced;
	CConnection*	pcConnection;

	if (pMesh.IsNull() || (pMesh->mapConnections.NumElements() == 0))
	{
		return NULL;
	}
	pcConnection = &pMesh->mapConnections.Get(0);
	ppcPlaced = mcByConnection.Get(pcConnection);
	if ((ppcPlaced == NULL) || (*ppcPlaced)->MakesCopies())
	{
		ppcPlaced = pcConnection->mpParent.IsNotNull() ? mcByConnection.Get(&pcConnection->mpParent) : NULL;
		if ((ppcPlaced == NULL) || !(*ppcPlaced)->MakesCopies())
		{
			return NULL;
		}
	}
	return (*ppcPlaced)->mpInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose mesh pcMesh is an instance of: an object's own, or what a copy a
// scatter shows is of.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBuilt> CSculptBuilder::FindDrawn(CInstanceMesh* pcMesh)
{
	size	i;

	for (i = 0; (pcMesh != NULL) && (i < mapBuilt.NumElements()); i++)
	{
		if (mapBuilt.Get(i)->mpEditor == pcMesh->mpEditor)
		{
			return mapBuilt.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The way out of the face a pick met, in the world, a unit long, on the
// side the pick came from: its way was psWay, and it may have met the back
// of a two sided face.  False if it isn't an object's or the face has no
// area.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::FindFacing(SScenePickHit* psHit, SFloat32Vec3* psWay, SFloat32Vec3* psNormal)
{
	Ptr<CSculptBuilt>		pBuilt;
	CMesh*					pcMesh;
	int*					piCorners;
	SFloat4x4				sWorld;
	SFloat32Vec3			asCorners[3];
	SFloat32Vec3			sAlong;
	SFloat32Vec3			sAcross;
	float32					fSize;
	int						i;

	pBuilt = FindDrawn(psHit->pcInstanceMesh);
	if (pBuilt.IsNull() || pBuilt->mpMade.IsNull() || pBuilt->mpMade->mpMesh.IsNull() || (psHit->iFace >= pBuilt->mpMade->mpMesh->NumFaces()))
	{
		return false;
	}
	pcMesh = &pBuilt->mpMade->mpMesh;
	piCorners = pcMesh->GetFaceCorners(psHit->iFace);
	sWorld = psHit->pcInstanceMesh->mapConnections.Get(0)->msWorldMatrix;  //The pick's own, as it's of what was drawn.
	for (i = 0; i < 3; i++)
	{
		Float32Vec3TransformCoord(&asCorners[i], pcMesh->GetPosition(piCorners[i]), &sWorld);
	}
	sAlong = asCorners[1] - asCorners[0];
	sAcross = asCorners[2] - asCorners[0];
	Float32Vec3Cross(psNormal, &sAlong, &sAcross);
	fSize = (float32)psNormal->Magnitude();
	if (fSize == 0.0f)
	{
		return false;
	}
	*psNormal /= (Float32Vec3Dot(psNormal, psWay) > 0.0f) ? -fSize : fSize;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's editor's stack has its CSculptObject's modifiers and meshing,
// before a job is described from it, as the current object's has already
// after a change in the Modify tab.  The mesh drawn is kept until the queue makes the next, as
// the renderer would otherwise make the stack's output now.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Sync(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptModifiers>	pModifiers;

	pModifiers = pBuilt->mpObject->mpModifiers;
	if (pModifiers.IsNull() || pModifiers->Same(&pBuilt->mpEditor))
	{
		return;
	}
	pModifiers->Give(&pBuilt->mpEditor);
	mpViewed->KeepMesh(pBuilt->mpEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, described from pBuilt's editor, is about to be given to the
// queue: it is pBuilt's newest.  pBefore is the coarse job it's the whole
// of, if that isn't shown yet, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Asked(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CSculptJob> pBefore)
{
	muiRevision++;
	pJob->SetFor(pBuilt->mpObject, muiRevision);
	pBuilt->muiAsked = muiRevision;
	pBuilt->mbCoarseAsked = pJob->mbCoarse;
	pBuilt->mpAsked = pJob;
	pBuilt->mpBefore = pBefore;
	mapJobs.Add(pJob);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's base has no shape now (no spheres yet): its objects leave the
// drawn scene, and no job asked for it earlier is shown.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::NothingToMake(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	muiRevision++;
	pBuilt->muiAsked = muiRevision;
	pBuilt->muiShown = muiRevision;
	pBuilt->mpAsked = NULL;
	pBuilt->mpBefore = NULL;
	pBuilt->mpMade = NULL;
	mpViewed->SetMade(pBuilt->mpEditor, NULL);
	pBuilt->mbCoarseAsked = false;
	pBuilt->mbCoarseShown = false;
	pBuilt->mbMeshShown = false;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			TakeOutOfScene(mapPlaced.Get(i));
		}
	}
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// What the queue has made is shown, the newest of each CSculptObject's
// first: a job asked for after the mesh shown is shown, and one asked for
// earlier let go of, as are jobs dropped.  Once one is shown, the rest
// wait for the next call when the budget has gone by (the header says
// what it is), unless bAll.
// True if anything was shown.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::ShowMade(bool bAll)
{
	Ptr<CSculptJob>		pJob;
	Ptr<CSculptBuilt>	pBuilt;
	bool				bShown;
	size				i;
	int64				iStart;
	int64				iBudget;

	bShown = false;
	iStart = GetDebugTickCount();
	iBudget = (miLastShown == 0) ? SCULPT_SHOW_PAUSE : (iStart - miLastShown) / SCULPT_SHOW_SHARE;
	iBudget = (iBudget < SCULPT_SHOW_PAUSE) ? SCULPT_SHOW_PAUSE : ((iBudget > SCULPT_SHOW_MOST) ? SCULPT_SHOW_MOST : iBudget);
	miLastShown = iStart;
	for (i = mapJobs.NumElements(); i > 0; i--)
	{
		pJob = mapJobs.Get(i - 1);
		if (pJob->IsBaked() || pJob->IsDropped())
		{
			pBuilt = FindBuilt(pJob->mpObject);
			if (pJob->IsBaked() && pBuilt.IsNotNull() && (pJob->muiRevision > pBuilt->muiShown))
			{
				if (!bAll && bShown && (GetDebugTickCount() - iStart >= iBudget))
				{
					break;  //The rest at the next tick.
				}
				Show(pBuilt, pJob);
				bShown = true;
			}
			if (pBuilt.IsNotNull() && (pBuilt->mpAsked == pJob))
			{
				pBuilt->mpAsked = NULL;
			}
			if (pBuilt.IsNotNull() && (pBuilt->mpBefore == pJob))
			{
				pBuilt->mpBefore = NULL;
			}
			LetGo(pJob);
			mapJobs.RemoveAt(i - 1);
		}
	}
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// How many CSculptBuilts have a job asked for and not yet shown.
//
//////////////////////////////////////////////////////////////////////////
size CSculptBuilder::NumMaking(void)
{
	size	uiMaking;
	size	i;

	uiMaking = 0;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->muiAsked > mapBuilt.Get(i)->muiShown)
		{
			uiMaking++;
		}
	}
	return uiMaking;
}


bool CSculptBuilder::IsCoarse(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mbCoarseAsked)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The last job asked for pBuilt, if it isn't shown, let go of or dropped
// yet (ShowMade); NULL otherwise.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptBuilder::FindAsked(Ptr<CSculptBuilt> pBuilt)
{
	return pBuilt->mpAsked;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some object of pBuilt is in psView, a view iWidth by iHeight
// pixels: its shape's bounds, placed, as a sphere about them, in front of
// the eye and inside the four sides the view sees between.  A CSculptBuilt
// whose bounds aren't known is taken to be in view, and so is every one
// before the view has a size.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsInView(Ptr<CSculptBuilt> pBuilt, STurntable* psView, int32 iWidth, int32 iHeight)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Bounds		sLocal;
	SSculptSeen			sSeen;
	size				i;

	if ((pBuilt->msMinimum.x > pBuilt->msMaximum.x) || !sSeen.Init(psView, iWidth, iHeight))
	{
		return true;
	}
	sLocal.Init(&pBuilt->msMinimum, &pBuilt->msMaximum);
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if ((pPlaced->mpBuilt == pBuilt) && pPlaced->IsShown() && IsPlacedInView(pPlaced, &sLocal, &sSeen))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each CSculptBuilt's mbInView and mbAllHidden, as IsInView and IsHidden
// would say, found in one pass over the objects.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindInView(STurntable* psView, int32 iWidth, int32 iHeight)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pBuilt;
	SFloat32Bounds		sLocal;
	SSculptSeen			sSeen;
	bool				bAnyView;
	size				i;

	bAnyView = sSeen.Init(psView, iWidth, iHeight);
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		pBuilt->mbInView = !bAnyView || (pBuilt->msMinimum.x > pBuilt->msMaximum.x);
		pBuilt->mbAllHidden = true;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		pBuilt = pPlaced->mpBuilt;
		if (pBuilt.IsNotNull() && pPlaced->IsShown())
		{
			pBuilt->mbAllHidden = false;
			if (!pBuilt->mbInView)
			{
				sLocal.Init(&pBuilt->msMinimum, &pBuilt->msMaximum);
				pBuilt->mbInView = IsPlacedInView(pPlaced, &sLocal, &sSeen);
			}
		}
	}
	ShowCopiedInView();
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (pBuilt->mbAllHidden)
		{
			pBuilt->mbInView = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SSculptSeen::Init(STurntable* psView, int32 iWidth, int32 iHeight)
{
	float32	fShape;

	if ((iWidth <= 0) || (iHeight <= 0) || (psView->fFOV <= 0.0f))
	{
		return false;
	}
	psView->World(&sCamera);
	fShape = (float32)iHeight / (float32)iWidth;
	bFlat = psView->IsFlat();
	fAcross = bFlat ? psView->GetWidth() * 0.5f : 0.0f;
	fTanAcross = bFlat ? 0.0f : tanf(psView->fFOV * 0.5f);
	fUpward = fAcross * fShape;
	fTanUpward = fTanAcross * fShape;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SSculptSeen::Sees(SFloat32Vec3* psCentre, float32 fRadius)
{
	SFloat32Vec3	sOffset;
	float32			fRight;
	float32			fUp;
	float32			fAhead;

	sOffset.Init(psCentre->x - sCamera.pos.x, psCentre->y - sCamera.pos.y, psCentre->z - sCamera.pos.z);
	fRight = sOffset.x * sCamera.x.x + sOffset.y * sCamera.x.y + sOffset.z * sCamera.x.z;
	fUp = sOffset.x * sCamera.y.x + sOffset.y * sCamera.y.y + sOffset.z * sCamera.y.z;
	fAhead = -(sOffset.x * sCamera.z.x + sOffset.y * sCamera.z.y + sOffset.z * sCamera.z.z);
	return (bFlat || (fAhead > -fRadius)) &&
		(fabsf(fRight) - fAcross - fAhead * fTanAcross <= fRadius * sqrtf(1.0f + fTanAcross * fTanAcross)) &&
		(fabsf(fUp) - fUpward - fAhead * fTanUpward <= fRadius * sqrtf(1.0f + fTanUpward * fTanUpward));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pPlaced, psLocal the bounds of its shape in its own space, is
// in the view psCamera says where is, which sees fTanAcross each way
// across for each unit ahead, and fTanUpward up and down: its bounds
// placed, as a sphere about them, are in front of the eye and inside the
// four sides.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsPlacedInView(Ptr<CSculptPlaced> pPlaced, SFloat32Bounds* psLocal, SSculptSeen* psSeen)
{
	SFloat32Bounds	sWorld;
	SFloat4x4		sMatrix;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sSize;

	WorldMatrix(&pPlaced->mpInstance, &sMatrix);
	sWorld.Init();
	sWorld.AddTransformed(psLocal, &sMatrix);
	sWorld.GetCenter(&sCentre);
	sWorld.GetSize(&sSize);
	return psSeen->Sees(&sCentre, (float32)sSize.Magnitude() * 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
// pSelection is what's selected now: each of its objects is found by its
// address, as looking down the list for each of a thousand would take a
// million looks.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::SetSelected(Ptr<CSculptSelection> pSelection)
{
	CHashMapSculptPlaced	cPlaced;
	CSculptPlaced*			pcPlaced;
	CSculptPlaced**			ppcFound;
	size					i;

	cPlaced.Init();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pcPlaced = &mapPlaced.Get(i);
		pcPlaced->mbSelected = false;
		cPlaced.Put(&pcPlaced->mpInstance, &pcPlaced);
	}
	for (i = 0; i < pSelection->NumObjects(); i++)
	{
		ppcFound = cPlaced.Get(&pSelection->GetObjectAt(i));
		if (ppcFound != NULL)
		{
			(*ppcFound)->mbSelected = true;
		}
	}
	cPlaced.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The corners in the world of the box pPlaced's shape is in as it's
// placed, a little outside it: a corner's x is the greater one if its
// number has a 1 in it, its y a 2 and its z a 4.  False for one with no
// bounds, which has nothing to show.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetCorners(Ptr<CSculptPlaced> pPlaced, SFloat32Vec3* asCorners)
{
	Ptr<CSculptBuilt>	pBuilt;
	SFloat4x4			sMatrix;
	SFloat32Vec3		sCorner;
	SFloat32Vec3		sSize;
	float32				fGap;
	int32				i;

	pBuilt = pPlaced->mpBuilt;
	if (pBuilt.IsNull() || (pBuilt->msMinimum.x > pBuilt->msMaximum.x))
	{
		return false;
	}
	sSize.Init(pBuilt->msMaximum.x - pBuilt->msMinimum.x, pBuilt->msMaximum.y - pBuilt->msMinimum.y, pBuilt->msMaximum.z - pBuilt->msMinimum.z);
	fGap = (sSize.x > sSize.y) ? sSize.x : sSize.y;
	fGap = ((sSize.z > fGap) ? sSize.z : fGap) * SCULPT_BRACKET_GAP;
	WorldMatrix(&pPlaced->mpInstance, &sMatrix);
	for (i = 0; i < 8; i++)
	{
		sCorner.x = (i & 1) ? pBuilt->msMaximum.x + fGap : pBuilt->msMinimum.x - fGap;
		sCorner.y = (i & 2) ? pBuilt->msMaximum.y + fGap : pBuilt->msMinimum.y - fGap;
		sCorner.z = (i & 4) ? pBuilt->msMaximum.z + fGap : pBuilt->msMinimum.z - fGap;
		asCorners[i].x = sCorner.x * sMatrix.x.x + sCorner.y * sMatrix.y.x + sCorner.z * sMatrix.z.x + sMatrix.pos.x;
		asCorners[i].y = sCorner.x * sMatrix.x.y + sCorner.y * sMatrix.y.y + sCorner.z * sMatrix.z.y + sMatrix.pos.y;
		asCorners[i].z = sCorner.x * sMatrix.x.z + sCorner.y * sMatrix.y.z + sCorner.z * sMatrix.z.z + sMatrix.pos.z;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The rectangle, in pixels, round a box's corners (GetCorners) as the
// eye sees them.  What of the box is nearer than the near plane isn't
// seen: each of its sides that crosses the plane is cut there.  False if
// that is all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetPictureBounds(SFloat32Vec3* asCorners, SRenderLinesView* psView, SFloat32Vec3* psMinimum, SFloat32Vec3* psMaximum)
{
	SFloat32Vec3	asView[8];
	SFloat32Vec3	sCut;
	float32			fX;
	float32			fY;
	float32			fShare;
	int32			i;
	int32			j;
	int32			iOther;
	bool			bAny;

	for (i = 0; i < 8; i++)
	{
		psView->ToView(&asView[i], &asCorners[i]);
	}

	bAny = false;
	for (i = 0; i < 8; i++)
	{
		if (asView[i].z < psView->fNear)
		{
			continue;
		}
		for (j = -1; j < 3; j++)  //The corner itself, then where the three sides from it cross the near plane.
		{
			sCut = asView[i];
			if (j >= 0)
			{
				iOther = i ^ (1 << j);
				if (asView[iOther].z >= psView->fNear)
				{
					continue;
				}
				fShare = (asView[i].z - psView->fNear) / (asView[i].z - asView[iOther].z);
				sCut.Init(asView[i].x + (asView[iOther].x - asView[i].x) * fShare, asView[i].y + (asView[iOther].y - asView[i].y) * fShare, psView->fNear);
			}
			psView->Screen(&fX, &fY, &sCut);
			if (!bAny)
			{
				psMinimum->Init(fX, fY, 0.0f);
				psMaximum->Init(fX, fY, 0.0f);
				bAny = true;
			}
			psMinimum->x = (fX < psMinimum->x) ? fX : psMinimum->x;
			psMinimum->y = (fY < psMinimum->y) ? fY : psMinimum->y;
			psMaximum->x = (fX > psMaximum->x) ? fX : psMaximum->x;
			psMaximum->y = (fY > psMaximum->y) ? fY : psMaximum->y;
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// The box in the world round the selected objects' boxes, those that are
// shown and have one.  False if there are none.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetSelectedBounds(SFloat32Bounds* psWorld)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		asCorners[8];
	size				i;
	size				j;

	psWorld->Init();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (pPlaced->mbSelected && pPlaced->IsShown() && GetCorners(pPlaced, asCorners))
		{
			for (j = 0; j < 8; j++)
			{
				psWorld->Add(&asCorners[j]);
			}
		}
	}
	return !psWorld->IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
// The box in the world round the box pInstance's shape is in, as it's
// placed.  False for one with no bounds.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetWorldBounds(Ptr<CSculptInstance> pInstance, SFloat32Bounds* psWorld)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptBuilt>	pBuilt;
	SFloat32Bounds		sOwn;
	SFloat4x4			sMatrix;

	psWorld->Init();
	pPlaced = FindPlaced(pInstance);
	pBuilt = pPlaced.IsNull() ? Ptr<CSculptBuilt>() : pPlaced->mpBuilt;
	if (pBuilt.IsNull() || (pBuilt->msMinimum.x > pBuilt->msMaximum.x))
	{
		return false;
	}
	sOwn.Init(&pBuilt->msMinimum, &pBuilt->msMaximum);
	WorldMatrix(&pInstance, &sMatrix);
	psWorld->AddTransformed(&sOwn, &sMatrix);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every object that isn't selected is hidden, until EndIsolate, its own
// flag as it was.  False, and nothing done, with nothing selected.  A
// compound is with its operands: any of them selected, all are shown.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::Isolate(void)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	for (i = 0; (i < mapPlaced.NumElements()) && !mapPlaced.Get(i)->mbSelected; i++) {}
	if (i == mapPlaced.NumElements())
	{
		return false;
	}
	mbIsolated = true;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		mapPlaced.Get(i)->mbSetAside = true;
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mbSelected)
		{
			FindPlaced(CSculptCompoundBase::TopOf(mapPlaced.Get(i)->mpInstance))->mbSetAside = false;
		}
	}
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (pPlaced->mbOperand)
		{
			pPlaced->mbSetAside = FindPlaced(CSculptCompoundBase::TopOf(pPlaced->mpInstance))->mbSetAside;
		}
		ShowOrHide(pPlaced);
	}
	return true;
}


void CSculptBuilder::EndIsolate(void)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	mbIsolated = false;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		pPlaced->mbSetAside = false;
		ShowOrHide(pPlaced);
	}
}


bool CSculptBuilder::IsIsolated(void) const { return mbIsolated; }


//////////////////////////////////////////////////////////////////////////
//
// White lines at the corners of each selected object's box, along its
// three sides there, as Max's: 24 an object.  None for one that's hidden
// or out of the view, or an operand, which has an outline.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::AddBrackets(CRenderLines* pcLines, SRenderLinesView* psView)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		asCorners[8];
	SFloat32Vec3		sMinimum;
	SFloat32Vec3		sMaximum;
	SFloat32Vec3		sEnd;
	SFloat32Vec3*		psOther;
	ARGB32				uiWhite;
	size				i;
	int32				j;
	int32				k;

	uiWhite = Set32BitColour((uint8)255, (uint8)255, (uint8)255);
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (!pPlaced->mbSelected || pPlaced->mbOperand || !pPlaced->IsShown() || !GetCorners(pPlaced, asCorners) || !GetPictureBounds(asCorners, psView, &sMinimum, &sMaximum))
		{
			continue;
		}
		if ((sMaximum.x < 0.0f) || (sMaximum.y < 0.0f) || (sMinimum.x > (float32)psView->iWidth) || (sMinimum.y > (float32)psView->iHeight))
		{
			continue;
		}
		for (j = 0; j < 8; j++)
		{
			for (k = 0; k < 3; k++)
			{
				psOther = &asCorners[j ^ (1 << k)];
				sEnd.x = asCorners[j].x + (psOther->x - asCorners[j].x) * SCULPT_BRACKET_SHARE;
				sEnd.y = asCorners[j].y + (psOther->y - asCorners[j].y) * SCULPT_BRACKET_SHARE;
				sEnd.z = asCorners[j].z + (psOther->z - asCorners[j].z) * SCULPT_BRACKET_SHARE;
				pcLines->AddLine(&asCorners[j], &sEnd, uiWhite, 1.0f);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The outlines of the operands of each compound that's selected or has one
// selected: those selected are white.  Not one that is hidden, though it
// cuts and joins as it did.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::AddOutlines(CRenderLines* pcLines)
{
	Ptr<CSculptSelection>	pDone;
	Ptr<CSculptInstance>	pCompound;
	Ptr<CSculptInstance>	pOperand;
	CSculptCompoundBase*	pcBase;
	CArrayFloat32Vec3		asEnds;
	SFloat4x4				sWorld;
	SFloat32Vec3			sFrom;
	SFloat32Vec3			sTo;
	ARGB32					uiColour;
	size					i;
	size					j;
	size					k;

	pDone = OTMalloc<CSculptSelection>();
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (!mapPlaced.Get(i)->mbSelected)
		{
			continue;
		}
		pCompound = mapPlaced.Get(i)->mbOperand ? mapPlaced.Get(i)->mpInstance->mpParent : mapPlaced.Get(i)->mpInstance;
		pcBase = dynamic_cast<CSculptCompoundBase*>(&pCompound->mpObject->mpBase);
		if ((pcBase == NULL) || pDone->Has(pCompound) || !FindPlaced(CSculptCompoundBase::TopOf(pCompound))->IsShown())
		{
			continue;
		}
		pDone->AddNew(pCompound);
		for (j = 0; j < pcBase->NumOperands(); j++)
		{
			pOperand = pcBase->GetOperand(j)->mpInstance;
			if (pOperand->mbHidden)
			{
				continue;
			}
			uiColour = FindPlaced(pOperand)->mbSelected ? Set32BitColour((uint8)255, (uint8)255, (uint8)255) : Set32BitColour((uint8)230, (uint8)150, (uint8)50);
			WorldMatrix(&pOperand, &sWorld);
			asEnds.Init();
			pOperand->mpObject->mpBase->AddOutline(&asEnds);
			for (k = 0; k + 1 < asEnds.NumElements(); k += 2)
			{
				Float32Vec3TransformCoord(&sFrom, asEnds.Get(k), &sWorld);
				Float32Vec3TransformCoord(&sTo, asEnds.Get(k + 1), &sWorld);
				pcLines->AddLine(&sFrom, &sTo, uiColour, 1.0f);
			}
			asEnds.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shown objects, in the scene's order, whose boxes the rectangle
// psFrom, psTo of the picture meets, any two of its corners.  As in Max
// by default (Crossing), one that's partly in it is.  Operands aren't met.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindInside(CArray<CSculptInstance>* papInside, SRenderLinesView* psView, SInt32Vec2* psFrom, SInt32Vec2* psTo)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		asCorners[8];
	SFloat32Vec3		sMinimum;
	SFloat32Vec3		sMaximum;
	float32				fLeft;
	float32				fTop;
	float32				fRight;
	float32				fBottom;
	size				i;

	fLeft = (float32)((psFrom->x < psTo->x) ? psFrom->x : psTo->x);
	fRight = (float32)((psFrom->x < psTo->x) ? psTo->x : psFrom->x) + 1.0f;
	fTop = (float32)((psFrom->y < psTo->y) ? psFrom->y : psTo->y);
	fBottom = (float32)((psFrom->y < psTo->y) ? psTo->y : psFrom->y) + 1.0f;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if (!pPlaced->mbOperand && pPlaced->IsShown() && GetCorners(pPlaced, asCorners) && GetPictureBounds(asCorners, psView, &sMinimum, &sMaximum) &&
			(sMinimum.x < fRight) && (sMaximum.x > fLeft) && (sMinimum.y < fBottom) && (sMaximum.y > fTop))
		{
			papInside->Add(pPlaced->mpInstance);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every object of pBuilt is hidden.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsHidden(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptPlaced>	pPlaced;
	size				i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		pPlaced = mapPlaced.Get(i);
		if ((pPlaced->mpBuilt == pBuilt) && pPlaced->IsShown())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob's mesh is pBuilt's editor's output, as if its stack had made it,
// and the view is given it cooked and ready to pick, as the queue made it; its objects go
// into the drawn scene, if they aren't yet.  pJob is kept for what reads
// pBuilt (mpMade).  One whose base couldn't say its bounds, a tree, has the
// mesh's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::Show(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	size	i;

	pBuilt->muiShown = pJob->muiRevision;
	pBuilt->mbCoarseShown = pJob->mbCoarse;
	pBuilt->mpMade = pJob;
	if (pJob->mpMesh.IsNotNull())
	{
		pBuilt->mpEditor->SetOutput(pJob->mpMesh);
		mpViewed->SetCooked(pBuilt->mpEditor, pJob->mpCooked);
		mpViewed->SetMade(pBuilt->mpEditor, pJob->mpPick);
		if ((pBuilt->msMinimum.x > pBuilt->msMaximum.x) && pJob->mpPick.IsNotNull() && !pJob->mpPick->msBounds.IsEmpty())
		{
			pBuilt->msMinimum = pJob->mpPick->msBounds.sMinimum;
			pBuilt->msMaximum = pJob->mpPick->msBounds.sMaximum;
		}
	}
	else if (!pBuilt->mpObject->mpBase->MakesCopies())
	{
		return;
	}
	pBuilt->mbMeshShown = true;
	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			PutInScene(mapPlaced.Get(i));
		}
	}
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::PutInScene(Ptr<CSculptPlaced> pPlaced)
{
	if (!pPlaced->mbInScene)
	{
		mpDrawn->mapInstances.Add(pPlaced->mpDrawn);
		pPlaced->mbInScene = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::TakeOutOfScene(Ptr<CSculptPlaced> pPlaced)
{
	if (pPlaced->mbInScene)
	{
		mpDrawn->mapInstances.Remove(pPlaced->mpDrawn);
		pPlaced->mbInScene = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every object leaves the drawn scene until its CSculptObject's next job
// is made: a queue with a thread was given in place of one without, and
// nothing is to ask the stacks for a mesh meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::TakeOutOfScene(void)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		TakeOutOfScene(mapPlaced.Get(i));
	}
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		mapBuilt.Get(i)->mbMeshShown = false;
	}
	FindCopies();
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt is the CSculptObject of an object still in the scene.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsUsed(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The matrix of a turn of three angles: about x, then y, then z (Max's
// Euler XYZ), with vectors on the left.  Unturned it is exactly the
// identity: a turn of 0 is left out, as cosf(0) is a little under 1 with
// floats compiled fast (/fp:fast, Common.props).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::TurnMatrix(SFloat32Vec3* psRotation, SFloat4x4* psDest)
{
	SFloat4x4	sTurn;
	SFloat4x4	sSoFar;

	psDest->Identity();
	if (psRotation->x != 0.0f)
	{
		Float4x4RotationX(psDest, psRotation->x);
	}
	if (psRotation->y != 0.0f)
	{
		Float4x4RotationY(&sTurn, psRotation->y);
		sSoFar = *psDest;
		Float4x4Multiply(psDest, &sSoFar, &sTurn);
	}
	if (psRotation->z != 0.0f)
	{
		Float4x4RotationZ(&sTurn, psRotation->z);
		sSoFar = *psDest;
		Float4x4Multiply(psDest, &sSoFar, &sTurn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The three angles of a matrix that's a turn and nothing else.  The one
// about y is from x's row by atan2, not asin, which near a quarter turn is
// out by a thousandth.  Turned a quarter about y, x and z are one axis,
// and the turn about z is taken as none.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::TurnFromMatrix(SFloat4x4* psMatrix, SFloat32Vec3* psRotation)
{
	float32		fCosY;

	fCosY = sqrtf((psMatrix->x.x * psMatrix->x.x) + (psMatrix->x.y * psMatrix->x.y));
	psRotation->y = atan2f(-psMatrix->x.z, fCosY);
	if (fCosY > 1e-5f)
	{
		psRotation->x = atan2f(psMatrix->y.z, psMatrix->z.z);
		psRotation->z = atan2f(psMatrix->x.y, psMatrix->x.x);
	}
	else
	{
		psRotation->x = atan2f((psMatrix->x.z < 0.0f) ? psMatrix->y.x : -psMatrix->y.x, psMatrix->y.y);
		psRotation->z = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcInstance's matrix from its parent: its scale, then its rotation, then
// its position.  At scale 1 and unturned it is exactly the identity moved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::LocalMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest)
{
	TurnMatrix(&pcInstance->msRotation, psDest);
	psDest->x.x *= pcInstance->msScale.x;
	psDest->x.y *= pcInstance->msScale.x;
	psDest->x.z *= pcInstance->msScale.x;
	psDest->y.x *= pcInstance->msScale.y;
	psDest->y.y *= pcInstance->msScale.y;
	psDest->y.z *= pcInstance->msScale.y;
	psDest->z.x *= pcInstance->msScale.z;
	psDest->z.y *= pcInstance->msScale.z;
	psDest->z.z *= pcInstance->msScale.z;
	psDest->pos.x = pcInstance->msPosition.x;
	psDest->pos.y = pcInstance->msPosition.y;
	psDest->pos.z = pcInstance->msPosition.z;
	psDest->pos.w = 1.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// pcInstance's matrix in the world: its own, then its parents', as a
// connection's (CConnection::UpdateWorldMatrix).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::WorldMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest)
{
	SFloat4x4	sLocal;
	SFloat4x4	sParent;

	LocalMatrix(pcInstance, &sLocal);
	if (pcInstance->mpParent.IsNull())
	{
		*psDest = sLocal;
		return;
	}
	WorldMatrix(&pcInstance->mpParent, &sParent);
	Float4x4Multiply(psDest, &sLocal, &sParent);
}


//////////////////////////////////////////////////////////////////////////
//
// What a matrix in the world, psWorld, is from a parent's, psParent.
// The parent's is made about a unit in size before it's inverted, and
// the other with it, as SFloat4x4::Inverse refuses a determinant under
// SMALL_NUMBER, which a parent a fiftieth its size has.  False for a
// parent that flattens its children.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::LocalFromWorld(SFloat4x4* psWorld, SFloat4x4* psParent, SFloat4x4* psDest)
{
	SFloat4x4	sParent;
	SFloat4x4	sInverse;
	SFloat4x4	sWorld;
	float32		fLargest;
	float32		fScale;
	float32*	pfRow;
	int			i;
	int			j;

	fLargest = 0.0f;
	for (i = 0; i < 3; i++)
	{
		pfRow = (float32*)(&psParent->x + i);
		for (j = 0; j < 3; j++)
		{
			fLargest = fmaxf(fLargest, fabsf(pfRow[j]));
		}
	}
	if (fLargest == 0.0f)
	{
		return false;
	}
	fScale = 1.0f / fLargest;
	sParent = *psParent;
	sParent.x *= fScale;
	sParent.y *= fScale;
	sParent.z *= fScale;
	sParent.pos *= fScale;
	sParent.pos.w = 1.0f;
	if (!sParent.Inverse(&sInverse, NULL))
	{
		return false;
	}
	sWorld = *psWorld;
	sWorld.x *= fScale;
	sWorld.y *= fScale;
	sWorld.z *= fScale;
	sWorld.pos *= fScale;
	sWorld.pos.w = 1.0f;
	Float4x4Multiply(psDest, &sWorld, &sInverse);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcInstance's position, rotation and scale are those psLocal is made of,
// as LocalMatrix makes one (Float4x4Decompose: a shear is lost, and a
// mirror is a negative z scale).
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::SetPlace(CSculptInstance* pcInstance, SFloat4x4* psLocal)
{
	SQuaternion	sRotation;
	SFloat4x4	sMatrix;

	Float4x4Decompose(&pcInstance->msScale, &sRotation, &pcInstance->msPosition, psLocal);
	Float4x4RotationQuaternion(&sMatrix, &sRotation);
	TurnFromMatrix(&sMatrix, &pcInstance->msRotation);
}


//////////////////////////////////////////////////////////////////////////
//
// Who reads whom is found again for each CSculptBuilt whose base has
// changed since it was last found (a new one's too, and those
// FindReadsAgain marked): each loses its old reads first, so a read
// refused as a ring is only one that the bases as they are now would
// close.  Then each one's depth, if a link changed or a CSculptBuilt
// was let go of: adding objects that read nothing finds none, as each
// would cost a walk of them all.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindReads(void)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;
	bool				bLink;
	bool				bChanged;

	bLink = false;
	bChanged = mbDepthsStale;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (pBuilt->mpReadsOf != pBuilt->mpObject->mpBase)
		{
			bChanged |= Unlink(pBuilt);
			pBuilt->mpReadsOf = NULL;
			bLink = true;
		}
	}
	if (bLink)
	{
		for (i = 0; i < mapBuilt.NumElements(); i++)
		{
			pBuilt = mapBuilt.Get(i);
			if (pBuilt->mpReadsOf.IsNull())
			{
				bChanged |= LinkReads(pBuilt);
			}
		}
	}
	if (!bChanged)
	{
		return;  //Each that was linked again reads nothing, as before, and is 0 deep.
	}

	mbDepthsStale = false;
	miDeepest = 0;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		mapBuilt.Get(i)->miDepth = -1;
	}
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		FindDepth(mapBuilt.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject has a CSculptBuilt now: the bases that read it, which found
// nothing of it before, find their reads again at the next FindReads.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindReadsAgain(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CSculptBase>	pBase;
	size				i;
	size				j;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		pBase = pBuilt->mpObject->mpBase;
		for (j = 0; j < pBase->NumReads(); j++)
		{
			if (pBase->GetRead(j) == pObject)
			{
				pBuilt->mpReadsOf = NULL;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt reads nothing: it leaves the readers of what it read.  Whether
// it read anything, or had a read refused.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::Unlink(Ptr<CSculptBuilt> pBuilt)
{
	size	i;
	bool	bChanged;

	bChanged = pBuilt->mbRing || (pBuilt->mapReads.NumElements() > 0);
	for (i = 0; i < pBuilt->mapReads.NumElements(); i++)
	{
		pBuilt->mapReads.Get(i)->mapReaders.Remove(pBuilt);
	}
	if (pBuilt->mapReads.NumElements() > 0)
	{
		pBuilt->mapReads.RemoveAll();
	}
	pBuilt->mbRing = false;
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt reads what its base reads that has a CSculptBuilt, but not what
// reads it already, or itself: such a read would close a ring, and is
// refused, said in the log, and nothing is made of pBuilt (mbRing).
// Whether it reads anything, or had a read refused.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::LinkReads(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptBuilt>	pRead;
	size				i;

	pBase = pBuilt->mpObject->mpBase;
	pBuilt->mpReadsOf = pBase;
	for (i = 0; i < pBase->NumReads(); i++)
	{
		pRead = FindBuilt(pBase->GetRead(i));
		if (pRead.IsNull() || pBuilt->mapReads.Contains(pRead))
		{
			continue;
		}
		if ((pRead == pBuilt) || Reads(pRead, pBuilt))
		{
			gcLogger.Warning2(__METHOD__, " An object's base reads an object that reads it: refused, and nothing is made of it.", NULL);
			pBuilt->mbRing = true;
			continue;
		}
		pBuilt->mapReads.Add(pRead);
		pRead->mapReaders.Add(pBuilt);
	}
	return pBuilt->mbRing || (pBuilt->mapReads.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's depth, found from what it reads first.  -1 until found.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptBuilder::FindDepth(Ptr<CSculptBuilt> pBuilt)
{
	int32	iDepth;
	int32	iRead;
	size	i;

	if (pBuilt->miDepth >= 0)
	{
		return pBuilt->miDepth;
	}
	iDepth = 0;
	for (i = 0; i < pBuilt->mapReads.NumElements(); i++)
	{
		iRead = FindDepth(pBuilt->mapReads.Get(i)) + 1;
		if (iRead > iDepth)
		{
			iDepth = iRead;
		}
	}
	pBuilt->miDepth = iDepth;
	if (iDepth > miDeepest)
	{
		miDeepest = iDepth;
	}
	return iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pReader reads pRead, itself or through what it reads, as
// FindReads last found.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::Reads(Ptr<CSculptBuilt> pReader, Ptr<CSculptBuilt> pRead)
{
	size	i;

	for (i = 0; i < pReader->mapReads.NumElements(); i++)
	{
		if ((pReader->mapReads.Get(i) == pRead) || Reads(pReader->mapReads.Get(i), pRead))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pBase, given to pReader, would close a ring: it reads pReader,
// or something that reads it.  Asked before a read is made, which is
// then refused.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::WouldRing(Ptr<CSculptObject> pReader, Ptr<CSculptBase> pBase)
{
	Ptr<CSculptBuilt>	pReaderBuilt;
	Ptr<CSculptBuilt>	pRead;
	size				i;

	FindReads();
	pReaderBuilt = FindBuilt(pReader);
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetRead(i) == pReader)
		{
			return true;
		}
		pRead = FindBuilt(pBase->GetRead(i));
		if (pReaderBuilt.IsNotNull() && pRead.IsNotNull() && Reads(pRead, pReaderBuilt))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every reader of a CSculptBuilt marked to be asked for (mbToAsk) is
// marked too, and theirs: a change to what is read makes its readers
// again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MarkReaders(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mbToAsk)
		{
			MarkReadersOf(mapBuilt.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MarkReadersOf(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptBuilt>	pReader;
	size				i;

	for (i = 0; i < pBuilt->mapReaders.NumElements(); i++)
	{
		pReader = pBuilt->mapReaders.Get(i);
		if (!pReader->mbToAsk)
		{
			pReader->mbToAsk = true;
			MarkReadersOf(pReader);
		}
	}
}


int32 CSculptBuilder::GetDeepest(void) { return miDeepest; }


//////////////////////////////////////////////////////////////////////////
//
// The job a reader of pObject reads: the newest asked for, unless it was
// dropped, or else the one shown.  NULL for none, as when pObject has no
// CSculptBuilt or nothing is made of it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptBuilder::GetReadJob(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pRead;

	pRead = FindBuilt(pObject);
	if (pRead.IsNull() || pRead->mbRing)
	{
		return NULL;
	}
	if (pRead->mpAsked.IsNotNull() && !pRead->mpAsked->IsDropped())
	{
		return pRead->mpAsked;
	}
	return pRead->mpMade;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every SR_Made read of pBuilt's base has a job to read
// (GetReadJob): if not, nothing can be made of it now.  An SR_Placed one
// with none is only passed over.  *pbCoarse is set if one of those jobs is
// coarse, as a whole job of pBuilt's would then read less than the whole.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::HasReads(Ptr<CSculptBuilt> pBuilt, bool* pbCoarse)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptJob>		pJob;
	size				i;

	pBase = pBuilt->mpObject->mpBase;
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetReadKind(i) != SR_Settings)
		{
			pJob = GetReadJob(pBase->GetRead(i));
			if (pJob.IsNotNull())
			{
				*pbCoarse = *pbCoarse || pJob->mbCoarse;
			}
			else if (pBase->GetReadKind(i) == SR_Made)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, described for pBuilt, reads the jobs HasReads found, one for each
// read of its base of what is made, in order, and where the placed ones
// are is kept.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::GiveReads(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptJob>		pReadJob;
	SFloat4x4			sIdentity;
	SFloat4x4			sFlat;
	SFloat4x4*			psPlace;
	size				uiPlaced;
	size				i;

	FindPlacings(pBuilt, &pBuilt->masPlacings);
	sIdentity.Identity();
	sFlat.Zero();
	uiPlaced = 0;
	pBase = pBuilt->mpObject->mpBase;
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetReadKind(i) == SR_Settings)
		{
			continue;
		}
		psPlace = &sIdentity;
		if (pBase->GetReadKind(i) == SR_Placed)
		{
			psPlace = pBuilt->masPlacings.Get((int)uiPlaced);
			uiPlaced++;
		}
		pReadJob = GetReadJob(pBase->GetRead(i));
		if (pReadJob.IsNotNull() && !Float4x4Equals(psPlace, &sFlat))
		{
			pJob->mapRead.Add(OTMalloc<CSculptRead>(pReadJob, i, psPlace));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The object of the scene that's of pBuilt's CSculptObject: the only one,
// of a base with SR_Placed reads.  NULL for none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptBuilder::FindInstanceOf(Ptr<CSculptBuilt> pBuilt)
{
	size	i;

	for (i = 0; i < mapPlaced.NumElements(); i++)
	{
		if (mapPlaced.Get(i)->mpBuilt == pBuilt)
		{
			return mapPlaced.Get(i)->mpInstance;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The matrix from each of pBuilt's base's SR_Placed reads' own space to
// its base's, which its XForms put in its object's.  All zeroes from one
// scaled flat, which has no space of its own.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindPlacings(Ptr<CSculptBuilt> pBuilt, CArraySculptPlacings* pasPlacings)
{
	Ptr<CSculptBase>		pBase;
	Ptr<CSculptInstance>	pInstance;
	SFloat4x4				sXForms;
	SFloat4x4				sObject;
	SFloat4x4				sWorld;
	SFloat4x4				sRead;
	SFloat4x4				sPlace;
	size					i;

	pasPlacings->Kill();
	pasPlacings->Init();
	pBase = pBuilt->mpObject->mpBase;
	if (!pBase->ReadsPlaced())
	{
		return;
	}
	pInstance = FindInstanceOf(pBuilt);
	CSculptJob::GetXForms(&pBuilt->mpEditor, &sXForms);
	sObject.Identity();
	if (pInstance.IsNotNull())
	{
		WorldMatrix(&pInstance, &sObject);
	}
	Float4x4Multiply(&sWorld, &sXForms, &sObject);
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetReadKind(i) == SR_Placed)
		{
			WorldMatrix(&pBase->GetReadInstance(i), &sRead);
			if (!LocalFromWorld(&sRead, &sWorld, &sPlace))
			{
				sPlace.Zero();
			}
			pasPlacings->Add(&sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two placings the same but for what rounding does when both objects are
// moved together.
//
//////////////////////////////////////////////////////////////////////////
static bool SameSculptPlacing(SFloat4x4* psFirst, SFloat4x4* psSecond)
{
	float32*	pfFirst;
	float32*	pfSecond;
	int32		i;

	pfFirst = (float32*)psFirst;
	pfSecond = (float32*)psSecond;
	for (i = 0; i < 16; i++)
	{
		if (fabsf(pfFirst[i] - pfSecond[i]) > SCULPT_PLACING_SAME * (1.0f + fabsf(pfFirst[i])))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with an SR_Placed read that stands elsewhere from them than when
// they were last asked for are to be asked for (mbApplied), as they or
// it moved.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::FindMoved(void)
{
	Ptr<CSculptBuilt>		pBuilt;
	CArraySculptPlacings	asPlacings;
	size					i;
	int						j;
	bool					bMoved;
	bool					bFound;

	asPlacings.Init();
	bFound = false;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (!pBuilt->mpObject->mpBase->ReadsPlaced())
		{
			continue;
		}
		FindPlacings(pBuilt, &asPlacings);
		bMoved = (asPlacings.NumElements() != pBuilt->masPlacings.NumElements());
		for (j = 0; !bMoved && (j < asPlacings.NumElements()); j++)
		{
			bMoved = !SameSculptPlacing(asPlacings.Get(j), pBuilt->masPlacings.Get(j));
		}
		if (bMoved)
		{
			pBuilt->mbApplied = true;
			bFound = true;
		}
	}
	asPlacings.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob is made or dropped and its asker is done with it: so is it with
// the jobs it read.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::LetGo(Ptr<CSculptJob> pJob)
{
	pJob->LetGoOfReads();
}


size CSculptBuilder::NumCopies(Ptr<CSculptPlaced> pPlaced) { return pPlaced->mpCopiesOf.IsNull() ? 0 : (size)pPlaced->mpCopiesOf->masPlaces.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Which of the objects pPlaced copies is at its uiPlace'th place, and where
// its mesh is there in pPlaced's own space.  False if nothing is drawn
// there, as that object has no mesh.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::GetCopy(Ptr<CSculptPlaced> pPlaced, size uiPlace, size* puiCopied, SFloat4x4* psLocal)
{
	SScatterPlace*	psPlace;
	SSculptCopied*	psCopied;
	size			uiNumCopied;

	uiNumCopied = (size)pPlaced->masCopied.NumElements();
	if (uiNumCopied == 0)
	{
		return false;
	}
	psPlace = pPlaced->mpCopiesOf->masPlaces.Get((int)uiPlace);
	*puiCopied = (size)(psPlace->fWhich * (float32)uiNumCopied);
	*puiCopied = (*puiCopied < uiNumCopied) ? *puiCopied : uiNumCopied - 1;
	psCopied = pPlaced->masCopied.Get((int)*puiCopied);
	if (psCopied->pcEditor == NULL)
	{
		return false;
	}
	Float4x4Multiply(psLocal, &psCopied->sStands, &psPlace->sPlace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance as it's copied now.  Its pivot is what stands at each place,
// so what's before its matrix is the pivot's position the other way.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindCopied(Ptr<CSculptInstance> pInstance, SSculptCopied* psCopied)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		sPivot;
	CArrayMaterial*		papPlain;
	size				i;

	psCopied->pcEditor = NULL;
	psCopied->pcPlain = NULL;
	psCopied->pcMade = NULL;
	psCopied->sStands.Identity();
	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull() || pPlaced->mpBuilt.IsNull() || pPlaced->MakesCopies() || !pPlaced->mpBuilt->mbMeshShown)
	{
		return;
	}
	psCopied->pcEditor = &pPlaced->mpBuilt->mpEditor;
	psCopied->pcMade = &pPlaced->mpBuilt->mpMade;
	papPlain = &pPlaced->mpDrawn->mapMeshes.Get(0)->mapMaterials;
	for (i = 0; (psCopied->pcPlain == NULL) && (i < papPlain->NumElements()); i++)
	{
		psCopied->pcPlain = &papPlain->Get(i);
	}
	WorldMatrix(&pInstance, &psCopied->sStands);
	psCopied->sStands.pos.x = 0.0f;
	psCopied->sStands.pos.y = 0.0f;
	psCopied->sStands.pos.z = 0.0f;
	Float32Vec3TransformCoord(&sPivot, &pInstance->msPivotPosition, &psCopied->sStands);
	psCopied->sStands.pos.x = -sPivot.x;
	psCopied->sStands.pos.y = -sPivot.y;
	psCopied->sStands.pos.z = -sPivot.z;
}


void CSculptBuilder::FindCopies(void)
{
	size	i;

	for (i = 0; i < mapCopying.NumElements(); i++)
	{
		FindCopies(mapCopying.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pPlaced's copies are of what its base copies as that is now, where its
// job shown put them.  Nothing if they are already.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindCopies(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CSculptBase>	pBase;
	CArraySculptCopied	asCopied;
	SSculptCopied*		psNow;
	SSculptCopied*		psWas;
	bool				bOthers;
	bool				bMoved;
	int					i;

	pBase = pPlaced->mpInstance->mpObject->mpBase;
	asCopied.Init();
	bOthers = (pPlaced->mpCopiesOf != pPlaced->mpBuilt->mpMade) || (pBase->NumCopied() != (size)pPlaced->masCopied.NumElements());
	bMoved = false;
	for (i = 0; i < (int)pBase->NumCopied(); i++)
	{
		psNow = asCopied.Add();
		FindCopied(pBase->GetCopied(i), psNow);
		if (!bOthers)
		{
			psWas = pPlaced->masCopied.Get(i);
			bOthers = (psNow->pcEditor != psWas->pcEditor) || (psNow->pcPlain != psWas->pcPlain);
			bMoved = bMoved || (psNow->pcMade != psWas->pcMade) || !Float4x4Equals(&psNow->sStands, &psWas->sStands);
		}
	}
	if (bOthers || bMoved)
	{
		pPlaced->masCopied.Copy(&asCopied);
	}
	if (bOthers)
	{
		MakeCopies(pPlaced);
	}
	if (bOthers || bMoved)
	{
		PlaceCopies(pPlaced);
	}
	asCopied.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An instance mesh and its connection for each copy, in the places' order,
// with the materials what it's a copy of is drawn with, so the renderers have nothing
// more to make of the mesh.  They're where PlaceCopies puts them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MakeCopies(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CConnection>	pOwn;
	Ptr<CConnection>	pConnection;
	Ptr<CInstanceMesh>	pMesh;
	CArrayMaterial*		papPlain;
	SFloat4x4			sLocal;
	size				uiCopied;
	size				i;
	size				j;

	pBase = pPlaced->mpInstance->mpObject->mpBase;
	pPlaced->mpCopiesOf = pPlaced->mpBuilt->mpMade;
	pOwn = pPlaced->GetConnection();
	pPlaced->mpDrawn->mapMeshes.RemoveAll();
	pPlaced->mpDrawn->mapConnections.RemoveAll();
	pPlaced->mpDrawn->mapConnections.Add(pOwn);
	for (i = 0; i < NumCopies(pPlaced); i++)
	{
		if (!GetCopy(pPlaced, i, &uiCopied, &sLocal))
		{
			continue;
		}
		pConnection = OTMalloc<CConnection>();
		pConnection->mpParent = pOwn;
		pPlaced->mpDrawn->mapConnections.Add(pConnection);
		pMesh = OTMalloc<CInstanceMesh>(Ptr<CMeshEditor>(pPlaced->masCopied.Get((int)uiCopied)->pcEditor));
		pMesh->mapConnections.Add(pConnection);
		papPlain = &FindPlaced(pBase->GetCopied(uiCopied))->mpDrawn->mapMeshes.Get(0)->mapMaterials;
		for (j = 0; j < papPlain->NumElements(); j++)
		{
			pMesh->mapMaterials.Add(papPlain->Get(j));
		}
		pPlaced->mpDrawn->mapMeshes.Add(pMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The copies MakeCopies made are where they stand, and the box round theirs
// is the object's bounds, for all that's found by them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::PlaceCopies(Ptr<CSculptPlaced> pPlaced)
{
	CConnection*	pcConnection;
	SFloat32Bounds	sBounds;
	SFloat4x4		sLocal;
	SFloat4x4*		psWorld;
	CSculptJob*		pcMade;
	size			uiCopied;
	size			uiConnection;
	size			i;

	sBounds.Init();
	psWorld = &pPlaced->GetConnection()->msWorldMatrix;
	uiConnection = 1;  //The first is the object's own.
	for (i = 0; i < NumCopies(pPlaced); i++)
	{
		if (!GetCopy(pPlaced, i, &uiCopied, &sLocal))
		{
			continue;
		}
		pcConnection = pPlaced->mpDrawn->mapConnections.GetPlain(uiConnection);
		uiConnection++;
		pcConnection->msLocalMatrix = sLocal;
		Float4x4Multiply(&pcConnection->msWorldMatrix, &sLocal, psWorld);
		pcMade = pPlaced->masCopied.Get((int)uiCopied)->pcMade;
		if ((pcMade != NULL) && pcMade->mpPick.IsNotNull())
		{
			sBounds.AddTransformed(&pcMade->mpPick->msBounds, &sLocal);
		}
	}
	pPlaced->mpBuilt->msMinimum.Init(1.0f, 1.0f, 1.0f);
	pPlaced->mpBuilt->msMaximum.Init(0.0f, 0.0f, 0.0f);
	if (!sBounds.IsEmpty())
	{
		pPlaced->mpBuilt->msMinimum = sBounds.sMinimum;
		pPlaced->mpBuilt->msMaximum = sBounds.sMaximum;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a scatter that's shown copies is as much in the view as it is, and
// isn't hidden, though the object itself may be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::ShowCopiedInView(void)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptPlaced>	pCopied;
	Ptr<CSculptBase>	pBase;
	size				i;
	size				j;

	for (i = 0; i < mapCopying.NumElements(); i++)
	{
		pPlaced = mapCopying.Get(i);
		pBase = pPlaced->mpInstance->mpObject->mpBase;
		for (j = 0; pPlaced->IsShown() && (j < pBase->NumCopied()); j++)
		{
			pCopied = FindPlaced(pBase->GetCopied(j));
			if (pCopied.IsNotNull() && pCopied->mpBuilt.IsNotNull())
			{
				pCopied->mpBuilt->mbAllHidden = false;
				pCopied->mpBuilt->mbInView = pCopied->mpBuilt->mbInView || pPlaced->mpBuilt->mbInView;
			}
		}
	}
}

