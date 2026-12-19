/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Box.h"
#include "SupportLib/HalfSpace.h"
#include "SupportLib/ShapeUnion.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/SolidBricks.h"
#include "ProceduralLib/SolidCavity.h"
#include "ProceduralLib/SolidGradient.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ProceduralLib/SolidSlope.h"
#include "SculptLib/SculptDocument.h"
#include "SculptLib/SculptUpgrade.h"
#include "TestLib/Assert.h"


#define TEST_SCULPT_UPGRADE_DIRECTORY	"Output" _FS_ "TestSculptUpgrade"


//////////////////////////////////////////////////////////////////////////
//
// The six materials ProceduralLib makes, and a seventh, bricks weathered
// on the panel's box: a Cavity of a shape, and a Slope.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> TestSculptUpgradeMake(int iMaterial)
{
	SFloat32Box		sBox;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	asAxes[3];

	switch (iMaterial)
	{
	case 0:
		return MakeSolidMarble(3);
	case 1:
		return MakeSolidWood(3);
	case 2:
		return MakeSolidStone(3);
	case 3:
		return MakeSolidRust(3);
	case 4:
		return MakeSolidBricks(3);
	case 5:
		return MakeSolidTiles(3);
	default:
		sCentre.Init(0, 0, 0);
		asAxes[0].Init(1, 0, 0);
		asAxes[1].Init(0, 1, 0);
		asAxes[2].Init(0, 0, 1);
		sBox.Init(&sCentre, &asAxes[0], 0.8f, &asAxes[1], 0.75f, &asAxes[2], 0.8f);
		return MakeSolidWeathered(MakeSolidBricks(3), OMalloc<CBox>(&sBox), 5);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a grid of points, each with its own normal, the two
// textures' colours differ at by more than one in a channel.
//
//////////////////////////////////////////////////////////////////////////
static size TestSculptUpgradeDiffer(Ptr<CSolidTexture> pTexture1, Ptr<CSolidTexture> pTexture2)
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;
	ARGB32			ui1;
	ARGB32			ui2;
	int				x;
	int				y;
	int				z;
	int				iShift;
	size			uiDiffer;
	bool			bDiffer;

	uiDiffer = 0;
	for (z = -3; z <= 3; z++)
	{
		for (y = -3; y <= 3; y++)
		{
			for (x = -3; x <= 3; x++)
			{
				sPosition.Init(x * 0.29f + 0.013f, y * 0.31f - 0.021f, z * 0.27f + 0.007f);
				sNormal.Init(sPosition.x + 0.1f, sPosition.y - 0.2f, sPosition.z + 0.3f);
				sNormal.Normalize();
				ui1 = pTexture1->Colour(&sPosition, &sNormal, 0.002f);
				ui2 = pTexture2->Colour(&sPosition, &sNormal, 0.002f);
				bDiffer = false;
				for (iShift = 0; iShift < 32; iShift += 8)
				{
					if (abs((int)((ui1 >> iShift) & 0xFF) - (int)((ui2 >> iShift) & 0xFF)) > 1)
					{
						bDiffer = true;
					}
				}
				uiDiffer += bDiffer ? 1 : 0;
			}
		}
	}
	return uiDiffer;
}


//////////////////////////////////////////////////////////////////////////
//
// The first object in memory of szClassName; NULL if there's none.  Held
// by the test's own pointers.
//
//////////////////////////////////////////////////////////////////////////
static CBaseObject* TestSculptUpgradeFind(const char* szClassName)
{
	SIndexesIterator	sIter;
	OIndex				oi;
	CPointer			p;
	CBaseObject*		pcFound;

	pcFound = NULL;
	oi = gcObjects.StartMemoryIteration(&sIter);
	while ((oi != INVALID_O_INDEX) && (pcFound == NULL))
	{
		p = gcObjects.TestGetFromMemory(oi);
		if (StringCompare(p->ClassName(), szClassName) == 0)
		{
			pcFound = (&p)->GetEmbeddingContainer();
		}
		oi = gcObjects.IterateMemory(&sIter);
	}
	p = NULL;
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A material's file written without field descriptions, as Sculpt and
// ProceduralLib wrote one before y was up.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSculptUpgradeWriteOld(Ptr<CSolidTexture> pSurface, const char* szFilename, const char* szName = SOLID_MATERIAL_NAME)
{
	Ptr<CSolidMaterial>	pMaterial;
	bool				bResult;

	pMaterial = gcObjects.Malloc<CSolidMaterial>(szName);
	pMaterial->Init(pSurface);
	bResult = WriteNamedObjectFile(&pMaterial, szFilename, false);
	pMaterial = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A point turns to y up and back; a texture's placement turns with its
// own space, so a gradient samples at the turned point what it did; a
// brick's size and a slope's direction turn, so the materials as F7 left
// them turn back into what they were before (bricks 0.15 deep along y and
// 0.1 high along z, moss on what faces z) and up again.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptUpgradeTurn(void)
{
	SFloat32Vec3	sVector;
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sXAxis;
	SFloat32Vec3	sYAxis;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;
	CChars			szError;
	SSolidSample	sBefore;
	SSolidSample	sAfter;
	int				iKind;

	sVector.Init(1, 2, 3);
	SculptTurnUp(&sVector);
	AssertFloat3(SFloat32Vec3(1, 3, -2), &sVector, 6);
	SculptTurnUp(&sVector, true);
	AssertFloat3(SFloat32Vec3(1, 2, 3), &sVector, 6);

	ObjectsInit();
	for (iKind = SG_Plane; iKind <= SG_Point; iKind += SG_Point - SG_Plane)  //An axis's rings are turned by F7's code.
	{
		Ptr<CSolidGradient>	pGradient;

		pGradient = OMalloc<CSolidGradient>((ESolidGradient)iKind, SR_Saw);
		sOrigin.Init(0.1f, 0.2f, 0.3f);
		sXAxis.Init(0, 0.6f, 0.8f);
		sYAxis.Init(1, 0, 0);
		pGradient->Place(&sOrigin, &sXAxis, &sYAxis, 0.5f);
		sPosition.Init(0.37f, -0.41f, 0.23f);
		sNormal.Init(0, 0, 1);
		pGradient->Sample(&sPosition, &sNormal, 0.001f, &sBefore);

		szError.Init();
		AssertTrue(SculptTurnObjectsUp(&pGradient, &szError));
		AssertString("", szError.Text());
		szError.Kill();
		AssertFloat3(SFloat32Vec3(0.1f, 0.3f, -0.2f), &pGradient->msOrigin, 6);
		SculptTurnUp(&sPosition);
		SculptTurnUp(&sNormal);
		pGradient->Sample(&sPosition, &sNormal, 0.001f, &sAfter);
		AssertFloat(sBefore.sColour.x, sAfter.sColour.x, 5);
	}
	ObjectsFlush();
	ObjectsKill();

	ObjectsInit();
	{
		Ptr<CSolidTexture>	pWeathered;
		CSolidBricks*		pcBricks;
		CSolidSlope*		pcSlope;
		CBox*				pcBox;

		pWeathered = TestSculptUpgradeMake(6);
		pcBricks = dynamic_cast<CSolidBricks*>(TestSculptUpgradeFind("CSolidBricks"));
		pcSlope = dynamic_cast<CSolidSlope*>(TestSculptUpgradeFind("CSolidSlope"));
		pcBox = dynamic_cast<CBox*>(TestSculptUpgradeFind("CBox"));
		AssertNotNull(pcBricks);
		AssertNotNull(pcSlope);
		AssertNotNull(pcBox);
		AssertFloat3(SFloat32Vec3(0.3f, 0.1f, 0.15f), &pcBricks->msSize, 6);
		AssertFloat3(SFloat32Vec3(0, 1, 0), &pcSlope->msDirection, 6);

		szError.Init();
		AssertTrue(SculptTurnObjectsUp(&pWeathered, &szError, true));
		AssertFloat3(SFloat32Vec3(0.3f, 0.15f, 0.1f), &pcBricks->msSize, 6);
		AssertFloat3(SFloat32Vec3(0, 0, 1), &pcSlope->msDirection, 6);
		AssertFloat3(SFloat32Vec3(0, 0, 1), &pcBox->msBox.asAxes[1], 6);  //The box's height, 0.75, along z.
		AssertFloat(0.75f, pcBox->msBox.afHalfLengths[1], 6);
		AssertFloat3(SFloat32Vec3(1, 0, 0), &pcBricks->masAxes[0], 6);  //A placement as it starts is the same turned.
		AssertFloat3(SFloat32Vec3(0, 1, 0), &pcBricks->masAxes[1], 6);
		AssertFloat3(SFloat32Vec3(0, 0, 1), &pcBricks->masAxes[2], 6);

		AssertTrue(SculptTurnObjectsUp(&pWeathered, &szError));
		AssertFloat3(SFloat32Vec3(0.3f, 0.1f, 0.15f), &pcBricks->msSize, 6);
		AssertFloat3(SFloat32Vec3(0, 1, 0), &pcSlope->msDirection, 6);
		AssertFloat3(SFloat32Vec3(0, 1, 0), &pcBox->msBox.asAxes[1], 6);
		AssertString("", szError.Text());
		szError.Kill();
		pWeathered = NULL;
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each material, turned back to z up and written as an old file, is
// brought over by SculptUpgradeFile: the file as it was is kept, the new
// one has field descriptions and reads back as what ProceduralLib makes
// now, everywhere.  Brought over again, it's left as it is.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptUpgradeMaterials(void)
{
	const char*	aszNames[] = { "Marble", "Wood", "Stone", "Rust", "Bricks", "Tiles", "Weathered" };
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szKept;
	CChars		szWas;
	CChars		szMessage;
	CChars		szExpected;
	CChars		szError;
	int			i;

	for (i = 0; i < 7; i++)
	{
		szFile.Init(TEST_SCULPT_UPGRADE_DIRECTORY _FS_);
		szFile.Append(aszNames[i]);
		szFile.Append(".DRG");
		szKept.Init(szFile.Text());
		szKept.Append(SCULPT_UPGRADE_KEPT);
		szWas.Init(szFile.Text());
		szWas.Append(".was");

		ObjectsInit();
		{
			Ptr<CSolidTexture>	pNew;
			Ptr<CSolidTexture>	pOld;
			Ptr<CSolidTexture>	pRead;
			bool				bOld;

			pNew = TestSculptUpgradeMake(i);
			pOld = TestSculptUpgradeMake(i);
			AssertSize(0, TestSculptUpgradeDiffer(pNew, pOld));
			szError.Init();
			AssertTrue(SculptTurnObjectsUp(&pOld, &szError, true));
			szError.Kill();
			if ((i == 4) || (i == 6))
			{
				AssertTrue(TestSculptUpgradeDiffer(pNew, pOld) > 0);  //Bricks' courses were along z.
			}
			else
			{
				AssertSize(0, TestSculptUpgradeDiffer(pNew, pOld));  //The rest is as it was: a gradient's rings are turned by F7's code.
			}
			AssertTrue(TestSculptUpgradeWriteOld(pOld, szFile.Text()));
			AssertTrue(cFileUtil.Copy(szFile.Text(), szWas.Text()));
			pOld = NULL;
			AssertTrue(ReadSolidMaterial(szFile.Text(), &bOld).IsNull());
			AssertTrue(bOld);

			AssertInt(SU_Upgraded, SculptUpgradeFile(szFile.Text(), &szMessage));
			szExpected.Init(szFile.Text());
			szExpected.Append(": a material, turned to y up and written again; as it was, it's kept as ");
			szExpected.Append(szKept.Text());
			szExpected.Append(".");
			AssertString(szExpected.Text(), szMessage.Text());
			szExpected.Kill();
			szMessage.Kill();
			AssertTrue(cFileUtil.Compare(szWas.Text(), szKept.Text()));
			AssertInt(NOF_Described, NamedObjectFileKind(szFile.Text()));

			pRead = ReadSolidMaterial(szFile.Text(), &bOld);
			AssertTrue(pRead.IsNotNull());
			AssertFalse(bOld);
			AssertSize(0, TestSculptUpgradeDiffer(pNew, pRead));
			pRead = NULL;
			pNew = NULL;

			AssertInt(SU_New, SculptUpgradeFile(szFile.Text(), &szMessage));
			szExpected.Init(szFile.Text());
			szExpected.Append(": written since y was up; left as it is.");
			AssertString(szExpected.Text(), szMessage.Text());
			szExpected.Kill();
			szMessage.Kill();
		}
		ObjectsFlush();
		ObjectsKill();
		szWas.Kill();
		szKept.Kill();
		szFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Input's OlderSculpt.DRG, which Sculpt saved before y was up, is brought
// over: the file as it was is kept byte for byte, and the new one, read,
// has the graph, the panel's settings and the view it had, and the light
// turned.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptUpgradeOlder(void)
{
	char			szInput[] = "Input" _FS_ "OlderSculpt.DRG";
	char			szFile[] = TEST_SCULPT_UPGRADE_DIRECTORY _FS_ "OlderSculpt.DRG";
	char			szKept[] = TEST_SCULPT_UPGRADE_DIRECTORY _FS_ "OlderSculpt.DRG" SCULPT_UPGRADE_KEPT;
	CFileUtil		cFileUtil;
	CChars			szMessage;
	SFloat32Vec3	sLight;
	size			uiNodes;
	int32			iShape;
	int32			iSpheres;
	float32			fYaw;

	AssertTrue(cFileUtil.Copy(szInput, szFile));

	ObjectsInit();
	{
		Ptr<CSculptViewDocument>	pOld;

		AddSculptConstructors();
		pOld = Ptr<CSculptViewDocument>(dynamic_cast<CSculptViewDocument*>(ReadNamedObjectFile(szInput, SCULPT_DOCUMENT_NAME)));
		AssertTrue(pOld.IsNotNull());
		sLight = pOld->msLight;
		uiNodes = pOld->mpGraph->NumNodes();
		iShape = pOld->miShape;
		iSpheres = pOld->miSpheres;
		fYaw = pOld->msView.fYaw;
		pOld = NULL;
	}
	ObjectsFlush();
	ObjectsKill();

	ObjectsInit();
	{
		Ptr<CSculptViewDocument>	pNew;

		AssertInt(SU_Upgraded, SculptUpgradeFile(szFile, &szMessage));
		AssertString("Output" _FS_ "TestSculptUpgrade" _FS_ "OlderSculpt.DRG: a Sculpt file, turned to y up and written again; as it was, it's kept as Output" _FS_ "TestSculptUpgrade" _FS_ "OlderSculpt.DRG.zup.", szMessage.Text());
		szMessage.Kill();
		AssertTrue(cFileUtil.Compare(szInput, szKept));
		AssertInt(NOF_Described, NamedObjectFileKind(szFile));

		pNew = Ptr<CSculptViewDocument>(dynamic_cast<CSculptViewDocument*>(ReadNamedObjectFile(szFile, SCULPT_DOCUMENT_NAME)));
		AssertTrue(pNew.IsNotNull());
		SculptTurnUp(&sLight);
		AssertFloat3(sLight, &pNew->msLight, 6);
		AssertSize(uiNodes, pNew->mpGraph->NumNodes());
		AssertInt(iShape, pNew->miShape);
		AssertInt(iSpheres, pNew->miSpheres);
		AssertFloat(fYaw, pNew->msView.fYaw, 6);
		pNew = NULL;
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't brought over, and is left as it is: no file, and an old file
// that's neither a Sculpt file nor a material's.  A shape no Sculpt file
// holds (a half space) can't be read from a material's file, nor turned:
// none of what it's with is.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptUpgradeRefused(void)
{
	char		szNothing[] = TEST_SCULPT_UPGRADE_DIRECTORY _FS_ "Nothing.DRG";
	char		szThing[] = TEST_SCULPT_UPGRADE_DIRECTORY _FS_ "Thing.DRG";
	CChars		szMessage;

	ObjectsInit();
	{
		Ptr<CSolidCavity>	pCavity;
		Ptr<CShapeUnion>	pUnion;
		Ptr<CSphere>		pSphere;
		SFloat32Plane		sPlane;
		SFloat32Vec3		sNormal;
		SFloat32Vec3		sCentre;
		CChars				szError;

		AssertInt(SU_NotSculpt, SculptUpgradeFile(szNothing, &szMessage));
		AssertString("Output" _FS_ "TestSculptUpgrade" _FS_ "Nothing.DRG: no such file, or not a file of objects.", szMessage.Text());
		szMessage.Kill();

		AssertTrue(TestSculptUpgradeWriteOld(MakeSolidMarble(1), szThing, "Thing"));
		AssertInt(SU_NotSculpt, SculptUpgradeFile(szThing, &szMessage));
		AssertString("Output" _FS_ "TestSculptUpgrade" _FS_ "Thing.DRG: not read as a Sculpt file or a material's; left as it is.", szMessage.Text());
		szMessage.Kill();
		AssertInt(NOF_Plain, NamedObjectFileKind(szThing));

		sNormal.Init(0, 0, 1);
		sPlane.Init(&sNormal, 0.0f);
		sCentre.Init(1, 2, 3);
		pSphere = OMalloc<CSphere>(&sCentre, 0.5f);
		pUnion = OMalloc<CShapeUnion>();
		pUnion->Add(pSphere);
		pUnion->Add(OMalloc<CHalfSpace>(&sPlane));
		pCavity = OMalloc<CSolidCavity>(pUnion, 0.1f);
		szError.Init();
		AssertFalse(SculptTurnObjectsUp(&pCavity, &szError));
		AssertString("it holds a CHalfSpace, which can't be turned", szError.Text());
		szError.Kill();
		AssertFloat3(SFloat32Vec3(1, 2, 3), &pSphere->msSphere.sCenter, 6);
		pCavity = NULL;
		pUnion = NULL;
		pSphere = NULL;
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptUpgrade(void)
{
	CFileUtil	cFileUtil;

	BeginTests();
	cFileUtil.RemoveDir(TEST_SCULPT_UPGRADE_DIRECTORY);
	cFileUtil.TouchDir(TEST_SCULPT_UPGRADE_DIRECTORY);

	TestSculptUpgradeTurn();
	TestSculptUpgradeMaterials();
	TestSculptUpgradeOlder();
	TestSculptUpgradeRefused();

	cFileUtil.RemoveDir(TEST_SCULPT_UPGRADE_DIRECTORY);
	TestStatistics();
}

