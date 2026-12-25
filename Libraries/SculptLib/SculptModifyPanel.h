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
#ifndef __SCULPT_MODIFY_PANEL_H__
#define __SCULPT_MODIFY_PANEL_H__
#include "WindowLib/Button.h"
#include "WindowLib/GridContainer.h"
#include "SceneViewLib/ModifierStackPanel.h"
#include "SculptNameRow.h"
#include "SculptOperandForm.h"
#include "SculptPresetForm.h"
#include "SculptScatterForm.h"
#include "SculptSlotList.h"
#include "SculptSurroundingsForm.h"
#include "SculptTileForm.h"


class CSculptPage;


//Its rows, from the top.  Those between the name and the stack are there only for an object that has them.
enum ESculptModifyRow
{
	SMR_Name,
	SMR_NameGap,
	SMR_Unique,
	SMR_Operand,
	SMR_Slots,
	SMR_Surroundings,
	SMR_Presets,
	SMR_Scatter,
	SMR_Tile,
	SMR_Stack,
};


//The command panel's Modify tab, as 3ds Max's: the current object's name and colour, over its modifier stack (SceneViewLib's
//CModifierStackPanel), and between them the rows only some objects have.  Those are Make Unique, while a selected object is an
//instance; what an operand does and a compound's buttons; the material slots, while it has several; what a plant grows by; a
//generator's presets; what a scatter copies; and whether a tile repeats.
//
//It shows what its page has (CSculptPage::GetCurrent), when the page tells it to.  Its page listens to the name row, the stack, the
//presets and Make Unique; the other forms ask the page for what they do.
//Design page: Docs/sculpt/design.md
class CSculptModifyPanel : public CGridContainer
{
CONSTRUCTABLE(CSculptModifyPanel);
DESTRUCTABLE(CSculptModifyPanel);
protected:
	CSculptPage*					mpcPage;  //Which has it.
	Ptr<CSculptNameRow>				mpNameRow;
	Ptr<CGridContainer>				mpUniqueRow;
	Ptr<CButton>					mpUnique;  //In mpUniqueRow.
	Ptr<CSculptOperandForm>			mpOperand;
	Ptr<CSculptSlotList>			mpSlots;
	Ptr<CSculptSurroundingsForm>	mpSurroundings;
	Ptr<CSculptPresetForm>			mpPresets;
	Ptr<CSculptScatterForm>			mpScatter;
	Ptr<CSculptTileForm>			mpTile;
	Ptr<CModifierStackPanel>		mpStack;

public:
	void							Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void							Class(void) override;
	void							Free(void) override;

	void							ShowRows(void);  //All those between the name and the stack.
	void							ShowOperand(void);
	void							ShowSlots(void);
	void							ShowTile(void);
	void							ShowTool(void);  //Which of its buttons the page's tool holds down.
	bool							IsUniqueShown(void);

	Ptr<CSculptNameRow>				GetNameRow(void) const;
	Ptr<CButton>					GetUniqueButton(void) const;
	Ptr<CSculptOperandForm>			GetOperandForm(void) const;
	Ptr<CSculptSlotList>			GetSlotList(void) const;
	Ptr<CSculptSurroundingsForm>	GetSurroundingsForm(void) const;
	Ptr<CSculptPresetForm>			GetPresetForm(void) const;
	Ptr<CSculptScatterForm>			GetScatterForm(void) const;
	Ptr<CSculptTileForm>			GetTileForm(void) const;
	Ptr<CModifierStackPanel>		GetStack(void) const;

protected:
	void							ShowRow(Ptr<CComponent> pRow, ESculptModifyRow eRow, bool bShown);
};


#endif // __SCULPT_MODIFY_PANEL_H__

