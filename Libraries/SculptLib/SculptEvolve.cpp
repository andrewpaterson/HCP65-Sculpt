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
#include "SupportLib/Material.h"
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshSheet.h"
#include "ProceduralLib/MeshTree.h"
#include "SculptGenerator.h"
#include "SculptScene.h"
#include "SculptEvolve.h"


//////////////////////////////////////////////////////////////////////////
//
// 7 to 8: no material was two sided, nor a sheet's faces, whose mesh has a
// leaf's faces both ways.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveMaterial(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	((CMaterial*)pcObject)->msProperties.mbTwoSided = false;
	return CEvolver::EvolveLoadBlock(pcOld, pcObject, pcEvolver);  //Its images'.
}


static bool SculptEvolveSculptMaterial(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	((CSculptMaterial*)pcObject)->mbTwoSided = false;
	return true;
}


static bool SculptEvolveSheet(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	((CMeshSheet*)pcObject)->mbTwoSided = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// 7 to 8: Leaf faces and Flower faces counted both sides of each, and count
// one, so half as many are as many leaves.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveGenerator(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptGeneratorBase*	pcBase;
	int32					iLeafFaces;
	int32					iFlowerFaces;

	pcBase = (CSculptGeneratorBase*)pcObject;
	switch (pcBase->GetGenerator())
	{
	case SG_Tree:
		iLeafFaces = MTS_LeafFaces;
		iFlowerFaces = MTS_FlowerFaces;
		break;
	case SG_Plant:
		iLeafFaces = MPS_LeafFaces;
		iFlowerFaces = MPS_FlowerFaces;
		break;
	case SG_Climber:
		iLeafFaces = MCS_LeafFaces;
		iFlowerFaces = MCS_FlowerFaces;
		break;
	default:
		return true;
	}
	pcBase->HalveValue(iLeafFaces);
	pcBase->HalveValue(iFlowerFaces);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSculptEvolverRows(CEvolver* pcEvolver)
{
	pcEvolver->AddFieldChange("CMaterial", SculptEvolveMaterial);
	pcEvolver->AddFieldChange("CSculptMaterial", SculptEvolveSculptMaterial);
	pcEvolver->AddFieldChange("CMeshSheet", SculptEvolveSheet);
	pcEvolver->AddFieldChange("CSculptGeneratorBase", SculptEvolveGenerator);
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
