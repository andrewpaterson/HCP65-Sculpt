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
#ifndef __SCULPT_TABLE_LIST_H__
#define __SCULPT_TABLE_LIST_H__
#include "WindowLib/FillContainer.h"
#include "WindowLib/Form.h"
#include "WindowLib/TreeTable.h"
#include "SculptLayout.h"


class CSculptPage;


//A list of the page's in a table that fills it.  Its columns, and what its rows are, are for the class it's a base of.
class CSculptTableList : public CFillContainer
{
DESTRUCTABLE(CSculptTableList);
protected:
	CSculptPage*			mpcPage;  //Which has it.
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CTreeTable>			mpTable;
	Ptr<CTreeContainer>		mpTree;  //mpTable's.
	bool					mbShowing;  //The rows are being made, or one selected to show what's so, which isn't the user's choice.

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage);
	void					Class(void) override;
	void					Free(void) override;

	Ptr<CTreeTable>			GetTable(void) const;
	Ptr<CTreeContainer>		GetTree(void) const;
};


//One that's a pane of the page's layout, whose first column's names are typed in place: the scene's objects or its materials.  The
//page says when what it lists or what's chosen of it has changed (Changed), and it's shown once (Refresh), before the next frame,
//however much did.
class CSculptPaneList : public CSculptTableList
{
DESTRUCTABLE(CSculptPaneList);
protected:
	ESculptPane				mePane;
	bool					mbListChanged;  //Since the rows were made.

public:
	void					Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage, ESculptPane ePane);
	void					Class(void) override;
	void					Free(void) override;

	void					Changed(bool bList);  //bList for what it lists, or the names; otherwise only what's chosen.
	void					Refresh(void);
	void					NameTyped(void);

protected:
	virtual void			MakeRows(void) =0;
	virtual void			ShowChosen(void) =0;
	virtual void			Rename(int32 iNode, const char* szName) =0;
};


void	SetSculptRowsHigh(Ptr<CTreeTable> pTable, Ptr<CWindowTheme> pTheme, int32 iRows, int32 iMost);


#endif // __SCULPT_TABLE_LIST_H__

