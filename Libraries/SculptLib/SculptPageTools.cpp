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
#include "SupportLib/MeshXForm.h"
#include "WindowLib/MessageDialog.h"
#include "SculptPage.h"

//CSculptPage's functions for 3ds Max's tools on the selected objects: Reset XForm.


//////////////////////////////////////////////////////////////////////////
//
// Neither turned nor scaled.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPlaceTurned(CSculptInstance* pcObject)
{
	SFloat32Vec3	sNone;
	SFloat32Vec3	sOne;

	sNone.Init(0.0f, 0.0f, 0.0f);
	sOne.Init(1.0f, 1.0f, 1.0f);
	return !(pcObject->msRotation == sNone) || !(pcObject->msScale == sOne);
}


static size NumAbove(CSculptInstance* pcObject)
{
	size	uiAbove;

	for (uiAbove = 0; pcObject->mpParent.IsNotNull(); pcObject = &pcObject->mpParent)
	{
		uiAbove++;
	}
	return uiAbove;
}


//////////////////////////////////////////////////////////////////////////
//
// An operand's modifiers aren't its compound's to use, so its place can't
// be put in one.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::CanResetXForm(void)
{
	size	i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		if (IsPlaceTurned(&mpSelection->GetObjectAt(i)) && CSculptCompoundBase::Of(&mpSelection->GetObjectAt(i)).IsNull())
		{
			return true;
		}
	}
	return false;
}


void CSculptPage::ResetXFormCommand(void) { ResetXForm(); }


