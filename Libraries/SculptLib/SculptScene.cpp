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
#include "BaseLib/Quaternion.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/ShapeRock.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "SupportLib/Capsule.h"
#include "SupportLib/Cone.h"
#include "SupportLib/Cylinder.h"
#include "SupportLib/HalfSpace.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/ShapeIntersection.h"
#include "SupportLib/ShapeSubtraction.h"
#include "SupportLib/ShapeTransform.h"
#include "SupportLib/Torus.h"
#include "SupportLib/Tube.h"
#include "SculptCompound.h"
#include "SculptMeshBase.h"
#include "SculptGenerator.h"
#include "SculptMatrix.h"
#include "SculptScatter.h"
#include "SculptShow.h"
#include "SculptSurrounded.h"
#include "SculptScene.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMaterial::Init(const char* szName, Ptr<CSculptGraph> pGraph)
{
	PreInit();
	mszName.Init(szName);
	mpGraph = pGraph;
	mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;
	miLargestImage = SCULPT_LARGEST_IMAGE;
	mbTwoSided = false;
	PostInit();
}


void CSculptMaterial::Class(void)
{
	U_String(mszName);
	M_Pointer(mpGraph);
	U_Float32(mfTexelsPerUnit);
	U_Int32(miLargestImage);
	U_Bool(mbTwoSided);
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
	mpMaterials = OLMalloc<CArray<CSculptMaterial>>(Lifetime());
	SetMaterial(0, pMaterial);
	PostInit();
}


void CSculptObject::Class(void)
{
	M_Pointer(mpBase);
	M_Pointer(mpModifiers);
	M_Pointer(mpMaterials);
}


void CSculptObject::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// Another of the same base, the same values and the same materials, which
// a change to either then leaves the other as it was.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptObject> CSculptObject::Copy(void)
{
	Ptr<CSculptObject>	pCopy;
	size				i;

	pCopy = OPMalloc<CSculptObject>(mpBase, mpModifiers, GetMaterial());
	for (i = 1; i < mpMaterials->NumElements(); i++)
	{
		pCopy->SetMaterial((int32)i, GetMaterial((int32)i));
	}
	return pCopy;
}


