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
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "SculptPage.h"
#include "SculptScatter.h"
#include "SculptScatterForm.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptScatterForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CSculptObjectsForm::Init(pWindow, psLook, pcPage, "Copied");
	mpPick = OTMalloc<CButton>(pWindow, mpTheme, "Pick Surface");
	mpPick->SetDesiredSize(0, -1);  //As wide as there's room for, whatever the name.
	mpPick->SetAlignment(CSH_Stretch, CSV_Center);
	mpPick->GetClickEvent()->Add(this, &CSculptScatterForm::PickClicked);
	AddComponent(mpPick, 0, 0, 3, 1, 1, 0);
	AddGap(0, 1, 1, mpTheme->GetMetric(TM_DialogRowGap));
	PostInit();
}


void CSculptScatterForm::Class(void)
{
	CSculptObjectsForm::Class();
	M_Pointer(mpPick);
}


void CSculptScatterForm::Free(void) { CSculptObjectsForm::Free(); }


bool CSculptScatterForm::Show(Ptr<CSculptInstance> pObject)
{
	Ptr<CSculptInstance>	pSurface;
	CChars					szCaption;

	if (!CSculptObjectsForm::Show(pObject))
	{
		return false;
	}
	pSurface = static_cast<CSculptScatterBase*>(&pObject->mpObject->mpBase)->GetSurface();
	szCaption.Init("Pick Surface");
	if (pSurface.IsNotNull())
	{
		szCaption.Set("Surface: ");
		szCaption.Append(pSurface->mszName.Text());
	}
	if (!szCaption.Equals(mpPick->GetCaption()))
	{
		mpPick->SetCaption(szCaption.Text());
	}
	szCaption.Kill();
	return true;
}


void CSculptScatterForm::SetPicking(bool bPicking) { mpPick->SetHighlighted(bPicking); }
Ptr<CButton> CSculptScatterForm::GetPickButton(void) const { return mpPick; }
bool CSculptScatterForm::HasList(CSculptBase* pcBase) { return dynamic_cast<CSculptScatterBase*>(pcBase) != NULL; }
size CSculptScatterForm::NumListed(CSculptBase* pcBase) { return pcBase->NumCopied(); }
Ptr<CSculptInstance> CSculptScatterForm::GetListed(CSculptBase* pcBase, size uiIndex) { return pcBase->GetCopied(uiIndex); }
void CSculptScatterForm::PickClicked(void) { mpcPage->PickScatter(SCP_Surface); }
void CSculptScatterForm::AddClicked(void) { mpcPage->PickScatter(SCP_Copied); }
void CSculptScatterForm::Remove(size uiIndex) { mpcPage->RemoveCopied(mpShown, uiIndex); }

