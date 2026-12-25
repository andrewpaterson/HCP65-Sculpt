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
#ifndef __SCULPT_SHOW_H__
#define __SCULPT_SHOW_H__


//What of the material is shown.
enum ESculptShow
{
	SSH_Baked,		//Its colour, shaded by its height's relief: what a bake makes of it.
	SSH_Colour,		//Its colour alone.
	SSH_Height,		//One of its other channels, as greys.
	SSH_Shine,
	SSH_Gloss,
	SSH_Glow,
	SSH_LitBumps,	//Its colour, its height's bumps lit by the view's light as it turns: the renderer lights the baked normals.
	SSH_Normals,	//Its height's normals, in the shape's space, as colours (x, y and z as red, green and blue), unlit.

	SSH_NumShows,
};


#endif // __SCULPT_SHOW_H__

