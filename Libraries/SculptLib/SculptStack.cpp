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
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshXForm.h"
#include "ProceduralLib/MeshGenerator.h"
#include "SculptMeshBase.h"
#include "SculptShapeNormals.h"
#include "SculptStack.h"


static Ptr<CMeshShapeEditor> MakeMeshing(ELifetime eLifetime) { return OLMalloc<CMeshShapeEditor>(eLifetime, Ptr<CShape>(), SCULPT_SMALLEST_CELL, SCULPT_LARGEST_CELL); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSculptMeshing::Init(void)
{
	fSmallest = SCULPT_SMALLEST_CELL;
	fLargest = SCULPT_LARGEST_CELL;
	fSplitAngle = MESH_SHAPE_SPLIT_ANGLE;
	fCentreTolerance = SCULPT_SMALLEST_CELL * 0.1f;
}


void SSculptMeshing::Read(CMeshShapeEditor* pcFrom)
{
	fSmallest = pcFrom->mfSmallest;
	fLargest = pcFrom->mfLargest;
	fSplitAngle = pcFrom->mfSplitAngle;
	fCentreTolerance = pcFrom->mfCentreTolerance;
}


void SSculptMeshing::Give(CMeshShapeEditor* pcTo)
{
	pcTo->mfSmallest = fSmallest;
	pcTo->mfLargest = fLargest;
	pcTo->mfSplitAngle = fSplitAngle;
	pcTo->mfCentreTolerance = fCentreTolerance;
}


bool SSculptMeshing::Same(SSculptMeshing* psOther)
{
	return (fSmallest == psOther->fSmallest) && (fLargest == psOther->fLargest) && (fSplitAngle == psOther->fSplitAngle) && (fCentreTolerance == psOther->fCentreTolerance);
}


//////////////////////////////////////////////////////////////////////////
//
// An editor of an empty mesh whose stack meshes a shape, gives the mesh
// the shape's normals (so it's smooth), unwraps it and bakes a texture
// onto it.  Apply says which shape and texture, and how.  The user's
// modifiers go between the normals and the unwrap.  The unwrap and bake
// are always shown, as the Modify tab has them, so that being given the
// editor doesn't change it.  Of eLifetime, with its mesh: a
// CSculptBuilder's are transient, as nothing saves them.  pcBase's own
// modifier is at the bottom if it has one (GiveBase).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshEditor> CSculptStack::MakeEditor(ELifetime eLifetime, CSculptBase* pcBase)
{
	Ptr<CMeshEditor>	pEditor;
	int					iModifiers;
	int					i;

	pEditor = OLMalloc<CMeshEditor>(eLifetime, OLMalloc<CMesh>(eLifetime));
	pEditor->mcModifiers.InsertModifier(0, MakeMeshing(eLifetime));
	pEditor->AddModifier<CSculptShapeNormals>(MakeMeshing(eLifetime));
	pEditor->AddModifier<CMeshUnwrap>(1.0f);
	pEditor->AddModifier<CMeshBake>(Ptr<CSolidTexture>());
	iModifiers = pEditor->mcModifiers.NumModifiers();
	for (i = iModifiers - SCULPT_BAKE_MODIFIERS; i < iModifiers; i++)
	{
		pEditor->mcModifiers.SetAlwaysShown(i, true);
	}
	GiveBase(&pEditor, pcBase);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The bottom of a stack MakeEditor made is as pcBase has it: its own
// modifier with its settings, or the one that meshes a shape.  One of the
// class it's to be is kept and given the settings, so a panel showing it
// still is.  How the shape is meshed stays as it was.  False if it was so
// already.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptStack::GiveBase(CMeshEditor* pcEditor, CSculptBase* pcBase)
{
	Ptr<CMeshModifier>	pSource;
	Ptr<CMeshModifier>	pOld;
	SSculptMeshing		sMeshing;
	bool				bChanged;
	int32				i;

	pSource = (pcBase == NULL) ? Ptr<CMeshModifier>() : pcBase->MakeSource(pcEditor->Lifetime());
	pOld = pcEditor->mcModifiers.GetModifier(0);
	if (pSource.IsNull())
	{
		if (GetShapeEditor(pcEditor).IsNotNull())
		{
			return false;
		}
		pSource = MakeMeshing(pcEditor->Lifetime());
	}
	else if (StringCompare(pSource->ClassName(), pOld->ClassName()) == 0)
	{
		bChanged = GiveSculptMeshSource(&pOld, &pSource);
		for (i = 0; i < pSource->NumParameters(); i++)
		{
			if (pOld->GetParameterValue(i) != pSource->GetParameterValue(i))
			{
				pOld->SetParameterValue(i, pSource->GetParameterValue(i));
				bChanged = true;
			}
		}
		if (bChanged)
		{
			pcEditor->mcModifiers.Touch();
		}
		return bChanged;
	}
	sMeshing.Read(&GetMeshing(pcEditor));
	pcEditor->mcModifiers.RemoveModifier(0);
	pcEditor->mcModifiers.InsertModifier(0, pSource);
	sMeshing.Give(&GetMeshing(pcEditor));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a stack MakeEditor made are the user's.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptStack::NumUserModifiers(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.NumModifiers() - SCULPT_SHAPE_MODIFIERS - SCULPT_BAKE_MODIFIERS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptStack::UserModifierIndex(int32 iModifier)
{
	return SCULPT_SHAPE_MODIFIERS + iModifier;
}


//////////////////////////////////////////////////////////////////////////
//
// A stack MakeEditor made: its bake is last and its unwrap before it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshBake> CSculptStack::GetBake(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.GetModifier(pcEditor->mcModifiers.NumModifiers() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshUnwrap> CSculptStack::GetUnwrap(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.GetModifier(pcEditor->mcModifiers.NumModifiers() - 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A stack MakeEditor made: the shape editor is first, unless the base's
// own modifier is.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshShapeEditor> CSculptStack::GetShapeEditor(CMeshEditor* pcEditor)
{
	return Ptr<CMeshShapeEditor>(dynamic_cast<CMeshShapeEditor*>(&pcEditor->mcModifiers.GetModifier(0)));
}


//////////////////////////////////////////////////////////////////////////
//
// The stack's second: the shape's normals.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptShapeNormals> CSculptStack::GetShapeNormals(CMeshEditor* pcEditor)
{
	return pcEditor->mcModifiers.GetModifier(1);
}


CMeshGenerator* CSculptStack::GetGenerator(CMeshEditor* pcEditor) { return dynamic_cast<CMeshGenerator*>(&pcEditor->mcModifiers.GetModifier(0)); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshShapeEditor> CSculptStack::GetMeshing(CMeshEditor* pcEditor)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;

	pShapeEditor = GetShapeEditor(pcEditor);
	return pShapeEditor.IsNotNull() ? pShapeEditor : GetShapeNormals(pcEditor)->mpMeshing;
}


//////////////////////////////////////////////////////////////////////////
//
// A base's own mesh isn't what's drawn, as the material displaces it: its
// shape is meshed, by the settings the base row shows after its own.  True
// if that's a change, for whoever shows the row.  The stack isn't touched.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptStack::SetDisplaced(CMeshEditor* pcEditor, bool bDisplaced)
{
	Ptr<CSculptShapeNormals>	pNormals;
	bool						bChanged;

	pNormals = GetShapeNormals(pcEditor);
	bChanged = (pNormals->mbDisplaced != bDisplaced);
	pNormals->mbDisplaced = bDisplaced;
	return bChanged;
}


bool CSculptStack::IsDisplaced(CMeshEditor* pcEditor) { return GetShapeNormals(pcEditor)->mbDisplaced; }


//////////////////////////////////////////////////////////////////////////
//
// The shape is meshed as MakeEditor meshes it, as before the meshing
// could be changed.  The stack isn't touched.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStack::DefaultMeshing(CMeshEditor* pcEditor)
{
	SSculptMeshing	sMeshing;

	sMeshing.Init();
	sMeshing.Give(&GetMeshing(pcEditor));
}


//////////////////////////////////////////////////////////////////////////
//
// pcEditor's stack meshes the shape as DefaultMeshing has it.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptStack::IsDefaultMeshing(CMeshEditor* pcEditor)
{
	SSculptMeshing	sMeshing;
	SSculptMeshing	sDefault;

	sMeshing.Read(&GetMeshing(pcEditor));
	sDefault.Init();
	return sMeshing.Same(&sDefault);
}


//////////////////////////////////////////////////////////////////////////
//
// The stack's index past the last modifier shown: "Show end result" off
// passes over those above the selected one.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptStack::GetShownTop(CMeshEditor* pcEditor)
{
	int32	iShown;

	iShown = pcEditor->mcModifiers.GetShown();
	return (iShown == MESH_MODIFIER_STACK_ALL) ? pcEditor->mcModifiers.NumModifiers() : iShown;
}


//The stack's iIndex'th does something to what's made of those under iBelow.
static bool IsModifierUsed(CMeshEditor* pcEditor, int32 iIndex, int32 iBelow) { return (iIndex < iBelow) && pcEditor->mcModifiers.IsEnabled(iIndex); }


//////////////////////////////////////////////////////////////////////////
//
// Copies of the user's modifiers that are on and under the stack's
// iBelow'th, added to papDest.  One the Modifier list hasn't, which only
// code could have added, isn't.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStack::CopyModifiers(ELifetime eLifetime, CMeshEditor* pcEditor, int32 iBelow, CArray<CMeshModifier>* papDest)
{
	Ptr<CMeshModifier>	pCopy;
	int32				i;
	int32				iIndex;
	int32				iNumModifiers;

	iNumModifiers = NumUserModifiers(pcEditor);
	for (i = 0; i < iNumModifiers; i++)
	{
		iIndex = UserModifierIndex(i);
		if (IsModifierUsed(pcEditor, iIndex, iBelow))
		{
			pCopy = CopyListedMeshModifier(eLifetime, &pcEditor->mcModifiers.GetModifier(iIndex));
			if (pCopy.IsNotNull())
			{
				papDest->Add(pCopy);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// psXForm moved as pcModifier moves a mesh, if it's an XForm.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStack::AddXForm(CMeshModifier* pcModifier, SFloat4x4* psXForm)
{
	CMeshXForm*	pcXForm;
	SFloat4x4	sMatrix;
	SFloat4x4	sSoFar;

	pcXForm = dynamic_cast<CMeshXForm*>(pcModifier);
	if (pcXForm != NULL)
	{
		pcXForm->GetMatrix(&sMatrix);
		sSoFar = *psXForm;
		Float4x4Multiply(psXForm, &sSoFar, &sMatrix);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the XForms among papModifiers put what's under them all.
//
//////////////////////////////////////////////////////////////////////////
void CSculptStack::GetXForms(CArray<CMeshModifier>* papModifiers, SFloat4x4* psDest)
{
	size	i;

	psDest->Identity();
	for (i = 0; i < papModifiers->NumElements(); i++)
	{
		AddXForm(&papModifiers->Get(i), psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same of the user's modifiers in a stack, those a job made of it has
// (CSculptJob::CopyModifiers).
//
//////////////////////////////////////////////////////////////////////////
void CSculptStack::GetXForms(CMeshEditor* pcEditor, SFloat4x4* psDest)
{
	int32	iTop;
	int32	iIndex;
	int32	i;

	psDest->Identity();
	iTop = GetShownTop(pcEditor);
	for (i = 0; i < NumUserModifiers(pcEditor); i++)
	{
		iIndex = UserModifierIndex(i);
		if (IsModifierUsed(pcEditor, iIndex, iTop))
		{
			AddXForm(&pcEditor->mcModifiers.GetModifier(iIndex), psDest);
		}
	}
}
