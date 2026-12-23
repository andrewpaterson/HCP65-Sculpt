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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/EvolverFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ShapeSmoothUnion.h"
#include "SupportLib/Sphere.h"
#include "SculptBuilder.h"
#include "SculptCompound.h"
#include "SculptPrimitive.h"
#include "SculptScene.h"
#include "SculptEvolve.h"


enum ESculptEvolveShape
{
	SEV_Sphere,
	SEV_Box,
	SEV_Both,
	SEV_Sculpted,
};


//The base every object had until major version 6: one of the panel's four shapes, with the spheres dropped (mpSculpted, joined by
//smooth unions, miSpheres of them; NULL for none), kept whichever shape it was.  Only the evolver has it, to read a file of
//major version 5.
class CSculptShapeBase : public CSculptBase
{
CONSTRUCTABLE(CSculptShapeBase);
DESTRUCTABLE(CSculptShapeBase);
public:
	int32			miShape;  //An ESculptEvolveShape.
	Ptr<CShape>		mpSculpted;
	int32			miSpheres;

	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;
};


#define SCULPT_EVOLVE_BOX_HEIGHT	1.5	//The Box shape's.  It was about its middle, where a Box stands on its base.


void CSculptShapeBase::Init(void)
{
	PreInit();
	CSculptBase::Init();
	miShape = SEV_Sphere;
	miSpheres = 0;
	PostInit();
}


void CSculptShapeBase::Class(void)
{
	Deprecated();
	CSculptBase::Class();
	U_Int32(miShape);
	M_Pointer(mpSculpted);
	U_Int32(miSpheres);
}


void CSculptShapeBase::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// A sphere of a radius, and a box as wide as it's long.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSculptBase> SculptEvolveSphere(float64 fRadius)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSculptPrimitive(SP_Sphere)->fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fRadius);
	return OPMalloc<CSculptPrimitiveBase>(SP_Sphere, &pSettings);
}


static Ptr<CSculptBase> SculptEvolveBox(float64 fSide, float64 fHeight)
{
	Ptr<CMeshModifier>	pSettings;

	pSettings = GetSculptPrimitive(SP_Box)->fMakeSource(LT_Transient);
	pSettings->SetParameterValue(0, fSide);
	pSettings->SetParameterValue(1, fSide);
	pSettings->SetParameterValue(2, fHeight);
	return OPMalloc<CSculptPrimitiveBase>(SP_Box, &pSettings);
}


//////////////////////////////////////////////////////////////////////////
//
// pShape is pCompound's next operand, at psPosition and turned by fTurn
// about y, named as a new object of its kind.
//
//////////////////////////////////////////////////////////////////////////
static void SculptEvolveAddOperand(CSculptScene* pcScene, Ptr<CSculptInstance> pCompound, Ptr<CSculptBase> pShape, SFloat32Vec3* psPosition, float32 fTurn, ESculptOperation eOperation, float32 fBlend)
{
	Ptr<CSculptInstance>		pOperand;
	Ptr<CSculptCompoundBase>	pBase;
	CChars						szName;

	pcScene->NewName(pShape->GetKindName(), false, &szName);
	pOperand = OPMalloc<CSculptInstance>(szName.Text(), OPMalloc<CSculptObject>(pShape, OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), pCompound);
	szName.Kill();
	pOperand->msPosition = *psPosition;
	pOperand->msRotation.Init(0.0f, fTurn, 0.0f);
	pOperand->muiColour = pCompound->muiColour;
	pBase = pCompound->mpObject->mpBase;
	pBase->Add(pOperand, eOperation, fBlend);
}


