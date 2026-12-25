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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Define.h"
#ifdef LINUX_GNU
#include <unistd.h>
#else
#include "BaseLib/WindowsHeaders.h"
//As TestThreadMallocatorSpeed.cpp: kernel32's GetProcessMemoryInfo, so nothing more is linked.
#define PSAPI_VERSION 2
#include <psapi.h>
#endif // LINUX_GNU
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshRock.h"
#include "ProceduralLib/MeshScatter.h"
#include "ProceduralLib/MeshTree.h"
#include "SculptLib/SculptGenerator.h"
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptLib/SculptStartingMaterials.h"
#include "SculptTestJobs.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_GROWN_FOLDER	"Output" _FS_ "TestSculptGrown"
#define TEST_SCULPT_GROWN_FRAMES	20
#define TEST_SCULPT_GROWN_ROUNDS	10
#define TEST_SCULPT_GROWN_LOOKS		3
#define TEST_SCULPT_GROWN_STONE		2	//Of the starting materials.
#define TEST_SCULPT_GROWN_TREES		10
#define TEST_SCULPT_GROWN_CHANGES	12


//How the view shows the scene, each timed: as it is, with its edges over it, and as a wireframe.
static const char*	gaszTestSculptGrownLooks[TEST_SCULPT_GROWN_LOOKS] = { "lit", "edged", "wireframe" };


//A page as the app has it, whose bakes are made with every thread: what grown things take is measured on it, with
//SCULPT_GROWN_REPORT.  Its queue isn't started unless Start is called, so what's asked for is made then and there.
struct STestSculptGrown
{
	Ptr<CWinRefWindowFactory>	pFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CFontColours>			pFontColours;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CSculptPage>			pPage;
	Ptr<CSculptQueue>			pQueue;
	SDialogLook					sLook;
	CWorkerThreadJobs			cJobs;
	int64						iTicked;  //When its window was last ticked,
	int64						iTotal;  //and its frames since the first few.
	int64						iLongest;
	int32						iFrames;
	int32						iTimedFrom;  //The tick after which they're timed.
	int64						iDrawn;  //When the view was last drawn.
	int32						iLook;  //Which of gaszTestSculptGrownLooks the view has.
	int32						iChanges;  //How often the current tree was changed,
	int64						iChanged;  //when it last was, 0 once that's shown,
	size						uiChanged;  //the revision asked for,
	int64						iWaited;  //and how long the changes took to be shown.
	int64						iLongestWait;

	void					Init(bool bVulkan, SculptTestTickFunc fTick);
	void					Kill(void);
	void					Start(void);
	void					Stop(void);
	Ptr<CSculptInstance>	AddTree(int32 iSpecies);
	float64					MakeCoarse(void);
	float64					MakeWhole(void);
	void					Wait(void);
	void					Frames(void);
	void					Frame(int32 iTick);
	bool					NextLook(int32 iTick);
	void					Change(void);
};


//////////////////////////////////////////////////////////////////////////
//
// The frames, each drawn as if the scene had changed, of each look in
// turn.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptGrownTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptGrown*	psTest;

	psTest = (STestSculptGrown*)pvData;
	psTest->Frame(iTick);
	return (psTest->iFrames < TEST_SCULPT_GROWN_FRAMES) || psTest->NextLook(iTick);
}


