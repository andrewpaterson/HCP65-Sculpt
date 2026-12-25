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
#include "StandardLib/Objects.h"
#include "SculptBuilder.h"
#include "SculptMatrix.h"


#define SCULPT_PLACING_SAME	1e-4f	//Placings nearer than this are the same (MarkMoved): two objects moved together differ by rounding.


//////////////////////////////////////////////////////////////////////////
//
// Who reads whom is found again for each CSculptBuilt whose base has
// changed since it was last found (a new one's too, and those
// FindReadsAgain marked): each loses its old reads first, so a read
// refused as a ring is only one that the bases as they are now would
// close.  Then each one's depth, if a link changed or a CSculptBuilt
// was let go of: adding objects that read nothing finds none, as each
// would cost a walk of them all.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindReads(void)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;
	bool				bLink;
	bool				bChanged;

	bLink = false;
	bChanged = mbDepthsStale;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (pBuilt->mpReadsOf != pBuilt->mpObject->mpBase)
		{
			bChanged |= Unlink(pBuilt);
			pBuilt->mpReadsOf = NULL;
			bLink = true;
		}
	}
	if (bLink)
	{
		for (i = 0; i < mapBuilt.NumElements(); i++)
		{
			pBuilt = mapBuilt.Get(i);
			if (pBuilt->mpReadsOf.IsNull())
			{
				bChanged |= LinkReads(pBuilt);
			}
		}
	}
	if (!bChanged)
	{
		return;  //Each that was linked again reads nothing, as before, and is 0 deep.
	}

	mbDepthsStale = false;
	miDeepest = 0;
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		mapBuilt.Get(i)->miDepth = -1;
	}
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		FindDepth(mapBuilt.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pObject has a CSculptBuilt now: the bases that read it, which found
// nothing of it before, find their reads again at the next FindReads.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindReadsAgain(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CSculptBase>	pBase;
	size				i;
	size				j;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		pBase = pBuilt->mpObject->mpBase;
		for (j = 0; j < pBase->NumReads(); j++)
		{
			if (pBase->GetRead(j) == pObject)
			{
				pBuilt->mpReadsOf = NULL;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt reads nothing: it leaves the readers of what it read.  Whether
// it read anything, or had a read refused.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::Unlink(Ptr<CSculptBuilt> pBuilt)
{
	size	i;
	bool	bChanged;

	bChanged = pBuilt->mbRing || (pBuilt->mapReads.NumElements() > 0);
	for (i = 0; i < pBuilt->mapReads.NumElements(); i++)
	{
		pBuilt->mapReads.Get(i)->mapReaders.Remove(pBuilt);
	}
	if (pBuilt->mapReads.NumElements() > 0)
	{
		pBuilt->mapReads.RemoveAll();
	}
	pBuilt->mbRing = false;
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt reads what its base reads that has a CSculptBuilt, but not what
// reads it already, or itself: such a read would close a ring, and is
// refused, said in the log, and nothing is made of pBuilt (mbRing).
// Whether it reads anything, or had a read refused.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::LinkReads(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptBuilt>	pRead;
	size				i;

	pBase = pBuilt->mpObject->mpBase;
	pBuilt->mpReadsOf = pBase;
	for (i = 0; i < pBase->NumReads(); i++)
	{
		pRead = FindBuilt(pBase->GetRead(i));
		if (pRead.IsNull() || pBuilt->mapReads.Contains(pRead))
		{
			continue;
		}
		if ((pRead == pBuilt) || Reads(pRead, pBuilt))
		{
			gcLogger.Warning2(__METHOD__, " An object's base reads an object that reads it: refused, and nothing is made of it.", NULL);
			pBuilt->mbRing = true;
			continue;
		}
		pBuilt->mapReads.Add(pRead);
		pRead->mapReaders.Add(pBuilt);
	}
	return pBuilt->mbRing || (pBuilt->mapReads.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's depth, found from what it reads first.  -1 until found.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptBuilder::FindDepth(Ptr<CSculptBuilt> pBuilt)
{
	int32	iDepth;
	int32	iRead;
	size	i;

	if (pBuilt->miDepth >= 0)
	{
		return pBuilt->miDepth;
	}
	iDepth = 0;
	for (i = 0; i < pBuilt->mapReads.NumElements(); i++)
	{
		iRead = FindDepth(pBuilt->mapReads.Get(i)) + 1;
		if (iRead > iDepth)
		{
			iDepth = iRead;
		}
	}
	pBuilt->miDepth = iDepth;
	if (iDepth > miDeepest)
	{
		miDeepest = iDepth;
	}
	return iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pReader reads pRead, itself or through what it reads, as
// FindReads last found.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::Reads(Ptr<CSculptBuilt> pReader, Ptr<CSculptBuilt> pRead)
{
	size	i;

	for (i = 0; i < pReader->mapReads.NumElements(); i++)
	{
		if ((pReader->mapReads.Get(i) == pRead) || Reads(pReader->mapReads.Get(i), pRead))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pBase, given to pReader, would close a ring: it reads pReader,
// or something that reads it.  Asked before a read is made, which is
// then refused.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::WouldRing(Ptr<CSculptObject> pReader, Ptr<CSculptBase> pBase)
{
	Ptr<CSculptBuilt>	pReaderBuilt;
	Ptr<CSculptBuilt>	pRead;
	size				i;

	FindReads();
	pReaderBuilt = FindBuilt(pReader);
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetRead(i) == pReader)
		{
			return true;
		}
		pRead = FindBuilt(pBase->GetRead(i));
		if (pReaderBuilt.IsNotNull() && pRead.IsNotNull() && Reads(pRead, pReaderBuilt))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Some CSculptBuilt is to be asked for (CSculptBuilt::mbToAsk).
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::IsMarked(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mbToAsk)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every reader of a CSculptBuilt marked to be asked for (mbToAsk) is
// marked too, and theirs: a change to what is read makes its readers
// again.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MarkReaders(void)
{
	size	i;

	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		if (mapBuilt.Get(i)->mbToAsk)
		{
			MarkReadersOf(mapBuilt.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MarkReadersOf(Ptr<CSculptBuilt> pBuilt)
{
	Ptr<CSculptBuilt>	pReader;
	size				i;

	for (i = 0; i < pBuilt->mapReaders.NumElements(); i++)
	{
		pReader = pBuilt->mapReaders.Get(i);
		if (!pReader->mbToAsk)
		{
			pReader->mbToAsk = true;
			MarkReadersOf(pReader);
		}
	}
}


int32 CSculptBuilder::GetDeepest(void) { return miDeepest; }


//////////////////////////////////////////////////////////////////////////
//
// The job a reader of pObject reads: the newest asked for, unless it was
// dropped, or else the one shown.  NULL for none, as when pObject has no
// CSculptBuilt or nothing is made of it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptBuilder::GetReadJob(Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pRead;

	pRead = FindBuilt(pObject);
	if (pRead.IsNull() || pRead->mbRing)
	{
		return NULL;
	}
	if (pRead->mpAsked.IsNotNull() && !pRead->mpAsked->IsDropped())
	{
		return pRead->mpAsked;
	}
	return pRead->mpMade;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every SR_Made read of pBuilt's base has a job to read
// (GetReadJob): if not, nothing can be made of it now.  An SR_Placed one
// with none is only passed over.  *pbCoarse is set if one of those jobs is
// coarse, as a whole job of pBuilt's would then read less than the whole.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBuilder::HasReads(Ptr<CSculptBuilt> pBuilt, bool* pbCoarse)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CSculptJob>		pJob;
	size				i;

	pBase = pBuilt->mpObject->mpBase;
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetReadKind(i) != SR_Settings)
		{
			pJob = GetReadJob(pBase->GetRead(i));
			if (pJob.IsNotNull())
			{
				*pbCoarse = *pbCoarse || pJob->mbCoarse;
			}
			else if (pBase->GetReadKind(i) == SR_Made)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, described for pBuilt, reads the jobs HasReads found, one for each
// read of its base of what is made, in order, each where it stands now.
// It's a new one, or one that was made and let go of what it read.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::GiveReads(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	Ptr<CSculptBase>		pBase;
	Ptr<CSculptJob>			pReadJob;
	CArraySculptPlacings	asPlacings;
	SFloat4x4				sIdentity;
	SFloat4x4				sFlat;
	SFloat4x4*				psPlace;
	size					uiPlaced;
	size					i;

	asPlacings.Init();
	FindPlacings(pBuilt, &asPlacings);
	sIdentity.Identity();
	sFlat.Zero();
	uiPlaced = 0;
	pBase = pBuilt->mpObject->mpBase;
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetReadKind(i) == SR_Settings)
		{
			continue;
		}
		psPlace = &sIdentity;
		if (pBase->GetReadKind(i) == SR_Placed)
		{
			psPlace = asPlacings.Get((int)uiPlaced);
			uiPlaced++;
		}
		pReadJob = GetReadJob(pBase->GetRead(i));
		if (pReadJob.IsNotNull() && !Float4x4Equals(psPlace, &sFlat))
		{
			pJob->mapRead.Add(OTMalloc<CSculptRead>(pReadJob, i, psPlace));
		}
	}
	asPlacings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The matrix from each of pBuilt's base's SR_Placed reads' own space to
// its base's, which its XForms put in its object's.  All zeroes from one
// scaled flat, which has no space of its own.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindPlacings(Ptr<CSculptBuilt> pBuilt, CArraySculptPlacings* pasPlacings)
{
	Ptr<CSculptBase>	pBase;
	SFloat4x4			sXForms;
	SFloat4x4			sObject;
	SFloat4x4			sWorld;
	SFloat4x4			sRead;
	SFloat4x4			sPlace;
	size				i;

	pasPlacings->ReInit();
	pBase = pBuilt->mpObject->mpBase;
	if (!pBase->ReadsPlaced())
	{
		return;
	}
	CSculptStack::GetXForms(&pBuilt->mpEditor, &sXForms);
	sObject.Identity();
	if (pBuilt->NumPlaced() > 0)
	{
		pBuilt->GetPlaced(0)->mpInstance->GetWorldMatrix(&sObject);  //The only one, of a base that reads where others stand.
	}
	Float4x4Multiply(&sWorld, &sXForms, &sObject);
	for (i = 0; i < pBase->NumReads(); i++)
	{
		if (pBase->GetReadKind(i) == SR_Placed)
		{
			pBase->GetReadInstance(i)->GetWorldMatrix(&sRead);
			if (!SculptLocalFromWorld(&sRead, &sWorld, &sPlace))
			{
				sPlace.Zero();
			}
			pasPlacings->Add(&sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two placings the same but for what rounding does when both objects are
// moved together.
//
//////////////////////////////////////////////////////////////////////////
static bool SameSculptPlacing(SFloat4x4* psFirst, SFloat4x4* psSecond)
{
	float32*	pfFirst;
	float32*	pfSecond;
	int32		i;

	pfFirst = (float32*)psFirst;
	pfSecond = (float32*)psSecond;
	for (i = 0; i < 16; i++)
	{
		if (fabsf(pfFirst[i] - pfSecond[i]) > SCULPT_PLACING_SAME * (1.0f + fabsf(pfFirst[i])))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with an SR_Placed read that stands elsewhere from them than when
// they were last asked for are to be asked for (mbToAsk), as they or
// it moved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MarkMoved(void)
{
	Ptr<CSculptBuilt>		pBuilt;
	CArraySculptPlacings	asPlacings;
	size					i;
	int						j;
	bool					bMoved;

	asPlacings.Init();
	for (i = 0; i < mapBuilt.NumElements(); i++)
	{
		pBuilt = mapBuilt.Get(i);
		if (!pBuilt->mpObject->mpBase->ReadsPlaced())
		{
			continue;
		}
		FindPlacings(pBuilt, &asPlacings);
		bMoved = (asPlacings.NumElements() != pBuilt->masPlacings.NumElements());
		for (j = 0; !bMoved && (j < asPlacings.NumElements()); j++)
		{
			bMoved = !SameSculptPlacing(asPlacings.Get(j), pBuilt->masPlacings.Get(j));
		}
		if (bMoved)
		{
			pBuilt->mbToAsk = true;
		}
	}
	asPlacings.Kill();
}