//////////////////////////////////////////////////////////////////////////
//
// The Hierarchy tab's button: by the command, as that's posted, and it may
// show a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ResetXFormClicked(void)
{
	if (mwCommands.IsNotNull())
	{
		mwCommands.Get()->Run("Edit.ResetXForm");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject's place without its turn and scale, which are pcXForm's.  Its
// pivot stays where it is, turned with the parent's axes, as Max's, and so
// do the objects under it, as nearly as each can without the shear a scale
// that differs along its axes gives one that's turned.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ResetPlace(Ptr<CSculptInstance> pObject, CMeshXForm* pcXForm)
{
	Ptr<CSculptInstance>	pChild;
	SFloat4x4				sMatrix;
	SFloat4x4				sChild;
	SFloat4x4				sPlace;
	SFloat32Vec3			sPivot;
	size					i;

	pcXForm->GetMatrix(&sMatrix);
	Float32Vec3TransformCoord(&sPivot, &pObject->msPivotPosition, &sMatrix);
	pObject->msPivotPosition = sPivot;
	pObject->msPivotRotation.Init(0.0f, 0.0f, 0.0f);
	pObject->msRotation.Init(0.0f, 0.0f, 0.0f);
	pObject->msScale.Init(1.0f, 1.0f, 1.0f);
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pChild = mpScene->GetObjectAt(i);
		if (pChild->mpParent == pObject)
		{
			CSculptBuilder::LocalMatrix(&pChild, &sChild);
			Float4x4Multiply(&sPlace, &sChild, &sMatrix);
			CSculptBuilder::SetPlace(&pChild, &sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The selected objects that are turned or scaled, each with the XForm that
// does the same to its mesh, and pEdit, every place that changes.  One
// above another comes first, as what it's under is turned and scaled by
// it.  The places are worked out in the objects themselves, and put back.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::FindXForms(CArray<CSculptInstance>* papObjects, CArray<CMeshModifier>* papXForms, Ptr<CSculptPlaceEdit> pEdit)
{
	CArraySculptPlaces		asBefore;
	Ptr<CSculptInstance>	pObject;
	Ptr<CMeshXForm>			pXForm;
	SSculptPlace			sAfter;
	SFloat32Vec3			sMove;
	SFloat32Vec3			sTurn;
	size					uiLeft;
	size					uiAbove;
	size					i;

	asBefore.Init();
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		asBefore.Add()->Get(&mpScene->GetObjectAt(i));
	}
	sMove.Init(0.0f, 0.0f, 0.0f);
	uiLeft = mpSelection->NumObjects();
	for (uiAbove = 0; uiLeft > 0; uiAbove++)
	{
		for (i = 0; i < mpSelection->NumObjects(); i++)
		{
			pObject = mpSelection->GetObjectAt(i);
			if (NumAbove(&pObject) != uiAbove)
			{
				continue;
			}
			uiLeft--;
			if (IsPlaceTurned(&pObject) && CSculptCompoundBase::Of(&pObject).IsNull())
			{
				sTurn.Init(fmodf(pObject->msRotation.x, 2.0f * (float32)N_PI), fmodf(pObject->msRotation.y, 2.0f * (float32)N_PI), fmodf(pObject->msRotation.z, 2.0f * (float32)N_PI));
				pXForm = OLMalloc<CMeshXForm>(Lifetime(), &sMove, &sTurn, &pObject->msScale);
				ResetPlace(pObject, &pXForm);
				papObjects->Add(pObject);
				papXForms->Add(pXForm);
			}
		}
	}
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i);
		sAfter.Get(&pObject);
		if (!sAfter.IsSame(asBefore.Get(i)))
		{
			asBefore.Get(i)->Set(&pObject);
			pEdit->Add(pObject, asBefore.Get(i), &sAfter);
		}
	}
	asBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Reset XForm: each selected object's turn and scale go into its
// mesh, as an XForm on top of its modifiers, and leave its own plain.  An
// instance is made a copy first, if the user agrees, as its modifiers are
// the others' too and its place isn't.  One step; false if none is turned
// or scaled, or that's cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ResetXForm(void)
{
	CArray<CSculptInstance>	apObjects;
	CArray<CMeshModifier>	apXForms;
	CHashMapSculptUses		cUses;
	Ptr<CSculptPlaceEdit>	pPlaces;
	Ptr<CSculptObjectsEdit>	pCopies;
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptStep>		pStep;
	size					i;
	bool					bShared;
	bool					bReset;

	mpTool->Cancel(this);
	apObjects.Init();
	apXForms.Init();
	cUses.Init();
	pPlaces = OLMalloc<CSculptPlaceEdit>(Lifetime());
	FindXForms(&apObjects, &apXForms, pPlaces);
	CountUses(&cUses);
	bShared = false;
	for (i = 0; i < apObjects.NumElements(); i++)
	{
		bShared |= (*cUses.Get(&apObjects.Get(i)->mpObject) > 1);
	}
	bReset = (apObjects.NumElements() > 0) && (!bShared || AskResetCopies());
	if (bReset)
	{
		pStep = OLMalloc<CSculptStep>(Lifetime(), "Reset XForm");
		pCopies = OLMalloc<CSculptObjectsEdit>(Lifetime());
		if (bShared)
		{
			pStep->Add(pCopies);
		}
		for (i = 0; i < apObjects.NumElements(); i++)
		{
			pObject = apObjects.Get(i)->mpObject;
			if (*cUses.Get(&pObject) > 1)
			{
				pObject = pObject->Copy();
				pCopies->Add(apObjects.Get(i), pObject);
			}
			pStep->Add(OLMalloc<CSculptStackEdit>(Lifetime(), pObject, pObject->mpModifiers, pObject->mpModifiers->CopyWith(&apXForms.Get(i))));
		}
		pStep->Add(pPlaces);
		Do(pStep);
	}
	cUses.Kill();
	apXForms.Kill();
	apObjects.Kill();
	return bReset;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether instances are to be made copies, for their places to go in
// their meshes.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::AskResetCopies(void)
{
	Ptr<CMessageDialog>	pMessage;

	pMessage = OTMalloc<CMessageDialog>(mpWindow, mpsLook, "Reset XForm", "What's selected has instances, which share its modifiers but not its turn and scale.");
	pMessage->GetDialog()->SetOKCaption("Make a Copy");
	return pMessage->Show();
}

