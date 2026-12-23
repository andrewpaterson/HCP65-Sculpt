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
// 3 to 4: an object has a pivot, at its origin, and a colour, which
// SculptEvolveColours gives it once every object is evolved, as only the
// scene knows its place.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveInstance(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptInstance*	pcInstance;

	pcInstance = (CSculptInstance*)pcObject;
	pcInstance->muiColour = SculptObjectColour(0);
	pcInstance->msPivotPosition.Init(0, 0, 0);
	pcInstance->msPivotRotation.Init(0, 0, 0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// 3 to 4: a material says how large the image baked of it is, as every
// one was before but for the largest.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveMaterial(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptMaterial*	pcMaterial;

	pcMaterial = (CSculptMaterial*)pcObject;
	pcMaterial->mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;
	pcMaterial->miLargestImage = SCULPT_LARGEST_IMAGE;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// 3 to 4: each of the scene's objects has the palette's colour for its
// place in the list, as if they had been made in that order now.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveColours(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptScene*			pcScene;
	Ptr<CSculptInstance>	pInstance;
	size					i;

	pcScene = (CSculptScene*)pcObject;
	for (i = 0; i < pcScene->NumObjects(); i++)
	{
		pInstance = pcScene->GetObjectAt(i);
		pInstance->muiColour = SculptObjectColour(i);
		pInstance->SetDirty(true);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSculptEvolverRows(CEvolver* pcEvolver)
{
	pcEvolver->AddFieldChange("CSculptInstance", SculptEvolveInstance);
	pcEvolver->AddFieldChange("CSculptMaterial", SculptEvolveMaterial);
	pcEvolver->AddInstanceChange("CSculptScene", SculptEvolveColours);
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
