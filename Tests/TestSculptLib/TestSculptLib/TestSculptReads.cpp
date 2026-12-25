/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Atomic.h"
#include "BaseLib/Float32Bounds.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Sphere.h"
#include "SculptLib/SculptBuilder.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptQueue.h"
#include "SculptTestJobs.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_READS_TEXELS	4.0f	//A unit, at the whole density.
#define TEST_SCULPT_READS_GROWTH	1.5f	//A reading base's sphere's radius, of half the longest side of what it reads.
#define TEST_SCULPT_READS_TOLERANCE	0.06f	//Of a radius, as a share: a mesh's points lie a little inside its shape.
#define TEST_SCULPT_READS_CHANGES	24		//Of TestSculptReadsReplaced's first object, without waiting.
#define TEST_SCULPT_READS_MAKERS	4


//How many times a CTestSculptReadingBase made its shape from what it read, and how many of those found it not made.
static int32	giTestSculptReadsMade;
static int32	giTestSculptReadsUnready;


//A base for the tests: a sphere about what it reads, TEST_SCULPT_READS_GROWTH times as big.  It
//reads one CSculptObject: its settings (its base's shape, read on the thread that describes the job) or its mesh, made
//(read on the maker's thread, once made).
class CTestSculptReadingBase : public CSculptBase
{
CONSTRUCTABLE(CTestSculptReadingBase);
DESTRUCTABLE(CTestSculptReadingBase);
public:
	Ptr<CSculptObject>	mpRead;
	int32				miKind;  //An ESculptRead.

	void					Init(void) { Init(NULL, SR_Made); }
	void					Init(Ptr<CSculptObject> pRead, ESculptRead eKind) { PreInit(); CSculptBase::Init(); mpRead = pRead; miKind = eKind; PostInit(); }
	void					Class(void) override { CSculptBase::Class(); M_Pointer(mpRead); U_Int32(miKind); }
	void					Free(void) override {}
	bool					MakesMesh(void) override { return true; }
	const char*				GetKindName(void) override { return "Reader"; }
	size					NumReads(void) override { return mpRead.IsNull() ? 0 : 1; }
	Ptr<CSculptObject>		GetRead(size uiRead) override { return mpRead; }
	ESculptRead				GetReadKind(size uiRead) override { return (ESculptRead)miKind; }
	Ptr<CShape>				MakeShape(void) override;
	Ptr<CShape>				MakeShapeFrom(CSculptJob* pcJob) override;
	static Ptr<CShape>		MakeAbout(SFloat32Bounds* psBounds);
};


//////////////////////////////////////////////////////////////////////////
//
// A sphere about psBounds' centre, TEST_SCULPT_READS_GROWTH times half
// their longest side in radius; NULL for none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CTestSculptReadingBase::MakeAbout(SFloat32Bounds* psBounds)
{
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sSize;
	float32			fLongest;

	if (psBounds->IsEmpty())
	{
		return NULL;
	}
	psBounds->GetCenter(&sCentre);
	psBounds->GetSize(&sSize);
	fLongest = (sSize.x > sSize.y) ? sSize.x : sSize.y;
	fLongest = (sSize.z > fLongest) ? sSize.z : fLongest;
	return OTMalloc<CSphere>(&sCentre, fLongest * 0.5f * TEST_SCULPT_READS_GROWTH);
}


//////////////////////////////////////////////////////////////////////////
//
// Reading settings: about the shape of the base read.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CTestSculptReadingBase::MakeShape(void)
{
	Ptr<CShape>		pShape;
	SFloat32Bounds	sBounds;

	if (mpRead.IsNull() || mpRead->mpBase.IsNull())
	{
		return NULL;
	}
	pShape = mpRead->mpBase->MakeShape();
	if (pShape.IsNull())
	{
		return NULL;
	}
	pShape->GetBounds(&sBounds);
	return MakeAbout(&sBounds);
}