//////////////////////////////////////////////////////////////////////////
//
// The current tree changed, and again as soon as each change is shown,
// as a setting dragged is, while others are made; then until every one
// is whole.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptGrownDragTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptGrown*	psTest;
	Ptr<CSculptBuilt>	pBuilt;
	int64				iWait;

	psTest = (STestSculptGrown*)pvData;
	psTest->Frame(iTick);
	pBuilt = psTest->pPage->GetBuilder()->FindBuilt(psTest->pPage->GetCurrent()->mpObject);
	if ((psTest->iChanged != 0) && (pBuilt->muiShown >= psTest->uiChanged))
	{
		iWait = GetDebugMicroseconds() - psTest->iChanged;
		psTest->iWaited += iWait;
		psTest->iLongestWait = (iWait > psTest->iLongestWait) ? iWait : psTest->iLongestWait;
		psTest->iChanged = 0;
	}
	if ((iTick > 4) && (psTest->iChanged == 0) && (psTest->iChanges < TEST_SCULPT_GROWN_CHANGES))
	{
		psTest->Change();
	}
	return (psTest->iChanges < TEST_SCULPT_GROWN_CHANGES) || psTest->pPage->GetBuilder()->IsCoarse() || psTest->pPage->GetBuilder()->IsMaking();
}


void STestSculptGrown::Init(bool bVulkan, SculptTestTickFunc fTick)
{
	iTicked = 0;
	iTotal = 0;
	iLongest = 0;
	iFrames = 0;
	iTimedFrom = 4;
	iDrawn = 0;
	iLook = 0;
	iChanges = 0;
	iChanged = 0;
	uiChanged = 0;
	iWaited = 0;
	iLongestWait = 0;
	cJobs.Init(NumSculptBakeThreads());
	pWindow = SculptTestWindow(pFactory, 1350, 900, fTick, this);
	AssertTrue(SculptTestLook(pWindow, &sLook, pFontColours, pTheme));
	pPage = OTMalloc<CSculptPage>(pWindow, &sLook, pFontColours, bVulkan);
	SculptTestOneView(pPage);
	pPage->GetBaker()->GetQueue()->SetJobs(&cJobs);
	pWindow->SetContainer(pPage);
	pWindow->Layout();
}


void STestSculptGrown::Kill(void)
{
	pPage->GetBaker()->GetQueue()->SetJobs(NULL);
	pPage = NULL;
	sLook.Kill();
	pTheme = NULL;
	pFontColours = NULL;
	SculptTestWindowDone(pWindow, pFactory);
	cJobs.Kill();
}


//The app's makers, which make what's asked for from now.
void STestSculptGrown::Start(void)
{
	AssertTrue(ObjectsLocking(true));
	pQueue = OTMalloc<CSculptQueue>(&cJobs);
	ORoot()->Add(pQueue);
	AssertTrue(pQueue->Start(SCULPT_QUEUE_MAKERS));
	pPage->GetBaker()->SetQueue(pQueue);
}


void STestSculptGrown::Stop(void)
{
	pQueue->Stop();
	ORoot()->Remove(pQueue);
	pQueue = NULL;
	AssertTrue(ObjectsLocking(false));
}


//A tree of a species with its materials, as choosing it in the Modify tab gives.
Ptr<CSculptInstance> STestSculptGrown::AddTree(int32 iSpecies)
{
	Ptr<CSculptInstance>	pTree;
	CArray<CSculptObject>	apTrees;

	pTree = pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree)), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
	pPage->SetCurrent(pTree);
	apTrees.Init();
	apTrees.Add(pTree->mpObject);
	pPage->UsePreset(&apTrees, SculptGeneratorKind(SG_Tree), iSpecies);
	apTrees.Kill();
	return pTree;
}


//Every object made again coarsely, as a change to one does: seconds.
float64 STestSculptGrown::MakeCoarse(void)
{
	int64	iStart;

	iStart = GetDebugMicroseconds();
	pPage->PanelChanged();
	return (GetDebugMicroseconds() - iStart) / 1000000.0;
}


//Then whole.
float64 STestSculptGrown::MakeWhole(void)
{
	int64	iStart;

	iStart = GetDebugMicroseconds();
	pPage->GetBaker()->BakeFine();
	return (GetDebugMicroseconds() - iStart) / 1000000.0;
}


