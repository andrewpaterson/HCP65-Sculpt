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
#include "StandardLib/Objects.h"
#include "SculptScatter.h"
#include "SculptScene.h"
#include "SculptSelection.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptScatterBase::Init(void)
{
	Init((CMeshModifier*)NULL);
}


void CSculptScatterBase::Init(CMeshModifier* pcSettings)
{
	PreInit();
	CSculptGeneratorBase::Init(SG_Scatter, pcSettings);
	mpSurface = NULL;
	mapCopied.Init();
	PostInit();
}


void CSculptScatterBase::Init(CSculptScatterBase* pcLike, CMeshModifier* pcSettings)
{
	Ptr<CMeshModifier>	pSettings;
	size				i;

	PreInit();
	if (pcSettings == NULL)
	{
		pSettings = pcLike->MakeSource(LT_Transient);
		pcSettings = &pSettings;
	}
	CSculptGeneratorBase::Init(SG_Scatter, pcSettings);
	mpSurface = pcLike->mpSurface;
	mapCopied.Init();
	for (i = 0; i < pcLike->mapCopied.NumElements(); i++)
	{
		mapCopied.Add(pcLike->mapCopied.Get(i));
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptScatterBase::Class(void)
{
	CSculptGeneratorBase::Class();
	M_Pointer(mpSurface);
	M_Embedded(mapCopied);
}


void CSculptScatterBase::Free(void) { CSculptGeneratorBase::Free(); }
size CSculptScatterBase::NumReads(void) { return mpSurface.IsNull() ? 0 : 1; }
Ptr<CSculptObject> CSculptScatterBase::GetRead(size uiRead) { return mpSurface->mpObject; }
ESculptRead CSculptScatterBase::GetReadKind(size uiRead) { return SR_Placed; }
Ptr<CSculptInstance> CSculptScatterBase::GetReadInstance(size uiRead) { return mpSurface; }
bool CSculptScatterBase::CanBeShared(void) { return false; }
bool CSculptScatterBase::MakesCopies(void) { return true; }
size CSculptScatterBase::NumCopied(void) { return mapCopied.NumElements(); }
Ptr<CSculptInstance> CSculptScatterBase::GetCopied(size uiIndex) { return mapCopied.Get(uiIndex); }
CSculptScatterBase* CSculptScatterBase::From(CSculptInstance* pcInstance) { return dynamic_cast<CSculptScatterBase*>(&pcInstance->mpObject->mpBase); }
Ptr<CSculptInstance> CSculptScatterBase::GetSurface(void) const { return mpSurface; }
void CSculptScatterBase::SetSurface(Ptr<CSculptInstance> pSurface) { mpSurface = pSurface; }
void CSculptScatterBase::AddCopied(Ptr<CSculptInstance> pInstance) { mapCopied.Add(pInstance); }


Ptr<CSculptBase> CSculptScatterBase::MakeLike(CMeshModifier* pcSettings)
{
	return OPMalloc<CSculptScatterBase>(this, pcSettings);
}


bool CSculptScatterBase::IsCopied(CSculptInstance* pcInstance)
{
	size	i;

	for (i = 0; i < mapCopied.NumElements(); i++)
	{
		if (&mapCopied.Get(i) == pcInstance)
		{
			return true;
		}
	}
	return false;
}


Ptr<CSculptBase> CSculptScatterBase::MakeWithout(Ptr<CSculptSelection> pObjects)
{
	Ptr<CSculptScatterBase>	pWithout;
	bool					bChanged;
	size					i;

	pWithout = OPMalloc<CSculptScatterBase>(this);
	bChanged = mpSurface.IsNotNull() && pObjects->Has(mpSurface);
	if (bChanged)
	{
		pWithout->mpSurface = NULL;
	}
	for (i = mapCopied.NumElements(); i > 0; i--)
	{
		if (pObjects->Has(mapCopied.Get(i - 1)))
		{
			pWithout->mapCopied.RemoveAt(i - 1);
			bChanged = true;
		}
	}
	return bChanged ? Ptr<CSculptBase>(pWithout) : Ptr<CSculptBase>();
}


Ptr<CSculptBase> CSculptScatterBase::MakeWith(Ptr<CSculptSelection> pObjects, Ptr<CSculptSelection> pOthers)
{
	Ptr<CSculptScatterBase>	pWith;
	bool					bChanged;
	size					i;

	pWith = OPMalloc<CSculptScatterBase>(this);
	bChanged = false;
	pWith->mpSurface = pObjects->FindMatch(mpSurface, pOthers, &bChanged);
	pWith->mapCopied.RemoveAll();
	for (i = 0; i < mapCopied.NumElements(); i++)
	{
		pWith->mapCopied.Add(pObjects->FindMatch(mapCopied.Get(i), pOthers, &bChanged));
	}
	return bChanged ? Ptr<CSculptBase>(pWith) : Ptr<CSculptBase>();
}

