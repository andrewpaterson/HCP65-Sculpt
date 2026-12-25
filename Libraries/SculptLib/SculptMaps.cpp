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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/PNGWriter.h"
#include "ProceduralLib/SolidOperator.h"
#include "SculptMaps.h"


#define SCULPT_MAPS_SIZE		1024
#define SCULPT_MAPS_SAMPLES	2			//Each way in a texel: what its normals are found from, and enough, as a texture averages itself over what a sample covers.
#define SCULPT_MAPS_HIGHEST	65535.0f	//White, in 16 bits.
#define SCULPT_MAPS_NOTHING	0xffffffff	//A texel no face covers nor is near: a height's bits never are, as it's no number.


static const char* gaszSculptMaps[SMP_NumMaps] = { "Colour", "Height", "Normals", "Shine", "Gloss", "Glow" };


//////////////////////////////////////////////////////////////////////////
//
// Another texture's numbers as a colour, to bake as one: its shine, gloss
// and glow as red, green and blue, or its height's four bytes, which come
// back as they were from a bake of one sample a texel.
//
//////////////////////////////////////////////////////////////////////////
class CSculptNumbersTexture : public CSolidOperator
{
CONSTRUCTABLE(CSculptNumbersTexture);
DESTRUCTABLE(CSculptNumbersTexture);
protected:
	Ptr<CSolidTexture>	mpInput;
	bool				mbHeight;

public:
	void Init(Ptr<CSolidTexture> pInput, bool bHeight)
	{
		PreInit();
		CSolidTexture::Init();
		mpInput = pInput;
		mbHeight = bHeight;
		PostInit();
	}

	void Class(void) override
	{
		CSolidOperator::Class();
		Transient();  //Made for one bake: never saved.
		M_Pointer(mpInput);
		U_Bool(mbHeight);
	}

	void Free(void) override {}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		SSolidSample	sInput;
		uint8			auiBytes[sizeof(float32)];

