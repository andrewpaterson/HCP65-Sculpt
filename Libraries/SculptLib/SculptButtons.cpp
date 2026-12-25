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
#include "WindowLib/Window.h"
#include "SculptButtons.h"


Ptr<CButton> CreateSculptButton(Ptr<CWindow> pWindow, SDialogLook* psLook, const char* szCaption)
{
	Ptr<CButton>	pButton;

	pButton = OTMalloc<CButton>(pWindow, psLook->pcTheme, szCaption);
	pButton->SetAlignment(CSH_Stretch, CSV_Center);
	return pButton;
}


Ptr<CGridContainer> CreateSculptButtonPair(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CButton> pLeft, Ptr<CButton> pRight)
{
	Ptr<CGridContainer>	pPair;

	pLeft->SetDesiredSize(0, -1);  //So a longer caption makes neither the wider.
	pRight->SetDesiredSize(0, -1);
	pPair = OTMalloc<CGridContainer>(pWindow);
	pPair->SetAlignment(CSH_Stretch, CSV_Center);
	pPair->AddComponent(pLeft, 0, 0, 1, 1, 1, 0);
	pPair->AddGap(1, 0, psLook->pcTheme->GetMetric(TM_DialogRowGap), 1);
	pPair->AddComponent(pRight, 2, 0, 1, 1, 1, 0);
	return pPair;
}