//////////////////////////////////////////////////////////////////////////
//
// Reading what is made: about the mesh made of the object read, on the
// maker's thread.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CTestSculptReadingBase::MakeShapeFrom(CSculptJob* pcJob)
{
	Ptr<CMesh>		pMesh;
	SFloat32Bounds	sBounds;
	int				i;

	AtomicAdd(&giTestSculptReadsMade, 1);
	if (!pcJob->IsReady())
	{
		AtomicAdd(&giTestSculptReadsUnready, 1);
	}
	pMesh = pcJob->GetMade(0);
	if (pMesh.IsNull())
	{
		return NULL;
	}
	sBounds.Init();
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		sBounds.Add(pMesh->GetPosition(i));
	}
	return MakeAbout(&sBounds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptReadsNoTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The window runs until its page, pvData, has nothing coarse shown and
// nothing to make: the whole jobs the page posts are asked for, and
// shown, at its ticks.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptReadsWholeTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	CSculptPage*	pcPage;

	pcPage = *(CSculptPage**)pvData;
	if ((pcPage == NULL) || (iTick > 2000 * TEST_SCULPT_WAIT_SCALE))
	{
		return false;
	}
	return pcPage->GetBuilder()->IsMaking() || pcPage->GetBuilder()->IsCoarse();
}


//////////////////////////////////////////////////////////////////////////
//
// Half the longest side of what is shown of pObject; 0 for nothing.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestSculptReadsRadius(Ptr<CSculptPage> pPage, Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilt>	pBuilt;
	Ptr<CMesh>			pMesh;
	SFloat32Bounds		sBounds;
	SFloat32Vec3		sSize;
	float32				fLongest;
	int					i;

	pBuilt = pPage->GetBuilder()->FindBuilt(pObject);
	if (pBuilt.IsNull() || pBuilt->mpMade.IsNull() || pBuilt->mpMade->mpMesh.IsNull())
	{
		return 0.0f;
	}
	pMesh = pBuilt->mpMade->mpMesh;
	sBounds.Init();
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		sBounds.Add(pMesh->GetPosition(i));
	}
	sBounds.GetSize(&sSize);
	fLongest = (sSize.x > sSize.y) ? sSize.x : sSize.y;
	fLongest = (sSize.z > fLongest) ? sSize.z : fLongest;
	return fLongest * 0.5f;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is shown of pObject is fExpected in radius, near enough.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptReadsIs(Ptr<CSculptPage> pPage, Ptr<CSculptObject> pObject, float32 fExpected)
{
	float32	fRadius;

	fRadius = TestSculptReadsRadius(pPage, pObject);
	return (fRadius > fExpected * (1.0f - TEST_SCULPT_READS_TOLERANCE)) && (fRadius < fExpected * (1.0f + TEST_SCULPT_READS_TOLERANCE));
}


