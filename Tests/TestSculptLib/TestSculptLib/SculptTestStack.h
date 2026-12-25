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
#ifndef __SCULPT_TEST_STACK_H__
#define __SCULPT_TEST_STACK_H__
#include "SculptLib/SculptPage.h"
#include "SculptLib/SculptPrimitive.h"
#include "SculptTestWindow.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_STACK_TEXELS	16.0f	//To a unit.


//A page whose questions are answered by the test, which are counted.
class CTestSculptAnswersPage : public CSculptPage
{
CONSTRUCTABLE(CTestSculptAnswersPage);
DESTRUCTABLE(CTestSculptAnswersPage);
public:
	ESculptAssign			meAnswer;
	bool					mbResetCopies;
	int32					miAsked;
	bool					mbOK;  //What Mirror, Array and Align are answered, with these:
	SSculptMirrorOptions	msMirror;
	SSculptArrayOptions		msArray;
	SSculptAlignOptions		msAlign;
	bool					mbCanInstance;  //As the last of the first two was asked.
	Ptr<CSculptProperties>	mpProperties;  //What Object Properties is answered; NULL cancels it.
	Ptr<CSculptProperties>	mpShown;  //What it was shown.
	bool					mbOneShown;

	void Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours)
	{
		PreInit();
		meAnswer = SAS_Cancel;
		mbResetCopies = false;
		miAsked = 0;
		mbOK = true;
		msMirror.Init();
		msArray.Init();
		msAlign.Init();
		mbCanInstance = false;
		mbOneShown = false;
		CSculptPage::Init(pWindow, psLook, pFontColours, false);
		PostInit();
	}

	void Class(void) override
	{
		CSculptPage::Class();
		U_Enum(meAnswer);
		U_Bool(mbResetCopies);
		U_Int32(miAsked);
		U_Bool(mbOK);
		U_Unknown(SSculptMirrorOptions, msMirror);
		U_Unknown(SSculptArrayOptions, msArray);
		U_Unknown(SSculptAlignOptions, msAlign);
		U_Bool(mbCanInstance);
		M_Pointer(mpProperties);
		M_Pointer(mpShown);
		U_Bool(mbOneShown);
	}

	void Free(void) override { CSculptPage::Free(); }

protected:
	ESculptAssign AskInstances(const char* szTitle, const char* szMessage) override
	{
		AssertString("Collapse", szTitle);
		miAsked++;
		return meAnswer;
	}

	bool AskResetCopies(void) override
	{
		miAsked++;
		return mbResetCopies;
	}

	bool AskMirrorOptions(SSculptMirrorOptions* psOptions) override
	{
		miAsked++;
		mbCanInstance = psOptions->bCanInstance;
		*psOptions = msMirror;
		return mbOK;
	}

	bool AskArrayOptions(SSculptArrayOptions* psOptions) override
	{
		miAsked++;
		mbCanInstance = psOptions->bCanInstance;
		*psOptions = msArray;
		return mbOK;
	}

	bool AskAlignOptions(SSculptAlignOptions* psOptions) override
	{
		miAsked++;
		*psOptions = msAlign;
		return mbOK;
	}

	bool AskProperties(Ptr<CSculptProperties> pProperties, bool bOne) override
	{
		miAsked++;
		mbOneShown = bOne;
		mpShown = OTMalloc<CSculptProperties>(mpSelection->GetLast());
		AssertTrue(pProperties->IsSame(mpShown));
		if (mpProperties.IsNull())
		{
			return false;
		}
		pProperties->mszName.Set(mpProperties->mszName.Text());
		pProperties->muiColour = mpProperties->muiColour;
		pProperties->mbHidden = mpProperties->mbHidden;
		pProperties->mbFrozen = mpProperties->mbFrozen;
		pProperties->mbCastShadows = mpProperties->mbCastShadows;
		pProperties->mbReceiveShadows = mpProperties->mbReceiveShadows;
		return true;
	}
};


//A page of no objects in a window that isn't shown, with its commands, for tests of what they do to objects and their stacks.
struct STestSculptStack
{
	Ptr<CWinRefWindowFactory>		pFactory;
	Ptr<CWindow>					pWindow;
	Ptr<CFontColours>				pFontColours;
	Ptr<CWindowTheme>				pTheme;
	SDialogLook						sLook;
	Ptr<CTestSculptAnswersPage>	pPage;
	Ptr<CModifierStackPanel>		pPanel;
	Ptr<CCommandSet>				pCommands;

	void					Init(void);
	void					Kill(void);
	Ptr<CSculptInstance>	Add(ESculptPrimitive ePrimitive, Ptr<CSculptMaterial> pMaterial = Ptr<CSculptMaterial>());
	void					AddRow(const char* szListed);
	void					Select(Ptr<CSculptInstance> pFirst, Ptr<CSculptInstance> pSecond = Ptr<CSculptInstance>());
	bool					CanRun(const char* szCommand);
	void					Run(const char* szCommand);
	void					Made(Ptr<CSculptInstance> pInstance, CChars* pszDest);
	void					MadeIs(Ptr<CSculptInstance> pInstance, CChars* pszExpected);
	Ptr<CMesh>				Mesh(Ptr<CSculptInstance> pInstance);
	void					World(Ptr<CSculptInstance> pObject, CArrayFloat32Vec3* pasDest);
};


#endif // __SCULPT_TEST_STACK_H__

