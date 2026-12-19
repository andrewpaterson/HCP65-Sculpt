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
#include "SculptBake.h"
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
// The user's modifiers in pcEditor's stack, bottom up.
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

	iNumModifiers = CSculptBake::NumUserModifiers(pcEditor);
	for (i = 0; i < iNumModifiers; i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(CSculptBake::UserModifierIndex(i));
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
}


//////////////////////////////////////////////////////////////////////////
//
// How many modifiers, then each one's class, flags, and its parameters'
// count and values.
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
	return true;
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

	iIndex = CSculptBake::UserModifierIndex(iModifier);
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
// pcEditor's own modifiers between Sculpt's are taken away and new ones
// of these classes, with these parameters and flags, put there.  The
// stack's "Show end result" count is left as it was: whoever shows it
// sets it again (CModifierStackPanel::StacksChanged).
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

	pcStack = &pcEditor->mcModifiers;
	while (CSculptBake::NumUserModifiers(pcEditor) > 0)
	{
		pcStack->RemoveModifier(CSculptBake::UserModifierIndex(0));
	}

	iIndex = CSculptBake::UserModifierIndex(0);
	for (i = 0; i < NumModifiers(); i++)
	{
		iListed = ListedIndex(i);
		if (iListed < 0)
		{
			continue;
		}

		pModifier = MakeListedMeshModifier(iListed, 1);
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
// pcEditor's own modifiers are these: their classes, flags and
// parameters.  If not, *pbSameKinds says whether only parameters differ.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptModifiers::Same(CMeshEditor* pcEditor, bool* pbSameKinds)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				j;
	float64				fMine;
	float64				fTheirs;
	bool				bSameValues;

	SafeAssign(pbSameKinds, false);
	if (CSculptBake::NumUserModifiers(pcEditor) != NumModifiers())
	{
		return false;
	}

	bSameValues = true;
	for (i = 0; i < NumModifiers(); i++)
	{
		pModifier = pcEditor->mcModifiers.GetModifier(CSculptBake::UserModifierIndex(i));
		if ((StringCompare(pModifier->ClassName(), GetModifierClass(i)) != 0) || (StackFlags(pcEditor, i) != maiFlags.GetValue(i)) || (pModifier->NumParameters() != maiNumParameters.GetValue(i)))
		{
			return false;
		}
		for (j = 0; j < pModifier->NumParameters(); j++)
		{
			fMine = GetParameter(i, j);
			fTheirs = pModifier->GetParameterValue(j);
			if (fabs(fMine - fTheirs) > SCULPT_MODIFIERS_SAME * fmax(fabs(fMine), fabs(fTheirs)))
			{
				bSameValues = false;
			}
		}
	}
	SafeAssign(pbSameKinds, true);
	return bSameValues;
}