//Until the makers have made what's asked for and it's shown, or five minutes have passed: it's a forest.
void STestSculptGrown::Wait(void)
{
	int32	i;

	for (i = 0; (i < 300000 * TEST_SCULPT_WAIT_SCALE) && pPage->GetBuilder()->IsMaking(); i++)
	{
		ThreadSleep(1);
		pPage->GetBuilder()->ShowMade(true);
	}
	AssertFalse(pPage->GetBuilder()->IsMaking());
}


void STestSculptGrown::Frames(void)
{
	pPage->GetView()->GetDraw()->ZoomExtents();
	pWindow->Show();
	AssertInt(TEST_SCULPT_GROWN_LOOKS, iLook);
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// This look's times are printed and the next is begun; false after the last.
//
//////////////////////////////////////////////////////////////////////////
bool STestSculptGrown::NextLook(int32 iTick)
{
	Ptr<CSceneCanvasDraw>	pDraw;

	pDraw = pPage->GetView()->GetDraw();
	printf("%s%s %.1f ms a frame, %.1f at the longest", (iLook == 0) ? "" : "; ", gaszTestSculptGrownLooks[iLook], iTotal / (iFrames * 1000.0), iLongest / 1000.0);
	iLook++;
	pDraw->SetEdgesShown(iLook == 1);
	pDraw->SetShading((iLook == 2) ? RSH_Wireframe : RSH_Shaded);
	iTotal = 0;
	iLongest = 0;
	iFrames = 0;
	iTimedFrom = iTick + 4;
	return iLook < TEST_SCULPT_GROWN_LOOKS;
}


//A frame of the window's gone by; the next is drawn as if the scene had changed.
void STestSculptGrown::Frame(int32 iTick)
{
	int64	iNow;

	iNow = GetDebugMicroseconds();
	if (iTick > iTimedFrom)
	{
		iTotal += iNow - iTicked;
		iLongest = (iNow - iTicked > iLongest) ? (iNow - iTicked) : iLongest;
		iFrames++;
	}
	iTicked = iNow;
	pPage->GetView()->GetDraw()->SceneChanged(NULL);
}


//The current tree another of its species: its seed changed, as a drag of it does.
void STestSculptGrown::Change(void)
{
	iChanges++;
	iChanged = GetDebugMicroseconds();
	pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(MTS_Seed, 100 + iChanges);
	pPage->GetMeshEditor()->mcModifiers.Touch();
	pPage->ModifiersChanged();
	uiChanged = pPage->GetBuilder()->FindBuilt(pPage->GetCurrent()->mpObject)->muiAsked;
}


static int64 TestSculptGrownMemory(void)
{
#ifdef LINUX_GNU
	return 0;  //Not measured there.
#else
	PROCESS_MEMORY_COUNTERS	sCounters;

	return GetProcessMemoryInfo(GetCurrentProcess(), &sCounters, sizeof(sCounters)) ? (int64)sCounters.PagefileUsage : 0;
#endif // LINUX_GNU
}


//The faces of the current object's mesh, and the bytes of its images with their levels.
static int32 TestSculptGrownFaces(CSculptPage* pcPage, int64* piImages)
{
	Ptr<CMesh>			pMesh;
	Ptr<CMaterial>		pMaterial;
	Ptr<CMaterialImage>	pImage;
	Ptr<CImage>			pLevel;
	size				i;
	size				j;
	int32				iImage;

	*piImages = 0;
	pMesh = pcPage->GetMeshEditor()->GetOutput();
	for (i = 0; i < pMesh->mcMaterials.mapMaterials.NumElements(); i++)
	{
		pMaterial = pMesh->mcMaterials.mapMaterials.Get(i);
		for (iImage = 0; pMaterial.IsNotNull() && (iImage < MI_NumImages); iImage++)
		{
			pImage = pMaterial->GetImage((EMaterialImage)iImage);
			if (pImage.IsNull() || pImage->mpImage.IsNull())
			{
				continue;
			}
			pLevel = pImage->mpImage;
			*piImages += (int64)pLevel->GetByteSize();
			for (j = 0; j < pImage->mapLevels.NumElements(); j++)
			{
				pLevel = pImage->mapLevels.Get(j);
				*piImages += (int64)pLevel->GetByteSize();
			}
		}
	}
	return pMesh->NumFaces();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree of each species: seconds to grow, to grow and mesh with no
// material, and to make with its species' coarsely and whole.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownTrees(void)
{
	STestSculptGrown	s;
	Ptr<CMeshTree>		pTree;
	int64				iStart;
	int64				iBefore;
	int64				iImages;
	float64				fGrown;
	float64				fMeshed;
	float64				fCoarse;
	float64				fWhole;
	int32				iSpecies;
	int32				iNumSpecies;
	int32				iFaces;

	printf("Species     Grown s  Meshed s  Coarse s  Whole s  Faces    Images MB  Memory MB\n");
	iNumSpecies = 1;
	for (iSpecies = 0; iSpecies < iNumSpecies; iSpecies++)
	{
		ObjectsInit();
		{
			pTree = OTMalloc<CMeshTree>();
			iNumSpecies = pTree->NumPresets();
			pTree->UsePreset(iSpecies);
			iStart = GetDebugMicroseconds();
			pTree->Grow();
			fGrown = (GetDebugMicroseconds() - iStart) / 1000000.0;
			printf("%-11s ", pTree->GetPresetName(iSpecies));

			s.Init(false, TestSculptGrownTick);
			s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Tree), &pTree), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
			fMeshed = s.MakeCoarse();
			s.MakeWhole();
			s.pPage->NewScene();
			iBefore = TestSculptGrownMemory();
			s.AddTree(iSpecies);
			s.MakeWhole();
			fCoarse = s.MakeCoarse();
			fWhole = s.MakeWhole();
			iFaces = TestSculptGrownFaces(&s.pPage, &iImages);
			printf("%-8.2f %-9.2f %-9.2f %-8.2f %-8d %-10.1f %.0f\n", fGrown, fMeshed, fCoarse, fWhole, iFaces, iImages / 1048576.0, (TestSculptGrownMemory() - iBefore) / 1048576.0);
			fflush(stdout);
			pTree = NULL;
			s.Kill();
		}
		ORoot()->RemoveAll();
		ObjectsFlush();
		ObjectsKill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A rock of stone, smooth, as it's made and at its roughest.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownRocks(void)
{
	STestSculptGrown		s;
	Ptr<CMeshModifier>		pRock;
	Ptr<CSculptMaterial>	pStone;
	int64					iImages;
	float64					fMeshed;
	float64					fCoarse;
	float64					fWhole;
	int32					iFaces;
	int32					i;

	printf("Roughness  Meshed s  Coarse s  Whole s  Faces    Images MB\n");
	for (i = 0; i < 3; i++)
	{
		ObjectsInit();
		{
			s.Init(false, TestSculptGrownTick);
			pRock = OTMalloc<CMeshRock>();
			pRock->SetParameterValue(MRS_Roughness, i * 0.5);
			s.pPage->SetCurrent(s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Rock), &pRock), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>()));
			fMeshed = s.MakeCoarse();
			s.MakeWhole();
			pStone = s.pPage->NewMaterial(TEST_SCULPT_GROWN_STONE);
			AssertTrue(s.pPage->AssignMaterial(pStone, s.pPage->GetSelection()));
			s.MakeWhole();
			fCoarse = s.MakeCoarse();
			fWhole = s.MakeWhole();
			iFaces = TestSculptGrownFaces(&s.pPage, &iImages);
			printf("%-10.1f %-9.2f %-9.2f %-8.2f %-8d %.1f\n", i * 0.5, fMeshed, fCoarse, fWhole, iFaces, iImages / 1048576.0);
			fflush(stdout);
			pStone = NULL;
			pRock = NULL;
			s.Kill();
		}
		ORoot()->RemoveAll();
		ObjectsFlush();
		ObjectsKill();
	}
}


