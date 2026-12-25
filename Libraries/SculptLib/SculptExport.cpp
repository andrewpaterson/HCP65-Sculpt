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
#include "BaseLib/Float4x4.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/OBJWriter.h"
#include "SculptExport.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptExport::Init(const char* szFilename, ESculptShow eShow)
{
	PreInit();
	mszFilename.Init(szFilename);
	meShow = eShow;
	PostInit();
}


void CSculptExport::Class(void)
{
	Transient();  //The page's: never saved.
	U_String(mszFilename);
	U_Enum(meShow);
}


void CSculptExport::Free(void) { mszFilename.Kill(); }
const char* CSculptExport::GetFilename(void) const { return mszFilename.Text(); }
ESculptShow CSculptExport::GetShow(void) const { return meShow; }


bool CSculptExport::IsOBJ(const char* szFilename)
{
	CFileUtil	cFileUtil;

	return cFileUtil.IsExtension(szFilename, SCULPT_EXPORT_OBJ, true);
}


//////////////////////////////////////////////////////////////////////////
//
// pOnly is a selection of what's to be written, NULL for the scene.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSceneExport::Init(const char* szFilename, Ptr<CSculptSelection> pOnly, ESculptShow eShow)
{
	PreInit();
	CSculptExport::Init(szFilename, eShow);
	mpOnly = pOnly;
	mcConnections.Init();
	mcMeshes.Init();
	PostInit();
}


void CSculptSceneExport::Class(void)
{
	CSculptExport::Class();
	M_Pointer(mpOnly);
	U_Unknown(CHashMapSculptConnection, mcConnections);
	U_Unknown(CHashMapSculptMesh, mcMeshes);
}


