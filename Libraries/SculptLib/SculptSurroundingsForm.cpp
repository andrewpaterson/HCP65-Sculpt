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
#include "SculptPage.h"
#include "SculptSurrounded.h"
#include "SculptSurroundingsForm.h"


void CSculptSurroundingsForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage)
{
	PreInit();
	CSculptObjectsForm::Init(pWindow, psLook, pcPage, "Surroundings");
	PostInit();
}


void CSculptSurroundingsForm::Class(void) { CSculptObjectsForm::Class(); }
void CSculptSurroundingsForm::Free(void) { CSculptObjectsForm::Free(); }
bool CSculptSurroundingsForm::HasList(CSculptBase* pcBase) { return pcBase->UsesSurroundings(); }
size CSculptSurroundingsForm::NumListed(CSculptBase* pcBase) { return pcBase->NumReads(); }
Ptr<CSculptInstance> CSculptSurroundingsForm::GetListed(CSculptBase* pcBase, size uiIndex) { return pcBase->GetReadInstance(uiIndex); }
void CSculptSurroundingsForm::AddClicked(void) { mpcPage->AddSurroundingClicked(); }
void CSculptSurroundingsForm::Remove(size uiIndex) { mpcPage->RemoveSurrounding(mpShown, uiIndex); }