//Ten trees unlike each other, of each species in turn and a seed of its own, and instances of them up to iTrees, in a square.
static void TestSculptGrownWood(STestSculptGrown* ps, int32 iTrees)
{
	Ptr<CSculptInstance>	pTree;
	Ptr<CSculptBuilt>		pBuilt;
	SFloat32Vec3			sPosition;
	float32					fApart;
	int32					iNumSpecies;
	int32					iAcross;
	int32					iPlace;
	int32					i;
	int32					j;

	iNumSpecies = OTMalloc<CMeshTree>()->NumPresets();
	fApart = 0.0f;
	for (i = 0; i < TEST_SCULPT_GROWN_TREES; i++)
	{
		pTree = ps->AddTree(i % iNumSpecies);
		ps->pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(MTS_Seed, i + 1);
		ps->pPage->GetMeshEditor()->mcModifiers.Touch();
		ps->pPage->ModifiersChanged();
		ps->MakeWhole();
		pBuilt = ps->pPage->GetBuilder()->FindBuilt(pTree->mpObject);
		fApart = (pBuilt->msBounds.sMaximum.x - pBuilt->msBounds.sMinimum.x > fApart) ? (pBuilt->msBounds.sMaximum.x - pBuilt->msBounds.sMinimum.x) : fApart;
	}
	for (iAcross = 1; iAcross * iAcross < iTrees; iAcross++)
	{
	}
	for (i = 0; i < iTrees; i++)
	{
		j = i % TEST_SCULPT_GROWN_TREES;
		pTree = ps->pPage->GetScene()->GetObjectAt((size)j);
		if (i >= TEST_SCULPT_GROWN_TREES)
		{
			pTree = ps->pPage->AddObject(NULL, pTree->mpObject, Ptr<CSculptInstance>());
		}
		iPlace = (i * 7) % (iAcross * iAcross);
		sPosition.Init((iPlace % iAcross) * fApart, 0.0f, (iPlace / iAcross) * fApart);
		ps->pPage->PlaceObject(pTree, &sPosition, NULL, NULL);
	}
	ps->MakeWhole();
}