void CSculptSceneExport::Free(void)
{
	mcMeshes.Kill();
	mcConnections.Kill();
	CSculptExport::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// What's made of the scene's objects as they are now.  A coarse mesh is
// taken as it is: the page waits for whole ones.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScene> CSculptSceneExport::MakeScene(CSculptBuilder* pcBuilder, CSculptScene* pcScene)
{
	Ptr<CScene>				pMade;
	Ptr<CSculptInstance>	pInstance;
	size					i;

	mcConnections.ReInit();
	mcMeshes.ReInit();
	pMade = OTMalloc<CScene>();
	for (i = 0; i < pcScene->NumObjects(); i++)
	{
		pInstance = pcScene->GetObjectAt(i);
		if (mpOnly.IsNull() || mpOnly->Has(pInstance))
		{
			pMade->mapInstances.Add(MakeInstance(pcBuilder, pcBuilder->FindPlaced(pInstance)));
		}
	}
	for (i = 0; i < pcScene->NumObjects(); i++)
	{
		pInstance = pcScene->GetObjectAt(i);
		Hang(&pInstance);  //Once every object has its connection, as a parent may come after its child.
	}
	pMade->UpdateConnections();
	mcConnections.ReInit();
	mcMeshes.ReInit();
	return pMade;
}


Ptr<CInstance> CSculptSceneExport::MakeInstance(CSculptBuilder* pcBuilder, Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CInstance>			pMade;
	Ptr<CInstanceMesh>		pMesh;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CConnection>		pConnection;
	CSculptInstance*		pcInstance;
	CChars					szMesh;
	SFloat4x4				sPivot;
	bool					bCopies;

	pcInstance = &pPlaced->mpInstance;
	pMade = OTMalloc<CInstance>();
	pMade->mszName.Set(pcInstance->mszName.Text());
	pConnection = AddConnection(pMade, pcInstance->mszName.Text(), Ptr<CConnection>());
	*mcConnections.Put(pcInstance) = &pConnection;

	bCopies = pPlaced->MakesCopies();
	if (!bCopies)
	{
		pEditor = GetMesh(pPlaced);
		if (pEditor.IsNull())
		{
			return pMade;
		}
	}
	if (PivotMatrix(pcInstance, &sPivot))
	{
		szMesh.Init(pcInstance->mszName.Text());
		szMesh.Append(" Mesh");
		pConnection = AddConnection(pMade, szMesh.Text(), pConnection);
		sPivot.Inverse(&pConnection->msLocalMatrix, NULL);
		szMesh.Kill();
	}
	if (bCopies)
	{
		AddCopies(pcBuilder, pPlaced, pMade, pConnection);
		return pMade;
	}
	pMesh = pMade->AddMesh(pEditor);
	pMesh->mapConnections.Add(pConnection);
	CSculptPlaced::DressMesh(&pMesh, pcInstance, pcInstance->mszName.Text());
	return pMade;
}


//A new connection of pMade's that hangs from pParent, NULL for none.
Ptr<CConnection> CSculptSceneExport::AddConnection(Ptr<CInstance> pMade, const char* szName, Ptr<CConnection> pParent)
{
	Ptr<CConnection>	pConnection;

	pConnection = OTMalloc<CConnection>();
	pConnection->mszName.Set(szName);
	pConnection->mpParent = pParent;
	pMade->mapConnections.Add(pConnection);
	return pConnection;
}


//////////////////////////////////////////////////////////////////////////
//
// The copies pPlaced, a scatter, shows: an instance of its mesh each, on a
// connection of its own from pConnection, all of one object with the same
// materials.  The object copied needn't be written itself.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSceneExport::AddCopies(CSculptBuilder* pcBuilder, Ptr<CSculptPlaced> pPlaced, Ptr<CInstance> pMade, Ptr<CConnection> pConnection)
{
	Ptr<CSculptBase>		pBase;
	Ptr<CSculptInstance>	pCopied;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CInstanceMesh>		pMesh;
	Ptr<CInstanceMesh>		pFirst;
	Ptr<CConnection>		pCopy;
	CArray<CInstanceMesh>	apFirst;  //Of each object copied, in the base's order, NULL until there's one.
	SFloat4x4				sLocal;
	size					uiCopied;
	size					i;
	size					j;

	pBase = pPlaced->mpInstance->mpObject->mpBase;
	apFirst.Init();
	for (i = 0; i < pBase->NumCopied(); i++)
	{
		apFirst.Add(Ptr<CInstanceMesh>());
	}
	for (i = 0; i < pcBuilder->NumCopies(pPlaced); i++)
	{
		if (!pcBuilder->GetCopy(pPlaced, i, &uiCopied, &sLocal))
		{
			continue;
		}
		pCopied = pBase->GetCopied(uiCopied);
		pEditor = GetMesh(pcBuilder->FindPlaced(pCopied));
		if (pEditor.IsNull())
		{
			continue;
		}
		pCopy = AddConnection(pMade, pCopied->mszName.Text(), pConnection);
		pCopy->msLocalMatrix = sLocal;
		pMesh = pMade->AddMesh(pEditor);
		pMesh->mapConnections.Add(pCopy);
		pFirst = apFirst.Get(uiCopied);
		if (pFirst.IsNull())
		{
			CSculptPlaced::DressMesh(&pMesh, &pCopied, pCopied->mszName.Text());
			apFirst.Set(uiCopied, pMesh);
			continue;
		}
		for (j = 0; j < pFirst->mapMaterials.NumElements(); j++)
		{
			pMesh->mapMaterials.Add(pFirst->mapMaterials.Get(j));
		}
	}
	apFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh an object is drawn with, one editor of it for every object of
// its CSculptObject, named for the first; NULL for none.  Naming its
// materials is all that's done to what the view draws.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshEditor> CSculptSceneExport::GetMesh(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMesh>				pMesh;
	Ptr<CSculptMaterial>	pMaterial;
	CSculptBuilt*			pcBuilt;
	CMeshEditor**			ppcEditor;
	size					i;

	pcBuilt = &pPlaced->mpBuilt;
	if ((pcBuilt == NULL) || !pcBuilt->mbMeshShown)
	{
		return NULL;
	}
	ppcEditor = mcMeshes.Get(pcBuilt);
	if (ppcEditor != NULL)
	{
		return Ptr<CMeshEditor>(*ppcEditor);
	}

	pMesh = pcBuilt->mpEditor->GetOutput();
	if (pMesh.IsNull() || (pMesh->NumFaces() == 0))
	{
		return NULL;
	}
	pEditor = OTMalloc<CMeshEditor>(pMesh);
	pEditor->mszName.Set(pPlaced->mpInstance->mszName.Text());
	for (i = 0; i < pMesh->mcMaterials.mapMaterials.NumElements(); i++)
	{
		pMaterial = pcBuilt->mpObject->GetMaterial(pcBuilt->mpObject->mpBase->GetMeshSlot((int32)i));
		if (pMaterial.IsNotNull())
		{
			pMesh->mcMaterials.mapMaterials.Get(i)->mszName.Set(pMaterial->mszName.Text());
		}
	}
	*mcMeshes.Put(pcBuilt) = &pEditor;
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// Its connection is placed from its parent's, each being at its object's
// pivot.
//
//////////////////////////////////////////////////////////////////////////
void CSculptSceneExport::Hang(CSculptInstance* pcInstance)
{
	CConnection**		ppcConnection;
	CConnection**		ppcParent;
	CSculptInstance*	pcParent;
	SFloat4x4			sPivot;
	SFloat4x4			sPlace;
	SFloat4x4			sParentPivot;
	SFloat4x4			sBack;
	SFloat4x4			sFromParent;

	ppcConnection = mcConnections.Get(pcInstance);
	if (ppcConnection == NULL)
	{
		return;
	}
	pcParent = &pcInstance->mpParent;
	ppcParent = (pcParent != NULL) ? mcConnections.Get(pcParent) : NULL;
	PivotMatrix(pcInstance, &sPivot);
	if (ppcParent == NULL)
	{
		CSculptBuilder::WorldMatrix(pcInstance, &sPlace);
		Float4x4Multiply(&(*ppcConnection)->msLocalMatrix, &sPivot, &sPlace);
		return;
	}
	(*ppcConnection)->mpParent = Ptr<CConnection>(*ppcParent);
	CSculptBuilder::LocalMatrix(pcInstance, &sPlace);
	Float4x4Multiply(&sFromParent, &sPivot, &sPlace);
	if (PivotMatrix(pcParent, &sParentPivot))
	{
		sParentPivot.Inverse(&sBack, NULL);
		Float4x4Multiply(&(*ppcConnection)->msLocalMatrix, &sFromParent, &sBack);
	}
	else
	{
		(*ppcConnection)->msLocalMatrix = sFromParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pivot's place in the object's own space.  False if it's the
// object's own origin, not turned: psDest is then the identity.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSceneExport::PivotMatrix(CSculptInstance* pcInstance, SFloat4x4* psDest)
{
	SFloat32Vec3*	psPosition;
	SFloat32Vec3*	psRotation;

	psPosition = &pcInstance->msPivotPosition;
	psRotation = &pcInstance->msPivotRotation;
	CSculptBuilder::TurnMatrix(psRotation, psDest);
	psDest->pos.x = psPosition->x;
	psDest->pos.y = psPosition->y;
	psDest->pos.z = psPosition->z;
	return (psPosition->x != 0.0f) || (psPosition->y != 0.0f) || (psPosition->z != 0.0f) ||
		   (psRotation->x != 0.0f) || (psRotation->y != 0.0f) || (psRotation->z != 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// False if it couldn't be, leaving no file.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptSceneExport::Write(CSculptBuilder* pcBuilder, CSculptScene* pcScene)
{
	Ptr<CScene>	pMade;

	pMade = MakeScene(pcBuilder, pcScene);
	return IsOBJ(mszFilename.Text()) ? SaveOBJ(&pMade, mszFilename.Text()) : pMade->WriteFile(mszFilename.Text());
}

