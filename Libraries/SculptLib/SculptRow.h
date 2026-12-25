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
#ifndef __SCULPT_ROW_H__
#define __SCULPT_ROW_H__
#include "StandardLib/Object.h"


class CSculptNodeRows;


//One of the rows that show a material's nodes (CSculptNodeRows): a texture's setting (CSculptField), an input's own value
//(CSculptValue) or a ramp's keys (CSculptRamp).  The rows hold this while what they're in holds the components it makes.
class CSculptRow : public CObject
{
DESTRUCTABLE(CSculptRow);
protected:
	CSculptNodeRows*	mpcRows;  //Not held: they hold this.

public:
	void			Init(CSculptNodeRows* pcRows);
	void			Class(void) override;
	void			Free(void) override;

	virtual void	Show(void) =0;  //Its components show what its texture has now.

protected:
	void			RowChanged(void);  //By the user: its texture has been given it.
};


#endif // __SCULPT_ROW_H__

