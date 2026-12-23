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
#ifndef __SCULPT_STATUS_BAR_H__
#define __SCULPT_STATUS_BAR_H__
#include "SupportLib/FontColours.h"
#include "WindowLib/Button.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/NumberField.h"


class CSculptPage;


//The bottom of the page, as 3ds Max's: what the page says (its status and its line of help), the numbers of what's selected, which can be
//typed or dragged, and the lists of the axes they and the transform tools are of and of what's turned about.
//
//The three numbers are the position, the rotation in degrees or the scale in percent of the object selected last, as the tool is one that
//moves, turns or scales (CSculptTool::GetNumbers).  Along the world's axes they are where it is, and typed ones are set in each object
//selected.  Along its own the position and rotation are 0, and typed ones are how much further each goes.
//
//Changed has them shown again later, once for however many changes, but for one that's being typed or dragged.
//
//While the page waits to export (CSculptPage::Export), a Cancel is at the end of its second line.
//Design page: Docs/sculpt/design.md
class CSculptStatusBar : public CGridContainer
{
CONSTRUCTABLE(CSculptStatusBar);
DESTRUCTABLE(CSculptStatusBar);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CLabel>				mpStatus;
	Ptr<CLabel>				mpHelp;
	CArray<CNumberField>	mapNumbers;  //X, Y and Z.
	SFloat32Vec3			msGone;  //How much of each along an object's own axes has been done, while it's dragged.
	Ptr<CComboBox>			mpAxes;  //ESculptAxes' order.
	Ptr<CComboBox>			mpCentre;  //ESculptCentre's.
	Ptr<CButton>			mpCancel;  //In the bar while an export waits.

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	void					Changed(void);
	void					Refresh(void);
	void					SetExporting(bool bExporting);

	Ptr<CLabel>				GetStatus(void) const;
	Ptr<CLabel>				GetHelp(void) const;
	Ptr<CNumberField>		GetNumber(int32 iAxis);
	Ptr<CComboBox>			GetAxes(void) const;
	Ptr<CComboBox>			GetCentre(void) const;
	Ptr<CButton>			GetCancel(void) const;
	bool					IsCancelShown(void);

	void					NumberChanged(CNumberField* pcField);
	void					AxesChosen(void);
	void					CentreChosen(void);
	void					CancelClicked(void);
};


#endif // __SCULPT_STATUS_BAR_H__

