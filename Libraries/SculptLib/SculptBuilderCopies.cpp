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
#include "SculptBuilder.h"


//////////////////////////////////////////////////////////////////////////
//
// pInstance as it's copied now.  Its pivot is what stands at each place,
// so what's before its matrix is the pivot's position the other way.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindCopied(Ptr<CSculptInstance> pInstance, SSculptCopied* psCopied)
{
	Ptr<CSculptPlaced>	pPlaced;
	SFloat32Vec3		sPivot;
	CArrayMaterial*		papPlain;
	size				i;

	psCopied->pcEditor = NULL;
	psCopied->pcPlain = NULL;
	psCopied->pcMade = NULL;
	psCopied->sStands.Identity();
	pPlaced = FindPlaced(pInstance);
	if (pPlaced.IsNull() || pPlaced->mpBuilt.IsNull() || pPlaced->MakesCopies() || !pPlaced->mpBuilt->mbMeshShown)
	{
		return;
	}
	psCopied->pcEditor = &pPlaced->mpBuilt->mpEditor;
	psCopied->pcMade = &pPlaced->mpBuilt->mpMade;
	papPlain = &pPlaced->GetMesh()->mapMaterials;
	for (i = 0; (psCopied->pcPlain == NULL) && (i < papPlain->NumElements()); i++)
	{
		psCopied->pcPlain = &papPlain->Get(i);
	}
	pInstance->GetWorldMatrix(&psCopied->sStands);
	psCopied->sStands.pos.Init(0.0f, 0.0f, 0.0f, 1.0f);
	Float32Vec3TransformCoord(&sPivot, &pInstance->msPivotPosition, &psCopied->sStands);
	psCopied->sStands.pos.Init(-sPivot.x, -sPivot.y, -sPivot.z, 1.0f);
}


void CSculptBuilder::FindCopies(void)
{
	size	i;

	for (i = 0; i < mapCopying.NumElements(); i++)
	{
		FindCopies(mapCopying.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pPlaced's copies are of what its base copies as that is now, where its
// job shown put them.  Nothing if they are already.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::FindCopies(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CSculptBase>	pBase;
	CArraySculptCopied	asCopied;
	SSculptCopied*		psNow;
	SSculptCopied*		psWas;
	bool				bOthers;
	bool				bMoved;
	int					i;

	pBase = pPlaced->mpInstance->mpObject->mpBase;
	asCopied.Init();
	bOthers = (pPlaced->mpCopiesOf != pPlaced->mpBuilt->mpMade) || (pBase->NumCopied() != (size)pPlaced->masCopied.NumElements());
	bMoved = false;
	for (i = 0; i < (int)pBase->NumCopied(); i++)
	{
		psNow = asCopied.Add();
		FindCopied(pBase->GetCopied(i), psNow);
		if (!bOthers)
		{
			psWas = pPlaced->masCopied.Get(i);
			bOthers = (psNow->pcEditor != psWas->pcEditor) || (psNow->pcPlain != psWas->pcPlain);
			bMoved = bMoved || (psNow->pcMade != psWas->pcMade) || !Float4x4Equals(&psNow->sStands, &psWas->sStands);
		}
	}
	if (bOthers || bMoved)
	{
		pPlaced->masCopied.Copy(&asCopied);
	}
	if (bOthers)
	{
		MakeCopies(pPlaced);
	}
	if (bOthers || bMoved)
	{
		pPlaced->PlaceCopies();
	}
	asCopied.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An instance mesh and its connection for each copy, in the places' order,
// with the materials what it's a copy of is drawn with, so the renderers have nothing
// more to make of the mesh.  They're where PlaceCopies puts them.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::MakeCopies(Ptr<CSculptPlaced> pPlaced)
{
	Ptr<CSculptBase>	pBase;
	Ptr<CConnection>	pOwn;
	Ptr<CConnection>	pConnection;
	Ptr<CInstanceMesh>	pMesh;
	CArrayMaterial*		papPlain;
	SFloat4x4			sLocal;
	size				uiCopied;
	size				i;
	size				j;

	pBase = pPlaced->mpInstance->mpObject->mpBase;
	pPlaced->mpCopiesOf = pPlaced->mpBuilt->mpMade;
	pOwn = pPlaced->GetConnection();
	pPlaced->mpDrawn->mapMeshes.RemoveAll();
	pPlaced->mpDrawn->mapConnections.RemoveAll();
	pPlaced->mpDrawn->mapConnections.Add(pOwn);
	for (i = 0; i < pPlaced->NumCopies(); i++)
	{
		if (!pPlaced->GetCopy(i, &uiCopied, &sLocal))
		{
			continue;
		}
		pConnection = OTMalloc<CConnection>();
		pConnection->mpParent = pOwn;
		pPlaced->mpDrawn->mapConnections.Add(pConnection);
		pMesh = OTMalloc<CInstanceMesh>(Ptr<CMeshEditor>(pPlaced->masCopied.Get((int)uiCopied)->pcEditor));
		pMesh->mapConnections.Add(pConnection);
		papPlain = &FindPlaced(pBase->GetCopied(uiCopied))->GetMesh()->mapMaterials;
		for (j = 0; j < papPlain->NumElements(); j++)
		{
			pMesh->mapMaterials.Add(papPlain->Get(j));
		}
		pPlaced->mpDrawn->mapMeshes.Add(pMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a scatter that's shown copies is as much in the view as it is, and
// isn't hidden, though the object itself may be.
//
//////////////////////////////////////////////////////////////////////////
void CSculptBuilder::ShowCopiedInView(void)
{
	Ptr<CSculptPlaced>	pPlaced;
	Ptr<CSculptPlaced>	pCopied;
	Ptr<CSculptBase>	pBase;
	size				i;
	size				j;

	for (i = 0; i < mapCopying.NumElements(); i++)
	{
		pPlaced = mapCopying.Get(i);
		pBase = pPlaced->mpInstance->mpObject->mpBase;
		for (j = 0; pPlaced->IsShown() && (j < pBase->NumCopied()); j++)
		{
			pCopied = FindPlaced(pBase->GetCopied(j));
			if (pCopied.IsNotNull() && pCopied->mpBuilt.IsNotNull())
			{
				pCopied->mpBuilt->mbAllHidden = false;
				pCopied->mpBuilt->mbInView = pCopied->mpBuilt->mbInView || pPlaced->mpBuilt->mbInView;
			}
		}
	}
}