//////////////////////////////////////////////////////////////////////////
//
// The frame of one oak, of a wood of a hundred trees and of a thousand
// rocks of one mesh scattered on the ground, by both renderers, in each
// look.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownFrames(void)
{
	STestSculptGrown		s;
	Ptr<CSculptInstance>	pGround;
	Ptr<CSculptInstance>	pRock;
	Ptr<CSculptMaterial>	pStone;
	SFloat32Vec3			sScale;
	int32					iRenderer;
	int32					iCase;

	for (iRenderer = 0; iRenderer < 2; iRenderer++)
	{
		for (iCase = 0; iCase < 3; iCase++)
		{
			ObjectsInit();
			{
				s.Init(iRenderer == 1, TestSculptGrownTick);
				if (iCase == 0)
				{
					s.AddTree(0);
					s.MakeWhole();
				}
				else if (iCase == 1)
				{
					TestSculptGrownWood(&s, 100);
				}
				else
				{
					pStone = s.pPage->NewMaterial(TEST_SCULPT_GROWN_STONE);
					pGround = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Plane), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
					pRock = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SculptGeneratorKind(SG_Rock)), OPMalloc<CSculptModifiers>(), pStone), Ptr<CSculptInstance>());
					sScale.Init(0.02f, 0.02f, 0.02f);
					s.pPage->PlaceObject(pRock, NULL, NULL, &sScale);
					s.pPage->SetCurrent(pRock);
					AssertTrue(s.pPage->MakeScatter(pGround) == NULL);
					s.MakeWhole();
					s.pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(MSS_Number, 1000);
					s.pPage->GetMeshEditor()->mcModifiers.GetModifier(0)->SetParameterValue(MSS_Apart, 0.0);
					s.pPage->GetMeshEditor()->mcModifiers.Touch();
					s.pPage->ModifiersChanged();
					s.MakeWhole();
					printf("%d copies, ", (int32)s.pPage->GetBuilder()->FindPlaced(s.pPage->GetCurrent())->mpDrawn->mapMeshes.NumElements());
				}
				printf("%s, %s: ", (iRenderer == 1) ? "Vulkan" : "rasteriser", (iCase == 0) ? "one oak" : ((iCase == 1) ? "100 trees" : "1,000 rocks"));
				s.Frames();
				pStone = NULL;
				pRock = NULL;
				pGround = NULL;
				s.Kill();
			}
			ORoot()->RemoveAll();
			ObjectsFlush();
			ObjectsKill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frames of the view being worked in, of a scene that changes as soon
