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
#include "BaseLib/Atomic.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshDisplace.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshUnwrap.h"
#include "ProceduralLib/MeshGenerator.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/ShapeDisplaced.h"
#include "SculptMeshBase.h"
#include "SculptPlacedTexture.h"
#include "SculptShapeNormals.h"
#include "SculptJob.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Init(Ptr<CShape> pShape, Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, int iSamples, float32 fRelief, SFloat32Vec3* psLight, bool bCoarse, ESculptBakeNormals eNormals)
{
	PreInit();
	mpShape = pShape;
	mpSource = NULL;
	mpTexture = pTexture;
	mapSlots.Init();
	mfTexelsPerUnit = fTexelsPerUnit;
	miLargestImage = 0;
	mbTwoSided = false;
	mfDensityShare = 1.0f;
	miSamples = iSamples;
	mfRelief = fRelief;
	msLight = *psLight;
	mbCoarse = bCoarse;
	mpObject = NULL;
	muiRevision = 0;
	miPriority = 0;
	muiBegun = 0;
	mbHidden = false;
	meNormals = eNormals;
	mapModifiers.Init();
	msMeshing.Init();
	mpBase = NULL;
	mapRead.Init();
	mpDisplacing = NULL;
	mfDisplacement = 0.0f;
	mpMesh = NULL;
	mpCooked = NULL;
	mpPick = NULL;
	masPlaces.Init();
	miState = SJS_Described;
	miStop = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Class(void)
{
	M_Pointer(mpShape);
	M_Pointer(mpSource);
	M_Pointer(mpTexture);
	M_Embedded(mapSlots);
	U_Float32(mfTexelsPerUnit);
	U_Int32(miLargestImage);
	U_Bool(mbTwoSided);
	U_Float32(mfDensityShare);
	U_SInt(miSamples);
	U_Float32(mfRelief);
	U_3Float32(msLight);
	U_Bool(mbCoarse);
	M_Pointer(mpObject);
	U_Size(muiRevision);
	U_Int32(miPriority);
	U_Bool(mbHidden);
	U_Size(muiBegun);
	U_Enum(meNormals);
	M_Embedded(mapModifiers);
	U_Unknown(SSculptMeshing, msMeshing);
	M_Pointer(mpBase);
	M_Embedded(mapRead);
	M_Pointer(mpDisplacing);
	U_Float32(mfDisplacement);
	M_Pointer(mpMesh);
	M_TransientPointer(mpCooked);  //Not saved: after a load the draw cooks the mesh itself (CRenderSceneMesh::GetCooked).
	M_TransientPointer(mpPick);  //Nor this: the draw asks the editor.
	U_Unknown(CArrayScatterPlaces, masPlaces);
	U_Int32(miState);
	U_Int32(miStop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Free(void) { masPlaces.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// A material of one colour, lit by the view's light.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMaterial> CSculptJob::MakePlainMaterial(ELifetime eLifetime, ARGB32 uiColour)
{
	Ptr<CMaterial>	pMaterial;

	pMaterial = OLMalloc<CMaterial>(eLifetime);
	pMaterial->msProperties.mcDiffuseColour.Init(1.0f, (uiColour & 0xff) / 255.0f, ((uiColour >> 8) & 0xff) / 255.0f, ((uiColour >> 16) & 0xff) / 255.0f);
	return pMaterial;
}


Ptr<CMaterial> CSculptJob::MakeDefaultMaterial(void) { return MakePlainMaterial(LT_Transient, SculptObjectColour(0)); }


//////////////////////////////////////////////////////////////////////////
//
// The shape's meshing in pcEditor's stack (one MakeEditor made).
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::CopyMeshing(CMeshEditor* pcEditor) { msMeshing.Read(&CSculptStack::GetMeshing(pcEditor)); }


//////////////////////////////////////////////////////////////////////////
//
// The user's modifiers in pcEditor's stack that are on, and shown, copied.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::CopyModifiers(CMeshEditor* pcEditor)
{
	mapModifiers.RemoveAll();
	CSculptStack::CopyModifiers(Lifetime(), pcEditor, CSculptStack::GetShownTop(pcEditor), &mapModifiers);
}


//////////////////////////////////////////////////////////////////////////
//
// MakeEditor's modifiers are given what this describes.  The stack isn't
// touched: whether its output is to be made again is the caller's to say.
// Nor are the user's modifiers.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Apply(CMeshEditor* pcEditor)
{
	Apply(pcEditor, mpShape);
}


//////////////////////////////////////////////////////////////////////////
//
// Apply, of pShape: the job's, or one Make made from what it reads.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Apply(CMeshEditor* pcEditor, Ptr<CShape> pShape)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;
	Ptr<CMeshBake>			pBake;

	pShapeEditor = CSculptStack::GetShapeEditor(pcEditor);
	if (pShapeEditor.IsNotNull())
	{
		pShapeEditor->mpShape = pShape;
		msMeshing.Give(&pShapeEditor);
	}
	CSculptStack::GetShapeNormals(pcEditor)->mpShape = pShape;
	CSculptStack::GetUnwrap(pcEditor)->mfTexelsPerUnit = mfTexelsPerUnit;
	CSculptStack::GetUnwrap(pcEditor)->SetLargestLayout(miLargestImage, mfDensityShare);
	pBake = CSculptStack::GetBake(pcEditor);
	pBake->mpTexture = mpTexture;
	ApplyBake(&pBake);
}


//////////////////////////////////////////////////////////////////////////
//
// How anything of the job's is baked, whatever its texture.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::ApplyBake(CMeshBake* pcBake)
{
	pcBake->miSamples = miSamples;
	pcBake->mfRelief = mfRelief;
	pcBake->msLight = msLight;
	pcBake->mbNormals = (meNormals == SBN_Bumps);
	pcBake->mbNormalColours = (meNormals == SBN_Colours);
}


//////////////////////////////////////////////////////////////////////////
//
// Every face of a mesh nothing was baked onto has the one plain material,
// in the first slot, where an instance's own takes its place.
//
//////////////////////////////////////////////////////////////////////////
static void GivePlainMaterial(CMesh* pcMesh)
{
	CSculptSlotPart::UseFirstSlot(pcMesh);
	pcMesh->mcMaterials.mapMaterials.RemoveAll();
	pcMesh->mcMaterials.mapMaterials.Add(CSculptJob::MakeDefaultMaterial());
}


//////////////////////////////////////////////////////////////////////////
//
// A slot's texture as it is on the mesh: where its generator has it, if
// it has one, and then where psXForm puts that.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CSculptJob::PlaceTexture(CMeshGenerator* pcGenerator, int32 iSlot, Ptr<CSolidTexture> pTexture, SFloat4x4* psXForm)
{
	if ((pcGenerator != NULL) && pTexture.IsNotNull())
	{
		pTexture = pcGenerator->PlaceTexture(Lifetime(), iSlot, pTexture);
	}
	return CSculptPlacedTexture::Place(Lifetime(), pTexture, psXForm);
}


//////////////////////////////////////////////////////////////////////////
//
// What a Displace moves each face by: the material's surface, or that of
// the material the face's slot or sheet has.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::GiveHeights(CMeshDisplace* pcDisplace, CMeshGenerator* pcGenerator, SFloat4x4* psXForm)
{
	int32	iSlot;
	int32	i;

	if (mapSlots.NumElements() == 0)
	{
		pcDisplace->SetTexture(PlaceTexture(pcGenerator, 0, mpDisplacing, psXForm));
		return;
	}
	for (i = 0; i < NumMaterials(pcGenerator); i++)
	{
		iSlot = GetMaterialSlot(i, pcGenerator);
		pcDisplace->AddSlotTexture(PlaceTexture(pcGenerator, iSlot, mapSlots.Get(iSlot)->mpDisplacing, psXForm));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The meshes of the base's SR_Placed reads, where they stand from it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::GiveSurroundings(CMeshGenerator* pcGenerator)
{
	Ptr<CSurroundings>	pSurroundings;
	Ptr<CSculptRead>	pRead;
	size				i;

	if ((pcGenerator == NULL) || mpBase.IsNull() || !mpBase->ReadsPlaced())
	{
		return;
	}
	pSurroundings = OLMalloc<CSurroundings>(Lifetime());
	for (i = 0; i < mapRead.NumElements(); i++)
	{
		pRead = mapRead.Get(i);
		if (mpBase->GetReadKind(pRead->muiRead) == SR_Placed)
		{
			pSurroundings->Add(&pRead->mpJob->mpMesh, &pRead->msPlace);
		}
	}
	pcGenerator->SetSurroundings(pSurroundings);
}


//////////////////////////////////////////////////////////////////////////
//
// A stack that makes what this describes, with copies of papModifiers as
// the user's: a Displace is given the material's surface, or each slot's,
// which goes with the mesh from each XForm up.  Without bBake it neither unwraps nor
// bakes.  NULL if what the base reads isn't made.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshEditor> CSculptJob::MakeStack(CArray<CMeshModifier>* papModifiers, bool bBake)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshModifier>	pModifier;
	CMeshGenerator*		pcGenerator;
	CMeshDisplace*		pcDisplace;
	Ptr<CShape>			pShape;
	SFloat4x4			sXForm;
	size				i;
	int32				iTop;

	pShape = mpShape;
	if (mpBase.IsNotNull())
	{
		if (!IsReady())
		{
			return NULL;
		}
		pShape = Displace(mpBase->MakeShapeFrom(this), mpDisplacing, mfDisplacement, msMeshing.fSmallest);
	}

	pEditor = CSculptStack::MakeEditor(Lifetime(), &mpSource);
	pcGenerator = CSculptStack::GetGenerator(&pEditor);
	GiveSurroundings(pcGenerator);
	sXForm.Identity();
	for (i = 0; i < papModifiers->NumElements(); i++)
	{
		pModifier = CopyListedMeshModifier(Lifetime(), &papModifiers->Get(i));
		pcDisplace = dynamic_cast<CMeshDisplace*>(&pModifier);
		if (pcDisplace != NULL)
		{
			GiveHeights(pcDisplace, pcGenerator, &sXForm);
		}
		CSculptStack::AddXForm(&pModifier, &sXForm);
		pEditor->mcModifiers.InsertModifier(CSculptStack::UserModifierIndex((int32)i), pModifier);
	}
	Apply(&pEditor, pShape);
	if (bBake)
	{
		CSculptStack::GetBake(&pEditor)->mpTexture = PlaceTexture(pcGenerator, 0, mpTexture, &sXForm);
	}
	else
	{
		for (iTop = 1; iTop <= SCULPT_BAKE_MODIFIERS; iTop++)
		{
			pEditor->mcModifiers.SetEnabled(pEditor->mcModifiers.NumModifiers() - iTop, false);
		}
	}
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh this describes as it is before it's unwrapped, of the first
// iModifiers of the user's in pcEditor's stack, those that are on, shown
// or not, in place of the job's: a coarse job's is the whole one's, as
// its image is coarse and a generator is left whole here.  psXForms is where the XForms among them put
// the base.  On the page's thread; the job stays as it was.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptJob::MakeMesh(ELifetime eLifetime, CMeshEditor* pcEditor, int32 iModifiers, SFloat4x4* psXForms)
{
	CArray<CMeshModifier>	apModifiers;
	Ptr<CMeshEditor>		pStack;
	Ptr<CMesh>				pMesh;
	CMeshGenerator*			pcGenerator;

	apModifiers.Init();
	CSculptStack::CopyModifiers(Lifetime(), pcEditor, CSculptStack::UserModifierIndex(iModifiers), &apModifiers);
	CSculptStack::GetXForms(&apModifiers, psXForms);
	pStack = MakeStack(&apModifiers, false);
	apModifiers.Kill();
	if (pStack.IsNull())
	{
		return NULL;
	}
	pMesh = OLMalloc<CMesh>(eLifetime);
	pMesh->CopyFrom(&pStack->GetOutput());
	pcGenerator = CSculptStack::GetGenerator(&pStack);
	if ((pcGenerator != NULL) && (pcGenerator->NumSheets() > 0))
	{
		CSculptSlotPart::MakeSlots(&pMesh, pcGenerator->NumSlots(), pcGenerator);  //A sheet's faces that an Unwrap laid out again are its slot's.
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a made mesh's materials is two sided if the slot it's of has a
// material that is, or its base says it's drawn so whatever that says.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::GiveTwoSided(CMesh* pcMesh)
{
	Ptr<CMaterial>	pMaterial;
	int32			iSlot;
	int32			i;
	bool			bTwoSided;

	for (i = 0; i < (int32)pcMesh->mcMaterials.mapMaterials.NumElements(); i++)
	{
		pMaterial = pcMesh->mcMaterials.mapMaterials.Get(i);
		iSlot = mpSource.IsNull() ? i : mpSource->GetMeshSlot(i);
		bTwoSided = (iSlot < (int32)mapSlots.NumElements()) ? mapSlots.Get(iSlot)->mbTwoSided : mbTwoSided;
		if (pMaterial.IsNotNull())
		{
			pMaterial->msProperties.mbTwoSided = bTwoSided || (mpSource.IsNotNull() && mpSource->IsMeshSlotTwoSided(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What stops pcEditor's stack early is piStop, NULL for nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::SetStops(CMeshEditor* pcEditor, int32* piStop)
{
	Ptr<CMeshShapeEditor>	pShapeEditor;
	CMeshGenerator*			pcGenerator;

	CSculptStack::GetBake(pcEditor)->SetStop(piStop);
	pShapeEditor = CSculptStack::GetShapeEditor(pcEditor);
	if (pShapeEditor.IsNotNull())
	{
		pShapeEditor->SetStop(piStop);
	}
	pcGenerator = CSculptStack::GetGenerator(pcEditor);
	if (pcGenerator != NULL)
	{
		pcGenerator->SetStop(piStop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh is made by a stack of the calling thread's own, which it lets
// go of, with copies of its own of the user's modifiers.  On a worker the
// stack and what it makes on the way are the worker's objects, freed
// there.  Stopped, what the stack made isn't whole and goes with the
// stack: false, and the state is the caller's to set.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptJob::Make(CJobs* pcJobs)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	CMeshGenerator*		pcGenerator;

	if (mpBase.IsNotNull() && mpBase->MakesCopies())
	{
		return ScatterCopies();
	}
	pEditor = MakeStack(&mapModifiers, mpTexture.IsNotNull() && (mapSlots.NumElements() == 0));
	if (pEditor.IsNull())
	{
		return false;  //What it reads was dropped, or isn't made: the queue without threads was asked out of order.
	}
	CSculptStack::GetBake(&pEditor)->SetJobs(pcJobs);
	pcGenerator = CSculptStack::GetGenerator(&pEditor);
	if (pcGenerator != NULL)
	{
		pcGenerator->SetCoarse(mbCoarse);
	}
	SetStops(&pEditor, &miStop);
	pMesh = pEditor->GetOutput();
	if (mapSlots.NumElements() > 0)
	{
		pMesh = BakeSlots(&pMesh, pcGenerator, pcJobs);
	}
	else if (mpTexture.IsNull())
	{
		GivePlainMaterial(&pMesh);
	}
	SetStops(&pEditor, NULL);  //The stack is let go of here, but miStop isn't its.
	if (IsStopped())
	{
		return false;
	}
	GiveTwoSided(&pMesh);
	TakeMade(pMesh);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pMesh, whole, is what the job made, with it cooked and ready to pick.
// Made on a worker, each is adopted by the main object system, the mesh
// with its material and images, before this, a main object, is pointed at
// it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::TakeMade(Ptr<CMesh> pMesh)
{
	Ptr<CCookedMesh>	pCooked;
	Ptr<CScenePickMade>	pPick;

	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pMesh);
	pCooked->FindEdges();  //Here, not when a view first draws them: that would be all the meshes at once on the page's thread.
	pPick = OTMalloc<CScenePickMade>(pMesh);
	if ((ObjectsOwn() != NULL) && (!ObjectsAdopt(pMesh) || !ObjectsAdopt(pCooked) || !ObjectsAdopt(pPick)))
	{
		pMesh = NULL;  //Adopt has said why.  A main object can't point at a worker's.
		pCooked = NULL;
		pPick = NULL;
	}
	mpMesh = pMesh;
	mpCooked = pCooked;
	mpPick = pPick;
	SetState(SJS_Baked);
}


//////////////////////////////////////////////////////////////////////////
//
// Where mpBase's copies go: nowhere if its surface has no mesh.  The
// material is read where it would be on the surface were it the surface's
// own, which goes with the mesh from an XForm up.  False if stopped, as
// Make's is.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptJob::ScatterCopies(void)
{
	Ptr<CMeshModifier>	pSource;
	Ptr<CSculptRead>	pRead;
	Ptr<CSolidTexture>	pTexture;
	CMeshScatter*		pcScatter;
	CArrayScatterPlaces	asPlaces;
	SFloat4x4			sXForm;

	if (!IsReady())
	{
		return false;
	}
	pSource = mpBase->MakeSource(Lifetime());
	pcScatter = static_cast<CMeshScatter*>(&pSource);
	asPlaces.Init();
	if ((mapRead.NumElements() > 0) && mapRead.Get(0)->mpJob->mpMesh.IsNotNull())
	{
		pRead = mapRead.Get(0);
		CSculptStack::GetXForms(&pRead->mpJob->mapModifiers, &sXForm);
		pTexture = CSculptPlacedTexture::Place(Lifetime(), mpDisplacing, &sXForm);
		pcScatter->SetStop(&miStop);
		pcScatter->Scatter(&pRead->mpJob->mpMesh, &pRead->msPlace, &pTexture, &asPlaces);
		pcScatter->SetStop(NULL);
	}
	if (!IsStopped())
	{
		masPlaces.Copy(&asPlaces);
		SetState(SJS_Baked);
	}
	asPlaces.Kill();
	return IsBaked();
}


//////////////////////////////////////////////////////////////////////////
//
// pShape moved by pSurface's height, fDisplacement times it
// (CShapeDisplaced), averaged over fSmallest, the smallest cell it's
// meshed with, so what's finer is left to the bump; pShape itself with
// none, or if the height moves it nowhere (marble has none): a
// primitive is then its own mesh, not an isosurface a third of a second
// in the making.  Transient, as the job's shapes are.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CSculptJob::Displace(Ptr<CShape> pShape, Ptr<CSolidTexture> pSurface, float32 fDisplacement, float32 fSmallest)
{
	Ptr<CShapeDisplaced>	pDisplaced;

	if (pShape.IsNull() || pSurface.IsNull() || (fDisplacement == 0.0f))
	{
		return pShape;
	}
	pDisplaced = OTMalloc<CShapeDisplaced>(pShape, pSurface, fDisplacement, fSmallest);
	if (pDisplaced->mfReach == 0.0f)
	{
		return pShape;
	}
	return pDisplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// The job is for pBase, which reads what is made of others: its shape is
// made on the maker's thread, displaced by mpDisplacing's height,
// fDisplacement times it.  The jobs it reads are added to mapRead
// after (CSculptBuilder::GiveReads).  Before the queue is given it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::SetReads(Ptr<CSculptBase> pBase, float32 fDisplacement)
{
	mpBase = pBase;
	mfDisplacement = fDisplacement;
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh made for the base's uiRead'th read, NULL if that read isn't of
// what is made (or nothing was).  Its job is made, and the mesh never
// changes: it is read without a lock.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CSculptJob::GetMade(size uiRead)
{
	size	i;

	for (i = 0; i < mapRead.NumElements(); i++)
	{
		if (mapRead.Get(i)->muiRead == uiRead)
		{
			return mapRead.Get(i)->mpJob->mpMesh;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every job it reads is made.  On the queue's threads, under its
// mutex.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptJob::IsReady(void)
{
	size	i;

	for (i = 0; i < mapRead.NumElements(); i++)
	{
		if (!mapRead.Get(i)->mpJob->IsBaked())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a job it reads was dropped, so it can never be made.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptJob::IsReadDropped(void)
{
	size	i;

	for (i = 0; i < mapRead.NumElements(); i++)
	{
		if (mapRead.Get(i)->mpJob->IsDropped())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs it read go, and their meshes if nothing else holds them: its
// asker's, once it's made or dropped, on the thread that asked.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::LetGoOfReads(void)
{
	mapRead.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Stop(void)
{
	AtomicStore(&miStop, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptJob::IsStopped(void)
{
	return AtomicLoad(&miStop) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Stopped to let another job by (the queue's), it waits to be made again
// from the start: nothing of the stopped making is kept.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::Restart(void)
{
	AtomicStore(&miStop, 0);
	SetState(SJS_Waiting);
}


//////////////////////////////////////////////////////////////////////////
//
// The job is for pObject's uiRevision'th change, as its asker counts.
// Set before the queue is given it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::SetFor(Ptr<CSculptObject> pObject, size uiRevision)
{
	mpObject = pObject;
	muiRevision = uiRevision;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ESculptJobState CSculptJob::GetState(void)
{
	return (ESculptJobState)AtomicLoad(&miState);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptJob::SetState(ESculptJobState eState)
{
	AtomicStore(&miState, (int32)eState);
}


bool CSculptJob::IsBaked(void) { return GetState() == SJS_Baked; }
bool CSculptJob::IsDropped(void) { return GetState() == SJS_Dropped; }
