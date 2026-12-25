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
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/VectorPath.h"
#include "SupportLib/VectorShapes.h"
#include "SculptIcons.h"


#define SCULPT_ICON_SIZE		16		//Pixels each way.
#define SCULPT_ICON_HALF_STROKE	0.6		//Half a line's width.


//Lines, each from a point to another: x1, y1, x2, y2, from the icon's top left.  Points on the middles of pixels keep straight ones sharp.
static const float64	gafSculptUndo[] =
{
	6.0, 2.5, 2.5, 6.0,
	2.5, 6.0, 6.0, 9.5,
	2.5, 6.0, 9.5, 6.0,
	9.5, 6.0, 12.0, 7.0,
	12.0, 7.0, 13.0, 9.5,
	13.0, 9.5, 12.0, 12.0,
	12.0, 12.0, 9.5, 13.0,
	9.5, 13.0, 6.5, 13.0,
};
static const float64	gafSculptSelect[] =
{
	4.0, 2.0, 4.0, 12.5,
	4.0, 12.5, 6.7, 10.0,
	6.7, 10.0, 8.5, 13.8,
	8.5, 13.8, 10.2, 13.0,
	10.2, 13.0, 8.4, 9.3,
	8.4, 9.3, 12.0, 9.0,
	12.0, 9.0, 4.0, 2.0,
};
static const float64	gafSculptMove[] =
{
	8.0, 2.0, 8.0, 14.0,
	2.0, 8.0, 14.0, 8.0,
	6.0, 4.0, 8.0, 2.0,
	8.0, 2.0, 10.0, 4.0,
	6.0, 12.0, 8.0, 14.0,
	8.0, 14.0, 10.0, 12.0,
	4.0, 6.0, 2.0, 8.0,
	2.0, 8.0, 4.0, 10.0,
	12.0, 6.0, 14.0, 8.0,
	14.0, 8.0, 12.0, 10.0,
};
static const float64	gafSculptRotate[] =
{
	12.3, 4.5, 9.9, 2.8,
	9.9, 2.8, 7.0, 2.6,
	7.0, 2.6, 4.4, 3.9,
	4.4, 3.9, 2.8, 6.3,
	2.8, 6.3, 2.6, 9.1,
	2.6, 9.1, 3.9, 11.7,
	3.9, 11.7, 6.4, 13.3,
	6.4, 13.3, 9.3, 13.4,
	9.3, 13.4, 11.9, 12.0,
	11.9, 12.0, 13.4, 9.0,
	12.8, 1.5, 12.3, 4.5,
	12.3, 4.5, 9.2, 5.2,
};
static const float64	gafSculptScale[] =
{
	2.5, 8.5, 7.5, 8.5,
	7.5, 8.5, 7.5, 13.5,
	7.5, 13.5, 2.5, 13.5,
	2.5, 13.5, 2.5, 8.5,
	8.5, 7.5, 13.5, 2.5,
	9.5, 2.5, 13.5, 2.5,
	13.5, 2.5, 13.5, 6.5,
};


struct SSculptIconLines
{
	const float64*	pfLines;
	size			uiNumLines;
	bool			bMirrored;  //Left for right.
};


#define SCULPT_ICON_LINES(af, bMirrored)	{ af, sizeof(af) / (4 * sizeof(float64)), bMirrored }


static const SSculptIconLines	gasSculptIcons[] =
{
	SCULPT_ICON_LINES(gafSculptUndo, false),
	SCULPT_ICON_LINES(gafSculptUndo, true),
	SCULPT_ICON_LINES(gafSculptSelect, false),
	SCULPT_ICON_LINES(gafSculptMove, false),
	SCULPT_ICON_LINES(gafSculptRotate, false),
	SCULPT_ICON_LINES(gafSculptScale, false),
};
static_assert(sizeof(gasSculptIcons) / sizeof(SSculptIconLines) == SIC_Count, "Each ESculptIcon needs its lines in gasSculptIcons.");


//////////////////////////////////////////////////////////////////////////
//
// The lines are one path, so that where they meet is blended once.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CreateSculptIcon(ESculptIcon eIcon, ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	const SSculptIconLines*	psIcon;
	const float64*			pfLine;
	Ptr<CImage>				pImage;
	CImageDraw				cDraw;
	CVectorPath				cPath;
	SFloat64Vec2			sStart;
	SFloat64Vec2			sEnd;
	size					i;

	psIcon = &gasSculptIcons[eIcon];
	cPath.Init();
	cPath.BeginPart(true);
	for (i = 0; i < psIcon->uiNumLines; i++)
	{
		pfLine = psIcon->pfLines + i * 4;
		sStart.Init(psIcon->bMirrored ? SCULPT_ICON_SIZE - pfLine[0] : pfLine[0], pfLine[1]);
		sEnd.Init(psIcon->bMirrored ? SCULPT_ICON_SIZE - pfLine[2] : pfLine[2], pfLine[3]);
		AddVectorStroke(&cPath, &sStart, &sEnd, SCULPT_ICON_HALF_STROKE);
	}

	pImage = OTMalloc<CImage>(SCULPT_ICON_SIZE, SCULPT_ICON_SIZE, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	pImage->Black();
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);
	cDraw.Kill();
	cPath.Kill();
	return OTMalloc<CImageCel>(CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder));
}


Ptr<CImageCel> CreateSculptCommandIcon(Ptr<CWindow> pWindow, const char* szCommand, ARGB32 sColour)
{
	static const char* const	aszCommands[SIC_Count] = { "Edit.Undo", "Edit.Redo", "Edit.SelectObject", "Edit.Move", "Edit.Rotate", "Edit.Scale" };
	CColourFormatHelper			cFormat;
	size						i;

	for (i = 0; i < SIC_Count; i++)
	{
		if (StringCompare(aszCommands[i], szCommand) == 0)
		{
			pWindow->GetColourFormat(&cFormat);
			return CreateSculptIcon((ESculptIcon)i, sColour, &cFormat);
		}
	}
	return NULL;
}