int32 CSculptObject::NumSlots(void) { return mpBase.IsNull() ? 1 : mpBase->NumSlots(); }
Ptr<CSculptMaterial> CSculptObject::GetMaterial(int32 iSlot) { return ((size)iSlot < mpMaterials->NumElements()) ? mpMaterials->Get((size)iSlot) : Ptr<CSculptMaterial>(); }
bool CSculptObject::HasAnyMaterial(void) { return mpMaterials->NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// NULL for none.  The list ends with a slot that has one.
//
//////////////////////////////////////////////////////////////////////////
void CSculptObject::SetMaterial(int32 iSlot, Ptr<CSculptMaterial> pMaterial)
{
	size	uiNum;

	while (mpMaterials->NumElements() <= (size)iSlot)
	{
		mpMaterials->Add(Ptr<CSculptMaterial>());
	}
	mpMaterials->Set((size)iSlot, pMaterial);
	for (uiNum = mpMaterials->NumElements(); (uiNum > 0) && (mpMaterials->GetPlain(uiNum - 1) == NULL); uiNum--)
	{
		mpMaterials->RemoveAt(uiNum - 1);
	}
}


bool CSculptObject::HasMaterial(CSculptMaterial* pcMaterial)
{
	size	i;

	for (i = 0; (pcMaterial != NULL) && (i < mpMaterials->NumElements()); i++)
	{
		if (mpMaterials->GetPlain(i) == pcMaterial)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSculptPlace::Get(CSculptInstance* pcInstance)
{
	sPosition = pcInstance->msPosition;
	sRotation = pcInstance->msRotation;
	sScale = pcInstance->msScale;
	sPivotPosition = pcInstance->msPivotPosition;
	sPivotRotation = pcInstance->msPivotRotation;
}


void SSculptPlace::Set(CSculptInstance* pcInstance)
{
	pcInstance->msPosition = sPosition;
	pcInstance->msRotation = sRotation;
	pcInstance->msScale = sScale;
	pcInstance->msPivotPosition = sPivotPosition;
	pcInstance->msPivotRotation = sPivotRotation;
}


bool SSculptPlace::IsSame(SSculptPlace* psOther)
{
	return (sPosition == psOther->sPosition) && (sRotation == psOther->sRotation) && (sScale == psOther->sScale) &&
		(sPivotPosition == psOther->sPivotPosition) && (sPivotRotation == psOther->sPivotRotation);
}


//////////////////////////////////////////////////////////////////////////
//
// At the origin, unturned, at scale 1, shown, not frozen, casting and
// receiving shadows: Max's new object.  Of the palette's first colour,
// which whoever adds it to a scene sets, and its pivot at its origin.
//
//////////////////////////////////////////////////////////////////////////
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
	muiColour = SculptObjectColour(0);
	msPivotPosition.Init(0, 0, 0);
	msPivotRotation.Init(0, 0, 0);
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
	U_UInt32(muiColour);
	U_3Float32(msPivotPosition);
	U_3Float32(msPivotRotation);
}


void CSculptInstance::Free(void)
{
	mszName.Kill();
}


bool CSculptInstance::IsAtOrUnder(CSculptInstance* pcOther)
{
	CSculptInstance*	pcAt;

	for (pcAt = this; (pcAt != NULL) && (pcAt != pcOther); pcAt = &pcAt->mpParent) {}
	return pcAt != NULL;
}


Ptr<CSculptInstance> CSculptInstance::CopyAs(Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent)
{
	Ptr<CSculptInstance>	pCopy;
	SSculptPlace			sPlace;

	pCopy = OPMalloc<CSculptInstance>(mszName.Text(), pObject, pParent);
	sPlace.Get(this);
	sPlace.Set(&pCopy);
	pCopy->mbHidden = mbHidden;
	pCopy->mbFrozen = mbFrozen;
	pCopy->mbCastShadows = mbCastShadows;
	pCopy->mbReceiveShadows = mbReceiveShadows;
	pCopy->muiColour = muiColour;
	return pCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// Its matrix from its parent: its scale, then its rotation, then
// its position.  At scale 1 and unturned it is exactly the identity moved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptInstance::GetLocalMatrix(SFloat4x4* psDest)
{
	SculptTurnMatrix(&msRotation, psDest);
	psDest->x *= msScale.x;
	psDest->y *= msScale.y;
	psDest->z *= msScale.z;
	psDest->pos.Init(msPosition.x, msPosition.y, msPosition.z, 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Its matrix in the world: its own, then its parents', as a
// connection's (CConnection::UpdateWorldMatrix).
//
//////////////////////////////////////////////////////////////////////////
void CSculptInstance::GetWorldMatrix(SFloat4x4* psDest)
{
	SFloat4x4	sLocal;
	SFloat4x4	sParent;

	GetLocalMatrix(&sLocal);
	if (mpParent.IsNull())
	{
		*psDest = sLocal;
		return;
	}
	mpParent->GetWorldMatrix(&sParent);
	Float4x4Multiply(psDest, &sLocal, &sParent);
}


//////////////////////////////////////////////////////////////////////////
//
// Its position, rotation and scale are those psLocal is made of, as
// GetLocalMatrix makes one (Float4x4Decompose: a shear is lost, and a
// mirror is a negative z scale).
//
//////////////////////////////////////////////////////////////////////////
void CSculptInstance::SetPlace(SFloat4x4* psLocal)
{
	SQuaternion	sRotation;
	SFloat4x4	sMatrix;

	Float4x4Decompose(&msScale, &sRotation, &msPosition, psLocal);
	Float4x4RotationQuaternion(&sMatrix, &sRotation);
	SculptTurnFromMatrix(&sMatrix, &msRotation);
}


bool CSculptInstance::PlaceUnder(Ptr<CSculptInstance> pParent)
{
	SFloat4x4	sWorld;
	SFloat4x4	sParent;
	SFloat4x4	sLocal;

	GetWorldMatrix(&sWorld);
	if (pParent.IsNull())
	{
		sLocal = sWorld;
	}
	else
	{
		pParent->GetWorldMatrix(&sParent);
		if (!SculptLocalFromWorld(&sWorld, &sParent, &sLocal))
		{
			return false;
		}
	}
	SetPlace(&sLocal);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptView::Init(void)
{
	PreInit();
	msView.Init();
	miShading = 0;
	mbEdges = false;
	mbGrid = true;
	PostInit();
}


void CSculptView::Class(void)
{
	U_3Float32(msView.sTarget);
	U_Float32(msView.fYaw);
	U_Float32(msView.fPitch);
	U_Float32(msView.fRoll);
	U_Float32(msView.fDistance);
	U_Float32(msView.fFOV);
	U_Enum(msView.eKind);
	U_Int32(miShading);
	U_Bool(mbEdges);
	U_Bool(mbGrid);
}


void CSculptView::Free(void) {}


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
	miShow = SSH_Baked;
	miSamples = MESH_BAKE_SAMPLES;
	mfRelief = 1.0f;
	msLight.Init(MESH_BAKE_LIGHT_X, MESH_BAKE_LIGHT_Y, MESH_BAKE_LIGHT_Z);
	msLight.Normalize();
	mpViews = OPMalloc<CArray<CSculptView>>();
	miActiveView = SCULPT_VIEW_FIRST;
	mbOneView = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// What the Settings tab shows of it, and setting that.
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::GetShown(SSculptShown* psDest)
{
	psDest->iShow = miShow;
	psDest->iSamples = miSamples;
	psDest->fRelief = mfRelief;
	psDest->sLight = msLight;
}


void CSculptScene::SetShown(SSculptShown* psShown)
{
	miShow = psShown->iShow;
	miSamples = psShown->iSamples;
	mfRelief = psShown->fRelief;
	msLight = psShown->sLight;
}


bool SSculptShown::IsSame(SSculptShown* psOther)
{
	return (iShow == psOther->iShow) && (iSamples == psOther->iSamples) && (fRelief == psOther->fRelief) &&
		(sLight == psOther->sLight);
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
	M_Pointer(mpViews);
	U_Int32(miActiveView);
	U_Bool(mbOneView);
}


void CSculptScene::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// Max's four views: the last is psView, and the others look at what it looks
// at, and are as wide there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::MakeViews(STurntable* psView)
{
	static const ETurntableKind	aeKinds[SCULPT_VIEWS] = { TTK_Top, TTK_Front, TTK_Left, TTK_Perspective };
	Ptr<CSculptView>			pView;
	int32						i;

	mpViews = OPMalloc<CArray<CSculptView>>();  //New, as the evolver's scene has none.
	miActiveView = SCULPT_VIEW_FIRST;
	mbOneView = false;
	for (i = 0; i < SCULPT_VIEWS; i++)
	{
		pView = OPMalloc<CSculptView>();
		pView->msView = *psView;
		if (i != SCULPT_VIEW_FIRST)
		{
			pView->msView.SetKind(aeKinds[i]);
		}
		mpViews->Add(pView);
	}
}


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
//
//////////////////////////////////////////////////////////////////////////
CSculptInstance* CSculptScene::GetPlainAt(size uiIndex)
{
	if (uiIndex >= NumObjects())
	{
		return NULL;
	}
	return mpObjects->GetPlain(uiIndex);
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


size CSculptScene::FindMaterial(Ptr<CSculptMaterial> pMaterial)
{
	size	i;

	for (i = 0; i < NumMaterials(); i++)
	{
		if (GetMaterialAt(i) == pMaterial)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSculptOperands(CArray<CSculptInstance>* papAll, CSculptInstance* pcInstance)
{
	CSculptCompoundBase*	pcCompound;
	size					i;

	pcCompound = CSculptCompoundBase::From(pcInstance);
	for (i = 0; (pcCompound != NULL) && (i < pcCompound->NumOperands()); i++)
	{
		papAll->Add(pcCompound->GetOperand(i)->mpInstance);
		AddSculptOperands(papAll, &pcCompound->GetOperand(i)->mpInstance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::GetAll(CArray<CSculptInstance>* papAll)
{
	Ptr<CSculptInstance>	pObject;
	size					i;

	for (i = 0; i < NumObjects(); i++)
	{
		pObject = GetObjectAt(i);
		papAll->Add(pObject);
		AddSculptOperands(papAll, &pObject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If szName is szKind, uiLength long, and digits, their number is *piMost
// if it's more.
//
//////////////////////////////////////////////////////////////////////////
static void SculptNameNumber(const char* szName, const char* szKind, size uiLength, int32* piMost)
{
	int32		iNumber;
	const char*	szDigits;

	if (!StringStartsWith(szName, szKind) || (szName[uiLength] == '\0'))
	{
		return;
	}
	iNumber = 0;
	for (szDigits = &szName[uiLength]; (*szDigits >= '0') && (*szDigits <= '9'); szDigits++)
	{
		iNumber = iNumber * 10 + (*szDigits - '0');
	}
	if ((*szDigits == '\0') && (iNumber > *piMost))
	{
		*piMost = iNumber;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same of pcInstance's name, and its operands' if it's a compound.
//
//////////////////////////////////////////////////////////////////////////
static void SculptNameNumbers(CSculptInstance* pcInstance, const char* szKind, size uiLength, int32* piMost)
{
	CSculptCompoundBase*	pcCompound;
	size					i;

	SculptNameNumber(pcInstance->mszName.Text(), szKind, uiLength, piMost);
	pcCompound = CSculptCompoundBase::From(pcInstance);
	for (i = 0; (pcCompound != NULL) && (i < pcCompound->NumOperands()); i++)
	{
		SculptNameNumbers(&pcCompound->GetOperand(i)->mpInstance, szKind, uiLength, piMost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptMaterial> CSculptScene::GetMaterialNamed(const char* szName)
{
	size	i;

	for (i = 0; i < NumMaterials(); i++)
	{
		if (GetMaterialAt(i)->mszName.Equals(szName))
		{
			return GetMaterialAt(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// szKind and the number after iMost, in at least two digits: Sphere01 for
// the first, as Max names them.
//
//////////////////////////////////////////////////////////////////////////
static void SculptNumberedName(const char* szKind, int32 iMost, CChars* pszDest)
{
	pszDest->Init(szKind);
	if (iMost + 1 < 10)
	{
		pszDest->Append('0');
	}
	pszDest->Append(iMost + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A new object's name: szKind and one more than the most any object or
// operand of the scene named szKind and digits has.  Two may still have the
// same name, if the user gives it.  A material's, below, is of the scene's
// materials alone.
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::NewObjectName(const char* szKind, CChars* pszDest)
{
	size	i;
	int32	iMost;

	iMost = 0;
	for (i = 0; i < NumObjects(); i++)
	{
		SculptNameNumbers(GetPlainAt(i), szKind, StrLen(szKind), &iMost);
	}
	SculptNumberedName(szKind, iMost, pszDest);
}


void CSculptScene::NewMaterialName(const char* szKind, CChars* pszDest)
{
	size	i;
	int32	iMost;

	iMost = 0;
	for (i = 0; i < NumMaterials(); i++)
	{
		SculptNameNumber(GetMaterialAt(i)->mszName.Text(), szKind, StrLen(szKind), &iMost);
	}
	SculptNumberedName(szKind, iMost, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// szName without its digits.
//
//////////////////////////////////////////////////////////////////////////
static void SculptNameKind(const char* szName, CChars* pszDest)
{
	size	uiLength;

	uiLength = StrLen(szName);
	while ((uiLength > 0) && (szName[uiLength - 1] >= '0') && (szName[uiLength - 1] <= '9'))
	{
		uiLength--;
	}
	pszDest->Init(szName);
	pszDest->SetLength(uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A clone's name, or a copied material's: the next of its original's.
//
//////////////////////////////////////////////////////////////////////////
void CSculptScene::NewObjectNameLike(const char* szName, CChars* pszDest)
{
	CChars	szKind;

	SculptNameKind(szName, &szKind);
	NewObjectName(szKind.Text(), pszDest);
	szKind.Kill();
}


void CSculptScene::NewMaterialNameLike(const char* szName, CChars* pszDest)
{
	CChars	szKind;

	SculptNameKind(szName, &szKind);
	NewMaterialName(szKind.Text(), pszDest);
	szKind.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Twelve colours apart from each other and from the view's grey, none so
// dark or so light that its shading is lost.  Max picks a new object's
// at random; in turn, a scene made the same way twice is drawn the same.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SculptObjectColour(size uiIndex)
{
	static const uint8	aauiColours[SCULPT_OBJECT_COLOURS][3] =
	{
		{ 88, 144, 200 }, { 208, 120, 72 }, { 112, 168, 88 }, { 176, 104, 176 },
		{ 208, 176, 72 }, { 72, 168, 168 }, { 200, 88, 104 }, { 120, 120, 200 },
		{ 160, 136, 96 }, { 88, 176, 128 }, { 216, 136, 168 }, { 152, 184, 72 }
	};
	const uint8*		puiColour;

	puiColour = aauiColours[uiIndex % SCULPT_OBJECT_COLOURS];
	return Set32BitColour(puiColour[0], puiColour[1], puiColour[2]);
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
	gcObjects.AddConstructor<CSculptView>();
	gcObjects.AddConstructor<CSculptInstance>();
	gcObjects.AddConstructor<CSculptObject>();
	gcObjects.AddConstructor<CSculptBase>();
	gcObjects.AddConstructor<CSculptPrimitiveBase>();
	gcObjects.AddConstructor<CSculptGeneratorBase>();
	gcObjects.AddConstructor<CSculptSurroundedBase>();
	gcObjects.AddConstructor<CSculptScatterBase>();
	gcObjects.AddConstructor<CSculptCompoundBase>();
	gcObjects.AddConstructor<CSculptHalfSpaceBase>();
	gcObjects.AddConstructor<CSculptMeshBase>();
	gcObjects.AddConstructor<CSculptSheetsBase>();
	gcObjects.AddConstructor<CMeshSheet>();
	gcObjects.AddConstructor<CArray<CMeshSheet>>();
	gcObjects.AddConstructor<CSculptOperand>();
	gcObjects.AddConstructor<CSculptMaterial>();
	gcObjects.AddConstructor<CSculptGraph>();
	gcObjects.AddConstructor<CSculptNode>();
	gcObjects.AddConstructor<CSculptModifiers>();
	gcObjects.AddConstructor<CArray<CSculptInstance>>();
	gcObjects.AddConstructor<CArray<CSculptMaterial>>();
	gcObjects.AddConstructor<CArray<CSculptView>>();
	gcObjects.AddConstructor<CMesh>();  //A CSculptMeshBase's, with its slots, and the shapes it was made from, besides the materials'.
	gcObjects.AddConstructor<CMaterial>();
	gcObjects.AddConstructor<CCapsule>();
	gcObjects.AddConstructor<CCone>();
	gcObjects.AddConstructor<CCylinder>();
	gcObjects.AddConstructor<CTorus>();
	gcObjects.AddConstructor<CTube>();
	gcObjects.AddConstructor<CHalfSpace>();
	gcObjects.AddConstructor<CShapeRock>();
	gcObjects.AddConstructor<CShapeIntersection>();
	gcObjects.AddConstructor<CShapeSubtraction>();
	gcObjects.AddConstructor<CShapeTransform>();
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
void SculptExportFilename(const char* szSculptFile, CChars* pszDest, const char* szWhat)
{
	CFileUtil	cFileUtil;

	pszDest->Init();
	if ((szSculptFile == NULL) || (szSculptFile[0] == '\0'))
	{
		return;
	}
	pszDest->Append(szSculptFile);
	cFileUtil.RemoveExtension(pszDest);
	pszDest->Append(szWhat);
}