//////////////////////////////////////////////////////////////////////////
//
// What the page's queue has made is shown, until nothing is left to
// make: false if something still is after ten seconds
// (TEST_SCULPT_WAIT_SCALE times that under ThreadSanitizer).
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptReadsWait(Ptr<CSculptPage> pPage)
{
	int32	i;

	for (i = 0; i < 10000 * TEST_SCULPT_WAIT_SCALE; i++)
	{
		pPage->GetBuilder()->ShowMade(true);
		if (!pPage->GetBuilder()->IsMaking())
		{
			return true;
		}
		ThreadSleep(1);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A page whose queue has no thread, its current object a sphere of a
// material with no displacement.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptPage> TestSculptReadsPage(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours)
{
	Ptr<CSculptPage>	pPage;

	pPage = SculptTestPage(pWindow, psLook, pFontColours, false);
	pPage->SetTexelsPerUnit(TEST_SCULPT_READS_TEXELS);
	pPage->GetNodes()->GetGraph()->GetOutput()->mfDisplacement = 0.0f;
	pWindow->SetContainer(pPage);
	pWindow->Layout();
	pPage->ApplyBase(pPage->GetCurrent()->mpObject, OPMalloc<CTestSculptShapeBase>(STS_Sphere));
	return pPage;
}


//////////////////////////////////////////////////////////////////////////
//
// A new object of a new CSculptObject of pBase, of the current object's
// material, fX along from it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptObject> TestSculptReadsAdd(Ptr<CSculptPage> pPage, Ptr<CSculptBase> pBase, float32 fX)
{
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	SFloat32Vec3			sPosition;

	pObject = OPMalloc<CSculptObject>(pBase, OPMalloc<CSculptModifiers>(), pPage->GetCurrent()->mpObject->GetMaterial());
	pInstance = pPage->AddObject(NULL, pObject, Ptr<CSculptInstance>());
	sPosition.Init(fX, 0.0f, 0.0f);
	pPage->PlaceObject(pInstance, &sPosition, NULL, NULL);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every object of pObject is in the drawn scene.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptReadsInScene(Ptr<CSculptPage> pPage, Ptr<CSculptObject> pObject)
{
	Ptr<CSculptBuilder>	pBuilder;
	Ptr<CSculptPlaced>	pPlaced;
	size				i;
	bool				bAny;

	pBuilder = pPage->GetBuilder();
	bAny = false;
	for (i = 0; i < pBuilder->NumPlaced(); i++)
	{
		pPlaced = pBuilder->GetPlaced(i);
		if (pPlaced->mpInstance->mpObject == pObject)
		{
			if (!pPlaced->mbInScene)
			{
				return false;
			}
			bAny = true;
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// A chain of three, each reading the mesh made of the one before: what
// is read is made first, with the page's queue unthreaded (in the order
// asked) and then started with TEST_SCULPT_READS_MAKERS makers; the
// builder finds the depths; a coarse result read makes its reader
// coarse, and the whole ones read the whole; a change to the first
// runs down the chain.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptReadsChain(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptBuilder>			pBuilder;
		Ptr<CSculptQueue>			pQueue;
		Ptr<CSculptObject>			pFirst;
		Ptr<CSculptObject>			pSecond;
		Ptr<CSculptObject>			pThird;
		Ptr<CSculptBuilt>			pThirdBuilt;
		SDialogLook					sLook;
		size						uiThreadErrors;
		CSculptPage*				pcPage;

		giTestSculptReadsMade = 0;
		giTestSculptReadsUnready = 0;
		uiThreadErrors = ObjectsNumThreadErrors();
		pcPage = NULL;
		pWindow = SculptTestWindow(pFactory, 800, 600, TestSculptReadsWholeTick, &pcPage);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptReadsPage(pWindow, &sLook, pFontColours);
		pBuilder = pPage->GetBuilder();

		//Unthreaded: each made as it's asked for, what is read first.
		pFirst = pPage->GetCurrent()->mpObject;
		pSecond = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Made), 3.0f);
		pThird = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pSecond, SR_Made), 6.0f);
		AssertTrue(TestSculptReadsWait(pPage));
		AssertTrue(TestSculptReadsIs(pPage, pFirst, 1.0f));
		AssertTrue(TestSculptReadsIs(pPage, pSecond, 1.5f));
		AssertTrue(TestSculptReadsIs(pPage, pThird, 2.25f));
		AssertTrue(TestSculptReadsInScene(pPage, pThird));
		pThirdBuilt = pBuilder->FindBuilt(pThird);
		AssertInt(2, pThirdBuilt->miDepth);
		AssertInt(2, pBuilder->GetDeepest());
		AssertSize(1, pThirdBuilt->mapReads.NumElements());
		AssertSize(0, pThirdBuilt->mapReaders.NumElements());
		AssertSize(1, pBuilder->FindBuilt(pFirst)->mapReaders.NumElements());
		AssertTrue(pThirdBuilt->mpMade->mbCoarse);  //Added, so asked for coarsely, as what it read was.
		AssertTrue(pThirdBuilt->mpMade->mpBase.IsNotNull());
		AssertSize(0, pThirdBuilt->mpMade->mapRead.NumElements());  //Let go of once shown.
		AssertInt(2, giTestSculptReadsMade);
		AssertInt(0, giTestSculptReadsUnready);

		//Threaded: every object asked for again, coarsely as last asked, then whole at the window's ticks, each reader
		//reading the whole.
		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start(TEST_SCULPT_READS_MAKERS));
		pPage->GetBaker()->SetQueue(pQueue);
		pcPage = &pPage;
		pWindow->Show();
		AssertFalse(pPage->GetBuilder()->IsMaking());
		AssertFalse(pPage->GetBuilder()->IsCoarse());
		AssertFalse(pBuilder->FindBuilt(pFirst)->mbCoarseShown);
		AssertFalse(pBuilder->FindBuilt(pSecond)->mbCoarseShown);
		AssertFalse(pThirdBuilt->mbCoarseShown);
		AssertFalse(pThirdBuilt->mpMade->mbCoarse);
		AssertTrue(TestSculptReadsIs(pPage, pThird, 2.25f));
		AssertTrue(giTestSculptReadsMade >= 6);

		//A change to the first runs down the chain: a box's longest side is 1.6.
		pPage->ApplyBase(pFirst, OPMalloc<CTestSculptShapeBase>(STS_Box));
		AssertTrue(TestSculptReadsWait(pPage));
		AssertTrue(TestSculptReadsIs(pPage, pFirst, 0.8f));
		AssertTrue(TestSculptReadsIs(pPage, pSecond, 1.2f));
		AssertTrue(TestSculptReadsIs(pPage, pThird, 1.8f));
		AssertInt(0, giTestSculptReadsUnready);

		pcPage = NULL;
		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
		pThirdBuilt = NULL;
		pFirst = NULL;
		pSecond = NULL;
		pThird = NULL;
		pBuilder = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A base that reads another's settings has its shape made when its job
// is described, from them: its job reads no job, and a change to what it
// reads makes it again.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptReadsSettings(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptObject>			pFirst;
		Ptr<CSculptObject>			pSecond;
		SDialogLook					sLook;

		giTestSculptReadsMade = 0;
		pWindow = SculptTestWindow(pFactory, 800, 600, TestSculptReadsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptReadsPage(pWindow, &sLook, pFontColours);

		pFirst = pPage->GetCurrent()->mpObject;
		pSecond = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Settings), 3.0f);
		AssertTrue(TestSculptReadsWait(pPage));
		AssertTrue(TestSculptReadsIs(pPage, pSecond, 1.5f));
		AssertTrue(pPage->GetBuilder()->FindBuilt(pSecond)->mpMade->mpBase.IsNull());
		AssertInt(1, pPage->GetBuilder()->FindBuilt(pSecond)->miDepth);

		pPage->ApplyBase(pFirst, OPMalloc<CTestSculptShapeBase>(STS_Box));
		AssertTrue(TestSculptReadsWait(pPage));
		AssertTrue(TestSculptReadsIs(pPage, pSecond, 1.2f));
		AssertInt(0, giTestSculptReadsMade);

		pFirst = NULL;
		pSecond = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A read that would close a ring: WouldRing says so beforehand, for an
