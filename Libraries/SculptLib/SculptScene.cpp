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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "SculptScene.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterial::Init(void)
{
	Init("", NULL);
}


void CSculptMaterial::Init(const char* szName, Ptr<CSculptGraph> pGraph)
{
	PreInit();
	mszName.Init(szName);
	mpGraph = pGraph;
	PostInit();
}


void CSculptMaterial::Class(void)
{
	U_String(mszName);
	M_Pointer(mpGraph);
}


void CSculptMaterial::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptObject::Init(void)
{
	Init(NULL, NULL, NULL);
}


void CSculptObject::Init(Ptr<CSculptBase> pBase, Ptr<CSculptModifiers> pModifiers, Ptr<CSculptMaterial> pMaterial)
{
	PreInit();
	mpBase = pBase;
	mpModifiers = pModifiers;
	mpMaterial = pMaterial;
	PostInit();
}


void CSculptObject::Class(void)
{
	M_Pointer(mpBase);
	M_Pointer(mpModifiers);
	M_Pointer(mpMaterial);
}


void CSculptObject::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// At the origin, unturned, at scale 1, shown, not frozen, casting and
// receiving shadows: Max's new object.
//
//////////////////////////////////////////////////////////////////////////
void CSculptInstance::Init(void)
{
	Init("", NULL, NULL);
}


void CSculptInstance::Init(const char* szName, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent)
{
	PreInit();
	mszName.Init(szName);
	mpObject = pObject;
	mpParent = pParent;
	msPosition.Init(0, 0, 0);
	msRotation.Init(0, 0, 0);
	msScale.Init(1, 1, 1);
	mbHidden = false;
	mbFrozen = false;
	mbCastShadows = true;
	mbReceiveShadows = true;
	PostInit();
}


void CSculptInstance::Class(void)
{
	U_String(mszName);
	M_Pointer(mpObject);
	M_Pointer(mpParent);
	U_3Float32(msPosition);
	U_3Float32(msRotation);
	U_3Float32(msScale);
	U_Bool(mbHidden);
	U_Bool(mbFrozen);
	U_Bool(mbCastShadows);
	U_Bool(mbReceiveShadows);
}


void CSculptInstance::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No objects and no materials: the page makes the first of each.
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::Init(void)
{
	PreInit();

	mpObjects = OPMalloc<CArray<CSculptInstance>>();
	mpMaterials = OPMalloc<CArray<CSculptMaterial>>();
	miShow = 0;
	miSamples = 1;
	mfRelief = 0.0f;
	msLight.Init(0, 0, 1);
	msView.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::Class(void)
{
	M_Pointer(mpObjects);
	M_Pointer(mpMaterials);
	U_Int32(miShow);
	U_Int32(miSamples);
	U_Float32(mfRelief);
	U_3Float32(msLight);
	U_Data(STurntable, msView);
}


void CSculptScene::Free(void) {}
size CSculptScene::NumObjects(void) { return mpObjects.IsNull() ? 0 : mpObjects->NumElements(); }
size CSculptScene::NumMaterials(void) { return mpMaterials.IsNull() ? 0 : mpMaterials->NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptInstance> CSculptScene::GetObjectAt(size uiIndex)
{
	if (uiIndex >= NumObjects())
	{
		return NULL;
	}
	return mpObjects->Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptScene::GetMaterialAt(size uiIndex)
{
	if (uiIndex >= NumMaterials())
	{
		return NULL;
	}
	return mpMaterials->Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A new object's name, or a material's: szKind and two digits, one more
// than the most any object (or material) of the scene named szKind and
// digits has, Sphere01 for the first, as Max names them.  Two objects
// may still have the same name, if the user gives it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::NewName(const char* szKind, bool bMaterial, CChars* pszDest)
{
	size		i;
	size		uiNum;
	size		uiLength;
	int32		iMost;
	int32		iNumber;
	const char*	szName;
	const char*	szDigits;

	iMost = 0;
	uiLength = StrLen(szKind);
	uiNum = bMaterial ? NumMaterials() : NumObjects();
	for (i = 0; i < uiNum; i++)
	{
		szName = bMaterial ? GetMaterialAt(i)->mszName.Text() : GetObjectAt(i)->mszName.Text();
		if (StringStartsWith(szName, szKind) && (szName[uiLength] != '\0'))
		{
			iNumber = 0;
			for (szDigits = &szName[uiLength]; (*szDigits >= '0') && (*szDigits <= '9'); szDigits++)
			{
				iNumber = iNumber * 10 + (*szDigits - '0');
			}
			if ((*szDigits == '\0') && (iNumber > iMost))
			{
				iMost = iNumber;
			}
		}
	}

	pszDest->Init(szKind);
	if (iMost + 1 < 10)
	{
		pszDest->Append('0');
	}
	pszDest->Append(iMost + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The solid textures and shapes a material may hold, and Sculpt's own.
//
//////////////////////////////////////////////////////////////////////////
void AddSculptConstructors(void)
{
	AddSolidTextureConstructors();
	gcObjects.AddConstructor<CSculptScene>();
	gcObjects.AddConstructor<CSculptInstance>();
	gcObjects.AddConstructor<CSculptObject>();
	gcObjects.AddConstructor<CSculptBase>();
	gcObjects.AddConstructor<CSculptShapeBase>();
	gcObjects.AddConstructor<CSculptMaterial>();
	gcObjects.AddConstructor<CSculptGraph>();
	gcObjects.AddConstructor<CSculptNode>();
	gcObjects.AddConstructor<CSculptModifiers>();
	gcObjects.AddConstructor<CArray<CSculptInstance>>();
	gcObjects.AddConstructor<CArray<CSculptMaterial>>();
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the program's schema Sculpt's, at Sculpt's versions: a file
// written from then on says so, and one of another name or major version
// isn't read.  A program that reads a material Sculpt exported is of
// Sculpt's schema too, and calls this before it does.
//
//////////////////////////////////////////////////////////////////////////
void SetSculptSchemaIdentity(void)
{
	gcObjects.SetSchemaIdentity(SCULPT_SCHEMA_NAME, SCULPT_SCHEMA_MAJOR, SCULPT_SCHEMA_MINOR);
}


//////////////////////////////////////////////////////////////////////////
//
// The file Export Material suggests for the Sculpt file szSculptFile:
// beside it, its name and " Material", as both are DRG files and the
// material written over the Sculpt file would lose the rest.  Empty for
// no Sculpt file.
//
//////////////////////////////////////////////////////////////////////////
void SculptExportFilename(const char* szSculptFile, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init();
	if ((szSculptFile == NULL) || (szSculptFile[0] == '\0'))
	{
		return;
	}
	pszDest->Append(szSculptFile);
	cFileUtil.RemoveExtension(pszDest);
	pszDest->Append(" Material.DRG");
}
