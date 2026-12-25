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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptMeshBase.h"
#include "SupportLib/ShapeTransform.h"
#include "SculptPage.h"

//CSculptPage's functions for the stack's Collapse To and Collapse All.


//////////////////////////////////////////////////////////////////////////
//
// How many of the user's modifiers a collapse takes of the uiModified'th
// stack the Modify tab shows: all, or the selected one and those under it,
// none for the base row, which alone is made a mesh.  -1 if there's
// nothing to do: it's a plain mesh already, an operand, whose shape is what
// is wanted of it, or has nothing made of it, or its shape is made from
// other objects' meshes, as a scatter is.  One that grew by others is only
// a mesh after, and isn't collapsed until it's made: what its job reads is
// the queue's till then.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptPage::NumToCollapse(size uiModified, bool bAll)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CSculptBase>	pBase;
	int32				iSelected;
	int32				iModifiers;

	pBuilt = mapModified.Get(uiModified);
	pBase = pBuilt->mpObject->mpBase;
	if (pBase->ReadsMade() && pBuilt->mpAsked.IsNotNull() && !pBuilt->mpAsked->IsBaked())
	{
		return -1;
	}
	if (pBuilt->mbOperand || pBase->MakesCopies() || (pBase->ReadsMade() && !pBase->ReadsPlaced()) || (pBuilt->mpAsked.IsNull() && pBuilt->mpMade.IsNull()))
	{
		return -1;
	}
	if (bAll)
	{
		iModifiers = CSculptStack::NumUserModifiers(&pBuilt->mpEditor);
	}
	else
	{
		iSelected = mpModify->GetStack()->GetSelectedIn(uiModified);
		iModifiers = (iSelected < 0) ? 0 : iSelected - CSculptStack::UserModifierIndex(0) + 1;
	}
	return ((iModifiers == 0) && pBase->GetMesh().IsNotNull()) ? -1 : iModifiers;
}


bool CSculptPage::CanCollapse(bool bAll)
{
	size	i;

	for (i = 0; i < mapModified.NumElements(); i++)
	{
		if (NumToCollapse(i, bAll) >= 0)
		{
			return true;
		}
	}
	return false;
}


bool CSculptPage::CanCollapseTo(void) { return CanCollapse(false); }
bool CSculptPage::CanCollapseAll(void) { return CanCollapse(true); }
void CSculptPage::CollapseToCommand(void) { Collapse(false); }
void CSculptPage::CollapseAllCommand(void) { Collapse(true); }


//////////////////////////////////////////////////////////////////////////
//
// Added to pStep: pGiven, pBuilt's object or a copy of it, has for its base
// the mesh pBuilt's stack makes up to its iModifiers'th of the user's, which
// go.  The mesh is made here, by what was last asked of the queue for it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCollapsed(Ptr<CSculptStep> pStep, Ptr<CSculptBuilt> pBuilt, Ptr<CSculptObject> pGiven, int32 iModifiers)
{
	Ptr<CSculptJob>			pJob;
	Ptr<CMesh>				pMesh;
	Ptr<CShape>				pShape;
	Ptr<CShapeTransform>	pMoved;
	SFloat4x4				sXForms;
	SFloat4x4				sIdentity;

	pJob = pBuilt->mpAsked.IsNotNull() ? pBuilt->mpAsked : pBuilt->mpMade;
	pJob->LetGoOfReads();
	mpBuilder->GiveReads(pBuilt, pJob);  //It let go of them when it was made.
	pMesh = pJob->MakeMesh(LT_Persistent, &pBuilt->mpEditor, iModifiers, &sXForms);
	pJob->LetGoOfReads();

	pShape = pGiven->mpBase->HasInside() ? pGiven->mpBase->MakeShape() : Ptr<CShape>();
	sIdentity.Identity();
	if (pShape.IsNotNull() && !Float4x4Equals(&sXForms, &sIdentity))
	{
		pMoved = OPMalloc<CShapeTransform>(pShape, &sXForms);
		pShape = (pMoved->mfScale > 0.0f) ? Ptr<CShape>(pMoved) : Ptr<CShape>();  //None for a mesh made flat.
	}
	pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pGiven, MakeSculptMeshBase(pMesh, pShape, &pGiven->mpBase)));
	pStep->Add(OLMalloc<CSculptStackEdit>(Lifetime(), pGiven, pGiven->mpModifiers->CopyAbove(iModifiers)));
}


//////////////////////////////////////////////////////////////////////////
//
// The selected operands of compounds of papObjects, which go with them once
// they're collapsed.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptSelection> CSculptPage::FindOperandsOf(CArray<CSculptObject>* papObjects)
{
	Ptr<CSculptSelection>	pOperands;
	Ptr<CSculptInstance>	pObject;
	Ptr<CSculptInstance>	pTop;
	size					i;

	pOperands = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pObject = mpSelection->GetObjectAt(i);
		pTop = CSculptCompoundBase::TopOf(pObject);
		if ((pTop != pObject) && papObjects->Contains(pTop->mpObject))
		{
			pOperands->AddNew(pObject);
		}
	}
	return pOperands;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Collapse All, or its Collapse To: the base of each object the
// Modify tab shows is the mesh its stack makes, up to the selected
// modifier, with its material's displacement and none of its image, and
// those modifiers go.  One that's off does nothing and goes too.  Faces that
// share an image still do (MakeSculptMeshBase).  If some of an object's
// instances aren't selected it's asked whether those that are become a
// copy.  One step; false if there's nothing to do, or that's cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Collapse(bool bAll)
{
	CArray<CSculptBuilt>	apBuilt;
	CArray<CSculptObject>	apObjects;
	CArray<CSculptObject>	apGiven;
	CArrayInt				aiModifiers;
	Ptr<CSculptObjectsEdit>	pCopies;
	Ptr<CSculptStep>		pStep;
	int32					iModifiers;
	size					i;
	bool					bCollapsed;

	apBuilt.Init();
	apObjects.Init();
	apGiven.Init();
	aiModifiers.Init();
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		iModifiers = NumToCollapse(i, bAll);
		if (iModifiers >= 0)
		{
			apBuilt.Add(mapModified.Get(i));
			apObjects.Add(mapModified.Get(i)->mpObject);
			aiModifiers.Add(iModifiers);
		}
	}
	pCopies = OLMalloc<CSculptObjectsEdit>(Lifetime());
	bCollapsed = (apBuilt.NumElements() > 0) &&
				 ChooseInstances(mpSelection, &apObjects, &apGiven, pCopies, "Collapse", "What's selected has instances that aren't, which share its modifiers.");
	if (bCollapsed)
	{
		mpTool->Cancel(this);
		pStep = OLMalloc<CSculptStep>(Lifetime(), bAll ? "Collapse All" : "Collapse To");
		AddDeselect(pStep, FindOperandsOf(&apObjects));
		if (pCopies->NumObjects() > 0)
		{
			pStep->Add(pCopies);
		}
		for (i = 0; i < apBuilt.NumElements(); i++)
		{
			AddCollapsed(pStep, apBuilt.Get(i), apGiven.Get(i), aiModifiers.GetValue(i));
		}
		Do(pStep);
	}
	aiModifiers.Kill();
	apGiven.Kill();
	apObjects.Kill();
	apBuilt.Kill();
	return bCollapsed;
}

