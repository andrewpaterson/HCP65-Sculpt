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
#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/NativeThread.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/JewelTheme.h"
#include "TestLib/Assert.h"
#include "SculptTestJobs.h"
#include "SculptTestShape.h"
#include "SculptTestWindow.h"


#define SCULPT_TEST_FONT	".." _FS_ ".." _FS_ ".." _FS_ "HCP65Sculpt" _FS_ "HCP65Sculpt" _FS_ "Resources" _FS_ "InterVariable.ttf"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTestTick::Init(SculptTestTickFunc fTick, void* pvData)
{
	PreInit();

	CWindowTick::Init();
	mfTick = fTick;
	mpvData = pvData;
	miTick = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptTestTick::Class(void)
{
	CWindowTick::Class();

	U_Pointer(mpvData);
	U_Int32(miTick);
}


//////////////////////////////////////////////////////////////////////////
//
// The window is drawn again and ticked again at once, whatever the tick
// did, until the test's function stops it.  One that redraws partially,
// as the app's does, is drawn only where the tick changed it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptTestTick::Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds)
{
	miTick++;
	if ((mfTick == NULL) || !mfTick(pWindow, miTick, mpvData))
	{
		pWindow->Stop();
	}
	else
	{
		if (!pWindow->IsPartialRedraw())
		{
			pWindow->Invalidate();
		}
		pWindow->RequestTick(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window's pixels are B, G, R, X and its background the dark
// theme's panel colour, as Sculpt's are.  It writes no frames.
//
// As in Sculpt, the objects aren't validated each time one changes while
// the window is there: a graph kept for every change is too many for
// that.  SculptTestWindowDone validates them once.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWindow> SculptTestWindow(Ptr<CWinRefWindowFactory>& pFactory, int32 iWidth, int32 iHeight, SculptTestTickFunc fTick, void* pvData)
{
	Ptr<CWindow>	pWindow;

	gcObjects.DisableValidation();
	gcObjects.AddConstructor<CTestSculptShapeBase>();
	gcObjects.AddConstructor<CTestSculptSlotsBase>();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, iWidth, iHeight, (char*)NULL);
	pWindow = OTMalloc<CWindow>("Sculpt Test", &pFactory, OTMalloc<CSculptTestTick>(fTick, pvData), OTMalloc<CClearCanvasDraw>(JEWEL_PANEL), CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	ORoot()->Add(pWindow);
	return pWindow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptPage> SculptTestPage(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, bool bVulkan)
{
	Ptr<CSculptPage>	pPage;

	pPage = OTMalloc<CSculptPage>(pWindow, psLook, pFontColours, bVulkan);
	SculptTestAddSphere(pPage, 0);
	return pPage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SculptTestNewScene(Ptr<CSculptPage> pPage, size uiMaterial)
{
	pPage->NewScene();
	SculptTestAddSphere(pPage, uiMaterial);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SculptTestAddSphere(Ptr<CSculptPage> pPage, size uiMaterial)
{
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptInstance>	pSphere;

	pMaterial = pPage->NewMaterial(uiMaterial);
	pSphere = pPage->AddObject(NULL, OPMalloc<CSculptObject>(OPMalloc<CTestSculptShapeBase>(STS_Sphere), OPMalloc<CSculptModifiers>(), pMaterial), Ptr<CSculptInstance>());
	pPage->GetHistory()->Clear();
	pPage->SetCurrent(pSphere);  //Now, as the history keeps the graph shown.
}


//////////////////////////////////////////////////////////////////////////
//
// The page's view level and along -z, ten units from the origin exactly:
// a new page's looks from above and to one side, and its numbers, found
// from a turned camera's matrix, are out in their last bits.
//
//////////////////////////////////////////////////////////////////////////
void SculptTestViewFront(Ptr<CSculptPage> pPage)
{
	STurntable	sView;

	sView = pPage->GetView()->GetDraw()->GetView();
	sView.sTarget.Init(0.0f, 0.0f, 0.0f);
	sView.fDistance = 10.0f;
	sView.fYaw = 0.0f;
	sView.fPitch = 0.0f;
	pPage->GetView()->GetDraw()->SetView(&sView);
}


//////////////////////////////////////////////////////////////////////////
//
// The view in perspective alone, as large as four views are together, and
// without its grid, whose lines a test of pixels would find.
//
//////////////////////////////////////////////////////////////////////////
void SculptTestOneView(Ptr<CSculptPage> pPage)
{
	pPage->GetViews()->SetActive(SCENE_VIEWS_PERSPECTIVE);
	pPage->GetViews()->SetOne(true);
	pPage->GetView()->GetDraw()->SetGridShown(false);
}


bool SculptTestMade(Ptr<CSculptPage> pPage)
{
	int32	i;

	for (i = 0; (i < 60000 * TEST_SCULPT_WAIT_SCALE) && pPage->GetBuilder()->IsMaking(); i++)
	{
		ThreadSleep(1);
		pPage->GetBaker()->ShowBaked();
	}
	return !pPage->GetBuilder()->IsMaking();
}


//////////////////////////////////////////////////////////////////////////
//
// A scene just opened has nothing selected.  Its first object is made
// the current one, for a test of what that's shown and changed by.
//
//////////////////////////////////////////////////////////////////////////
void SculptTestSelectFirst(Ptr<CSculptPage> pPage)
{
	AssertSize(0, pPage->GetSelection()->NumObjects());
	AssertTrue(pPage->GetCurrent().IsNull());
	pPage->SetCurrent(pPage->GetScene()->GetObjectAt(0));
}


void SculptTestShowScene(Ptr<CSculptPage> pPage, bool bShown)
{
	pPage->GetLayout()->Show(SPN_Explorer, bShown);
	pPage->GetLayout()->Show(SPN_Materials, bShown);
}


//////////////////////////////////////////////////////////////////////////
//
// The app's font (from its Resources), white, its colours, and the dark
// theme.  False if the font can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool SculptTestLook(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours>& pFontColours, Ptr<CWindowTheme>& pTheme)
{
	Ptr<CFont>	pWhite;

	memset(psLook, 0, sizeof(SDialogLook));
	pWhite = ReadTrueTypeFont(SCULPT_TEST_FONT, "Inter 13px", 13.0f, pWindow->GetColourOrder());
	if (pWhite.IsNull())
	{
		return false;
	}
	pFontColours = OTMalloc<CFontColours>(pWhite);
	pTheme = CJewelTheme::CreateDarkTheme(pWindow, pFontColours);
	psLook->Init(&pTheme, &pFontColours->GetFont(pTheme->GetColour(TC_Icon)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SculptTestWindowDone(Ptr<CWindow>& pWindow, Ptr<CWinRefWindowFactory>& pFactory)
{
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	ORoot()->Remove(pWindow);
	pWindow = NULL;
	pFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 SculptTestWhere(Ptr<CSculptPage> pPage, SFloat32Vec3* psPosition)
{
	SRenderLinesView	sView;
	SFloat32Vec3		sPoint;
	SInt32Vec2			sWhere;
	float32				fX;
	float32				fY;

	AssertTrue(pPage->GetView()->GetDraw()->GetLinesView(&sView));
	sView.ToView(&sPoint, psPosition);
	sView.Screen(&fX, &fY, &sPoint);
	sWhere.Init((int32)fX, (int32)fY);
	return sWhere;
}


//////////////////////////////////////////////////////////////////////////
//
// The left button pressed at sFrom, moved to sTo and let go, with Control
// or Alt held.
//
//////////////////////////////////////////////////////////////////////////
void SculptTestDrag(Ptr<CSculptPage> pPage, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bControl, bool bAlt)
{
	SComponentInputEvent	sEvent;

	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = sFrom.x;
	sEvent.y = sFrom.y;
	sEvent.bControl = bControl;
	sEvent.bAlt = bAlt;
	pPage->GetView()->PressAction(&sEvent);
	if ((sFrom.x != sTo.x) || (sFrom.y != sTo.y))
	{
		sEvent.x = sTo.x;
		sEvent.y = sTo.y;
		pPage->GetView()->MovementAction(&sEvent);
	}
	pPage->GetView()->ReleaseAction(&sEvent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 SculptTestViewPixel(Ptr<CImage> pImage, int32 x, int32 y)
{
	uint32	uiPixel;

	memcpy(&uiPixel, (uint8*)pImage->GetData() + ((size)y * pImage->GetWidth() + (size)x) * 4, 4);
	return uiPixel & 0x00FFFFFF;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 SculptTestListed(const char* szName)
{
	int32	i;

	for (i = 0; i < NumListedMeshModifiers(); i++)
	{
		if (StringCompare(GetListedMeshModifier(i)->szName, szName) == 0)
		{
			return i;
		}
	}
	return -1;
}

