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
#ifndef __SCULPT_EXPORT_H__
#define __SCULPT_EXPORT_H__
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "SculptBuilder.h"
#include "SculptShow.h"
#include "SculptScene.h"
#include "SculptSelection.h"


#define SCULPT_EXPORT_OBJ	"OBJ"	//The extension of a file written as an OBJ, in either case; any other is a scene file.


typedef CHashMapPrimitiveTemplate<CSculptInstance*, CConnection*>	CHashMapSculptConnection;
typedef CHashMapPrimitiveTemplate<CSculptBuilt*, CMeshEditor*>		CHashMapSculptMesh;


//Something File's exports write, to a file or files named by the name chosen.  The page keeps one while what the objects are drawn with is made
//(CSculptPage::StartExport), and Write then writes it.  The objects are made with the images it was asked for (GetShow), whatever the views'
//Show is.
//Design page: Docs/sculpt/design.md
class CSculptExport : public CObject
{
CONSTRUCTABLE(CSculptExport);
DESTRUCTABLE(CSculptExport);
protected:
	CChars		mszFilename;
	ESculptShow	meShow;

public:
	void			Init(const char* szFilename, ESculptShow eShow);
	void			Class(void) override;
	void			Free(void) override;

	const char*		GetFilename(void) const;
	ESculptShow		GetShow(void) const;
	virtual bool	Write(CSculptBuilder* pcBuilder, CSculptScene* pcScene) = 0;  //False if it couldn't be.
	static bool		IsOBJ(const char* szFilename);
};


//What Export and Export Selected write: the scene's objects, or those that were selected when it was
//asked for and are still in it when it's written.  It's an OBJ (SupportLib's SaveOBJ) if the file's name says so, otherwise a scene file.
//
//MakeScene is a scene of SupportLib's for either: an instance for each object, hidden ones too, as nothing in a file says they are.
//An instance's first connection is at the object's pivot, turned as it is, so a door exported with its pivot at the hinge is turned by that
//connection alone.  It hangs from the first of the object's parent, or stands in the world if that isn't written.  The mesh, which objects of one
//CSculptObject share, is what the object is drawn with, on that connection, or, as they may have a pivot each, on a second one
//that puts it back where it was from the pivot.  An object that makes nothing is its connection alone, for what hangs from it.  A compound's
//operands aren't written.  A mesh's material has its CSculptMaterial's name; an object with none has a plain one of its colour, its own.
class CSculptSceneExport : public CSculptExport
{
CONSTRUCTABLE(CSculptSceneExport);
DESTRUCTABLE(CSculptSceneExport);
protected:
	Ptr<CSculptSelection>		mpOnly;  //What was selected; NULL for the whole scene.
	CHashMapSculptConnection	mcConnections;  //Each object's first, while a scene is made.
	CHashMapSculptMesh			mcMeshes;  //Each mesh in the scene being made.

public:
	void				Init(const char* szFilename, Ptr<CSculptSelection> pOnly, ESculptShow eShow);
	void				Class(void) override;
	void				Free(void) override;

	bool				Write(CSculptBuilder* pcBuilder, CSculptScene* pcScene) override;

protected:
	Ptr<CScene>			MakeScene(CSculptBuilder* pcBuilder, CSculptScene* pcScene);
	Ptr<CInstance>		MakeInstance(CSculptBuilder* pcBuilder, Ptr<CSculptPlaced> pPlaced);
	void				AddCopies(CSculptBuilder* pcBuilder, Ptr<CSculptPlaced> pPlaced, Ptr<CInstance> pMade, Ptr<CConnection> pConnection);
	void				Hang(CSculptInstance* pcInstance);
	Ptr<CMeshEditor>	GetMesh(Ptr<CSculptPlaced> pPlaced);
	static Ptr<CConnection>	AddConnection(Ptr<CInstance> pMade, const char* szName, Ptr<CConnection> pParent);
	static bool			PivotMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest);
};


#endif // __SCULPT_EXPORT_H__

