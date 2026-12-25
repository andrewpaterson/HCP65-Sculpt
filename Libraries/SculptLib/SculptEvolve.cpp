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
#include "BaseLib/MemoryFile.h"
#include "StandardLib/EvolverFile.h"
#include "StandardLib/Objects.h"
#include "SculptScene.h"
#include "SculptEvolve.h"


//////////////////////////////////////////////////////////////////////////
//
// 9 to 10: a collection has no subroot flag.  The collections, and each
// class that holds one as a field of its own, are read as they were
// without it.
//
//////////////////////////////////////////////////////////////////////////
void AddSculptEvolverRows(CEvolver* pcEvolver)
{
	pcEvolver->AddFieldChange("CArrayCommonObject", CEvolver::EvolveLoadBlock);
	pcEvolver->AddFieldChange("CShapeGroup", CEvolver::EvolveLoadBlock);  //A union's and an intersection's.
	pcEvolver->AddFieldChange("CMaterial", CEvolver::EvolveLoadBlock);  //Its images' levels.
	pcEvolver->AddFieldChange("CMesh", CEvolver::EvolveLoadBlock);  //Its materials.
	pcEvolver->AddFieldChange("CSculptGraph", CEvolver::EvolveLoadBlock);
	pcEvolver->AddFieldChange("CSculptCompoundBase", CEvolver::EvolveLoadBlock);
	pcEvolver->AddFieldChange("CSculptSurroundedBase", CEvolver::EvolveLoadBlock);
	pcEvolver->AddFieldChange("CSculptScatterBase", CEvolver::EvolveLoadBlock);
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


//Why not, in up to three parts.
static void SculptNotEvolved(CChars* pszMessage, const char* szWhy, const char* szName = "", const char* szAfter = "")
{
	pszMessage->Append("Not evolved: ");
	pszMessage->Append(szWhy);
	pszMessage->Append(szName);
	pszMessage->Append(szAfter);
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
		SculptNotEvolved(pszMessage, "", szCopy.Text(), ", a copy of it as it was, is there already.  Move it away and evolve the file again.");
		szCopy.Kill();
		return false;
	}

	sLogConfig = gcLogger.SetSilent();
	if (!cFile.Init(szFilename))
	{
		gcLogger.SetConfig(&sLogConfig);
		SculptNotEvolved(pszMessage, "it isn't a file of objects.");
		cFile.Kill();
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
		SculptNotEvolved(pszMessage, "", szFailures.Text(), ".");
	}
	else if (!cFileUtil.Copy(szFilename, szCopy.Text()))
	{
		SculptNotEvolved(pszMessage, "it couldn't be copied to ", szCopy.Text(), " first.");
	}
	else if (!cEvolver.Evolve())
	{
		cFileUtil.Delete(szCopy.Text());
		SculptNotEvolved(pszMessage, "the evolver stopped, and the file is as it was.");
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