// object reading itself and for one reading what reads it, and not for
// one reading something else.  Made all the same, it's refused and
// logged, nothing is made of the object nor of what reads it, until it
// reads nothing that reads it again.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptReadsRing(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptBuilder>			pBuilder;
		Ptr<CSculptObject>			pFirst;
		Ptr<CSculptObject>			pSecond;
		Ptr<CSculptObject>			pThird;
		Ptr<CSculptObject>			pOther;
		SDialogLook					sLook;
		SLogConfig					sLogConfig;

		pWindow = SculptTestWindow(pFactory, 800, 600, TestSculptReadsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptReadsPage(pWindow, &sLook, pFontColours);
		pBuilder = pPage->GetBuilder();

		pFirst = pPage->GetCurrent()->mpObject;
		pSecond = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Made), 3.0f);
		pThird = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pSecond, SR_Made), 6.0f);
		pOther = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptShapeBase>(STS_Box), -3.0f);
		AssertTrue(TestSculptReadsWait(pPage));

		AssertTrue(pBuilder->WouldRing(pFirst, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Made)));
		AssertTrue(pBuilder->WouldRing(pFirst, OPMalloc<CTestSculptReadingBase>(pThird, SR_Made)));
		AssertTrue(pBuilder->WouldRing(pFirst, OPMalloc<CTestSculptReadingBase>(pThird, SR_Settings)));
		AssertTrue(pBuilder->WouldRing(pSecond, OPMalloc<CTestSculptReadingBase>(pThird, SR_Made)));
		AssertFalse(pBuilder->WouldRing(pFirst, OPMalloc<CTestSculptReadingBase>(pOther, SR_Made)));
		AssertFalse(pBuilder->WouldRing(pThird, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Made)));
		AssertTrue(pBuilder->Reads(pBuilder->FindBuilt(pThird), pBuilder->FindBuilt(pFirst)));
		AssertFalse(pBuilder->Reads(pBuilder->FindBuilt(pFirst), pBuilder->FindBuilt(pThird)));

		sLogConfig = gcLogger.SetSilent();
		pPage->ApplyBase(pFirst, OPMalloc<CTestSculptReadingBase>(pThird, SR_Made));
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(TestSculptReadsWait(pPage));
		AssertTrue(pBuilder->FindBuilt(pFirst)->mbRing);
		AssertSize(0, pBuilder->FindBuilt(pFirst)->mapReads.NumElements());
		AssertFalse(TestSculptReadsInScene(pPage, pFirst));
		AssertFalse(TestSculptReadsInScene(pPage, pSecond));
		AssertFalse(TestSculptReadsInScene(pPage, pThird));
		AssertTrue(TestSculptReadsInScene(pPage, pOther));

		pPage->ApplyBase(pFirst, OPMalloc<CTestSculptReadingBase>(pOther, SR_Made));
		AssertTrue(TestSculptReadsWait(pPage));
		AssertFalse(pBuilder->FindBuilt(pFirst)->mbRing);
		AssertTrue(TestSculptReadsIs(pPage, pFirst, 1.2f));
		AssertTrue(TestSculptReadsIs(pPage, pSecond, 1.8f));
		AssertTrue(TestSculptReadsIs(pPage, pThird, 2.7f));
		AssertTrue(TestSculptReadsInScene(pPage, pThird));
		AssertInt(3, pBuilder->FindBuilt(pThird)->miDepth);

		pFirst = NULL;
		pSecond = NULL;
		pThird = NULL;
		pOther = NULL;
		pBuilder = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a chain of three, and of a fourth that reads it too,