		Input(mpInput, psPosition, psNormal, fWidth, &sInput);
		psSample->Init();
		if (!mbHeight)
		{
			psSample->sColour.Init(sInput.fShine, sInput.fGloss, sInput.fGlow, 1.0f);
			return;
		}
		memcpy(auiBytes, &sInput.fHeight, sizeof(float32));
		psSample->sColour.Init((float32)auiBytes[0] / 255.0f, (float32)auiBytes[1] / 255.0f, (float32)auiBytes[2] / 255.0f, (float32)auiBytes[3] / 255.0f);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSculptMapsOptions::Init(void)
{
	int32	i;

	iSize = SCULPT_MAPS_SIZE;
	for (i = 0; i < SMP_NumMaps; i++)
	{
		abMaps[i] = true;
	}
}


bool SSculptMapsOptions::HasAny(void) const
{
	int32	i;

	for (i = 0; i < SMP_NumMaps; i++)
	{
		if (abMaps[i])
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
void CSculptMapsPart::Init(Ptr<CMesh> pMesh, Ptr<CSolidTexture> pTexture, int32 iMeshSlot, int32 iAcross, int32 iDown)
{
	PreInit();
	mpMesh = pMesh;
	mpTexture = pTexture;
	miMeshSlot = iMeshSlot;
	miAcross = iAcross;
	miDown = iDown;
	PostInit();
}


void CSculptMapsPart::Class(void)
{
	Transient();  //Made for one export: never saved.
	M_Pointer(mpMesh);
	M_Pointer(mpTexture);
	U_Int32(miMeshSlot);
	U_Int32(miAcross);
	U_Int32(miDown);
}


void CSculptMapsPart::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMapsExport::Init(const char* szFilename, Ptr<CSculptInstance> pInstance, SSculptMapsOptions* psOptions, ESculptShow eShow, CJobs* pcJobs)
{
	PreInit();
	CSculptExport::Init(szFilename, eShow);
	mpInstance = pInstance;
	msOptions = *psOptions;
	mpcJobs = pcJobs;
	PostInit();
}


void CSculptMapsExport::Class(void)
{
	CSculptExport::Class();
	M_Pointer(mpInstance);
	U_Unknown(SSculptMapsOptions, msOptions);
	U_Pointer(mpcJobs);
}


void CSculptMapsExport::Free(void) { CSculptExport::Free(); }
const char* CSculptMapsExport::GetMapName(ESculptMap eMap) { return gaszSculptMaps[eMap]; }


//////////////////////////////////////////////////////////////////////////
//
// The end of the name of the maps of one slot of an object's: "_" and the
// slot's name, and nothing for an object of only one.  A sheet is its
// slot's, and numbered if that has several.
//
//////////////////////////////////////////////////////////////////////////
static void GetSlotEnd(CChars* pszDest, CSculptBase* pcBase, int32 iMeshSlot)
{
	int32	iSheet;
	int32	iNumber;
	int32	iNumSheets;
	int32	i;

	pszDest->Init();
	if (pcBase->NumMeshSlots() <= 1)
	{
		return;
	}
	pszDest->Append("_");
	pszDest->Append(pcBase->GetSlotName(pcBase->GetMeshSlot(iMeshSlot)));
	iSheet = iMeshSlot - pcBase->NumSlots();
	if (iSheet >= 0)
	{
		pszDest->Append("Sheet");
		iNumber = 0;
		iNumSheets = 0;
		for (i = 0; i < pcBase->NumSheets(); i++)
		{
			if (pcBase->GetSheetSlot(i) == pcBase->GetSheetSlot(iSheet))
			{
				iNumSheets++;
				iNumber += (i <= iSheet) ? 1 : 0;
			}
		}
		if (iNumSheets > 1)
		{
			pszDest->Append(iNumber);
		}
	}
	pszDest->Replace(" ", "");
}


static bool RemoveEnd(CChars* psz, CChars* pszEnd)
{
	if (pszEnd->Empty() || !psz->EndsWith(pszEnd->Text()))
	{
		return false;
	}
	psz->RemoveFromEnd(pszEnd->Length());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was chosen without its extension, nor the slot's and the map's names
// if what was chosen is a map of pcBase's written before.
//
//////////////////////////////////////////////////////////////////////////
static void GetMapsStem(CChars* pszDest, const char* szChosen, CSculptBase* pcBase)
{
	CFileUtil	cFileUtil;
	CChars		szEnd;
	int32		i;
	bool		bMap;

	pszDest->Init(szChosen);
	if (cFileUtil.IsExtension(szChosen, SCULPT_MAPS_FILE, true))
	{
		cFileUtil.RemoveExtension(pszDest);
	}
	bMap = false;
	for (i = 0; !bMap && (i < SMP_NumMaps); i++)
	{
		szEnd.Init("_");
		szEnd.Append(gaszSculptMaps[i]);
		bMap = RemoveEnd(pszDest, &szEnd);
		szEnd.Kill();
	}
	for (i = 0; bMap && (i < pcBase->NumMeshSlots()); i++)
	{
		GetSlotEnd(&szEnd, pcBase, i);
		bMap = !RemoveEnd(pszDest, &szEnd);
		szEnd.Kill();
	}
}


void CSculptMapsExport::GetMapFilename(CChars* pszDest, const char* szChosen, CSculptBase* pcBase, int32 iMeshSlot, ESculptMap eMap)
{
	CChars	szSlot;

	GetMapsStem(pszDest, szChosen, pcBase);
	GetSlotEnd(&szSlot, pcBase, iMeshSlot);
	pszDest->Append(szSlot.Text());
	szSlot.Kill();
	pszDest->Append("_");
	pszDest->Append(gaszSculptMaps[eMap]);
	pszDest->Append(".png");
}


void CSculptMapsExport::GetHeightsFilename(CChars* pszDest, const char* szChosen, CSculptBase* pcBase)
{
	GetMapsStem(pszDest, szChosen, pcBase);
	pszDest->Append("_");
	pszDest->Append(gaszSculptMaps[SMP_Height]);
	pszDest->Append(".txt");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMapsExport::FindFiles(CArrayChars* paszDest, const char* szChosen, CSculptBase* pcBase, SSculptMapsOptions* psOptions)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	int32		i;
	int32		j;

	for (i = 0; i < pcBase->NumMeshSlots(); i++)
	{
		for (j = 0; j < SMP_NumMaps; j++)
		{
			if (psOptions->abMaps[j])
			{
				GetMapFilename(&szFile, szChosen, pcBase, i, (ESculptMap)j);
				if (cFileUtil.Exists(szFile.Text()))
				{
					paszDest->Add(szFile.Text());
				}
				szFile.Kill();
			}
		}
	}
	if (psOptions->abMaps[SMP_Height])
	{
		GetHeightsFilename(&szFile, szChosen, pcBase);
		if (cFileUtil.Exists(szFile.Text()))
		{
			paszDest->Add(szFile.Text());
		}
		szFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if it's no longer in the scene, has no material on any face, or a
// file can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptMapsExport::Write(CSculptBuilder* pcBuilder, CSculptScene* pcScene)
{
	CArray<CSculptMapsPart>	apParts;
	Ptr<CSculptPlaced>		pPlaced;
	Ptr<CSculptBuilt>		pBuilt;
	Ptr<CSculptJob>			pJob;
	CTextFile				cHeights;
	CChars					szHeights;
	CChars					szFile;
	CSculptBase*			pcBase;
	size					i;
	bool					bWritten;

	pPlaced = pcBuilder->FindPlaced(mpInstance);
	if (pPlaced.IsNull() || pPlaced->mpBuilt.IsNull() || !pPlaced->mpBuilt->mbMeshShown || pPlaced->mpBuilt->mpMade.IsNull())
	{
		return false;
	}
	pBuilt = pPlaced->mpBuilt;
	pcBase = &pBuilt->mpObject->mpBase;
	pJob = pBuilt->mpMade;
	apParts.Init();
	pcBuilder->GiveReads(pBuilt, pJob);  //It let go of them when it was made.
	pJob->DescribeMaps(&apParts);
	pJob->LetGoOfReads();

	szHeights.Init("In each image 0 is the lowest and 65535 the highest, in the material's units.\n");
	bWritten = (apParts.NumElements() > 0);
	for (i = 0; bWritten && (i < apParts.NumElements()); i++)
	{
		bWritten = WritePart(&apParts.Get(i), pcBase, &szHeights);
	}
	if (bWritten && msOptions.abMaps[SMP_Height])
	{
		GetHeightsFilename(&szFile, GetFilename(), pcBase);
		cHeights.Init();
		cHeights.mcText.Append(szHeights.Text());
		bWritten = cHeights.Write(szFile.Text());
		cHeights.Kill();
		szFile.Kill();
	}
	szHeights.Kill();
	apParts.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// pszHeights gains a line of what its heights' black and white are.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptMapsExport::WritePart(CSculptMapsPart* pcPart, CSculptBase* pcBase, CChars* pszHeights)
{
	int32	iWidth;
	int32	iHeight;

	GetPartSize(pcPart, &iWidth, &iHeight);
	return WriteColourAndNormals(pcPart, pcBase, iWidth, iHeight) &&
		   WriteNumbers(pcPart, pcBase, iWidth, iHeight) &&
		   WriteHeights(pcPart, pcBase, iWidth, iHeight, pszHeights);
}


//Its longer side is as many texels as was asked for.
void CSculptMapsExport::GetPartSize(CSculptMapsPart* pcPart, int32* piWidth, int32* piHeight)
{
	*piWidth = msOptions.iSize;
	*piHeight = msOptions.iSize;
	if (pcPart->miAcross > pcPart->miDown)
	{
		*piHeight = (int32)(((int64)msOptions.iSize * pcPart->miDown + pcPart->miAcross / 2) / pcPart->miAcross);
	}
	else
	{
		*piWidth = (int32)(((int64)msOptions.iSize * pcPart->miAcross + pcPart->miDown / 2) / pcPart->miDown);
	}
	*piWidth = (*piWidth < 1) ? 1 : *piWidth;
	*piHeight = (*piHeight < 1) ? 1 : *piHeight;
}


//The normals' bake makes the colour too.
bool CSculptMapsExport::WriteColourAndNormals(CSculptMapsPart* pcPart, CSculptBase* pcBase, int32 iWidth, int32 iHeight)
{
	SMeshBakeSettings	sSettings;
	Ptr<CImage>			pColour;
	Ptr<CImage>			pNormals;

	sSettings.Init();
	sSettings.iSamples = SCULPT_MAPS_SAMPLES;
	sSettings.pcJobs = mpcJobs;
	if (msOptions.abMaps[SMP_Normals])
	{
		pColour = BakeMeshTexture(LT_Transient, &pcPart->mpMesh, 0, &pcPart->mpTexture, iWidth, iHeight, NULL, &sSettings, pNormals);
		if (pNormals.IsNull())
		{
			return false;
		}
		pNormals->RenameChannel(IMAGE_NORMAL_X, IMAGE_DIFFUSE_RED);  //A PNG has only colours.
		pNormals->RenameChannel(IMAGE_NORMAL_Y, IMAGE_DIFFUSE_GREEN);
		pNormals->RenameChannel(IMAGE_NORMAL_Z, IMAGE_DIFFUSE_BLUE);
		if (!WriteImage(pNormals, pcBase, pcPart->miMeshSlot, SMP_Normals))
		{
			return false;
		}
	}
	else if (msOptions.abMaps[SMP_Colour])
	{
		pColour = BakeMeshTexture(LT_Transient, &pcPart->mpMesh, 0, &pcPart->mpTexture, iWidth, iHeight, NULL, &sSettings);
	}
	return !msOptions.abMaps[SMP_Colour] || WriteImage(pColour, pcBase, pcPart->miMeshSlot, SMP_Colour);
}


//Its shine, gloss and glow, a grey image each, from one bake.
bool CSculptMapsExport::WriteNumbers(CSculptMapsPart* pcPart, CSculptBase* pcBase, int32 iWidth, int32 iHeight)
{
	SMeshBakeSettings	sSettings;
	Ptr<CSolidTexture>	pNumbers;
	Ptr<CImage>			pImage;
	Ptr<CImage>			pGrey;
	int32				iMap;
	size				i;

	if (!msOptions.abMaps[SMP_Shine] && !msOptions.abMaps[SMP_Gloss] && !msOptions.abMaps[SMP_Glow])
	{
		return true;
	}
	sSettings.Init();
	sSettings.iSamples = SCULPT_MAPS_SAMPLES;
	sSettings.pcJobs = mpcJobs;
	pNumbers = OTMalloc<CSculptNumbersTexture>(pcPart->mpTexture, false);
	pImage = BakeMeshTexture(LT_Transient, &pcPart->mpMesh, 0, &pNumbers, iWidth, iHeight, NULL, &sSettings);
	if (pImage.IsNull())
	{
		return false;
	}
	for (iMap = SMP_Shine; iMap <= SMP_Glow; iMap++)
	{
		if (msOptions.abMaps[iMap])
		{
			pGrey = OTMalloc<CImage>((uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_DIFFUSE_GREY, CHANNEL_STOP);
			for (i = 0; i < (size)iWidth * (size)iHeight; i++)
			{
				((uint8*)pGrey->GetData())[i] = ((uint8*)pImage->GetData())[i * 3 + (size)(iMap - SMP_Shine)];
			}
			if (!WriteImage(pGrey, pcBase, pcPart->miMeshSlot, (ESculptMap)iMap))
			{
				return false;
			}
		}
	}
	return true;
}


bool CSculptMapsExport::WriteHeights(CSculptMapsPart* pcPart, CSculptBase* pcBase, int32 iWidth, int32 iHeight, CChars* pszHeights)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	Ptr<CImage>	pImage;
	float32		fLowest;
	float32		fHighest;

	if (!msOptions.abMaps[SMP_Height])
	{
		return true;
	}
	pImage = BakeHeights(pcPart, iWidth, iHeight, &fLowest, &fHighest);
	GetMapFilename(&szFile, GetFilename(), pcBase, pcPart->miMeshSlot, SMP_Height);
	cFileUtil.RemovePath(&szFile);
	pszHeights->Append(szFile.Text());
	pszHeights->Append(": lowest ");
	pszHeights->Append(fLowest, 6);
	pszHeights->Append(", highest ");
	pszHeights->Append(fHighest, 6);
	pszHeights->Append("\n");
	szFile.Kill();
	return WriteImage(pImage, pcBase, pcPart->miMeshSlot, SMP_Height);
}


bool CSculptMapsExport::WriteImage(Ptr<CImage> pImage, CSculptBase* pcBase, int32 iMeshSlot, ESculptMap eMap)
{
	CChars	szFile;
	bool	bWritten;

	if (pImage.IsNull())
	{
		return false;
	}
	GetMapFilename(&szFile, GetFilename(), pcBase, iMeshSlot, eMap);
	bWritten = SavePNG(pImage, szFile.Text());
	szFile.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// The height a CSculptNumbersTexture's colour is.  False for a texel that
// has none, which is given 0.
//
//////////////////////////////////////////////////////////////////////////
static bool GetNumbersHeight(float32* pfHeight, ARGB32 uiColour)
{
	uint8	auiBytes[sizeof(float32)];

	*pfHeight = 0.0f;
	if (uiColour == SCULPT_MAPS_NOTHING)
	{
		return false;
	}
	auiBytes[0] = Get8BitRedColour(uiColour);
	auiBytes[1] = Get8BitGreenColour(uiColour);
	auiBytes[2] = Get8BitBlueColour(uiColour);
	auiBytes[3] = Get8BitAlphaColour(uiColour);
	memcpy(pfHeight, auiBytes, sizeof(float32));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The heights as 16 bit greys, the lowest there is 0 and the highest
// 65535, or all 0 if it's flat.  One sample a texel, at its centre.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CSculptMapsExport::BakeHeights(CSculptMapsPart* pcPart, int32 iWidth, int32 iHeight, float32* pfLowest, float32* pfHighest)
{
	SMeshBakeSettings	sSettings;
	SMeshBakePlace		sPlace;
	CMeshBakeRegion		cRegion;
	Ptr<CSolidTexture>	pNumbers;
	Ptr<CImage>			pImage;
	uint16*				puiTexels;
	float32				fHeight;
	lsize				u;
	bool				bAny;

	sSettings.Init();
	sSettings.pcJobs = mpcJobs;
	sPlace.Init((float32)iWidth, (float32)iHeight, 0.0f, 0.0f);
	pNumbers = OTMalloc<CSculptNumbersTexture>(pcPart->mpTexture, true);
	cRegion.Init(iWidth, iHeight);
	cRegion.Bake(&pcPart->mpMesh, 0, &pNumbers, NULL, &sSettings, &sPlace, false);
	cRegion.Dilate();

	*pfLowest = 0.0f;
	*pfHighest = 0.0f;
	bAny = false;
	for (u = 0; u < cRegion.masTexels.NumElements(); u++)
	{
		if (GetNumbersHeight(&fHeight, cRegion.masTexels.Get(u)->uiColour))
		{
			*pfLowest = (!bAny || (fHeight < *pfLowest)) ? fHeight : *pfLowest;
			*pfHighest = (!bAny || (fHeight > *pfHighest)) ? fHeight : *pfHighest;
			bAny = true;
		}
	}

	pImage = OTMalloc<CImage>((uint32)iWidth, (uint32)iHeight, PT_uint16, IMAGE_DIFFUSE_GREY, CHANNEL_STOP);
	puiTexels = (uint16*)pImage->GetData();
	for (u = 0; u < cRegion.masTexels.NumElements(); u++)
	{
		if (!GetNumbersHeight(&fHeight, cRegion.masTexels.Get(u)->uiColour))
		{
			fHeight = *pfLowest;
		}
		puiTexels[u] = (*pfHighest > *pfLowest) ? (uint16)((fHeight - *pfLowest) / (*pfHighest - *pfLowest) * SCULPT_MAPS_HIGHEST + 0.5f) : 0;
	}
	cRegion.Kill();
	return pImage;
}