//////////////////////////////////////////////////////////////////////////
//
// The spheres of pShape, each joined to those before it by a smooth
// union: pCompound's operands, the first dropped first.  False for a
// shape that isn't of them.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveAddSpheres(CSculptScene* pcScene, Ptr<CSculptInstance> pCompound, Ptr<CShape> pShape, float32 fBlend)
{
	Ptr<CShapeSmoothUnion>	pUnion;
	Ptr<CSphere>			pSphere;

	if (pShape.IsNull())
	{
		return true;  //None were dropped.
	}
	pUnion = Ptr<CShapeSmoothUnion>(dynamic_cast<CShapeSmoothUnion*>(&pShape));
	if (pUnion.IsNotNull())
	{
		return SculptEvolveAddSpheres(pcScene, pCompound, pUnion->mpShape1, fBlend) && SculptEvolveAddSpheres(pcScene, pCompound, pUnion->mpShape2, pUnion->mfRadius);
	}
	pSphere = Ptr<CSphere>(dynamic_cast<CSphere*>(&pShape));
	if (pSphere.IsNull())
	{
		return false;
	}
	SculptEvolveAddOperand(pcScene, pCompound, SculptEvolveSphere(pSphere->msSphere.fRadius), &pSphere->msSphere.sCenter, 0.0f, (fBlend > 0.0f) ? SOO_SmoothUnion : SOO_Union, (fBlend > 0.0f) ? fBlend : SCULPT_OPERAND_BLEND);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pInstance's box was about its middle and stands on its base now, so it's
// placed half its height lower, and it, its pivot and the objects under it
// are all where they were.
//
//////////////////////////////////////////////////////////////////////////
static void SculptEvolveBoxPlace(CSculptScene* pcScene, Ptr<CSculptInstance> pInstance)
{
	Ptr<CSculptInstance>	pChild;
	SFloat4x4				sLocal;
	float32					fHalf;
	size					i;

	fHalf = (float32)(SCULPT_EVOLVE_BOX_HEIGHT / 2.0);
	CSculptBuilder::LocalMatrix(&pInstance, &sLocal);
	pInstance->msPosition.x -= sLocal.y.x * fHalf;
	pInstance->msPosition.y -= sLocal.y.y * fHalf;
	pInstance->msPosition.z -= sLocal.y.z * fHalf;
	pInstance->msPivotPosition.y += fHalf;
	pInstance->SetDirty(true);
	for (i = 0; i < pcScene->NumObjects(); i++)
	{
		pChild = pcScene->GetObjectAt(i);
		if (pChild->mpParent == pInstance)
		{
			pChild->msPosition.y += fHalf;
			pChild->SetDirty(true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The objects of the scene from the one at uiFirst that are of its
// CSculptObject, whose base is pOld.  A sphere and a box stay shared.  A
// compound is one object's alone: each after the first has a copy.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveObject(CSculptScene* pcScene, size uiFirst, Ptr<CSculptShapeBase> pOld)
{
	Ptr<CSculptObject>		pObject;
	Ptr<CSculptInstance>	pInstance;
	SFloat32Vec3			sPosition;
	size					i;

	pObject = pcScene->GetObjectAt(uiFirst)->mpObject;
	for (i = uiFirst; i < pcScene->NumObjects(); i++)
	{
		pInstance = pcScene->GetObjectAt(i);
		if (pInstance->mpObject != pObject)
		{
			continue;
		}
		if (pOld->miShape == SEV_Box)
		{
			SculptEvolveBoxPlace(pcScene, pInstance);
		}
		else if ((pOld->miShape == SEV_Both) || (pOld->miShape == SEV_Sculpted))
		{
			if (i > uiFirst)
			{
				pInstance->mpObject = pObject->Copy();
			}
			pInstance->mpObject->mpBase = OPMalloc<CSculptCompoundBase>();
			pInstance->mpObject->SetDirty(true);
			pInstance->SetDirty(true);
			if (pOld->miShape == SEV_Both)
			{
				sPosition.Init(-1.05f, 0.0f, 0.0f);
				SculptEvolveAddOperand(pcScene, pInstance, SculptEvolveSphere(1.0), &sPosition, 0.0f, SOO_Union, SCULPT_OPERAND_BLEND);
				sPosition.Init(1.0f, -1.05f, 0.0f);
				SculptEvolveAddOperand(pcScene, pInstance, SculptEvolveBox(1.6, 1.6), &sPosition, (float32)(N_PI / 3.0), SOO_Union, SCULPT_OPERAND_BLEND);
			}
			else if (!SculptEvolveAddSpheres(pcScene, pInstance, pOld->mpSculpted, 0.0f))
			{
				return false;
			}
		}
	}
	if (pOld->miShape == SEV_Box)
	{
		pObject->mpBase = SculptEvolveBox(1.6, SCULPT_EVOLVE_BOX_HEIGHT);
	}
	else if ((pOld->miShape != SEV_Both) && (pOld->miShape != SEV_Sculpted))
	{
		pObject->mpBase = SculptEvolveSphere(1.0);  //One of no shape Sculpt had was shown as a sphere.
	}
	pObject->SetDirty(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// 5 to 6: each object's base is a primitive or a compound.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveScene(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CSculptScene*			pcScene;
	Ptr<CSculptShapeBase>	pOld;
	Ptr<CSculptObject>		pObject;
	size					i;

	pcScene = (CSculptScene*)pcObject;
	for (i = 0; i < pcScene->NumObjects(); i++)
	{
		pObject = pcScene->GetObjectAt(i)->mpObject;
		if (pObject.IsNull() || pObject->mpBase.IsNull())
		{
			continue;
		}
		pOld = Ptr<CSculptShapeBase>(dynamic_cast<CSculptShapeBase*>(&pObject->mpBase));
		if (pOld.IsNotNull() && (!SculptEvolveObject(pcScene, i, pOld) || !pOld->Destroy()))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// None is any object's base now, and its record goes.
//
//////////////////////////////////////////////////////////////////////////
static bool SculptEvolveShapeBase(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	return pcObject->Destroy();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSculptEvolverRows(CEvolver* pcEvolver)
{
	pcEvolver->AddInstanceChange("CSculptScene", SculptEvolveScene);
	pcEvolver->AddInstanceChange("CSculptShapeBase", SculptEvolveShapeBase);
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
	gcObjects.AddConstructor<CSculptShapeBase>();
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
