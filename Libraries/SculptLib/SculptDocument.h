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
#ifndef __SCULPT_DOCUMENT_H__
#define __SCULPT_DOCUMENT_H__
#include "StandardLib/Object.h"
#include "SupportLib/Shape.h"
#include "SceneViewLib/Turntable.h"
#include "SculptGraph.h"
#include "SculptModifiers.h"


#define SCULPT_DOCUMENT_NAME	"Sculpt"	//What the object a Sculpt file holds is called.


//What a Sculpt file holds: the material's graph, its nodes where they were, the spheres dropped and the panel's
//settings; one written now is a CSculptDescribedDocument, which keeps the view and the user's modifiers too.  It's the named object of the file (WriteNamedObjectFile), there only while it's written and read.  A file
//that holds a material alone (ProceduralLib's WriteSolidMaterial) is opened too, as a graph to arrange.
class CSculptDocument : public CObject
{
CONSTRUCTABLE(CSculptDocument);
DESTRUCTABLE(CSculptDocument);
public:
	Ptr<CSculptGraph>	mpGraph;
	Ptr<CShape>			mpSculpted;  //NULL for no spheres.
	int32				miSpheres;
	int32				miShape;  //An ESculptShape,
	int32				miShow;  //and an ESculptShow.
	int32				miSamples;
	float32				mfRelief;
	SFloat32Vec3		msLight;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A Sculpt file's object since the view was kept (2026-12-06): a CSculptDocument and the view.  Reading an object needs
//all the fields its class names, so the view is a subclass's: a file written before it holds a CSculptDocument, which
//still reads, and opens with the view left as it is.
class CSculptViewDocument : public CSculptDocument
{
CONSTRUCTABLE(CSculptViewDocument);
DESTRUCTABLE(CSculptViewDocument);
public:
	STurntable	msView;

	void	Init(void);
	void	Class(void) override;
};


//A Sculpt file's object since files describe their fields (EditorPlan.txt F1): a CSculptViewDocument, the user's
//modifiers and the material's displacement.  It gains fields as Sculpt does, as a file with descriptions still opens once its classes gain fields.  The
//two classes below it don't: a file written before F1 has no descriptions, and SculptUpgrade reads one field by field as
//those classes name them, so they stay as such files hold them.  A file holding one of them opens with no modifiers and
//no displacement, as does one of this class written before a field was (a field gained is as Init leaves it).
class CSculptDescribedDocument : public CSculptViewDocument
{
CONSTRUCTABLE(CSculptDescribedDocument);
DESTRUCTABLE(CSculptDescribedDocument);
public:
	Ptr<CSculptModifiers>	mpModifiers;  //The user's, in the Modify tab.
	float32					mfDisplacement;  //The Output node's (CSculptNodes::GetDisplacement).

	void	Init(void);
	void	Class(void) override;
};


void	AddSculptConstructors(void);  //For every class a Sculpt file may hold.
void	SculptExportFilename(const char* szSculptFile, CChars* pszDest);


#endif // __SCULPT_DOCUMENT_H__

