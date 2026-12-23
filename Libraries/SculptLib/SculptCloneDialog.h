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
#ifndef __SCULPT_CLONE_DIALOG_H__
#define __SCULPT_CLONE_DIALOG_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/Dialog.h"


#define SCULPT_CLONES_MOST	1000	//The most sets of clones made at once.


//What Clone is asked for: copies, each with a CSculptObject of its own, or instances of the same one; how many of each object; and what
//the first is called, if one object is cloned.
struct SSculptCloneOptions
{
	bool	bInstance;
	bool	bCanInstance;  //One of them at least can be an instance: neither a compound nor an operand is ever one.
	int32	iCopies;
	CChars	szName;

	void	Init(void);
	void	Kill(void);
};


//Max's Clone Options: Copy or Instance, how many when it was a drag that asked, and the name when one object is cloned.
//Design page: Docs/sculpt/design.md
class CSculptCloneDialog : public CObject
{
CONSTRUCTABLE(CSculptCloneDialog);
DESTRUCTABLE(CSculptCloneDialog);
protected:
	Ptr<CDialog>		mpDialog;
	Ptr<CComboBox>		mpKind;  //NULL if they can only be copies.
	Ptr<CTextField>		mpCopies;  //NULL if it's one.
	Ptr<CTextField>		mpName;  //NULL for several objects.

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptCloneOptions* psOptions, bool bCopies, bool bName);
	void				Class(void) override;
	void				Free(void) override;

	bool				Show(void);
	void				Get(SSculptCloneOptions* psOptions);
	bool				Approve(void);

	Ptr<CDialog>		GetDialog(void) const;
	Ptr<CComboBox>		GetKindBox(void) const;
	Ptr<CTextField>		GetCopiesField(void) const;
	Ptr<CTextField>		GetNameField(void) const;
};


#endif // __SCULPT_CLONE_DIALOG_H__

