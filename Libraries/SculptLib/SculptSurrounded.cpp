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
#include "SculptScene.h"
#include "SculptSurrounded.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSurroundedBase::Init(CSculptGeneratorBase* pcLike, CMeshModifier* pcSettings)
{
	Ptr<CMeshModifier>		pSettings;
	CSculptSurroundedBase*	pcSurrounded;
	size					i;

	PreInit();
	if (pcSettings == NULL)
	{
		pSettings = pcLike->MakeSource(LT_Transient);
		pcSettings = &pSettings;
	}
	CSculptGeneratorBase::Init(pcLike->GetGenerator(), pcSettings);
	mapSurroundings.Init();
	pcSurrounded = dynamic_cast<CSculptSurroundedBase*>(pcLike);
	for (i = 0; (pcSurrounded != NULL) && (i < pcSurrounded->NumReads()); i++)
	{
		mapSurroundings.Add(pcSurrounded->GetReadInstance(i));
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptSurroundedBase::Class(void)
{
	CSculptGeneratorBase::Class();
	M_Embedded(mapSurroundings);
}


size CSculptSurroundedBase::NumReads(void) { return mapSurroundings.NumElements(); }
Ptr<CSculptObject> CSculptSurroundedBase::GetRead(size uiRead) { return mapSurroundings.Get(uiRead)->mpObject; }
ESculptRead CSculptSurroundedBase::GetReadKind(size uiRead) { return SR_Placed; }
Ptr<CSculptInstance> CSculptSurroundedBase::GetReadInstance(size uiRead) { return mapSurroundings.Get(uiRead); }
void CSculptSurroundedBase::Add(Ptr<CSculptInstance> pInstance) { mapSurroundings.Add(pInstance); }


Ptr<CSculptBase> CSculptSurroundedBase::MakeLike(CMeshModifier* pcSettings)
{
	return OPMalloc<CSculptSurroundedBase>(this, pcSettings);
}


size CSculptSurroundedBase::FindSurrounding(CSculptInstance* pcInstance)
{
	size	i;

	for (i = 0; i < mapSurroundings.NumElements(); i++)
	{
		if (&mapSurroundings.Get(i) == pcInstance)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// The same but for pObjects.  With none left it's the base Create makes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptBase> CSculptSurroundedBase::MakeWithout(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptSurroundedBase>	pWithout;
	Ptr<CMeshModifier>			pSettings;

	pWithout = OPMalloc<CSculptSurroundedBase>(this);
	if (!pObjects->RemoveFrom(&pWithout->mapSurroundings))
	{
		return NULL;
	}
	if (pWithout->NumReads() == 0)
	{
		pSettings = MakeSource(LT_Transient);
		return MakeSculptBase(GetKind(), &pSettings);
	}
	return pWithout;
}


Ptr<CSculptBase> CSculptSurroundedBase::MakeWith(Ptr<CSculptSelection> pObjects, Ptr<CSculptSelection> pOthers)
{
	Ptr<CSculptSurroundedBase>	pWith;
	bool						bChanged;

	pWith = OPMalloc<CSculptSurroundedBase>(this);
	bChanged = false;
	pObjects->MatchAll(&pWith->mapSurroundings, pOthers, &bChanged);
	return bChanged ? Ptr<CSculptBase>(pWith) : Ptr<CSculptBase>();
}

