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

//CSculptPage's functions for 3ds Max's tools on the selected objects: Mirror, Array, Align, Reset XForm and Object
//Properties.


//////////////////////////////////////////////////////////////////////////
//
// Turned or scaled.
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


//Turned or scaled, and of what has modifiers: not an operand or a scatter.
static bool CanHaveXForm(CSculptInstance* pcObject) { return IsPlaceTurned(pcObject) && !CSculptCompoundBase::IsOperand(pcObject) && !pcObject->mpObject->mpBase->MakesCopies(); }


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
		if (CanHaveXForm(&mpSelection->GetObjectAt(i)))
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
			if (CanHaveXForm(&pObject))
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
			pStep->Add(OLMalloc<CSculptStackEdit>(Lifetime(), pObject, pObject->mpModifiers->CopyWith(&apXForms.Get(i))));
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


//////////////////////////////////////////////////////////////////////////
//
// What a tool that may clone the selected objects starts from.  It's the
// objects it transforms, never their pivots alone.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptClones> CSculptPage::BeginTool(SSculptTransformBy* psBy, bool* pbCanInstance)
{
	Ptr<CSculptClones>	pClones;

	DescribeTransform(psBy);
	psBy->bPivot = false;
	pClones = OLMalloc<CSculptClones>(Lifetime(), this, WithoutInner(mpSelection), psBy);
	*pbCanInstance = CanInstance(pClones->GetOf());
	return pClones;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Mirror, posted as it shows a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MirrorCommand(void)
{
	SSculptMirrorOptions	sOptions;

	mpTool->Cancel(this);
	if (!HasSelection())
	{
		return;
	}
	sOptions.Init();
	sOptions.bCanInstance = CanInstance(WithoutInner(mpSelection));
	if (AskMirrorOptions(&sOptions))
	{
		Mirror(&sOptions);
	}
}


bool CSculptPage::AskMirrorOptions(SSculptMirrorOptions* psOptions)
{
	return AskSculptDialog(OTMalloc<CSculptMirrorDialog>(mpWindow, mpsLook, psOptions), psOptions);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected objects are mirrored, or clones of them are, along the axes
// and about the centre the transform tools have.  One step.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Mirror(SSculptMirrorOptions* psOptions)
{
	Ptr<CSculptClones>		pClones;
	Ptr<CSculptSelection>	pSet;
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptTransform>	pTransform;
	Ptr<CSculptStep>		pStep;
	SSculptTransformBy		sBy;
	bool					bCanInstance;

	mpTool->Cancel(this);
	if (!HasSelection())
	{
		return false;
	}
	pClones = BeginTool(&sBy, &bCanInstance);
	if (psOptions->eClone == SMC_None)
	{
		pTransform = OLMalloc<CSculptTransform>(Lifetime(), mpSelection, &sBy);
		pTransform->Mirror(this, psOptions->iAxes, psOptions->fOffset);
		return KeepTransform(pTransform, "Mirror");
	}
	pSet = pClones->MakeSet((psOptions->eClone == SMC_Instance) && bCanInstance);
	pTransform = OLMalloc<CSculptTransform>(Lifetime(), pSet, &sBy);
	pTransform->Mirror(this, psOptions->iAxes, psOptions->fOffset);
	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Mirror");
	AddCloneSet(pStep, pClones->GetOf(), pSet, NULL, 1, pAfter);
	AddedClones(pStep, pAfter);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Array, posted as it shows a dialog.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ArrayCommand(void)
{
	SSculptArrayOptions	sOptions;

	mpTool->Cancel(this);
	if (!HasSelection())
	{
		return;
	}
	sOptions.Init();
	sOptions.bCanInstance = CanInstance(WithoutInner(mpSelection));
	if (AskArrayOptions(&sOptions))
	{
		Array(&sOptions);
	}
}


bool CSculptPage::AskArrayOptions(SSculptArrayOptions* psOptions)
{
	return AskSculptDialog(OTMalloc<CSculptArrayDialog>(mpWindow, mpsLook, psOptions), psOptions);
}


//////////////////////////////////////////////////////////////////////////
//
// Clones of the selected objects, in a row, in rows of that and in layers
// of those, the first of which is the objects themselves.  One step; false
// if that's all there'd be, or more than are made at once.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Array(SSculptArrayOptions* psOptions)
{
	Ptr<CSculptClones>		pClones;
	Ptr<CSculptSelection>	pSet;
	Ptr<CSculptSelection>	pAfter;
	Ptr<CSculptTransform>	pTransform;
	Ptr<CSculptStep>		pStep;
	SSculptTransformBy		sBy;
	SSculptRepeat			sRepeat;
	bool					bCanInstance;
	int32					iClones;
	int32					i;

	mpTool->Cancel(this);
	iClones = psOptions->NumClones();
	if (!HasSelection() || (iClones < 1) || (iClones > SCULPT_CLONES_MOST))
	{
		return false;
	}
	pClones = BeginTool(&sBy, &bCanInstance);
	pAfter = OLMalloc<CSculptSelection>(Lifetime());
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Array");
	for (i = 1; i <= iClones; i++)
	{
		psOptions->Describe(i, &sRepeat);
		pSet = pClones->MakeSet(psOptions->bInstance && bCanInstance);
		pTransform = OLMalloc<CSculptTransform>(Lifetime(), pSet, &sBy);
		pTransform->Repeat(this, &sRepeat);
		AddCloneSet(pStep, pClones->GetOf(), pSet, NULL, i, pAfter);
	}
	AddedClones(pStep, pAfter);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Align: the next object clicked is what the selected ones are
// aligned with.  Again while it waits for that, it's back to selecting.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AlignCommand(void)
{
	SetTool(IsAligning() ? Ptr<CSculptTool>() : Ptr<CSculptTool>(OLMalloc<CSculptAlignTool>(Lifetime(), this)));
}


bool CSculptPage::IsAligning(void) { return dynamic_cast<CSculptAlignTool*>(&mpTool) != NULL; }


//One that's selected, or under one that is, would be moved itself.
bool CSculptPage::CanAlignWith(Ptr<CSculptInstance> pTarget)
{
	return HasSelection() && !mpSelection->Has(pTarget) && !mpSelection->HasAbove(pTarget);
}


void CSculptPage::AskToAlign(Ptr<CSculptInstance> pTarget)
{
	SSculptAlignOptions	sOptions;

	SetTool(NULL);
	sOptions.Init();
	sOptions.bCanBeOne = (mpSelection->NumObjects() > 1);
	if (AskAlignOptions(&sOptions))
	{
		Align(pTarget, &sOptions);
	}
}


bool CSculptPage::AskAlignOptions(SSculptAlignOptions* psOptions)
{
	return AskSculptDialog(OTMalloc<CSculptAlignDialog>(mpWindow, mpsLook, psOptions), psOptions);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the selected objects is moved, or its pivot with Affect Pivot
// Only, so that its point is where pTarget's is; or with bAsOne all of
// them alike, so that the point of the box round them all is, and they
// keep their places to each other.  One step; false if none moved.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::Align(Ptr<CSculptInstance> pTarget, SSculptAlignOptions* psOptions)
{
	Ptr<CSculptTransform>	pTransform;
	SFloat32Vec3			sTo;
	SFloat32Vec3			sFrom;

	mpTool->Cancel(this);
	if (!CanAlignWith(pTarget))
	{
		return false;
	}
	CSculptTransform::FindAlignPoint(this, pTarget, psOptions->eTarget, &sTo);
	CSculptTransform::FindAlignPoint(this, mpSelection, mbPivotOnly ? SAP_Pivot : psOptions->eCurrent, mbPivotOnly, &sFrom);
	pTransform = MakeTransform();
	pTransform->Align(this, psOptions->abAxes, psOptions->eCurrent, &sTo, psOptions->bAsOne ? &sFrom : NULL);
	return KeepTransform(pTransform, "Align");
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Object Properties, posted as it shows a dialog.  Several objects
// are shown as the last selected is, with no name.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PropertiesCommand(void)
{
	Ptr<CSculptProperties>	pChosen;

	mpTool->Cancel(this);
	if (!HasSelection())
	{
		return;
	}
	pChosen = OLMalloc<CSculptProperties>(Lifetime(), mpSelection->GetLast());
	if (AskProperties(pChosen, mpSelection->NumObjects() == 1))
	{
		SetProperties(mpSelection, OLMalloc<CSculptProperties>(Lifetime(), mpSelection->GetLast()), pChosen);
	}
}


bool CSculptPage::AskProperties(Ptr<CSculptProperties> pProperties, bool bOne)
{
	return AskSculptDialog(OTMalloc<CSculptPropertiesDialog>(mpWindow, mpsLook, pProperties, bOne), pProperties);
}


//////////////////////////////////////////////////////////////////////////
//
// What pChosen has that isn't as pShown was is set for each of pObjects,
// and the rest left as each has it, but its parent, which isn't changed.
// Those hidden or frozen now aren't selected after.  One step; false if
// it's as they all were.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::SetProperties(Ptr<CSculptSelection> pObjects, Ptr<CSculptProperties> pShown, Ptr<CSculptProperties> pChosen)
{
	Ptr<CSculptProperties>		pBefore;
	Ptr<CSculptProperties>		pAfter;
	Ptr<CSculptPropertiesEdit>	pEdit;
	Ptr<CSculptSelection>		pGone;
	Ptr<CSculptStep>			pStep;
	size						i;

	pEdit = OLMalloc<CSculptPropertiesEdit>(Lifetime());
	pGone = OLMalloc<CSculptSelection>(Lifetime());
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pBefore = OLMalloc<CSculptProperties>(Lifetime(), pObjects->GetObjectAt(i));
		pAfter = OLMalloc<CSculptProperties>(Lifetime(), pObjects->GetObjectAt(i));
		if (!pChosen->mszName.Equals(pShown->mszName.Text()))
		{
			pAfter->mszName.Set(pChosen->mszName.Text());
		}
		pAfter->muiColour = (pChosen->muiColour != pShown->muiColour) ? pChosen->muiColour : pAfter->muiColour;
		pAfter->mbHidden = (pChosen->mbHidden != pShown->mbHidden) ? pChosen->mbHidden : pAfter->mbHidden;
		pAfter->mbFrozen = (pChosen->mbFrozen != pShown->mbFrozen) ? pChosen->mbFrozen : pAfter->mbFrozen;
		pAfter->mbCastShadows = (pChosen->mbCastShadows != pShown->mbCastShadows) ? pChosen->mbCastShadows : pAfter->mbCastShadows;
		pAfter->mbReceiveShadows = (pChosen->mbReceiveShadows != pShown->mbReceiveShadows) ? pChosen->mbReceiveShadows : pAfter->mbReceiveShadows;
		if (!pAfter->IsSame(pBefore))
		{
			pEdit->Add(pObjects->GetObjectAt(i), pAfter);
		}
		if (pAfter->mbHidden || pAfter->mbFrozen)
		{
			pGone->AddNew(pObjects->GetObjectAt(i));
		}
	}
	if (pEdit->mapObjects.NumElements() == 0)
	{
		return false;
	}
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Object Properties");
	AddDeselect(pStep, pGone);
	pStep->Add(pEdit);
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects clicked from now on are for ePick, until it's asked for again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::Pick(ESculptPick ePick)
{
	SetTool(IsPicking(ePick) ? Ptr<CSculptTool>() : Ptr<CSculptTool>(OLMalloc<CSculptPickTool>(Lifetime(), ePick)));
}


bool CSculptPage::IsPicking(ESculptPick ePick)
{
	CSculptPickTool*	pcTool;

	pcTool = dynamic_cast<CSculptPickTool*>(&mpTool);
	return (pcTool != NULL) && (pcTool->GetPick() == ePick);
}


//////////////////////////////////////////////////////////////////////////
//
// The object at the view's x, y is what the tool was after: a step, or why
// it can't be is said.  Nothing for no object there.  Something to scatter
// over once picked, it's back to selecting; and a frozen object can be that,
// as the ground may be frozen so as not to be moved by mistake.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::PickAt(ESculptPick ePick, int32 x, int32 y)
{
	Ptr<CSculptInstance>	pObject;
	const char*				szWhyNot;
	const char*				szTitle;
	bool					bOver;

	bOver = (ePick == SPK_Surface) || (ePick == SPK_Scatter);
	pObject = PickObject(x, y, !bOver);
	if (mpCurrent.IsNull() || pObject.IsNull())
	{
		return;
	}
	szTitle = "Scatter";
	switch (ePick)
	{
	case SPK_Operand:
		szTitle = "Compound";
		szWhyNot = FindCompound(mpCurrent).IsNull() ? NULL : AddOperand(FindCompound(mpCurrent), pObject);
		break;

	case SPK_Surrounding:
		szTitle = "Surroundings";
		szWhyNot = AddSurrounding(mpCurrent, pObject);
		break;

	case SPK_Copied:
		szWhyNot = AddCopied(mpCurrent, pObject);
		break;

	case SPK_Surface:
		szWhyNot = SetSurface(mpCurrent, pObject);
		break;

	default:
		szWhyNot = MakeScatter(pObject);
		break;
	}
	if (szWhyNot != NULL)
	{
		mpOperandForm->Refuse(szWhyNot, szTitle);
	}
	else if (bOver)
	{
		SetTool(NULL);
	}
}

