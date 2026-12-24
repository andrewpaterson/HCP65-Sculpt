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
#ifndef __SCULPT_OPERAND_FORM_H__
#define __SCULPT_OPERAND_FORM_H__
#include "WindowLib/Button.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Form.h"
#include "WindowLib/NumberField.h"
#include "SculptCompound.h"


class CSculptPage;


//The Modify tab's rows for the current object while it's a compound's operand, or a compound (CSculptCompoundBase), or both.  An
//operand's are what it does to those before it, a smooth union's blend radius, and Extract Operand; the first operand's operation is
//greyed, as it does nothing.  A compound's are Add Operand, which is down while the next object clicked is to be one
//(CSculptOperandTool), and Half Space.  What they do they ask their page to, which makes a step of it.
class CSculptOperandForm : public CForm
{
CONSTRUCTABLE(CSculptOperandForm);
DESTRUCTABLE(CSculptOperandForm);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CSculptInstance>	mpShown;
	Ptr<CComboBox>			mpOperation;
	Ptr<CNumberField>		mpBlend;
	Ptr<CButton>			mpExtract;
	Ptr<CButton>			mpAdd;
	Ptr<CButton>			mpHalfSpace;
	const char*				mszRefused;  //What Refuse was last given, NULL before.
	const char*				mszRefusedTitle;
	bool					mbShowing;  //It's being given an object's, which isn't the user's change.

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	bool					Show(Ptr<CSculptInstance> pObject);  //False, with no rows, for one that's neither.
	void					SetAdding(bool bAdding);
	void					Refuse(const char* szWhyNot, const char* szTitle = "Compound");  //Says so in a dialog, from a tick.  Both are constants.
	const char*				GetRefused(void) const;

	Ptr<CComboBox>			GetOperationBox(void) const;
	Ptr<CNumberField>		GetBlendField(void) const;
	Ptr<CButton>			GetExtractButton(void) const;
	Ptr<CButton>			GetAddButton(void) const;
	Ptr<CButton>			GetHalfSpaceButton(void) const;

	void					OperationChosen(void);
	void					BlendChanged(void);
	void					ExtractClicked(void);
	void					AddClicked(void);
	void					HalfSpaceClicked(void);
	void					ShowRefused(void);

protected:
	void					SetRowShown(int32 iRow, bool bShown);
};


#endif // __SCULPT_OPERAND_FORM_H__

