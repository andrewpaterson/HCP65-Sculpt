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
#include "SculptSelection.h"


//////////////////////////////////////////////////////////////////////////
//
// Nothing selected, at the object level.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelection::Init(void)
{
	PreInit();
	mapObjects.Init();
	mcHas.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The same as pOther, to be changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelection::Init(Ptr<CSculptSelection> pOther)
{
	size	i;

	PreInit();
	mapObjects.Init();
	mcHas.Init();
	for (i = 0; i < pOther->mapObjects.NumElements(); i++)
	{
		AddNew(pOther->mapObjects.Get(i));
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Of pObject alone, or of nothing for NULL.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelection::Init(Ptr<CSculptInstance> pObject)
{
	Init();
	if (pObject.IsNotNull())
	{
		AddNew(pObject);
	}
}


void CSculptSelection::Class(void)
{
	Transient();  //The page's: never saved.
	M_Embedded(mapObjects);
	U_Unknown(CHashSetSculptSelected, mcHas);
}


void CSculptSelection::Free(void) { mcHas.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// pObject selected last, whether or not it was selected already.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelection::Add(Ptr<CSculptInstance> pObject)
{
	Remove(pObject);
	AddNew(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
// pObject selected last, for one that is known not to be selected.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSelection::AddNew(Ptr<CSculptInstance> pObject)
{
	CSculptInstance*	pcObject;

	pcObject = &pObject;
	mapObjects.Add(pObject);
	mcHas.Add(&pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
// False if it wasn't selected.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSelection::Remove(Ptr<CSculptInstance> pObject)
{
	CSculptInstance*	pcObject;

	pcObject = &pObject;
	return mcHas.Remove(&pcObject) && mapObjects.Remove(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSelection::Has(Ptr<CSculptInstance> pObject)
{
	CSculptInstance*	pcObject;

	pcObject = &pObject;
	return mcHas.HasKey(&pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one pObject is under, however far up, is selected.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSelection::HasAbove(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptInstance>	pParent;

	for (pParent = pObject->mpParent; pParent.IsNotNull(); pParent = pParent->mpParent)
	{
		if (Has(pParent))
		{
			return true;
		}
	}
	return false;
}


bool CSculptSelection::HasAny(bool (*fIs)(CSculptInstance* pcObject))
{
	size	i;

	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		if (fIs(&mapObjects.Get(i)))
		{
			return true;
		}
	}
	return false;
}


Ptr<CSculptInstance> CSculptSelection::FindMatch(Ptr<CSculptInstance> pObject, Ptr<CSculptSelection> pOthers, bool* pbFound)
{
	size	i;

	if (!Has(pObject))
	{
		return pObject;
	}
	for (i = 0; i < mapObjects.NumElements(); i++)
	{
		if (mapObjects.Get(i) == pObject)
		{
			*pbFound = true;
			return pOthers->GetObjectAt(i);
		}
	}
	return pObject;
}


bool CSculptSelection::RemoveFrom(CArray<CSculptInstance>* papObjects)
{
	size	uiBefore;
	size	i;

	uiBefore = papObjects->NumElements();
	for (i = uiBefore; i > 0; i--)
	{
		if (Has(papObjects->Get(i - 1)))
		{
			papObjects->RemoveAt(i - 1);
		}
	}
	return papObjects->NumElements() < uiBefore;
}


void CSculptSelection::MatchAll(CArray<CSculptInstance>* papObjects, Ptr<CSculptSelection> pOthers, bool* pbFound)
{
	size	i;

	for (i = 0; i < papObjects->NumElements(); i++)
	{
		papObjects->Set(i, FindMatch(papObjects->Get(i), pOthers, pbFound));
	}
}


bool CSculptSelection::IsSame(Ptr<CSculptSelection> pOther) { return IsSameSculptObjects(&mapObjects, &pOther->mapObjects); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the two are of the same objects in the same order.
//
//////////////////////////////////////////////////////////////////////////
bool IsSameSculptObjects(CArray<CSculptInstance>* papObjects, CArray<CSculptInstance>* papOthers)
{
	size	i;

	if (papObjects->NumElements() != papOthers->NumElements())
	{
		return false;
	}
	for (i = 0; i < papObjects->NumElements(); i++)
	{
		if (papObjects->Get(i) != papOthers->Get(i))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The current object, NULL with nothing selected.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptSelection::GetLast(void)
{
	return (mapObjects.NumElements() > 0) ? mapObjects.Get(mapObjects.NumElements() - 1) : Ptr<CSculptInstance>();
}


size CSculptSelection::NumObjects(void) { return mapObjects.NumElements(); }
Ptr<CSculptInstance> CSculptSelection::GetObjectAt(size uiIndex) { return mapObjects.Get(uiIndex); }