// as it has drawn it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptGrownViewsTick(Ptr<CWindow> pWindow, int32 iTick, void* pvData)
{
	STestSculptGrown*	psTest;
	int64				iDrawn;

	psTest = (STestSculptGrown*)pvData;
	iDrawn = psTest->pPage->GetView()->GetDraw()->GetLastDrawn();
	if ((psTest->iTicked != 0) && (iDrawn == psTest->iDrawn))
	{
		return true;
	}
	psTest->iDrawn = iDrawn;
	if (psTest->iTicked == 0)
	{
		psTest->iTimedFrom = iTick + 1;  //The window's ticks go on from when it was last shown.
	}
	psTest->Frame(iTick);
	return psTest->iFrames < TEST_SCULPT_GROWN_FRAMES;
}


//////////////////////////////////////////////////////////////////////////
//
// How long the views shown take to be drawn once, one of them and four, and
// then the window's frame as while an object's dragged; of 1, 100 and 1,000
// spheres of one mesh, and of a wood of a hundred trees, by both renderers.
// The round comes first, as what a view's last frame took says when it's
// next drawn.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownViews(void)
{
	STestSculptGrown		s;
	Ptr<CSculptInstance>	pFirst;
	Ptr<CSculptInstance>	pSphere;
	SFloat32Vec3			sPosition;
	int32					aiSpheres[] = { 1, 100, 1000, 0 };  //None for the wood.
	int64					iStart = 0;
	float64					fRound;
	size					uiView;
	int32					iRenderer;
	int32					iCase;
	int32					iFour;
	int32					iAcross;
	int32					iRound;
	int32					i;

	for (iRenderer = 0; iRenderer < 2; iRenderer++)
	{
		for (iCase = 0; iCase < 4; iCase++)
		{
			ObjectsInit();
			{
				s.Init(iRenderer == 1, TestSculptGrownViewsTick);
				s.pWindow->SetPartialRedraw(true);  //As the app's.
				if (aiSpheres[iCase] == 0)
				{
					TestSculptGrownWood(&s, 100);
				}
				else
				{
					iAcross = (int32)ceil(sqrt((float64)aiSpheres[iCase]));
					for (i = 0; i < aiSpheres[iCase]; i++)
					{
						pSphere = (i == 0) ? s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CSculptPrimitiveBase>(SP_Sphere), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>()) :
											 s.pPage->AddObject(NULL, pFirst->mpObject, Ptr<CSculptInstance>());
						pFirst = (i == 0) ? pSphere : pFirst;
						sPosition.Init((i % iAcross) * 3.0f, 0.0f, (i / iAcross) * 3.0f);
						s.pPage->PlaceObject(pSphere, &sPosition, NULL, NULL);
					}
					s.MakeWhole();
				}
				s.pPage->GetViews()->ZoomExtentsAll();
				printf("%s, %d %s:", (iRenderer == 1) ? "Vulkan" : "rasteriser", (aiSpheres[iCase] == 0) ? 100 : aiSpheres[iCase], (aiSpheres[iCase] == 0) ? "trees" : "spheres");
				for (iFour = 0; iFour < 2; iFour++)
				{
					s.pPage->GetViews()->SetOne(iFour == 0);
					s.pWindow->Layout();
					for (iRound = -1; iRound < TEST_SCULPT_GROWN_ROUNDS; iRound++)
					{
						iStart = (iRound <= 0) ? GetDebugMicroseconds() : iStart;  //The first of all makes what's drawn from.
						s.pPage->GetView()->GetDraw()->SceneChanged(NULL);
						for (uiView = 0; uiView < SCENE_VIEWS_NUM; uiView++)
						{
							if ((iFour == 1) || (uiView == s.pPage->GetViews()->GetActiveIndex()))
							{
								s.pPage->GetViews()->GetView(uiView)->GetDraw()->Draw(s.pPage->GetViews()->GetView(uiView));
							}
						}
					}
					fRound = (GetDebugMicroseconds() - iStart) / (TEST_SCULPT_GROWN_ROUNDS * 1000.0);
					s.iTicked = 0;
					s.iTotal = 0;
					s.iLongest = 0;
					s.iFrames = 0;
					s.pWindow->Show();
					printf("%s a round %.1f ms, %.1f a frame, %.1f at the longest", (iFour == 0) ? " one view" : "; four", fRound, s.iTotal / (s.iFrames * 1000.0), s.iLongest / 1000.0);
				}
				printf("\n");
				fflush(stdout);
				pSphere = NULL;
				pFirst = NULL;
				s.Kill();
			}
			ORoot()->RemoveAll();
			ObjectsFlush();
			ObjectsKill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A file of ten trees, opened with the app's makers: until
// it's read and asked for, until every tree is shown coarse, and whole.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownOpen(void)
{
	STestSculptGrown	s;
	CFileUtil			cFileUtil;
	int64				iStart;
	char				szFile[] = TEST_SCULPT_GROWN_FOLDER _FS_ "Trees.DRG";

	ObjectsInit();
	{
		s.Init(false, TestSculptGrownTick);
		TestSculptGrownWood(&s, TEST_SCULPT_GROWN_TREES);
		AssertTrue(s.pPage->Save(szFile));
		s.Start();
		iStart = GetDebugMicroseconds();
		AssertTrue(s.pPage->Open(szFile));
		printf("%d trees, %d bytes, read in %.0f ms", (int32)s.pPage->GetScene()->NumObjects(), (int32)cFileUtil.Size(szFile), (GetDebugMicroseconds() - iStart) / 1000.0);
		s.Wait();
		printf(", %s in %.1f s", s.pPage->GetBuilder()->IsCoarse() ? "coarse" : "whole", (GetDebugMicroseconds() - iStart) / 1000000.0);
		s.pPage->GetBaker()->BakeFine();
		s.Wait();
		printf(", whole in %.1f s\n", (GetDebugMicroseconds() - iStart) / 1000000.0);
		fflush(stdout);
		s.Stop();
		s.Kill();
	}
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ten trees being made whole by the app's makers while a setting of an
// oak is dragged: how long each change takes to be shown, and the
// window's longest frame.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownDrag(bool bVulkan)
{
	STestSculptGrown	s;
	int64				iStart;

	ObjectsInit();
	{
		s.Init(bVulkan, TestSculptGrownDragTick);
		TestSculptGrownWood(&s, TEST_SCULPT_GROWN_TREES);
		s.pPage->SetCurrent(s.pPage->GetScene()->GetObjectAt(0));
		s.pPage->GetView()->GetDraw()->ZoomExtents();
		s.Start();
		s.pPage->PanelChanged();
		s.Wait();
		iStart = GetDebugMicroseconds();
		s.pPage->GetBaker()->BakeFine();
		s.pWindow->Show();
		AssertInt(TEST_SCULPT_GROWN_CHANGES, s.iChanges);
		printf("%s: a change shown in %.0f ms, %.0f at the longest; %.1f ms a frame, %.1f at the longest; all whole in %.1f s\n", bVulkan ? "Vulkan" : "rasteriser",
				s.iWaited / (s.iChanges * 1000.0), s.iLongestWait / 1000.0, s.iTotal / (s.iFrames * 1000.0), s.iLongest / 1000.0, (GetDebugMicroseconds() - iStart) / 1000000.0);
		fflush(stdout);
		s.Stop();
		s.Kill();
	}
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wood of a hundred trees, ten of each mesh, written as a scene file,
// and ten trees as an OBJ, which has every instance's faces.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptGrownExport(void)
{
	STestSculptGrown	s;
	CFileUtil			cFileUtil;
	CArrayChars			aszWritten;
	int64				iStart;
	int64				iTime;
	int64				iSize;
	int32				iWood;
	size				i;

	for (iWood = 0; iWood < 2; iWood++)
	{
		ObjectsInit();
		{
			AssertTrue(cFileUtil.MakeDirs(true, TEST_SCULPT_GROWN_FOLDER, NULL));
			s.Init(false, TestSculptGrownTick);
			TestSculptGrownWood(&s, (iWood == 0) ? 100 : TEST_SCULPT_GROWN_TREES);
			iStart = GetDebugMicroseconds();
			AssertTrue(s.pPage->Export((iWood == 0) ? TEST_SCULPT_GROWN_FOLDER _FS_ "Wood.DRG" : TEST_SCULPT_GROWN_FOLDER _FS_ "Wood.obj", false, SSH_Baked));
			AssertTrue(s.pPage->WasExportWritten());
			iTime = GetDebugMicroseconds() - iStart;
			aszWritten.Init();
			cFileUtil.FindAllFiles(TEST_SCULPT_GROWN_FOLDER, &aszWritten);
			iSize = 0;
			for (i = 0; i < aszWritten.NumElements(); i++)
			{
				iSize += (int64)cFileUtil.Size(aszWritten.Get(i)->Text());
			}
			printf("%d trees as %s: %.1f s, %d files, %.1f MB\n", (int32)s.pPage->GetScene()->NumObjects(), (iWood == 0) ? "a scene file" : "an OBJ", iTime / 1000000.0, (int32)aszWritten.NumElements(), iSize / 1048576.0);
			fflush(stdout);
			aszWritten.Kill();
			s.Kill();
		}
		ORoot()->RemoveAll();
		ObjectsFlush();
		ObjectsKill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// SCULPT_GROWN_REPORT=trees, rocks, frames, views, open or export prints what
// that takes; nothing without it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a report of times, for a person to read
void TestSculptGrown(void)
{
	CFileUtil	cFileUtil;
	const char*	szReport;

	BeginTests();
	szReport = getenv("SCULPT_GROWN_REPORT");
	if (szReport != NULL)
	{
		AssertTrue(cFileUtil.MakeDirs(true, TEST_SCULPT_GROWN_FOLDER, NULL));
		if (strcmp(szReport, "trees") == 0)
		{
			TestSculptGrownTrees();
		}
		else if (strcmp(szReport, "rocks") == 0)
		{
			TestSculptGrownRocks();
		}
		else if (strcmp(szReport, "frames") == 0)
		{
			TestSculptGrownFrames();
		}
		else if (strcmp(szReport, "views") == 0)
		{
			TestSculptGrownViews();
		}
		else if (strcmp(szReport, "open") == 0)
		{
			TestSculptGrownOpen();
		}
		else if ((strcmp(szReport, "drag") == 0) || (strcmp(szReport, "dragvulkan") == 0))
		{
			TestSculptGrownDrag(strcmp(szReport, "dragvulkan") == 0);
		}
		else
		{
			TestSculptGrownExport();
		}
		AssertTrue(cFileUtil.RemoveDir(TEST_SCULPT_GROWN_FOLDER));
	}
	TestStatistics();
}

