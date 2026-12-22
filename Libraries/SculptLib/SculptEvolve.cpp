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
#include "BaseLib/FileUtil.h"
#include "StandardLib/EvolverFields.h"
#include "StandardLib/EvolverFile.h"
#include "StandardLib/Objects.h"
#include "SculptScene.h"
#include "SculptEvolve.h"


//////////////////////////////////////////////////////////////////////////
//
// 2 to 3: CSculptDocument, renamed CSculptScene, keeps the settings and the
// view, which the evolver copies as they were, and its other fields
// become its one object: a material named Material01 with its graph, a
// base of its shape and spheres, the CSculptObject of those and its
// modifiers, and an object named for the shape (Sphere01, Box01, Sphere
// and Box01, Sculpted01) at the origin, unturned, at scale 1, shown, not
// frozen, casting and receiving shadows.  The objects made are written
// with the scene, which reaches them.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveScene(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptScene*			pcScene;
	Ptr<CSculptGraph>		pGraph;
	Ptr<CShape>				pSculpted;
	Ptr<CSculptModifiers>	pModifiers;
	Ptr<CSculptMaterial>	pMaterial;
	Ptr<CSculptShapeBase>	pBase;
	Ptr<CSculptInstance>	pInstance;
	int32					iShape;
	int32					iSpheres;
	CChars					szName;

	pcScene = (CSculptScene*)pcObject;
	if (!pcOld->GetInt32("miShape", &iShape) || !pcOld->GetInt32("miSpheres", &iSpheres))
	{
		return false;
	}
	pGraph = pcOld->GetPointer("mpGraph");
	pSculpted = pcOld->GetPointer("mpSculpted");
	pModifiers = pcOld->GetPointer("mpModifiers");
	if (pModifiers.IsNull())
	{
		pModifiers = OPMalloc<CSculptModifiers>();
	}

	pcScene->mpObjects = OPMalloc<CArray<CSculptInstance>>();
	pcScene->mpMaterials = OPMalloc<CArray<CSculptMaterial>>();
	pMaterial = OPMalloc<CSculptMaterial>("Material01", pGraph);
	pcScene->mpMaterials->Add(pMaterial);
	pBase = OPMalloc<CSculptShapeBase>((ESculptShape)iShape, pSculpted, iSpheres);
	szName.Init(pBase->GetKindName());
	szName.Append("01");
	pInstance = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pBase, pModifiers, pMaterial), Ptr<CSculptInstance>());
	szName.Kill();
	pcScene->mpObjects->Add(pInstance);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The rename first: the rows name classes as they are now.
//
//////////////////////////////////////////////////////////////////////////
void AddSculptEvolverRows(CEvolver* pcEvolver)
{
	pcEvolver->AddRename("CSculptDocument", "CSculptScene");
	pcEvolver->AddFieldChange("CSculptScene", SculptEvolveScene);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SculptEvolvedCopyName(const char* szFilename, CChars* pszDest)
{
	pszDest->Init(szFilename);
	pszDest->Append(".v");
	pszDest->Append((int32)(SCULPT_SCHEMA_MAJOR - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// The file checked, copied, and evolved by the rows, with an object
// system of Sculpt's schema and classes over it.
//
//////////////////////////////////////////////////////////////////////////
bool EvolveSculptFile(const char* szFilename, CChars* pszMessage)
{
	CFileUtil		cFileUtil;
	CEvolverFile	cFile;
	CEvolver		cEvolver;
	CChars			szCopy;
	CChars			szFailures;
	SLogConfig		sLogConfig;
	bool			bEvolved;

	pszMessage->Init();
	if (!cFileUtil.Exists(szFilename))
	{
		pszMessage->Append("There's no such file.");
		return false;
	}
	SculptEvolvedCopyName(szFilename, &szCopy);
	if (cFileUtil.Exists(szCopy.Text()))
	{
		pszMessage->Append("Not evolved: ");
		pszMessage->Append(szCopy.Text());
		pszMessage->Append(", a copy of it as it was, is there already.  Move it away and evolve the file again.");
		szCopy.Kill();
		return false;
	}

	sLogConfig = gcLogger.SetSilent();
	if (!cFile.Init(szFilename))
	{
		gcLogger.SetConfig(&sLogConfig);
		pszMessage->Append("Not evolved: it isn't a file of objects.");
		szCopy.Kill();
		return false;
	}
	ObjectsInit(&cFile, &cFile);
	SetSculptSchemaIdentity();
	AddSculptConstructors();
	cEvolver.Init(&gcObjects, &cFile, SCULPT_SCHEMA_NAME, SCULPT_SCHEMA_MAJOR, SCULPT_SCHEMA_MINOR);
	AddSculptEvolverRows(&cEvolver);

	bEvolved = false;
	szFailures.Init();
	if (!cEvolver.Check(&szFailures))
	{
		pszMessage->Append("Not evolved: ");
		pszMessage->Append(szFailures.Text());
		pszMessage->Append('.');
	}
	else if (!cFileUtil.Copy(szFilename, szCopy.Text()))
	{
		pszMessage->Append("Not evolved: it couldn't be copied to ");
		pszMessage->Append(szCopy.Text());
		pszMessage->Append(" first.");
	}
	else if (!cEvolver.Evolve())
	{
		cFileUtil.Delete(szCopy.Text());
		pszMessage->Append("Not evolved: the evolver stopped, and the file is as it was.");
	}
	else
	{
		bEvolved = true;
		pszMessage->Append("Evolved to version ");
		pszMessage->Append((int32)SCULPT_SCHEMA_MAJOR);
		pszMessage->Append("; the file as it was is ");
		pszMessage->Append(szCopy.Text());
		pszMessage->Append('.');
	}
	szFailures.Kill();
	cEvolver.Kill();
	ObjectsKill(false);
	cFile.Kill();
	gcLogger.SetConfig(&sLogConfig);
	szCopy.Kill();
	return bEvolved;
}
