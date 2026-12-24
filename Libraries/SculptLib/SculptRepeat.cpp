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
#include <string.h>
#include "BaseLib/ArrayChars.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/SolidRepeated.h"
#include "SculptGraph.h"
#include "SculptRepeat.h"
#include "SolidShow.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptRepeater::Init(SSolidPeriod* psPeriod)
{
	PreInit();
	msPeriod = *psPeriod;
	mapFrom.Init();
	mapTo.Init();
	masPeriods.Init();
	mapUnfit.Init();
	PostInit();
}


void CSculptRepeater::Class(void)
{
	Transient();  //Made for one bake: never saved.
	U_Unknown(SSolidPeriod, msPeriod);
	M_Embedded(mapFrom);
	M_Embedded(mapTo);
	U_Unknown(CArraySolidPeriod, masPeriods);
	M_Embedded(mapUnfit);
}


void CSculptRepeater::Free(void) { masPeriods.Kill(); }
Ptr<CSolidTexture> CSculptRepeater::Make(Ptr<CSolidTexture> pSurface) { return MakeFor(pSurface, &msPeriod); }
size CSculptRepeater::NumUnfit(void) { return mapUnfit.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptRepeater::GetUnfitNames(CChars* pszDest)
{
	CArrayChars	aszNames;
	CChars		szName;
	size		i;
	size		j;
	bool		bNamed;

	aszNames.Init();
	for (i = 0; i < mapUnfit.NumElements(); i++)
	{
		szName.Init();
		SolidNodeTitle(&szName, &mapUnfit.Get(i));
		bNamed = false;
		for (j = 0; j < aszNames.NumElements(); j++)
		{
			bNamed = bNamed || aszNames.Get(j)->Equals(szName.Text());
		}
		if (!bNamed)
		{
			pszDest->Append((aszNames.NumElements() > 0) ? ", " : "");
			pszDest->Append(szName.Text());
			aszNames.Add(szName.Text());
		}
		szName.Kill();
	}
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pTexture, which is to repeat after psPeriod in the space of what reads
// it.  Itself, if there's nothing to change.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptRepeater::MakeFor(Ptr<CSolidTexture> pTexture, SSolidPeriod* psPeriod)
{
	Ptr<CSolidTexture>	pMade;
	SSolidPeriod		sPeriod;
	SSolidPeriod		sOwn;
	ESolidRepeats		eRepeats;
	int32				aiWraps[3];
	size				i;

	for (i = 0; i < mapFrom.NumElements(); i++)
	{
		sPeriod = *masPeriods.Get(i);
		if ((mapFrom.Get(i) == pTexture) && (memcmp(sPeriod.afLengths, psPeriod->afLengths, sizeof(sPeriod.afLengths)) == 0) &&
			(sPeriod.bTurned == psPeriod->bTurned))
		{
			return mapTo.Get(i);
		}
	}

	eRepeats = pTexture->Repeats(psPeriod, &sOwn, aiWraps);
	if (eRepeats == SRS_Wrapped)
	{
		pMade = OTMalloc<CSolidRepeated>(pTexture, aiWraps);
	}
	else if (eRepeats == SRS_AsItIs)
	{
		pMade = MakeOperator(pTexture, &sOwn);
	}
	else
	{
		pMade = pTexture;
		mapUnfit.Add(pTexture);
	}
	mapFrom.Add(pTexture);
	mapTo.Add(pMade);
	masPeriods.Add(psPeriod);
	return pMade;
}


//////////////////////////////////////////////////////////////////////////
//
// pTexture reading what's made of its inputs, which are in the space it's
// sampled in.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptRepeater::MakeOperator(Ptr<CSolidTexture> pTexture, SSolidPeriod* psOwn)
{
	Ptr<CSolidTexture>	pMade;
	Ptr<CSolidTexture>	pInput;
	Ptr<CSolidTexture>	pNew;
	size				i;

	pMade = pTexture;
	for (i = 0; i < SolidNumInputs(&pTexture); i++)
	{
		pInput = SolidGetInput(&pTexture, i);
		if (pInput.IsNull())
		{
			continue;
		}
		pNew = MakeFor(pInput, psOwn);
		if (pNew == pInput)
		{
			continue;
		}
		if (pMade == pTexture)
		{
			pMade = SolidCopy(LT_Transient, &pTexture);
			if (pMade.IsNull())  //Of a class that can't be made new.
			{
				mapUnfit.Add(pTexture);
				return pTexture;
			}
		}
		SolidSetInput(&pMade, i, pNew);
	}
	return pMade;
}