// changed TEST_SCULPT_READS_CHANGES times without waiting, what is made
// shown now and then meanwhile, with TEST_SCULPT_READS_MAKERS makers: a
// result is replaced while a reader reads it.  Every maker reads what is
// made, and the end is what the last change makes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptReadsReplaced(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		Ptr<CSculptQueue>			pQueue;
		Ptr<CSculptObject>			pFirst;
		Ptr<CSculptObject>			pSecond;
		Ptr<CSculptObject>			pThird;
		Ptr<CSculptObject>			pFourth;
		SDialogLook					sLook;
		size						uiThreadErrors;
		int32						i;

		giTestSculptReadsMade = 0;
		giTestSculptReadsUnready = 0;
		uiThreadErrors = ObjectsNumThreadErrors();
		pWindow = SculptTestWindow(pFactory, 800, 600, TestSculptReadsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptReadsPage(pWindow, &sLook, pFontColours);

		AssertTrue(ObjectsLocking(true));
		pQueue = OTMalloc<CSculptQueue>((CJobs*)NULL);
		ORoot()->Add(pQueue);
		AssertTrue(pQueue->Start(TEST_SCULPT_READS_MAKERS));
		pPage->GetBaker()->SetQueue(pQueue);

		pFirst = pPage->GetCurrent()->mpObject;
		pSecond = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Made), 3.0f);
		pThird = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pSecond, SR_Made), 6.0f);
		pFourth = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pFirst, SR_Made), -3.0f);
		for (i = 0; i < TEST_SCULPT_READS_CHANGES; i++)
		{
			pPage->ApplyBase(pFirst, OPMalloc<CTestSculptShapeBase>(((i % 2) == 0) ? STS_Box : STS_Sphere));
			if ((i % 3) == 2)
			{
				pPage->GetBuilder()->ShowMade(true);
				ThreadSleep(i % 7);
			}
		}
		AssertTrue(TestSculptReadsWait(pPage));
		AssertTrue(TestSculptReadsIs(pPage, pFirst, 1.0f));  //The last change was to a sphere.
		AssertTrue(TestSculptReadsIs(pPage, pSecond, 1.5f));
		AssertTrue(TestSculptReadsIs(pPage, pThird, 2.25f));
		AssertTrue(TestSculptReadsIs(pPage, pFourth, 1.5f));
		AssertTrue(giTestSculptReadsMade >= 3);
		AssertInt(0, giTestSculptReadsUnready);
		AssertSize(0, pQueue->NumWaiting());

		pQueue->Stop();
		ORoot()->Remove(pQueue);
		pQueue = NULL;
		AssertTrue(ObjectsLocking(false));
		AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
		pFirst = NULL;
		pSecond = NULL;
		pThird = NULL;
		pFourth = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A generator's mesh is read as any other's: about a rock, and about it
