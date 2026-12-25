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
#include "ProceduralLib/SolidMaterials.h"
#include "WindowLib/MessageDialog.h"
#include "SculptPage.h"
#include "SculptStartingMaterials.h"


//CSculptPage's functions for the scene's materials, and the one the node editor shows.


#define SCULPT_NO_INSIDE_NOTE	"This has no inside: add\na Displace modifier."  //In a node, which is narrow.
#define SCULPT_SCATTER_NOTE		"A scatter has no mesh for the Displacement to move."
#define SCULPT_SLOTS_NOTE		"Not one of several: add\na Displace modifier."
#define SCULPT_MESH_NOTE		"This is a plain mesh: add\na Displace modifier."


//////////////////////////////////////////////////////////////////////////
//
// pMaterial, one of the scene's or NULL for none, is in the node editor, and
// is the list's row.  The editor is only given its graph if it's another, as
// it frames what it's given.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowMaterial(Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptGraph>	pGraph;

	mpMaterial = pMaterial;
	if (pMaterial.IsNotNull())
	{
		pGraph = pMaterial->mpGraph;
		mpNodes->ShowImageSize(pMaterial->mfTexelsPerUnit, pMaterial->miLargestImage);
		mpNodes->ShowTwoSided(pMaterial->mbTwoSided);
	}
	mpMaterialForm->ShowName(pMaterial);
	if (mpNodes->GetGraph() != pGraph)
	{
		mpMaterialForm->CloseAll();
		mpNodes->SetGraph(pGraph);
	}
	ShowDisplaced();
	KeepGraph();
	mpMaterialList->Changed(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node says so if its Displacement doesn't move the current
// object, whose material is shown, as it has no inside to have a distance
// shape (a plane), or is a plain mesh.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowDisplaced(void)
{
	const char*			szNote;
	Ptr<CSculptBase>	pBase;

	szNote = "";
	if (mpCurrent.IsNotNull() && mpMaterial.IsNotNull() && (mpMaterial == GetCurrentMaterial()))
	{
		pBase = mpCurrent->mpObject->mpBase;
		if (!pBase->CanBeDisplaced())
		{
			szNote = pBase->GetMesh().IsNotNull() ? SCULPT_MESH_NOTE : ((pBase->NumSlots() > 1) ? SCULPT_SLOTS_NOTE : (pBase->MakesCopies() ? SCULPT_SCATTER_NOTE : SCULPT_NO_INSIDE_NOTE));
		}
	}
	mpNodes->ShowNote(szNote);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial is chosen in the list, so it's what the node editor shows
// until an object is selected; NULL for none, and it's the current
// object's again.  Not a step, as in Max.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ChooseMaterial(Ptr<CSculptMaterial> pMaterial)
{
	mbMaterialChosen = pMaterial.IsNotNull();
	ShowMaterial(mbMaterialChosen ? pMaterial : GetCurrentMaterial());
}


//The current object's, unless one is chosen in the list.
void CSculptPage::ShowCurrentMaterial(void)
{
	if (!mbMaterialChosen)
	{
		ShowMaterial(GetCurrentMaterial());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's iSlot'th material is what the node editor shows,
// and that slot what a material is assigned to, of every selected object
// that has it.  Kept when another object is selected.  Not a step.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ChooseSlot(int32 iSlot)
{
	miSlot = iSlot;
	mbMaterialChosen = false;
	ShowCurrentMaterial();
	ShowSlots();
}


int32 CSculptPage::GetSlotOf(Ptr<CSculptObject> pObject) { return (miSlot < pObject->NumSlots()) ? miSlot : 0; }
int32 CSculptPage::GetCurrentSlot(void) { return mpCurrent.IsNull() ? 0 : GetSlotOf(mpCurrent->mpObject); }


//////////////////////////////////////////////////////////////////////////
//
// The current object's slots are listed in the Modify tab and the Material
// tab, if it has several.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowSlots(void)
{
	mpModify->ShowSlots();
	mpMaterialForm->ShowSlots(mpCurrent, GetCurrentSlot());
}


//////////////////////////////////////////////////////////////////////////
//
// The history has a copy of the shown material's graph, for the next
// edit's before, if it hasn't one yet.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeepGraph(void)
{
	if (mpMaterial.IsNotNull() && mpMaterial->mpGraph.IsNotNull() && mpHistory->GetKept(mpMaterial).IsNull())
	{
		mpHistory->SetKept(mpMaterial, mpMaterial->mpGraph->Copy(Lifetime()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial's graph: the node editor's for the material it shows, which
// the material is given at each edit.  NULL for no material.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptGraph> CSculptPage::GetGraph(Ptr<CSculptMaterial> pMaterial)
{
	if (pMaterial.IsNull())
	{
		return NULL;
	}
	if (pMaterial == mpMaterial)
	{
		return mpNodes->GetGraph();
	}
	return pMaterial->mpGraph;
}


//////////////////////////////////////////////////////////////////////////
//
// The current object's material is the one pSurface is the top of: its
// graph is in the node editor and it's baked onto what's made; an object
// with no material has a new one, of the scene's.  Not a step: the
// history starts again, and there's unsaved work.  Nothing with no
// current object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetMaterial(Ptr<CSolidTexture> pSurface, float32 fDisplacement)
{
	Ptr<CSculptGraph>		pGraph;
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptObject>		pObject;
	int32					iSlot;

	pObject = GetCurrentObject();
	if (pObject.IsNull())
	{
		return;
	}
	iSlot = GetSlotOf(pObject);
	pGraph = OPMalloc<CSculptGraph>(pSurface);
	pGraph->GetOutput()->mfDisplacement = fDisplacement;
	if (pObject->GetMaterial(iSlot).IsNull())
	{
		pObject->SetMaterial(iSlot, AddMaterial(NULL, pGraph));
		mpBuilder->MaterialGiven(pObject);
	}
	pMaterial = pObject->GetMaterial(iSlot);
	pMaterial->mpGraph = pGraph;
	mbMaterialChosen = false;
	ShowMaterial(pMaterial);
	mpHistory->Clear(true);
	mpHistory->SetKept(pMaterial, pGraph->Copy(Lifetime()));
	MaterialChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The material as it would be after years outside (MakeSolidWeathered):
// dirt in the hollows and wear along the edges of whatever it's on, and
// moss on what faces up, round the material there is.  A change to undo.
// Nothing with no material.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::WeatherMaterial(void)
{
	if (mpNodes->GetGraph().IsNotNull())
	{
		mpNodes->ChangeGraph(OPMalloc<CSculptGraph>(MakeSolidWeathered(LT_Persistent, mpNodes->GetGraph()->GetSurface(), Ptr<CShape>(), SCULPT_MATERIAL_SEED)), "Weather");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The graph's surface, which may be another texture now, is baked again
// onto every CSculptObject of its material.  A setting's step is timed
// from now, once shown (CSculptHistory::SettingHandled).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::MaterialChanged(void)
{
	RebakeMaterial(mpMaterial);
	mpHistory->SettingHandled();
}


//The current object's, in the slot that's chosen; NULL if there's none.
Ptr<CSculptMaterial> CSculptPage::GetCurrentMaterial(void)
{
	Ptr<CSculptObject>	pObject;

	pObject = GetCurrentObject();
	return pObject.IsNull() ? Ptr<CSculptMaterial>() : pObject->GetMaterial(GetSlotOf(pObject));
}


Ptr<CSculptMaterial> CSculptPage::GetMaterial(void) const { return mpMaterial; }


//////////////////////////////////////////////////////////////////////////
//
// The density of every material there is, and of those made from now on.
// Not a step: a test's, to be quick.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::SetTexelsPerUnit(float32 fTexelsPerUnit)
{
	size	i;

	mfTexelsPerUnit = fTexelsPerUnit;
	for (i = 0; i < mpScene->NumMaterials(); i++)
	{
		mpScene->GetMaterialAt(i)->mfTexelsPerUnit = fTexelsPerUnit;
	}
	mpNodes->ShowImageSize(fTexelsPerUnit, mpNodes->GetLargestImage());
}


//////////////////////////////////////////////////////////////////////////
//
// A material whose graph is pGraph, persistent, for the scene to have.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::MakeMaterial(const char* szName, Ptr<CSculptGraph> pGraph)
{
	Ptr<CSculptMaterial>	pMaterial;

	pMaterial = OPMalloc<CSculptMaterial>(szName, pGraph);
	pMaterial->mfTexelsPerUnit = mfTexelsPerUnit;
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// A material of the scene, the last, named szName (NULL for Material01
// and on), whose graph is pGraph, persistent.  A step, called szStep.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::AddMaterial(const char* szName, Ptr<CSculptGraph> pGraph, const char* szStep)
{
	Ptr<CSculptMaterial>	pMaterial;
	CChars					szNew;

	if (szName == NULL)
	{
		mpScene->NewName("Material", true, &szNew);
		pMaterial = MakeMaterial(szNew.Text(), pGraph);
		szNew.Kill();
	}
	else
	{
		pMaterial = MakeMaterial(szName, pGraph);
	}
	DoEdit(szStep, OLMalloc<CSculptMaterialListEdit>(Lifetime(), pMaterial, mpScene->NumMaterials(), true));
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// The starting material uiStarting (SculptStartingMaterials.h) added to
// the scene, named for it (Marble01), and chosen.  No object has it yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::NewMaterial(size uiStarting)
{
	Ptr<CSculptMaterial>	pMaterial;
	CChars					szName;

	mpScene->NewName(GetStartingMaterialName(uiStarting), true, &szName);
	pMaterial = AddMaterial(szName.Text(), OPMalloc<CSculptGraph>(MakeStartingMaterial(LT_Persistent, uiStarting, SCULPT_MATERIAL_SEED)));
	szName.Kill();
	ChooseMaterial(pMaterial);
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of pMaterial, with the next name like its, chosen.  No object
// has it yet.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptPage::CopyMaterial(Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptMaterial>	pCopy;
	CChars					szName;

	mpScene->NewNameLike(pMaterial->mszName.Text(), true, &szName);
	pCopy = AddMaterial(szName.Text(), pMaterial->mpGraph->Copy(pMaterial->Lifetime()), "Copy Material");
	szName.Kill();
	OTMalloc<CSculptMaterialProperties>(pMaterial)->GiveImage(pCopy);
	ChooseMaterial(pCopy);
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting's step, as an object's name typed is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::RenameMaterial(Ptr<CSculptMaterial> pMaterial, const char* szName)
{
	Ptr<CSculptMaterialProperties>	pAfter;

	if (pMaterial->mszName.Equals(szName))
	{
		return;
	}
	pAfter = OLMalloc<CSculptMaterialProperties>(Lifetime(), pMaterial);
	pAfter->mszName.Set(szName);
	DoEdit("Rename", OLMalloc<CSculptMaterialEdit>(Lifetime(), pMaterial, pAfter), true);
}


//////////////////////////////////////////////////////////////////////////
//
// pMaterial taken out of the scene, the objects that have it left with
// none, in their colours: one step.  False if it isn't in the scene.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::DeleteMaterial(Ptr<CSculptMaterial> pMaterial)
{
	CHashMapSculptUses	cDone;
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptStep>	pStep;
	size				uiIndex;
	size				i;
	size				j;

	uiIndex = mpScene->FindMaterial(pMaterial);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	mpTool->Cancel(this);
	pStep = OLMalloc<CSculptStep>(Lifetime(), "Delete Material");
	cDone.Init();
	for (i = 0; i < mpScene->NumObjects(); i++)
	{
		pObject = mpScene->GetObjectAt(i)->mpObject;
		if (pObject->HasMaterial(&pMaterial) && !cDone.HasKey(&pObject))
		{
			*cDone.Put(&pObject) = 1;
			for (j = 0; j < pObject->mpMaterials->NumElements(); j++)
			{
				if (pObject->GetMaterial((int32)j) == pMaterial)
				{
					pStep->Add(OLMalloc<CSculptAssignEdit>(Lifetime(), pObject, (int32)j, Ptr<CSculptMaterial>()));
				}
			}
		}
	}
	cDone.Kill();
	pStep->Add(OLMalloc<CSculptMaterialListEdit>(Lifetime(), pMaterial, uiIndex, false));
	Do(pStep);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of pObjects has pMaterial, or none for NULL, in the page's slot
// (GetSlotOf): one step.  Instances
// share a material, so if only some of an object's are in pObjects it's
// asked whether those are to be of a copy, instances of each other
// still, or all of them have it.  Operands have none.  False if that's
// cancelled, or they all have it already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::AssignMaterial(Ptr<CSculptMaterial> pMaterial, Ptr<CSculptSelection> pObjects)
{
	CArray<CSculptObject>	apWithout;  //What pObjects are of, each once, that hasn't pMaterial,
	CArray<CSculptObject>	apGiven;  //and what's given it: the same, or a copy.
	CHashMapSculptUses		cSeen;
	Ptr<CSculptObjectsEdit>	pCopies;
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptStep>		pStep;
	bool					bAssigned;
	size					i;

	apWithout.Init();
	apGiven.Init();
	cSeen.Init();
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		pObject = pObjects->GetObjectAt(i)->mpObject;
		if ((pObject->GetMaterial(GetSlotOf(pObject)) != pMaterial) && !cSeen.HasKey(&pObject) && !CSculptCompoundBase::IsOperand(&pObjects->GetObjectAt(i)))
		{
			*cSeen.Put(&pObject) = 1;
			apWithout.Add(pObject);
		}
	}
	pCopies = OLMalloc<CSculptObjectsEdit>(Lifetime());
	bAssigned = (apWithout.NumElements() > 0) &&
				ChooseInstances(pObjects, &apWithout, &apGiven, pCopies, "Materials", "What's selected has instances that aren't, which share its material.");
	if (bAssigned)
	{
		mpTool->Cancel(this);
		pStep = OLMalloc<CSculptStep>(Lifetime(), pMaterial.IsNull() ? "Take Material Off" : "Assign Material");
		if (pCopies->mapInstances.NumElements() > 0)
		{
			pStep->Add(pCopies);
		}
		for (i = 0; i < apGiven.NumElements(); i++)
		{
			pStep->Add(OLMalloc<CSculptAssignEdit>(Lifetime(), apGiven.Get(i), GetSlotOf(apGiven.Get(i)), pMaterial));
		}
		Do(pStep);
	}
	cSeen.Kill();
	apGiven.Kill();
	apWithout.Kill();
	return bAssigned;
}


//////////////////////////////////////////////////////////////////////////
//
// What a command that changes papObjects, each once, that some of
// pObjects are of, is to change, put in papGiven in their order: each
// itself, or, if some of its instances aren't in pObjects and the user
// says so, a copy, which pCopies gives those that are.  False if the user
// cancels.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPage::ChooseInstances(Ptr<CSculptSelection> pObjects, CArray<CSculptObject>* papObjects, CArray<CSculptObject>* papGiven, Ptr<CSculptObjectsEdit> pCopies, const char* szTitle, const char* szMessage)
{
	CHashMapSculptUses	cLeft;  //How many instances each has that aren't in pObjects,
	CHashMapSculptUses	cCopied;  //and where in papGiven the copies of those copied are.
	Ptr<CSculptObject>	pObject;
	int32*				piUses;
	ESculptAssign		eAssign;
	size				i;

	cLeft.Init();
	cCopied.Init();
	CountUses(&cLeft);
	for (i = 0; i < pObjects->NumObjects(); i++)
	{
		piUses = cLeft.Get(&pObjects->GetObjectAt(i)->mpObject);
		if (piUses != NULL)
		{
			(*piUses)--;
		}
	}
	eAssign = SAS_All;
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		if (*cLeft.Get(&papObjects->Get(i)) > 0)
		{
			eAssign = AskInstances(szTitle, szMessage);
			break;
		}
	}
	if (eAssign != SAS_Cancel)
	{
		for (i = 0; i < papObjects->NumElements(); i++)
		{
			pObject = papObjects->Get(i);
			if ((eAssign == SAS_Copy) && (*cLeft.Get(&pObject) > 0))
			{
				*cCopied.Put(&pObject) = (int32)i;
				pObject = pObject->Copy();
			}
			papGiven->Add(pObject);
		}
		for (i = 0; i < pObjects->NumObjects(); i++)
		{
			piUses = cCopied.Get(&pObjects->GetObjectAt(i)->mpObject);
			if (piUses != NULL)
			{
				pCopies->Add(pObjects->GetObjectAt(i), papGiven->Get((size)*piUses));
			}
		}
	}
	cCopied.Kill();
	cLeft.Kill();
	return eAssign != SAS_Cancel;
}


//////////////////////////////////////////////////////////////////////////
//
// Shown from a tick: the commands that ask it are posted.
//
//////////////////////////////////////////////////////////////////////////
ESculptAssign CSculptPage::AskInstances(const char* szTitle, const char* szMessage)
{
	Ptr<CMessageDialog>	pMessage;

	pMessage = OTMalloc<CMessageDialog>(mpWindow, mpsLook, szTitle, szMessage);
	pMessage->GetDialog()->SetOKCaption("Make a Copy");
	pMessage->GetDialog()->AddExtraButton("All Instances");
	if (pMessage->Show())
	{
		return SAS_Copy;
	}
	return (StringCompare(pMessage->GetClicked(), "All Instances") == 0) ? SAS_All : SAS_Cancel;
}


void CSculptPage::CopyMaterialCommand(void) { CopyMaterial(mpMaterial); }
void CSculptPage::DeleteMaterialCommand(void) { DeleteMaterial(mpMaterial); }
void CSculptPage::AssignMaterialCommand(void) { AssignMaterial(mpMaterial, mpSelection); }
void CSculptPage::TakeMaterialOffCommand(void) { AssignMaterial(Ptr<CSculptMaterial>(), mpSelection); }
bool CSculptPage::HasMaterial(void) { return mpMaterial.IsNotNull(); }


bool CSculptPage::CanAssignMaterial(void)
{
	size	i;

	for (i = 0; HasMaterial() && (i < mpSelection->NumObjects()); i++)
	{
		if (!CSculptCompoundBase::IsOperand(&mpSelection->GetObjectAt(i)))
		{
			return true;
		}
	}
	return false;
}


bool CSculptPage::CanTakeMaterialOff(void)
{
	Ptr<CSculptObject>	pObject;
	size				i;

	for (i = 0; i < mpSelection->NumObjects(); i++)
	{
		pObject = mpSelection->GetObjectAt(i)->mpObject;
		if (pObject->GetMaterial(GetSlotOf(pObject)).IsNotNull())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The node editor edited the shown material's graph: a step
// named as the edit, a setting's if it was one, of the graph as the
// history had it before and a copy of it now, which is the next edit's
// before.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::NodesEdited(void)
{
	Ptr<CSculptGraph>	pBefore;
	Ptr<CSculptGraph>	pAfter;
	Ptr<CSculptStep>	pStep;

	mpMaterial->mpGraph = mpNodes->GetGraph();
	pBefore = mpHistory->GetKept(mpMaterial);
	pAfter = mpNodes->GetGraph()->Copy(Lifetime());
	mpHistory->SetKept(mpMaterial, pAfter);
	pStep = OLMalloc<CSculptStep>(Lifetime(), mpNodes->GetEditName(), mpNodes->IsSettingEdit());
	pStep->Add(OLMalloc<CSculptGraphEdit>(Lifetime(), mpMaterial, pBefore, pAfter));
	mpHistory->Add(pStep);
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node's Texels per Unit or Largest Image was set: the
// material's, a setting's step.  Or its 2-Sided was ticked, a step each
// time.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::OutputSet(void)
{
	Ptr<CSculptMaterialProperties>	pAfter;
	const char*						szName;
	bool							bTicked;

	pAfter = OLMalloc<CSculptMaterialProperties>(Lifetime(), mpMaterial);
	pAfter->mbTwoSided = mpNodes->IsTwoSided();
	pAfter->mfTexelsPerUnit = mpNodes->GetTexelsPerUnit();
	pAfter->miLargestImage = mpNodes->GetLargestImage();
	if (pAfter->IsImageAs(mpMaterial))
	{
		return;
	}
	bTicked = (pAfter->mbTwoSided != mpMaterial->mbTwoSided);
	szName = bTicked ? "2-Sided" : ((pAfter->miLargestImage != mpMaterial->miLargestImage) ? "Largest Image" : "Texels per Unit");
	DoEdit(szName, OLMalloc<CSculptMaterialEdit>(Lifetime(), mpMaterial, pAfter), !bTicked);
}

