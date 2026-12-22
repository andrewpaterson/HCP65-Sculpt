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
#include "SculptDocument.h"
#include "SculptEvolve.h"


//////////////////////////////////////////////////////////////////////////
//
// 1 to 2: a node gained the Displacement, 0 in every node until the
// document's rule gives the output its own.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveNode(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptNode*	pcNode;

	pcNode = (CSculptNode*)pcObject;
	pcNode->mfDisplacement = 0.0f;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// 1 to 2: the document's Displacement goes onto its graph's Output node,
// which the node's row has evolved already.  The graph and the node are
// marked changed, as the evolver writes only the changed objects the
// evolved object reaches.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveDocument(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptDocument*	pcDocument;
	Ptr<CSculptNode>	pOutput;
	float32				fDisplacement;

	pcDocument = (CSculptDocument*)pcObject;
	if (!pcOld->GetData("mfDisplacement", &fDisplacement, sizeof(fDisplacement)))
	{
		return false;
	}
	if (pcDocument->mpGraph.IsNull())
	{
		return true;
	}
	pOutput = pcDocument->mpGraph->GetOutput();
	pOutput->mfDisplacement = fDisplacement;
	pOutput->SetDirty(true);
	pcDocument->mpGraph->SetDirty(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The node's row first: the document's rule reads the node.
//
//////////////////////////////////////////////////////////////////////////
void AddSculptEvolverRows(CEvolver* pcEvolver)
{
	pcEvolver->AddFieldChange("CSculptNode", SculptEvolveNode);
	pcEvolver->AddFieldChange("CSculptDocument", SculptEvolveDocument);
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
