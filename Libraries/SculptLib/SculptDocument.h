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

//The schema Sculpt's files, and the materials' files it exports, are of (StandardLib's objects.md, "Files hold their
//schema"; SetSculptSchemaIdentity).  The major version is the classes': raise it with any change to a class a file may
//hold (a field gained, lost, moved or changed, a Save's version, or what a field means), and write the database
//evolver's rule with it, as a file of another major version fails to open.  The minor version is Sculpt's own: raise
//it when Sculpt does something else with the same classes; a file of another minor version still opens.
#define SCULPT_SCHEMA_NAME		"Sculpt"
#define SCULPT_SCHEMA_MAJOR		1
#define SCULPT_SCHEMA_MINOR		0


//What a Sculpt file holds: the material's graph, its nodes where they were, the spheres dropped, the panel's settings,
//the view, the user's modifiers and the material's displacement.  It's the named object of the file
//(WriteNamedObjectFile).  The page keeps one from the start, the material's database object, held by the root, and
//holding what's shown as the page's history moves (CSculptPage::KeepDocument); a file read takes its place.  It gains
//fields as Sculpt does, and a file written before it gained one doesn't open (EditorPlan.txt E28, E32).  A file that holds a material alone (ProceduralLib's
//WriteSolidMaterial) is opened too, as a graph to arrange.
class CSculptDocument : public CObject
{
CONSTRUCTABLE(CSculptDocument);
DESTRUCTABLE(CSculptDocument);
public:
	Ptr<CSculptGraph>		mpGraph;
	Ptr<CShape>				mpSculpted;  //NULL for no spheres.
	int32					miSpheres;
	int32					miShape;  //An ESculptShape,
	int32					miShow;  //and an ESculptShow.
	int32					miSamples;
	float32					mfRelief;
	SFloat32Vec3			msLight;
	STurntable				msView;
	Ptr<CSculptModifiers>	mpModifiers;  //The user's, in the Modify tab.
	float32					mfDisplacement;  //The Output node's (CSculptNodes::GetDisplacement).

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


void	AddSculptConstructors(void);  //For every class a Sculpt file may hold.
void	SetSculptSchemaIdentity(void);  //Before a Sculpt file or one of its materials' is read or written: a page's Init calls it.
void	SculptExportFilename(const char* szSculptFile, CChars* pszDest);


#endif // __SCULPT_DOCUMENT_H__

