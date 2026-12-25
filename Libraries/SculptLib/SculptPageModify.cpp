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
#include "SculptPage.h"


//CSculptPage's functions for the Modify tab, and the stack it shows.


#define SCULPT_STACK_SIZE	1.0	//What a new modifier's distances are a share of, until the object's own size is known (ShowShapeInStack).
#define SCULPT_DISPLACED_NOTE	"Displaced by its material, so meshed from\nits shape, by the cells below."


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab is given the selected objects' stacks, the current
// object's first, whose values it shows.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowStacks(void)
{
	CArray<CMeshEditor>	apEditors;
	size				i;

	for (i = 0; i < mapModified.NumElements(); i++)
	{
		mapModified.Get(i)->mbModified = false;
	}
	mapModified.RemoveAll();
	AddModified(mpCurrent);
	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		AddModified(mpSelection->GetObjectAt(i));
	}

	apEditors.Init();
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		apEditors.Add(mapModified.Get(i)->mpEditor);
	}
	mbShowing = true;
	mpModify->GetStack()->SetEditors(&apEditors, SCULPT_STACK_SIZE);
	mpModify->GetStack()->SetAddable(mpCurrent.IsNull() || !mpCurrent->mpObject->mpBase->MakesCopies());
	mbShowing = false;
	apEditors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddModified(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;

	if (pObject.IsNull())
	{
		return;
	}
	pBuilt = mpBuilder->FindBuilt(pObject->mpObject);
	if (pBuilt.IsNotNull() && pObject->mpObject->mpBase->MakesCopies() && (pObject != mpCurrent))
	{
		return;  //It has no modifiers, so there's nothing of its stack to share.
	}
	if (pBuilt.IsNotNull() && !pBuilt->mbModified)
	{
		pBuilt->mbModified = true;
		mapModified.Add(pBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the material is looked at on: the current object's base's shape
// (CSculptBase::MakeShape).  NULL for none yet, or a base of no
// mesh.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptPage::GetShape(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	if (pObject.IsNull() || pObject->mpBase.IsNull())
	{
		return NULL;
	}
	return pObject->mpBase->MakeShape();
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's base if it's a primitive.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPrimitiveBase> CSculptPage::GetPrimitiveBase(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	if (pObject.IsNull())
	{
		return NULL;
	}
	return Ptr<CSculptPrimitiveBase>(dynamic_cast<CSculptPrimitiveBase*>(&pObject->mpBase));
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab changed the stack, which is baked again.  A change of
// what's made, not of "Show end result", is a step: the current
// object's CSculptObject is given the stack's values, new ones, as
// they're never changed once made.  A parameter's is a setting's, so
// one dragged is one step.  The mesh drawn is kept until the queue's is
// shown, as the view would otherwise make the stack's output now, bake
// and all, seeing it changed.  Not while the tab is given another
// object's stack (ShowStacks).  An operand has no modifiers, so one added
// to it is taken off again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ModifiersChanged(void)
{
	Ptr<CSculptBuilt>			pBuilt;
	Ptr<CSculptModifiers>		pAfter;
	CArray<CSculptModifiers>	apAfter;
	Ptr<CSculptStep>			pStep;
	size						i;
	bool						bSameKinds;
	bool						bAllSameKinds;
	bool						bChanged;
	bool						bPutBack;

	if (mbShowing || (mapModified.NumElements() == 0))
	{
		return;
	}

	apAfter.Init();
	bChanged = false;
	bPutBack = false;
	bAllSameKinds = true;
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		pBuilt = mapModified.Get(i);
		pAfter = pBuilt->mpObject->mpModifiers;
		if (pBuilt->mbOperand)
		{
			if (pBuilt->mpEditor->mcModifiers.GetShown() == MESH_MODIFIER_STACK_ALL)
			{
				bPutBack |= !pAfter->IsSame(&pBuilt->mpEditor);
				mpBuilder->Sync(pBuilt);
			}
		}
		else if (!pAfter->IsSame(&pBuilt->mpEditor, &bSameKinds))
		{
			pAfter = OPMalloc<CSculptModifiers>(&pBuilt->mpEditor);
			bChanged = true;
			bAllSameKinds = bAllSameKinds && bSameKinds;
		}
		apAfter.Add(pAfter);
	}
	if (bChanged)
	{
		pStep = OLMalloc<CSculptStep>(Lifetime(), bAllSameKinds ? "Parameter Change" : "Modifier Stack", bAllSameKinds);
		for (i = 0; i < mapModified.NumElements(); i++)
		{
			pBuilt = mapModified.Get(i);
			pStep->Add(OLMalloc<CSculptStackEdit>(Lifetime(), pBuilt->mpObject, apAfter.Get(i)));
			pBuilt->mpObject->mpModifiers = apAfter.Get(i);
		}
		mpHistory->Add(pStep);
	}
	apAfter.Kill();
	if (bPutBack)
	{
		mpModify->GetStack()->StacksChanged();
	}

	KeepBaseSettings();

	for (i = 0; i < mapModified.NumElements(); i++)
	{
		mpViews->GetViewed()->KeepMesh(mapModified.Get(i)->mpEditor);
	}
	mpBaker->MarkModified();
	BakeMarked();
	mpHistory->SettingHandled();
}


//////////////////////////////////////////////////////////////////////////
//
// Each selected object's base has the settings the bottom of its
// stack does, if the panel changed them there: one step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepBaseSettings(void)
{
	Ptr<CSculptObject>			pObject;
	Ptr<CSculptBase>			pBase;
	Ptr<CSculptBase>			pAfter;
	Ptr<CMeshModifier>			pSettings;
	Ptr<CSculptStep>			pStep;
	size						i;
	bool						bChanged;

	pStep = OLMalloc<CSculptStep>(Lifetime(), "Parameter Change", true);
	bChanged = false;
	for (i = 0; i < mapModified.NumElements(); i++)
	{
		pObject = mapModified.Get(i)->mpObject;
		pBase = pObject->mpBase;
		if (pBase->GetKind() == SCULPT_NO_KIND)
		{
			continue;
		}
		pAfter = pBase;
		pSettings = mapModified.Get(i)->mpEditor->mcModifiers.GetModifier(0);
		if (!pBase->IsSame(&pSettings))
		{
			pAfter = pBase->MakeLike(&pSettings);
			bChanged = true;
		}
		pStep->Add(OLMalloc<CSculptBaseEdit>(Lifetime(), pObject, pAfter));
		pObject->mpBase = pAfter;
	}
	if (bChanged)
	{
		mpHistory->Add(pStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The stack's bottom row is named for the current object's base, or says
// how many objects are selected if their bases aren't all of its kind,
// and its distances are shares of the shape's size, half the longest side
// of its bounds.  No shape leaves the size as it was.  A
// note says why a primitive that its material displaces has the meshing's
// settings too, and what a plain mesh is, which has none.
// There must be a current object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowShapeInStack(Ptr<CShape> pShape)
{
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sSize;
	float32			fLongest;
	Ptr<CMesh>		pMesh;
	CChars			szName;
	CChars			szNote;
	size			i;

	szName.Init(mpCurrent->mpObject->mpBase->GetKindName());
	for (i = 1; i < mapModified.NumElements(); i++)
	{
		if (!szName.Equals(mapModified.Get(i)->mpObject->mpBase->GetKindName()))
		{
			szName.Clear();
			szName.Append(mpSelection->NumObjects());
			szName.Append(" objects");
			break;
		}
	}
	if (!szName.Equals(mpModify->GetStack()->GetBaseName()))
	{
		mpModify->GetStack()->SetBaseName(szName.Text());
	}
	szName.Kill();
	szNote.Init(CSculptStack::IsDisplaced(&GetMeshEditor()) ? SCULPT_DISPLACED_NOTE : "");
	pMesh = mpCurrent->mpObject->mpBase->GetMesh();
	if (pMesh.IsNotNull())
	{
		szNote.Append("A plain mesh of ");
		szNote.Append(pMesh->NumFaces());
		szNote.Append(" faces.");
	}
	mpModify->GetStack()->SetBaseNote(szNote.Text());
	szNote.Kill();
	if (mpCurrent->mpObject->mpBase->GetBounds(&pShape, &sBounds))
	{
		sBounds.GetSize(&sSize);
		fLongest = (sSize.x > sSize.y) ? sSize.x : sSize.y;
		fLongest = (sSize.z > fLongest) ? sSize.z : fLongest;
		if (fLongest > 0.0f)
		{
			mpModify->GetStack()->SetSize(fLongest * 0.5f);
		}
	}
}


//The current object's, as it's drawn; NULL if there's none.
Ptr<CMeshEditor> CSculptPage::GetMeshEditor(void)
{
	Ptr<CSculptBuilt>	pBuilt;

	pBuilt = mpBuilder->FindBuilt(GetCurrentObject());
	return pBuilt.IsNull() ? Ptr<CMeshEditor>() : pBuilt->mpEditor;
}


Ptr<CMeshBake> CSculptPage::GetBake(void)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = GetMeshEditor();
	return pEditor.IsNull() ? Ptr<CMeshBake>() : CSculptStack::GetBake(&pEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab's rows over the stack are those the current object has,
// and the Material tab lists its slots.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifyRows(void)
{
	mpModify->ShowRows();
	mpMaterialForm->ShowSlots(mpCurrent, GetCurrentSlot());
}


void CSculptPage::ShowStacksApplied(void)
{
	if (miApplying > 0)
	{
		mbStacksApplied = true;
		return;
	}
	mpModify->GetStack()->StacksChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's editor's stack has its CSculptObject's modifiers, unless it
// has already, and the Modify tab shows them, if it's one of those it
// shows.  Not a change of the tab's, so not a step: whoever calls this
// bakes them.  The mesh drawn is kept until the queue makes the next, as
// for a change in the tab.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowModifiers(Ptr<CSculptBuilt> pBuilt)
{
	if (!pBuilt->mbModified || pBuilt->mpObject->mpModifiers->IsSame(&pBuilt->mpEditor))
	{
		return;
	}
	mpBuilder->Sync(pBuilt);
	ShowStacksApplied();
}

