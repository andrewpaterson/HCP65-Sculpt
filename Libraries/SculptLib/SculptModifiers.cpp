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
	Ptr<CMeshModifier>	pMeshing;
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				iNumModifiers;

	PreInit();
	InitArrays();

	pMeshing = CSculptStack::GetMeshing(pcEditor);
	for (i = 0; i < pMeshing->NumParameters(); i++)
	{
		mafBaseParameters.Add(pMeshing->GetParameterValue(i));
	}

	iNumModifiers = CSculptStack::NumUserModifiers(pcEditor);
	for (i = 0; i < iNumModifiers; i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(CSculptStack::UserModifierIndex(i));
		AddModifier(&pModifier, StackFlags(pcEditor, i));
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// pcModifier's values, above those there are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptModifiers::AddModifier(CMeshModifier* pcModifier, int iFlags)
{
	int32	i;

	maszClasses.Add(pcModifier->ClassName());
	maiFlags.Add(iFlags);
	maiNumParameters.Add(pcModifier->NumParameters());
	for (i = 0; i < pcModifier->NumParameters(); i++)
	{
		mafParameters.Add(pcModifier->GetParameterValue(i));
	}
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


//iNum of pafValues from iFirst: how many, then each.
static bool WriteSculptValues(CObjectWriter* pcFile, CArrayFloat64* pafValues, int32 iFirst, int32 iNum)
{
	int32	i;

	ReturnOnFalse(pcFile->WriteInt32(iNum));
	for (i = 0; i < iNum; i++)
	{
		ReturnOnFalse(pcFile->WriteFloat(pafValues->GetValue(iFirst + i)));
	}
	return true;
}


//What WriteSculptValues wrote, added to pafValues.
static bool ReadSculptValues(CObjectReader* pcFile, CArrayFloat64* pafValues, int32* piNum)
{
	float64	fValue;
	int32	i;

	ReturnOnFalse(pcFile->ReadInt32(piNum));
	for (i = 0; i < *piNum; i++)
	{
		ReturnOnFalse(pcFile->ReadFloat(&fValue));
		pafValues->Add(fValue);
	}
	return *piNum >= 0;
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
	int32	i;

	ReturnOnFalse(pcFile->WriteInt32(NumModifiers()));
	for (i = 0; i < NumModifiers(); i++)
	{
		ReturnOnFalse(maszClasses.Get(i)->WriteString(pcFile));
		ReturnOnFalse(pcFile->WriteInt32((int32)maiFlags.GetValue(i)));
		ReturnOnFalse(WriteSculptValues(pcFile, &mafParameters, FirstParameter(i), maiNumParameters.GetValue(i)));
	}
	return WriteSculptValues(pcFile, &mafBaseParameters, 0, NumBaseParameters());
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
	int32	iNumModifiers;
	int32	iFlags;
	int32	iNumParameters;

	InitArrays();
	ReturnOnFalse(pcFile->ReadInt32(&iNumModifiers));
	for (i = 0; i < iNumModifiers; i++)
	{
		ReturnOnFalse(szClass.ReadString(pcFile));
		maszClasses.Add(szClass.Text());
		szClass.Kill();

		ReturnOnFalse(pcFile->ReadInt32(&iFlags));
		ReturnOnFalse(ReadSculptValues(pcFile, &mafParameters, &iNumParameters));
		maiFlags.Add(iFlags);
		maiNumParameters.Add(iNumParameters);
	}
	return ReadSculptValues(pcFile, &mafBaseParameters, &iNumParameters);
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

	iIndex = CSculptStack::UserModifierIndex(iModifier);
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
	Ptr<CMeshModifier>	pMeshing;
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				j;
	int32				iListed;
	int32				iIndex;
	int32				iFirst;
	int32				iFlags;
	int32				iNumParameters;

	if (NumBaseParameters() == 0)
	{
		CSculptStack::DefaultMeshing(pcEditor);
	}
	pMeshing = CSculptStack::GetMeshing(pcEditor);
	for (i = 0; (i < NumBaseParameters()) && (i < pMeshing->NumParameters()); i++)
	{
		pMeshing->SetParameterValue(i, GetBaseParameter(i));
	}

	pcStack = &pcEditor->mcModifiers;
	while (CSculptStack::NumUserModifiers(pcEditor) > 0)
	{
		pcStack->RemoveModifier(CSculptStack::UserModifierIndex(0));
	}

	iIndex = CSculptStack::UserModifierIndex(0);
	for (i = 0; i < NumModifiers(); i++)
	{
		iListed = ListedIndex(i);
		if (iListed < 0)
		{
			continue;
		}

		pModifier = MakeListedMeshModifier(pcEditor->Lifetime(), iListed, 1);  //One of pcEditor's stack.
		iNumParameters = maiNumParameters.GetValue(i);
		iFirst = FirstParameter(i);
		for (j = 0; (j < iNumParameters) && (j < pModifier->NumParameters()); j++)
		{
			pModifier->SetParameterValue(j, mafParameters.GetValue(iFirst + j));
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
// These, but for the first iModifiers: what's left of a stack collapsed
// that far.  How a shape is meshed is as it was.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptModifiers> CSculptModifiers::CopyAbove(int32 iModifiers)
{
	Ptr<CSculptModifiers>	pCopy;
	int32					i;
	int32					j;

	pCopy = OPMalloc<CSculptModifiers>();
	for (i = iModifiers; i < NumModifiers(); i++)
	{
		pCopy->maszClasses.Add(GetModifierClass(i));
		pCopy->maiFlags.Add(maiFlags.GetValue(i));
		pCopy->maiNumParameters.Add(maiNumParameters.GetValue(i));
		for (j = 0; j < maiNumParameters.GetValue(i); j++)
		{
			pCopy->mafParameters.Add(GetParameter(i, j));
		}
	}
	for (i = 0; i < NumBaseParameters(); i++)
	{
		pCopy->mafBaseParameters.Add(GetBaseParameter(i));
	}
	return pCopy;
}


Ptr<CSculptModifiers> CSculptModifiers::CopyWith(CMeshModifier* pcModifier)
{
	Ptr<CSculptModifiers>	pCopy;

	pCopy = CopyAbove(0);
	pCopy->AddModifier(pcModifier, MESH_MODIFIER_ENABLED);
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// pcEditor's stack is these: the base row's parameters, and its own
// modifiers' classes, flags and parameters.  If not, *pbSameKinds says
// whether only parameters differ.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::IsSame(CMeshEditor* pcEditor, bool* pbSameKinds)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				j;
	int32				iFirst;
	bool				bSameValues;

	SafeAssign(pbSameKinds, false);
	if (CSculptStack::NumUserModifiers(pcEditor) != NumModifiers())
	{
		return false;
	}

	bSameValues = SameBase(pcEditor);
	for (i = 0; i < NumModifiers(); i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(CSculptStack::UserModifierIndex(i));
		if ((StringCompare(pModifier->ClassName(), GetModifierClass(i)) != 0) || (StackFlags(pcEditor, i) != maiFlags.GetValue(i)) || (pModifier->NumParameters() != maiNumParameters.GetValue(i)))
		{
			return false;
		}
		iFirst = FirstParameter(i);
		for (j = 0; j < pModifier->NumParameters(); j++)
		{
			if (!SameValue(mafParameters.GetValue(iFirst + j), pModifier->GetParameterValue(j)))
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
	Ptr<CMeshModifier>	pMeshing;
	int32				i;

	if (NumBaseParameters() == 0)
	{
		return CSculptStack::IsDefaultMeshing(pcEditor);
	}
	pMeshing = CSculptStack::GetMeshing(pcEditor);
	if (NumBaseParameters() != pMeshing->NumParameters())
	{
		return false;
	}
	for (i = 0; i < NumBaseParameters(); i++)
	{
		if (!SameValue(GetBaseParameter(i), pMeshing->GetParameterValue(i)))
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