// again once a setting of its is changed.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptReadsGenerator(void)
{
	ObjectsInit();
	{
		Ptr<CWinRefWindowFactory>	pFactory;
		Ptr<CWindow>				pWindow;
		Ptr<CFontColours>			pFontColours;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSculptPage>			pPage;
		SDialogLook					sLook;
		Ptr<CSculptObject>			pRock;
		Ptr<CSculptObject>			pReader;
		Ptr<CMeshModifier>			pSettings;
		float32						fRadius;

		pWindow = SculptTestWindow(pFactory, 1000, 700, TestSculptReadsNoTick, NULL);
		AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
		pPage = TestSculptReadsPage(pWindow, &sLook, pFontColours);
		pSettings = GetSculptKind(SculptGeneratorKind(SG_Rock))->fMakeSource(LT_Transient);
		pRock = TestSculptReadsAdd(pPage, MakeSculptBase(SculptGeneratorKind(SG_Rock)), 3.0f);
		pReader = TestSculptReadsAdd(pPage, OPMalloc<CTestSculptReadingBase>(pRock, SR_Made), 6.0f);
		pPage->GetBaker()->BakeFine();
		fRadius = TestSculptReadsRadius(pPage, pRock);
		AssertTrue(fRadius > 0.7f);
		AssertTrue(TestSculptReadsIs(pPage, pReader, fRadius * TEST_SCULPT_READS_GROWTH));

		pSettings->SetParameterValue(0, 2.0);
		pPage->ApplyBase(pRock, MakeSculptBase(SculptGeneratorKind(SG_Rock), &pSettings));
		pPage->GetBaker()->BakeFine();
		AssertFloat(fRadius * 2.0f, TestSculptReadsRadius(pPage, pRock), 1);
		AssertTrue(TestSculptReadsIs(pPage, pReader, TestSculptReadsRadius(pPage, pRock) * TEST_SCULPT_READS_GROWTH));

		pReader = NULL;
		pRock = NULL;
		pPage = NULL;
		sLook.Kill();
		pTheme = NULL;
		pFontColours = NULL;
		SculptTestWindowDone(pWindow, pFactory);
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptReads(void)
{
	int32	i;

	BeginTests();

	TestSculptReadsChain();
	TestSculptReadsSettings();
	TestSculptReadsRing();
	TestSculptReadsGenerator();
	for (i = 0; i < 5; i++)
	{
		TestSculptReadsReplaced();
	}

	TestStatistics();
}
