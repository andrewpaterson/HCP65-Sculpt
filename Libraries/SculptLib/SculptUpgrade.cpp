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
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ObjectFileGeneral.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Box.h"
#include "SupportLib/ShapeGroup.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "SupportLib/ShapeSubtraction.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/SolidBricks.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidSlope.h"
#include "SculptDocument.h"
#include "SculptUpgrade.h"


//////////////////////////////////////////////////////////////////////////
//
// (x, y, z) to (x, z, -y): z, up, becomes y, and -y, which faced the
// view, becomes +z.  Back is (x, -z, y).
//
//////////////////////////////////////////////////////////////////////////
void SculptTurnUp(SFloat32Vec3* psVector, bool bBack)
{
	float32	fY;

	fY = psVector->y;
	if (!bBack)
	{
		psVector->y = psVector->z;
		psVector->z = -fY;
	}
	else
	{
		psVector->y = -psVector->z;
		psVector->z = fY;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The three rows of a matrix turned as SculptTurnUp turns a vector's
// components: the turn on the left of a matrix that turns space.
//
//////////////////////////////////////////////////////////////////////////
static void SculptTurnUpRows(SFloat32Vec3* pasRows, bool bBack)
{
	SFloat32Vec3	sRow1;

	sRow1 = pasRows[1];
	if (!bBack)
	{
		pasRows[1] = pasRows[2];
		pasRows[2].Init(-sRow1.x, -sRow1.y, -sRow1.z);
	}
	else
	{
		pasRows[1].Init(-pasRows[2].x, -pasRows[2].y, -pasRows[2].z);
		pasRows[2] = sRow1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A texture's own space is turned with the world: a point's own position
// is ((point - origin) . axis) / scale, so with the turn R the origin
// becomes R origin and the axes, as the rows of a matrix A, R A R^T.  A
// value in its own space is turned as a point is: a slope's direction,
// and a brick's size, whose height and depth swap.
//
//////////////////////////////////////////////////////////////////////////
static void SculptTurnTextureUp(CSolidTexture* pcTexture, bool bBack)
{
	CSolidBricks*	pcBricks;
	CSolidSlope*	pcSlope;
	float32			fHeight;
	size			i;

	SculptTurnUp(&pcTexture->msOrigin, bBack);
	for (i = 0; i < 3; i++)
	{
		SculptTurnUp(&pcTexture->masAxes[i], bBack);
	}
	SculptTurnUpRows(pcTexture->masAxes, bBack);

	pcBricks = dynamic_cast<CSolidBricks*>(pcTexture);
	if (pcBricks != NULL)
	{
		fHeight = pcBricks->msSize.z;
		pcBricks->msSize.z = pcBricks->msSize.y;
		pcBricks->msSize.y = fHeight;
	}
	pcSlope = dynamic_cast<CSolidSlope*>(pcTexture);
	if (pcSlope != NULL)
	{
		SculptTurnUp(&pcSlope->msDirection, bBack);
	}
	pcTexture->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Every object but a shape can be: it has nothing to turn, or is turned
// below.  Of the shapes, the ones Sculpt makes (spheres, boxes and what
// joins them) can be; another, which no Sculpt file holds, isn't guessed
// at.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptCanTurnUp(CBaseObject* pcObject, CChars* pszError)
{
	if (dynamic_cast<CShape*>(pcObject) == NULL)
	{
		return true;
	}
	if ((dynamic_cast<CSphere*>(pcObject) != NULL) ||
		(dynamic_cast<CBox*>(pcObject) != NULL) ||
		(dynamic_cast<CShapeGroup*>(pcObject) != NULL) ||
		(dynamic_cast<CShapeSmoothUnion*>(pcObject) != NULL) ||
		(dynamic_cast<CShapeSubtraction*>(pcObject) != NULL))
	{
		return true;
	}
	pszError->Append("it holds a ");
	pszError->Append(pcObject->ClassName());
	pszError->Append(", which can't be turned");
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A shape's points are in the space it's in (the world, or a Cavity's
// own), which is turned.
//
//////////////////////////////////////////////////////////////////////////
static void SculptTurnObjectUp(CBaseObject* pcObject, bool bBack)
{
	CSolidTexture*		pcTexture;
	CSphere*			pcSphere;
	CBox*				pcBox;
	CSculptDocument*	pcDocument;
	size				i;

	pcTexture = dynamic_cast<CSolidTexture*>(pcObject);
	if (pcTexture != NULL)
	{
		SculptTurnTextureUp(pcTexture, bBack);
		return;
	}
	pcSphere = dynamic_cast<CSphere*>(pcObject);
	if (pcSphere != NULL)
	{
		SculptTurnUp(&pcSphere->msSphere.sCenter, bBack);
		return;
	}
	pcBox = dynamic_cast<CBox*>(pcObject);
	if (pcBox != NULL)
	{
		SculptTurnUp(&pcBox->msBox.sCenter, bBack);
		for (i = 0; i < 3; i++)
		{
			SculptTurnUp(&pcBox->msBox.asAxes[i], bBack);
		}
		return;
	}
	pcDocument = dynamic_cast<CSculptDocument*>(pcObject);
	if (pcDocument != NULL)
	{
		SculptTurnUp(&pcDocument->msLight, bBack);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The objects are gathered first, each once however many point to it,
// and none is turned unless all can be.
//
//////////////////////////////////////////////////////////////////////////
bool SculptTurnObjectsUp(CBaseObject* pcFrom, CChars* pszError, bool bBack)
{
	CArrayTemplatePtr<CBaseObject>	apcObjects;
	CArrayEmbeddedObjectPtr			apcTos;
	CBaseObject*					pcTo;
	size							i;
	size							j;
	bool							bResult;

	apcObjects.Init();
	apcObjects.Add(pcFrom);
	for (i = 0; i < apcObjects.NumElements(); i++)
	{
		apcTos.Init();
		apcObjects.GetPtr(i)->GetPointerTos(&apcTos);
		for (j = 0; j < apcTos.NumElements(); j++)
		{
			pcTo = apcTos.GetPtr(j)->GetEmbeddingContainer();
			if (apcObjects.Find(pcTo) == ARRAY_ELEMENT_NOT_FOUND)
			{
				apcObjects.Add(pcTo);
			}
		}
		apcTos.Kill();
	}

	bResult = true;
	for (i = 0; bResult && (i < apcObjects.NumElements()); i++)
	{
		bResult = SculptCanTurnUp(apcObjects.GetPtr(i), pszError);
	}
	for (i = 0; bResult && (i < apcObjects.NumElements()); i++)
	{
		SculptTurnObjectUp(apcObjects.GetPtr(i), bBack);
	}
	apcObjects.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szFilename's file, with the object files' extension whether it's given
// or not; *pszKept, Init'd, the name the file as it was is kept as.
//
//////////////////////////////////////////////////////////////////////////
static void SculptUpgradeNames(const char* szFilename, CChars* pszFile, CChars* pszKept)
{
	pszFile->Init(szFilename);
	if (!pszFile->EndsWithIgnoreCase("." OBJECT_FILE_EXTENSION))
	{
		pszFile->Append("." OBJECT_FILE_EXTENSION);
	}
	pszKept->Init(pszFile->Text());
	pszKept->Append(SCULPT_UPGRADE_KEPT);
}


//////////////////////////////////////////////////////////////////////////
//
// The file is read the old way: a file without field descriptions is
// read as the classes stand, which F1 leaves working while they're as
// they were.  Nothing is written unless all of it is turned, and the file
// as it was is copied aside before it's written over.
//
//////////////////////////////////////////////////////////////////////////
ESculptUpgrade SculptUpgradeFile(const char* szFilename, CChars* pszMessage)
{
	ENamedObjectFile		eKind;
	Ptr<CSculptDocument>	pDocument;
	Ptr<CSolidMaterial>		pMaterial;
	CBaseObject*			pcObject;
	CFileUtil				cFileUtil;
	CChars					szFile;
	CChars					szKept;
	CChars					szError;
	ESculptUpgrade			eResult;

	pszMessage->Init(szFilename);
	pszMessage->Append(": ");
	eKind = NamedObjectFileKind(szFilename);
	if (eKind == NOF_None)
	{
		pszMessage->Append("no such file, or not a file of objects.");
		return SU_NotSculpt;
	}
	if (eKind == NOF_Described)
	{
		pszMessage->Append("written since y was up; left as it is.");
		return SU_New;
	}

	AddSculptConstructors();
	pDocument = Ptr<CSculptDocument>(dynamic_cast<CSculptDocument*>(ReadNamedObjectFile(szFilename, SCULPT_DOCUMENT_NAME)));
	if (pDocument.IsNull() || pDocument->mpGraph.IsNull())
	{
		pDocument = NULL;
		pMaterial = Ptr<CSolidMaterial>(dynamic_cast<CSolidMaterial*>(ReadNamedObjectFile(szFilename, SOLID_MATERIAL_NAME)));
		if (pMaterial.IsNull() || pMaterial->mpSurface.IsNull())
		{
			pszMessage->Append("not read as a Sculpt file or a material's; left as it is.");
			return SU_NotSculpt;
		}
		pcObject = &pMaterial;
	}
	else
	{
		pcObject = &pDocument;
	}

	SculptUpgradeNames(szFilename, &szFile, &szKept);
	szError.Init();
	eResult = SU_Failed;
	if (!SculptTurnObjectsUp(pcObject, &szError))
	{
		pszMessage->Append("couldn't be turned: ");
		pszMessage->Append(szError.Text());
		pszMessage->Append("; left as it is.");
	}
	else if (!cFileUtil.Copy(szFile.Text(), szKept.Text()))
	{
		pszMessage->Append("couldn't be kept as ");
		pszMessage->Append(szKept.Text());
		pszMessage->Append("; left as it is.");
	}
	else if (!WriteNamedObjectFile(pcObject, szFile.Text(), true))
	{
		pszMessage->Append("couldn't be written; as it was, it's kept as ");
		pszMessage->Append(szKept.Text());
		pszMessage->Append(".");
	}
	else
	{
		pszMessage->Append(pDocument.IsNotNull() ? "a Sculpt file" : "a material");
		pszMessage->Append(", turned to y up and written again; as it was, it's kept as ");
		pszMessage->Append(szKept.Text());
		pszMessage->Append(".");
		eResult = SU_Upgraded;
	}
	szError.Kill();
	szKept.Kill();
	szFile.Kill();
	return eResult;
}

