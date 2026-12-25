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
#include "BaseLib/Float4x4.h"
#include "StandardLib/ClassDefines.h"
#include "ProceduralLib/SolidChannel.h"
#include "WindowLib/Window.h"
#include "SculptBaker.h"
#include "SculptPage.h"
#include "SculptRepeat.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::Init(CSculptPage* pcPage, Ptr<CSculptBuilder> pBuilder)
{
	PreInit();
	mpcPage = pcPage;
	mpBuilder = pBuilder;
	mpQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
	msPrioritised.Init();
	mapCopied.Init();
	mapCopies.Init();
	PostInit();
}


void CSculptBaker::Class(void)
{
	Transient();  //The page's: never saved.
	U_Pointer(mpcPage);
	M_Pointer(mpBuilder);
	M_Pointer(mpQueue);
	U_Unknown(STurntable, msPrioritised);
	M_Embedded(mapCopied);
	M_Embedded(mapCopies);
}


void CSculptBaker::Free(void) {}


Ptr<CSculptQueue> CSculptBaker::GetQueue(void) const { return mpQueue; }


//////////////////////////////////////////////////////////////////////////
//
// Bakes are pQueue's to make from now, and every object is asked for
// again from it.  Given a started one, the objects leave the drawn scene
// until the queue has made theirs, so that nothing asks a stack for a
// mesh, which it would make then and there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::SetQueue(Ptr<CSculptQueue> pQueue)
{
	mpQueue = pQueue;
	if (mpQueue->IsStarted())
	{
		mpBuilder->TakeOutOfScene();
	}
	BakeAll(mpBuilder->IsCoarse());
}


//////////////////////////////////////////////////////////////////////////
//
// What the window would have called: the whole bake still to come, and
// the next look at what was made.  A started queue finishes what it was
// given all the same, as it holds the jobs itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::CancelPosted(void) { mpcPage->GetWindow()->CancelPosted(this); }


void CSculptBaker::Mark(Ptr<CSculptBuilt> pBuilt) { pBuilt->mbToAsk = true; }


