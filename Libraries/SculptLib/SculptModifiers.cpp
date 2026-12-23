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
#include "BaseLib/PointerFunctions.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshModifierStack.h"
#include "SculptJob.h"
#include "SculptModifiers.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::Init(void)
{
	PreInit();
	InitArrays();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The base row's parameters and the user's modifiers in pcEditor's
// stack, bottom up.
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::Init(CMeshEditor* pcEditor)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				j;
	int32				iNumModifiers;
	int32				iNumParameters;

	PreInit();
	InitArrays();

	for (i = 0; i < NumStackBaseParameters(pcEditor); i++)
	{
		mafBaseParameters.Add(GetStackBaseParameter(pcEditor, i));
	}

	iNumModifiers = CSculptJob::NumUserModifiers(pcEditor);
	for (i = 0; i < iNumModifiers; i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(CSculptJob::UserModifierIndex(i));
		iNumParameters = pModifier->NumParameters();

		maszClasses.Add(pModifier->ClassName());
		maiFlags.Add(StackFlags(pcEditor, i));
		maiNumParameters.Add(iNumParameters);
		for (j = 0; j < iNumParameters; j++)
		{
			mafParameters.Add(pModifier->GetParameterValue(j));
		}
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::InitArrays(void)
{
	maszClasses.Init();
	maiFlags.Init();
	maiNumParameters.Init();
	mafParameters.Init();
	mafBaseParameters.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// All of it is saved by its own Save.
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::Class(void)
{
	U_Unknown(CArrayChars, maszClasses);
	U_Unknown(CArrayInt, maiFlags);
	U_Unknown(CArrayInt, maiNumParameters);
	U_Unknown(CArrayFloat64, mafParameters);
	U_Unknown(CArrayFloat64, mafBaseParameters);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::Free(void)
{
	maszClasses.Kill();
	maiFlags.Kill();
	maiNumParameters.Kill();
	mafParameters.Kill();
	mafBaseParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many modifiers, then each one's class, flags, and its parameters'
// count and values; then (version 1) how many base parameters and their
// values.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::Save(CObjectWriter* pcFile)
{
	CChars	szClass;
	int32	i;
	int32	j;
	int32	iFirst;
	int32	iNumParameters;
	bool	bResult;

	ReturnOnFalse(pcFile->WriteInt32(NumModifiers()));
	for (i = 0; i < NumModifiers(); i++)
	{
		szClass.Init(GetModifierClass(i));
		bResult = szClass.WriteString(pcFile);
		szClass.Kill();
		ReturnOnFalse(bResult);

		iNumParameters = maiNumParameters.GetValue(i);
		ReturnOnFalse(pcFile->WriteInt32((int32)maiFlags.GetValue(i)));
		ReturnOnFalse(pcFile->WriteInt32(iNumParameters));
		iFirst = FirstParameter(i);
		for (j = 0; j < iNumParameters; j++)
		{
			ReturnOnFalse(pcFile->WriteFloat(mafParameters.GetValue(iFirst + j)));
		}
	}

	ReturnOnFalse(pcFile->WriteInt32((int32)mafBaseParameters.NumElements()));
	for (i = 0; i < (int32)mafBaseParameters.NumElements(); i++)
	{
		ReturnOnFalse(pcFile->WriteFloat(mafBaseParameters.GetValue(i)));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// 1: the base row's parameters follow the user's modifiers.
//
//////////////////////////////////////////////////////////////////////////
uint32 CSculptModifiers::SaveVersion(void) const
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// What Save wrote.  An object read isn't Init'd, so the arrays are made
// here.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::Load(CObjectReader* pcFile)
{
	CChars	szClass;
	int32	i;
	int32	j;
	int32	iNumModifiers;
	int32	iFlags;
	int32	iNumParameters;
	float64	fValue;

	InitArrays();
	ReturnOnFalse(pcFile->ReadInt32(&iNumModifiers));
	for (i = 0; i < iNumModifiers; i++)
	{
		ReturnOnFalse(szClass.ReadString(pcFile));
		maszClasses.Add(szClass.Text());
		szClass.Kill();

		ReturnOnFalse(pcFile->ReadInt32(&iFlags));
		ReturnOnFalse(pcFile->ReadInt32(&iNumParameters));
		if (iNumParameters < 0)
		{
			return false;
		}
		maiFlags.Add(iFlags);
		maiNumParameters.Add(iNumParameters);
		for (j = 0; j < iNumParameters; j++)
		{
			ReturnOnFalse(pcFile->ReadFloat(&fValue));
			mafParameters.Add(fValue);
		}
	}

	ReturnOnFalse(pcFile->ReadInt32(&iNumParameters));
	if (iNumParameters < 0)
	{
		return false;
	}
	for (j = 0; j < iNumParameters; j++)
	{
		ReturnOnFalse(pcFile->ReadFloat(&fValue));
		mafBaseParameters.Add(fValue);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptModifiers::NumModifiers(void)
{
	return (int32)maszClasses.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSculptModifiers::GetModifierClass(int32 iModifier)
{
	return maszClasses.Get(iModifier)->Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CSculptModifiers::GetParameter(int32 iModifier, int32 iParameter)
{
	return mafParameters.GetValue(FirstParameter(iModifier) + iParameter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptModifiers::NumBaseParameters(void)
{
	return (int32)mafBaseParameters.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CSculptModifiers::GetBaseParameter(int32 iParameter)
{
	return mafBaseParameters.GetValue(iParameter);
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters of the modifiers at the bottom of pcEditor's stack (one
// MakeEditor made), numbered on from one modifier's to the next, as the
// Modify tab's base row shows them.  None if the base's own modifier is
// there, whose settings are the base's (CSculptPrimitiveBase).
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptModifiers::NumStackBaseParameters(CMeshEditor* pcEditor)
{
	int32	i;
	int32	iNumParameters;

	if (CSculptJob::GetShapeEditor(pcEditor).IsNull())
	{
		return 0;
	}
	iNumParameters = 0;
	for (i = 0; i < SCULPT_SHAPE_MODIFIERS; i++)
	{
		iNumParameters += pcEditor->mcModifiers.GetModifier(i)->NumParameters();
	}
	return iNumParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CSculptModifiers::GetStackBaseParameter(CMeshEditor* pcEditor, int32 iParameter)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;

	for (i = 0; i < SCULPT_SHAPE_MODIFIERS; i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(i);
		if (iParameter < pModifier->NumParameters())
		{
			return pModifier->GetParameterValue(iParameter);
		}
		iParameter -= pModifier->NumParameters();
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::SetStackBaseParameter(CMeshEditor* pcEditor, int32 iParameter, float64 fValue)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;

	for (i = 0; i < SCULPT_SHAPE_MODIFIERS; i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(i);
		if (iParameter < pModifier->NumParameters())
		{
			pModifier->SetParameterValue(iParameter, fValue);
			return;
		}
		iParameter -= pModifier->NumParameters();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the iModifier'th's parameters start in mafParameters.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptModifiers::FirstParameter(int32 iModifier)
{
	int32	i;
	int32	iFirst;

	iFirst = 0;
	for (i = 0; i < iModifier; i++)
	{
		iFirst += maiNumParameters.GetValue(i);
	}
	return iFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// The flags pcEditor's stack has for the user's iModifier'th.
//
//////////////////////////////////////////////////////////////////////////
int CSculptModifiers::StackFlags(CMeshEditor* pcEditor, int32 iModifier)
{
	int32	iIndex;
	int		iFlags;

	iIndex = CSculptJob::UserModifierIndex(iModifier);
	iFlags = pcEditor->mcModifiers.IsEnabled(iIndex) ? MESH_MODIFIER_ENABLED : 0;
	iFlags |= pcEditor->mcModifiers.IsAlwaysShown(iIndex) ? MESH_MODIFIER_ALWAYS_SHOWN : 0;
	return iFlags;
}


//////////////////////////////////////////////////////////////////////////
//
// The index in SupportLib's Modifier list of the iModifier'th's class,
// -1 if it isn't listed.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptModifiers::ListedIndex(int32 iModifier)
{
	int32	iListed;

	for (iListed = 0; iListed < NumListedMeshModifiers(); iListed++)
	{
		if (StringCompare(GetListedMeshModifier(iListed)->szClassName, GetModifierClass(iModifier)) == 0)
		{
			return iListed;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// pcEditor's modifiers at the bottom are given the base row's
// parameters, or MakeEditor's if these have none.  Its own modifiers
// between Sculpt's are taken away and new ones of these classes, with
// these parameters and flags, put there.  The stack's "Show end result"
// count is left as it was: whoever shows it sets it again
// (CModifierStackPanel::StacksChanged).
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::Give(CMeshEditor* pcEditor)
{
	CMeshModifierStack*	pcStack;
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				j;
	int32				iListed;
	int32				iIndex;
	int					iFlags;
	int32				iNumParameters;

	if (NumBaseParameters() == 0)
	{
		CSculptJob::DefaultMeshing(pcEditor);
	}
	for (i = 0; (i < NumBaseParameters()) && (i < NumStackBaseParameters(pcEditor)); i++)
	{
		SetStackBaseParameter(pcEditor, i, GetBaseParameter(i));
	}

	pcStack = &pcEditor->mcModifiers;
	while (CSculptJob::NumUserModifiers(pcEditor) > 0)
	{
		pcStack->RemoveModifier(CSculptJob::UserModifierIndex(0));
	}

	iIndex = CSculptJob::UserModifierIndex(0);
	for (i = 0; i < NumModifiers(); i++)
	{
		iListed = ListedIndex(i);
		if (iListed < 0)
		{
			continue;
		}

		pModifier = MakeListedMeshModifier(pcEditor->Lifetime(), iListed, 1);  //One of pcEditor's stack.
		iNumParameters = maiNumParameters.GetValue(i);
		for (j = 0; (j < iNumParameters) && (j < pModifier->NumParameters()); j++)
		{
			pModifier->SetParameterValue(j, GetParameter(i, j));
		}
		iFlags = maiFlags.GetValue(i);
		pcStack->InsertModifier(iIndex, pModifier);
		pcStack->SetEnabled(iIndex, (iFlags & MESH_MODIFIER_ENABLED) != 0);
		pcStack->SetAlwaysShown(iIndex, (iFlags & MESH_MODIFIER_ALWAYS_SHOWN) != 0);
		iIndex++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcEditor's stack is these: the base row's parameters, and its own
// modifiers' classes, flags and parameters.  If not, *pbSameKinds says
// whether only parameters differ.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::Same(CMeshEditor* pcEditor, bool* pbSameKinds)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				j;
	bool				bSameValues;

	SafeAssign(pbSameKinds, false);
	if (CSculptJob::NumUserModifiers(pcEditor) != NumModifiers())
	{
		return false;
	}

	bSameValues = SameBase(pcEditor);
	for (i = 0; i < NumModifiers(); i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(CSculptJob::UserModifierIndex(i));
		if ((StringCompare(pModifier->ClassName(), GetModifierClass(i)) != 0) || (StackFlags(pcEditor, i) != maiFlags.GetValue(i)) || (pModifier->NumParameters() != maiNumParameters.GetValue(i)))
		{
			return false;
		}
		for (j = 0; j < pModifier->NumParameters(); j++)
		{
			if (!SameValue(GetParameter(i, j), pModifier->GetParameterValue(j)))
			{
				bSameValues = false;
			}
		}
	}
	SafeAssign(pbSameKinds, true);
	return bSameValues;
}


//////////////////////////////////////////////////////////////////////////
//
// pcEditor's base row has these parameters.  None (an older file's) is
// MakeEditor's, as Give gives.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::SameBase(CMeshEditor* pcEditor)
{
	int32	i;

	if (NumBaseParameters() == 0)
	{
		return CSculptJob::IsDefaultMeshing(pcEditor);
	}
	if (NumBaseParameters() != NumStackBaseParameters(pcEditor))
	{
		return false;
	}
	for (i = 0; i < NumBaseParameters(); i++)
	{
		if (!SameValue(GetBaseParameter(i), GetStackBaseParameter(pcEditor, i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Within SCULPT_MODIFIERS_SAME of the larger.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::SameValue(float64 fMine, float64 fTheirs)
{
	return fabs(fMine - fTheirs) <= SCULPT_MODIFIERS_SAME * fmax(fabs(fMine), fabs(fTheirs));
}
