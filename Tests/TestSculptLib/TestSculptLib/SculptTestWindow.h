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
#ifndef __SCULPT_TEST_WINDOW_H__
#define __SCULPT_TEST_WINDOW_H__
#include "SculptLib/SculptPage.h"
#include "SupportLib/FontColours.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTheme.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"


//Called at each of the window's ticks, the first numbered 1.  False stops the window.  NULL is for one that's laid out and never shown,
//and so never ticks.
typedef bool (*SculptTestTickFunc)(Ptr<CWindow> pWindow, int32 iTick, void* pvData);


//A test window's tick: the test's function, with its data.
class CSculptTestTick : public CWindowTick
{
CONSTRUCTABLE(CSculptTestTick);
DESTRUCTABLE(CSculptTestTick);
protected:
	SculptTestTickFunc	mfTick;
	void*				mpvData;
	int32				miTick;

public:
	void	Init(SculptTestTickFunc fTick, void* pvData);
	void	Class(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


//A window with no screen (WinRefLib's), as Sculpt's is, and Sculpt's look: its font, colours and theme.  The window is
//added to the root; SculptTestWindowDone takes it out.  Between the two the objects aren't validated at each change.  The look's theme is held by pTheme, so that goes first.
//SculptTestPage is a page of one sphere of marble, as most tests start with; SculptTestNewScene a new scene of one of a starting
//material (SculptStartingMaterials.h), Marble01 on Sphere01, selected, with no history.  SculptTestAddSphere adds that to an empty one.
//SculptTestOneView has the view in perspective fill the room with no grid: for a test of pixels, or a time to compare.
Ptr<CWindow>	SculptTestWindow(Ptr<CWinRefWindowFactory>& pFactory, int32 iWidth, int32 iHeight, SculptTestTickFunc fTick = NULL, void* pvData = NULL);
Ptr<CSculptPage>	SculptTestPage(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, bool bVulkan);
bool			SculptTestLook(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours>& pFontColours, Ptr<CWindowTheme>& pTheme);
void			SculptTestViewFront(Ptr<CSculptPage> pPage);
void			SculptTestOneView(Ptr<CSculptPage> pPage);
void			SculptTestNewScene(Ptr<CSculptPage> pPage, size uiMaterial);
void			SculptTestAddSphere(Ptr<CSculptPage> pPage, size uiMaterial);
void			SculptTestSelectFirst(Ptr<CSculptPage> pPage);
bool			SculptTestMade(Ptr<CSculptPage> pPage);  //Waits until everything asked for is made, and shows it.  False if it isn't in a minute, TEST_SCULPT_WAIT_SCALE times that.
void			SculptTestShowScene(Ptr<CSculptPage> pPage, bool bShown);  //The Scene Explorer and the materials.
void			SculptTestWindowDone(Ptr<CWindow>& pWindow, Ptr<CWinRefWindowFactory>& pFactory);

//Where a point of the scene is in the view, and the left button pressed at one place in it, moved to another and let go.
SInt32Vec2		SculptTestWhere(Ptr<CSculptPage> pPage, SFloat32Vec3* psPosition);
void			SculptTestDrag(Ptr<CSculptPage> pPage, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bControl, bool bAlt);

//The B, G and R of pImage's pixel, for an image a view drew.
uint32			SculptTestViewPixel(Ptr<CImage> pImage, int32 x, int32 y);

//The index of a modifier in SupportLib's Modifier list, by its name there; -1 if it isn't listed.
int32			SculptTestListed(const char* szName);

//What the page shows as a line of text, of its mesh's and image's hashes, for a test that it's made the same (TestSculptBaseline.cpp's);
//and every field of a scene as text, and a scene of many objects of every kind of link and flag (TestSculptScene.cpp's).
void			TestSculptBaselineLine(Ptr<CSculptPage> pPage, const char* szName, CChars* pszDest);
void			TestSculptSceneDescribe(Ptr<CSculptScene> pScene, CChars* psz);
void			TestSculptSceneFill(Ptr<CSculptPage> pPage, int32 iObjects);


#endif // __SCULPT_TEST_WINDOW_H__