//////////////////////////////////////////////////////////////////////////
//
// Every one that has pMaterial in some slot.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::MarkMaterial(Ptr<CSculptMaterial> pMaterial)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		if (pBuilt->mpObject->HasMaterial(&pMaterial))
		{
			Mark(pBuilt);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those whose stacks the Modify tab shows.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::MarkModified(void)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		if (pBuilt->mbModified)
		{
			Mark(pBuilt);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's marked is baked as it is now, coarsely with bCoarse, and whole
// once nothing has changed for a while.  Nothing's done if nothing is
// marked.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::BakeMarked(bool bCoarse)
{
	if (mpBuilder->IsMarked())
	{
		AskForMarked(bCoarse, false);
	}
}


void CSculptBaker::BakeAll(bool bCoarse)
{
	size	i;

	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		Mark(mpBuilder->GetBuilt(i));
	}
	AskForMarked(bCoarse, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing has changed for a while: every object last asked for at the
// coarse density is baked at the whole one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::BakeFine(void)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	if (!mpBuilder->IsCoarse())
	{
		return;
	}
	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		if (pBuilt->mbCoarseAsked)
		{
			Mark(pBuilt);
		}
	}
	AskForMarked(false, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The queue is asked for a job for each that's marked, and for those that
// read them, and theirs (AskFor), what is read before what reads it, and
// what it has made is shown.  If any is left coarse the whole ones are
// posted for SCULPT_FINE_PAUSE from now, in place of any already posted;
// that may be so of a whole bake too, as a reader is coarse if what it
// read was.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::AskForMarked(bool bCoarse, bool bUnchanged)
{
	Ptr<CSculptBuilt>	pBuilt;
	size				i;
	int32				iDepth;

	CancelPosted();
	FindInView();
	mpBuilder->FindReads();
	mpBuilder->MarkReaders();
	for (iDepth = 0; iDepth <= mpBuilder->GetDeepest(); iDepth++)
	{
		for (i = 0; i < mpBuilder->NumBuilt(); i++)
		{
			pBuilt = mpBuilder->GetBuilt(i);
			if (pBuilt->mbToAsk && (pBuilt->miDepth == iDepth))
			{
				pBuilt->mbToAsk = false;
				AskFor(pBuilt, bCoarse, bUnchanged);
			}
		}
	}
	mapCopied.RemoveAll();
	mapCopies.RemoveAll();
	if (mpBuilder->IsCoarse())
	{
		mpcPage->GetWindow()->PostAfter(SCULPT_FINE_PAUSE, this, &CSculptBaker::BakeFine);
	}
	ShowBaked();
}


//////////////////////////////////////////////////////////////////////////
//
// The queue is asked for a job for pBuilt's CSculptObject as it is now.
// With no shape and no mesh of its own there's nothing to make, and
// nothing asked for earlier is shown; nor is anything made of a
// compound's operand but the shape its compound reads, which is asked for
// after it (CSculptBuilder::MarkReaders).  bUnchanged, nothing has changed
// since the last job was asked for (Give).
//
// A base that reads what is made of others (CSculptBase::ReadsMade) has
// its shape made by the maker, from the jobs the builder gives the job
// (GiveReads): none is made here, and its bounds aren't known.  If one of
// those jobs is coarse the job is too, and the whole ones are posted; if
// one has nothing to read, or a read of the base's was refused as a
// ring, there's nothing to make.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::AskFor(Ptr<CSculptBuilt> pBuilt, bool bCoarse, bool bUnchanged)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptBase>	pBase;
	Ptr<CShape>			pShape;
	Ptr<CSculptJob>		pJob;
	bool				bReadCoarse;

	pObject = pBuilt->mpObject;
	pBase = pObject->mpBase;
	mpBuilder->Sync(pBuilt);
	if (pBuilt->mbOperand)
	{
		pShape = pBase->MakeShape();
		mpBuilder->KeepOperand(pBuilt, &pShape);
		ShowShape(pObject, pShape);
		return;
	}

	bReadCoarse = false;
	if (pBuilt->mbRing || (pBase->ReadsMade() && !mpBuilder->HasReads(pBuilt, &bReadCoarse)))
	{
		mpBuilder->NothingToMake(pBuilt);
		return;
	}
	pShape = MakeShape(pBase);
	pJob = DescribeJob(pBuilt, pShape, (bCoarse && IsBaked(pObject)) || bReadCoarse);
	ShowShape(pObject, pShape);
	if (pShape.IsNull() && !pBase->ReadsMade() && (pBase->MakesCopies() || CSculptStack::GetShapeEditor(&pBuilt->mpEditor).IsNotNull()))
	{
		mpBuilder->NothingToMake(pBuilt);
		if (pObject == mpcPage->GetCurrentObject())
		{
			mpcPage->ShowStatus();
		}
		return;
	}
	Give(pBuilt, pJob, pShape, bUnchanged);
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, pBuilt's as it's described, is given what it reads, a copy of the
// modifiers and its CSculptObject's priority, and the queue is asked for
// it.  The shape's bounds are kept for finding it again; a scatter's has no
// surface to go over with nothing it reads, and is of no mesh, so its
// bounds are for the builder to find (CSculptBuilder::FindCopies).
// bUnchanged, if the last job asked for was a coarse one and still waits,
// it's left to be shown before this, the whole one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::Give(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CShape> pShape, bool bUnchanged)
{
	Ptr<CSculptJob>	pBefore;

	if (pBuilt->mpObject->mpBase->ReadsMade())
	{
		mpBuilder->GiveReads(pBuilt, pJob);
	}
	pJob->CopyModifiers(&pBuilt->mpEditor);
	if (!pBuilt->mpObject->mpBase->MakesCopies())
	{
		FindBounds(pBuilt, pJob, pShape);
	}
	pJob->miPriority = GetPriority(pBuilt);
	pJob->mbHidden = pBuilt->mbAllHidden;
	if (bUnchanged && !pJob->mbCoarse && pBuilt->mpAsked.IsNotNull() && pBuilt->mpAsked->mbCoarse)
	{
		pBefore = pBuilt->mpAsked;
	}
	mpBuilder->Asked(pBuilt, pJob, pBefore);
	mpQueue->Ask(pJob, pBefore);
}


//////////////////////////////////////////////////////////////////////////
//
// False if nothing is baked for pObject, and what's made of it is the same
// at either density: it's made whole at once.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptBaker::IsBaked(Ptr<CSculptObject> pObject)
{
	if (pObject->mpBase->MakesCopies())
	{
		return false;
	}
	return pObject->HasAnyMaterial() || (dynamic_cast<CSculptGeneratorBase*>(&pObject->mpBase) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What pBase is meshed from here: NULL if a maker makes it, from what it
// reads, and for one that can't be meshed, a compound of half spaces alone.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptBaker::MakeShape(Ptr<CSculptBase> pBase)
{
	Ptr<CShape>	pShape;

	if (pBase->ReadsMade())
	{
		return NULL;
	}
	pShape = pBase->MakeShape();
	if (pShape.IsNotNull() && !HasSculptEnds(&pShape))
	{
		return NULL;
	}
	return pShape;
}


//////////////////////////////////////////////////////////////////////////
//
// The Modify tab says what pObject's shape is, if it's the current object's,
// and whether its material repeats on a tile, as either may have changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::ShowShape(Ptr<CSculptObject> pObject, Ptr<CShape> pShape)
{
	if (pObject == mpcPage->GetCurrentObject())
	{
		mpcPage->GetModifyPanel()->ShowTile();
		mpcPage->ShowShapeInStack(pShape);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A job for pBuilt's CSculptObject, whose shape is pShape, of its materials'
// surfaces for a job to read (GetJobSurface).  An object of several slots
// gives the job what each is baked with.  A base that keeps a mesh has that
// made of it, its shape, if any, only weathering it.  Its editor is given
// the job's settings (CSculptJob::Apply).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptBaker::DescribeJob(Ptr<CSculptBuilt> pBuilt, Ptr<CShape> pShape, bool bCoarse)
{
	Ptr<CSculptObject>	pObject;
	Ptr<CSculptBase>	pBase;
	Ptr<CShape>			pMeshed;  //What it's meshed from, or has its normals from.
	Ptr<CShape>			pInside;
	Ptr<CSculptGraph>	pGraph;
	Ptr<CSolidTexture>	pSurface;
	Ptr<CSculptJob>		pJob;
	float32				fDisplacement;
	bool				bOwnMesh;
	bool				bDisplaced;

	pObject = pBuilt->mpObject;
	pBase = pObject->mpBase;
	pMeshed = pBase->GetMesh().IsNotNull() ? Ptr<CShape>() : pShape;
	pInside = pBase->HasInside() ? pShape : Ptr<CShape>();
	pGraph = mpcPage->GetGraph(pObject->GetMaterial());
	fDisplacement = (pGraph.IsNotNull() && pBase->CanBeDisplaced()) ? pGraph->GetOutput()->mfDisplacement : 0.0f;
	pSurface = MakeRepeat(pBase, GetJobSurface(pGraph, pInside));
	pJob = DescribeBake(pMeshed, pObject->GetMaterial(), pSurface, fDisplacement, pBuilt->mpEditor, bCoarse);
	if (pBase->NumMeshSlots() > 1)
	{
		DescribeSlots(pJob, pObject, pInside);
	}

	bOwnMesh = CSculptStack::GetShapeEditor(&pBuilt->mpEditor).IsNull();
	bDisplaced = (pJob->mpShape != pMeshed);
	if (bOwnMesh && !bDisplaced)
	{
		pJob->mpSource = pBase;
	}
	if (CSculptStack::SetDisplaced(&pBuilt->mpEditor, bOwnMesh && bDisplaced) && pBuilt->mbModified)
	{
		mpcPage->ShowStacksApplied();
	}
	pJob->Apply(&pBuilt->mpEditor);
	if (pBase->ReadsMade())
	{
		pJob->SetReads(pBase, fDisplacement);
	}
	return pJob;
}


//////////////////////////////////////////////////////////////////////////
//
// A bake of pShape, a CSculptObject's base's, displaced by pSurface, its
// material's surface (the page's own or a copy), fDisplacement times its
// height averaged over the smallest cell it's meshed with
// (CSculptJob::Displace), and pSurface baked as the panel says at
// pMaterial's density, or a share of it for a coarse one, and no larger than
// its largest image.  pMaterial and pSurface are NULL for an object with
// none.  Only the baked show has relief, as a channel's greys and the colour
// alone are the texture's own.  A light of no length leaves pEditor's bake's
// as it was.  The shape is meshed as pEditor's base row says, the
// CSculptObject's editor's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptJob> CSculptBaker::DescribeBake(Ptr<CShape> pShape, Ptr<CSculptMaterial> pMaterial, Ptr<CSolidTexture> pSurface, float32 fDisplacement, Ptr<CMeshEditor> pEditor, bool bCoarse)
{
	SFloat32Vec3					sLight;
	float32							fShare;
	Ptr<CSculptJob>					pBake;
	Ptr<CSculptMaterialProperties>	pImage;
	ESculptShow						eShow;

	eShow = mpcPage->GetBakedShow();
	pImage = OTMalloc<CSculptMaterialProperties>(pMaterial);
	if (!mpcPage->GetPanel()->GetUnitLight(&sLight))
	{
		sLight = CSculptStack::GetBake(&pEditor)->msLight;
	}
	fShare = bCoarse ? SCULPT_COARSE_SHARE : 1.0f;
	pBake = OTMalloc<CSculptJob>(CSculptJob::Displace(pShape, pSurface, fDisplacement, CSculptStack::GetMeshing(&pEditor)->mfSmallest), MakeBaked(pSurface),
			pImage->mfTexelsPerUnit * fShare,
			bCoarse ? 1 : mpcPage->GetPanel()->GetSamples(),  //A coarse bake is to see a change as it's made: one sample a texel.
			(eShow == SSH_Baked) ? mpcPage->GetPanel()->GetRelief() : 0.0f, &sLight, bCoarse,
			(eShow == SSH_LitBumps) ? SBN_Bumps : ((eShow == SSH_Normals) ? SBN_Colours : SBN_None));
	pBake->miLargestImage = pImage->miLargestImage;
	pBake->mbTwoSided = pImage->mbTwoSided;
	pBake->mfDensityShare = fShare;
	pBake->mpDisplacing = pSurface;
	pBake->CopyMeshing(&pEditor);
	return pBake;
}


//////////////////////////////////////////////////////////////////////////
//
// pJob is given what each of pObject's slots is baked with, shown as the
// job's own texture is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::DescribeSlots(Ptr<CSculptJob> pJob, Ptr<CSculptObject> pObject, Ptr<CShape> pInside)
{
	Ptr<CSculptMaterialProperties>	pImage;
	Ptr<CSolidTexture>				pSurface;
	int32							i;

	for (i = 0; i < pObject->NumSlots(); i++)
	{
		pSurface = GetJobSurface(mpcPage->GetGraph(pObject->GetMaterial(i)), pInside);
		pImage = OTMalloc<CSculptMaterialProperties>(pObject->GetMaterial(i));
		pJob->mapSlots.Add(OTMalloc<CSculptJobSlot>(MakeBaked(pSurface), pSurface, pImage->mfTexelsPerUnit * pJob->mfDensityShare, pImage->miLargestImage, pImage->mbTwoSided));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pGraph's surface for a job to bake: NULL for no graph.  One that
// weathers is a copy of the job's own, given pInside, the shape of
// something with an inside (NULL for none, and it's baked as something
// flat).  With a started queue any other is a copy too, which nothing
// changes while a maker reads it: the jobs asked for together share it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptBaker::GetJobSurface(Ptr<CSculptGraph> pGraph, Ptr<CShape> pInside)
{
	Ptr<CSculptGraph>	pOwn;
	size				i;

	if (pGraph.IsNull())
	{
		return NULL;
	}
	if (pInside.IsNotNull() && pGraph->NeedsShape())
	{
		pOwn = pGraph->Copy(Lifetime());
		pOwn->GiveShape(pInside);
		return pOwn->GetSurface();
	}
	if (!mpQueue->IsStarted())
	{
		return pGraph->GetSurface();
	}
	for (i = 0; i < mapCopied.NumElements(); i++)
	{
		if (mapCopied.Get(i) == pGraph)
		{
			return mapCopies.Get(i)->GetSurface();
		}
	}
	pOwn = pGraph->Copy(Lifetime());
	mapCopied.Add(pGraph);
	mapCopies.Add(pOwn);
	return pOwn->GetSurface();
}


//////////////////////////////////////////////////////////////////////////
//
// What's baked of pSurface, a material's surface: it, or for one of its
// channels a grey of that channel of it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptBaker::MakeBaked(Ptr<CSolidTexture> pSurface)
{
	if (pSurface.IsNull())
	{
		return NULL;
	}
	switch (mpcPage->GetBakedShow())
	{
	case SSH_Height:	return OTMalloc<CSolidChannel>(SCH_Height, pSurface);
	case SSH_Shine:		return OTMalloc<CSolidChannel>(SCH_Shine, pSurface);
	case SSH_Gloss:		return OTMalloc<CSolidChannel>(SCH_Gloss, pSurface);
	case SSH_Glow:		return OTMalloc<CSolidChannel>(SCH_Glow, pSurface);
	default:			return pSurface;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pSurface repeating as pBase does, or as it is on one that doesn't.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptBaker::MakeRepeat(Ptr<CSculptBase> pBase, Ptr<CSolidTexture> pSurface)
{
	SSolidPeriod	sPeriod;
	bool			bBlended;

	if (pSurface.IsNull() || !pBase->GetTilePeriod(&sPeriod, &bBlended))
	{
		return pSurface;
	}
	return OTMalloc<CSculptRepeater>(&sPeriod)->Make(pSurface);
}


//////////////////////////////////////////////////////////////////////////
//
// Its base's, as the modifiers pJob has move it, or none while the base
// can't say: they're known once it's made.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::FindBounds(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob, Ptr<CShape> pShape)
{
	SFloat32Bounds	sBase;
	SFloat4x4		sXForms;

	pBuilt->msBounds.Init();
	if (pBuilt->mpObject->mpBase->GetBounds(&pShape, &sBase))
	{
		CSculptStack::GetXForms(&pJob->mapModifiers, &sXForms);
		pBuilt->msBounds.AddTransformed(&sBase, &sXForms);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the queue has made is shown (CSculptBuilder::ShowMade), and the
// page says so (CSculptPage::BakesShown).  The waiting jobs' priorities are
// as the view is now.  Looked for again, while any is still to make.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::ShowBaked(void)
{
	bool	bShown;

	Prioritise();
	bShown = mpBuilder->ShowMade(!mpQueue->IsStarted());
	if (mpBuilder->IsMaking())
	{
		mpcPage->GetWindow()->PostAfter(SCULPT_BAKED_PAUSE, this, &CSculptBaker::ShowBaked);
	}
	mpcPage->BakesShown(bShown);
}


//////////////////////////////////////////////////////////////////////////
//
// pBuilt's job's priority: SCULPT_JOB_IN_VIEW if some object of it was in
// the view at the last FindInView, and SCULPT_JOB_CURRENT if it's a
// selected object's.
//
//////////////////////////////////////////////////////////////////////////
int32 CSculptBaker::GetPriority(Ptr<CSculptBuilt> pBuilt)
{
	int32	iPriority;

	iPriority = 0;
	if (pBuilt->mbInView)
	{
		iPriority += SCULPT_JOB_IN_VIEW;
	}
	if (pBuilt->mbModified)
	{
		iPriority += SCULPT_JOB_CURRENT;
	}
	return iPriority;
}


//////////////////////////////////////////////////////////////////////////
//
// Which CSculptObjects are in the view as it is now, and which hidden
// (CSculptBuilder::FindInView), for their jobs' priorities.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::FindInView(void)
{
	SInt32Vec2	sSize;

	msPrioritised = mpcPage->GetView()->GetDraw()->GetView();
	sSize = mpcPage->GetView()->GetActualSize();
	mpBuilder->FindInView(&msPrioritised, sSize.x, sSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The view moved since the waiting jobs' priorities were found, or with
// bShown what's shown changed: they're found again, so what is in view now
// is made first.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::Prioritise(bool bShown)
{
	STurntable			sView;
	Ptr<CSculptBuilt>	pBuilt;
	size				i;

	sView = mpcPage->GetView()->GetDraw()->GetView();
	if (!bShown && (memcmp(&sView, &msPrioritised, sizeof(STurntable)) == 0))
	{
		return;
	}
	FindInView();
	for (i = 0; i < mpBuilder->NumBuilt(); i++)
	{
		pBuilt = mpBuilder->GetBuilt(i);
		PrioritiseJob(pBuilt, pBuilt->mpAsked);
		PrioritiseJob(pBuilt, pBuilt->mpBefore);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pJob, one of pBuilt's or NULL, has pBuilt's priority if it still waits.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBaker::PrioritiseJob(Ptr<CSculptBuilt> pBuilt, Ptr<CSculptJob> pJob)
{
	if (pJob.IsNotNull() && (pJob->GetState() == SJS_Waiting))
	{
		mpQueue->SetPriority(pJob, GetPriority(pBuilt), pBuilt->mbAllHidden);
	}
}

