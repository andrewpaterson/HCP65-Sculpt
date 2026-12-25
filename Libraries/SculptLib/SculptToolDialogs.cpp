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
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "WindowLib/MessageDialog.h"
#include "SculptCloneDialog.h"
#include "SculptNameRow.h"
#include "SculptToolDialogs.h"


//The axes Mirror's list has, in its order, as CSculptTransform::Mirror has them.
static const int32	gaiSculptMirrorAxes[] = { TRANSFORM_GIZMO_X, TRANSFORM_GIZMO_Y, TRANSFORM_GIZMO_Z, TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Y, TRANSFORM_GIZMO_Y | TRANSFORM_GIZMO_Z, TRANSFORM_GIZMO_Z | TRANSFORM_GIZMO_X };
static const char*	gaszSculptMirrorAxes[] = { "X", "Y", "Z", "XY", "YZ", "ZX" };
static const char*	gaszSculptMirrorClones[] = { "No Clone", "Copy", "Instance" };
static const char*	gaszSculptCloneKinds[] = { "Copy", "Instance" };
static const char*	gaszSculptAlignPoints[] = { "Minimum", "Centre", "Pivot Point", "Maximum" };
static const char*	gaszSculptMapsSizes[] = { "256", "512", "1024", "2048", "4096" };


//The images Export's list has, in its order: the last isn't there for a file that can't have normals.
static const int32			gaiSculptExportImages[] = { SSH_Baked, SSH_Colour, SSH_LitBumps };
static const char*			gaszSculptExportImages[] = { "Colour with its Bumps Shaded In", "Colour Alone", "Colour and Normals" };


#define SCULPT_SMALLEST_MAPS		256  //The first of gaszSculptMapsSizes; each is twice the one before.
#define SCULPT_NUM_MAPS_SIZES		((int32)(sizeof(gaszSculptMapsSizes) / sizeof(gaszSculptMapsSizes[0])))
#define SCULPT_NUM_MIRROR_AXES		((int32)(sizeof(gaiSculptMirrorAxes) / sizeof(gaiSculptMirrorAxes[0])))
#define SCULPT_NUM_EXPORT_IMAGES	((int32)(sizeof(gaiSculptExportImages) / sizeof(gaiSculptExportImages[0])))


ESculptAsked AskSculptQuestion(Ptr<CWindow> pWindow, SDialogLook* psLook, const char* szTitle, const char* szText, const char* szOK, const char* szOther)
{
	Ptr<CMessageDialog>	pMessage;

	pMessage = OTMalloc<CMessageDialog>(pWindow, psLook, szTitle, szText);
	pMessage->GetDialog()->SetOKCaption(szOK);
	if (szOther != NULL)
	{
		pMessage->GetDialog()->AddExtraButton(szOther);
	}
	if (pMessage->Show())
	{
		return SAK_OK;
	}
	return ((szOther != NULL) && (StringCompare(pMessage->GetClicked(), szOther) == 0)) ? SAK_Other : SAK_Cancel;
}


//Which of a list's aiValues iValue is: the first if it's none of them.
static int32 SculptIndexOf(const int32* aiValues, int32 iNumValues, int32 iValue)
{
	int32	i;

	for (i = 0; i < iNumValues; i++)
	{
		if (aiValues[i] == iValue)
		{
			return i;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Max's dialog's own.
//
//////////////////////////////////////////////////////////////////////////
void SSculptMirrorOptions::Init(void)
{
	iAxes = TRANSFORM_GIZMO_X;
	fOffset = 0.0f;
	eClone = SMC_None;
	bCanInstance = true;
}


void SSculptArrayOptions::Init(void)
{
	sStep.Init();
	iCount = 10;
	iRows = 1;
	sRowOffset.Zero();
	iLayers = 1;
	sLayerOffset.Zero();
	bInstance = true;
	bCanInstance = true;
}


void SSculptAlignOptions::Init(void)
{
	abAxes[0] = true;
	abAxes[1] = true;
	abAxes[2] = true;
	eCurrent = SAP_Centre;
	eTarget = SAP_Centre;
	bAsOne = false;
	bCanBeOne = false;
}


//////////////////////////////////////////////////////////////////////////
//
// What was suggested, if a file can be written with it: the greys and the
// normals as colours are to look at, so it's the baked colour for them.
//
//////////////////////////////////////////////////////////////////////////
void SSculptExportOptions::Init(ESculptShow eSuggested, bool bNormals)
{
	bCanHaveNormals = bNormals;
	eShow = SSH_Baked;
	if ((eSuggested == SSH_Colour) || ((eSuggested == SSH_LitBumps) && !bNormals))
	{
		eShow = SSH_Colour;
	}
	else if (eSuggested == SSH_LitBumps)
	{
		eShow = SSH_LitBumps;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many sets of clones it makes.  0 for a count below 1, and more than
// SCULPT_CLONES_MOST for however many more that is.
//
//////////////////////////////////////////////////////////////////////////
int32 SSculptArrayOptions::NumClones(void)
{
	int64	iAll;

	if ((iCount < 1) || (iRows < 1) || (iLayers < 1))
	{
		return 0;
	}
	if ((iCount > SCULPT_CLONES_MOST + 1) || (iRows > SCULPT_CLONES_MOST + 1) || (iLayers > SCULPT_CLONES_MOST + 1))
	{
		return SCULPT_CLONES_MOST + 1;
	}
	iAll = (int64)iCount * iRows * iLayers - 1;
	return (iAll > SCULPT_CLONES_MOST) ? SCULPT_CLONES_MOST + 1 : (int32)iAll;
}


//////////////////////////////////////////////////////////////////////////
//
// What the iClone-th set, from 1, is from the objects: 0 would be them.
// They go along the row, then the rows, then the layers.
//
//////////////////////////////////////////////////////////////////////////
void SSculptArrayOptions::Describe(int32 iClone, SSculptRepeat* psDest)
{
	int32	iAlong;
	int32	iRow;
	int32	iLayer;

	iAlong = iClone % iCount;
	iRow = (iClone / iCount) % iRows;
	iLayer = iClone / iCount / iRows;
	psDest->bReorient = sStep.bReorient;
	psDest->sMove = sStep.sMove * (float32)iAlong + sRowOffset * (float32)iRow + sLayerOffset * (float32)iLayer;
	psDest->sTurn = sStep.sTurn * (float32)iAlong;
	SculptScaleTimes(&sStep.sScale, iAlong, &psDest->sScale);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptToolDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle)
{
	PreInit();
	OTMallocHeld<CDialog>(mpDialog, pOwner, psLook, szTitle);
	PostInit();
}


void CSculptToolDialog::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so one that
// approves takes itself off the dialog, if that's still here.
//
//////////////////////////////////////////////////////////////////////////
void CSculptToolDialog::Free(void)
{
	if (mpDialog.IsNotNull())
	{
		mpDialog->ClearApprover();
	}
}


bool CSculptToolDialog::Show(void) { return mpDialog->Show(); }
Ptr<CDialog> CSculptToolDialog::GetDialog(void) const { return mpDialog; }


Ptr<CNumberField> CSculptToolDialog::CreateNumber(const char* szName, float32 fValue)
{
	return OTMalloc<CNumberField>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme, szName, fValue);
}


//How many there are of something, from 1.
Ptr<CNumberField> CSculptToolDialog::AddCount(const char* szLabel, int32 iValue)
{
	Ptr<CNumberField>	pNumber;

	pNumber = CreateNumber("", (float32)iValue);
	pNumber->SetWhole(true);
	pNumber->SetMinimum(1.0);
	mpDialog->AddEditor(szLabel, pNumber);
	return pNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// A row of three numbers, along x, y and z, each as wide as the others.
//
//////////////////////////////////////////////////////////////////////////
void CSculptToolDialog::AddNumbers(const char* szLabel, CArray<CNumberField>* papNumbers, SFloat32Vec3* psValue)
{
	Ptr<CGridContainer>	pRow;
	Ptr<CNumberField>	pNumber;
	int32				i;

	pRow = OTMalloc<CGridContainer>(mpDialog->GetWindow());
	pRow->SetAlignment(CSH_Stretch, CSV_Center);
	for (i = 0; i < 3; i++)
	{
		if (i != 0)
		{
			pRow->AddGap(i * 2 - 1, 0, mpDialog->GetLook()->pcTheme->GetMetric(TM_DialogRowGap), 1);
		}
		pNumber = CreateNumber(gaszSculptAxes[i], (&psValue->x)[i]);
		papNumbers->Add(pNumber);
		pRow->AddComponent(pNumber, i * 2, 0, 1, 1, 1, 0);
	}
	mpDialog->AddEditor(szLabel, pRow);
}


void CSculptToolDialog::GetNumbers(CArray<CNumberField>* papNumbers, SFloat32Vec3* psDest)
{
	psDest->Init((float32)papNumbers->Get(0)->GetValue(), (float32)papNumbers->Get(1)->GetValue(), (float32)papNumbers->Get(2)->GetValue());
}


//Whether they're to be copies or instances: NULL if they can only be copies.
Ptr<CComboBox> CSculptToolDialog::AddKind(bool bCanInstance, bool bInstance)
{
	return bCanInstance ? mpDialog->AddComboBox("Object:", gaszSculptCloneKinds, 2, bInstance ? 1 : 0) : Ptr<CComboBox>();
}


void CSculptToolDialog::GetKind(Ptr<CComboBox> pKind, bool* pbInstance)
{
	if (pKind.IsNotNull())
	{
		*pbInstance = (pKind->GetSelected() == 1);
	}
}


//A name with nothing typed leaves the one there was, and so does no field.
void CSculptToolDialog::GetName(Ptr<CTextField> pName, CChars* pszDest)
{
	if (pName.IsNotNull() && (pName->GetText()[0] != '\0'))
	{
		pszDest->Set(pName->GetText());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Max's Mirror: the axes, how far further along them, and what's mirrored.
//
//////////////////////////////////////////////////////////////////////////
void CSculptMirrorDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptMirrorOptions* psOptions)
{
	PreInit();
	CSculptToolDialog::Init(pOwner, psLook, "Mirror");
	mpAxes = mpDialog->AddComboBox("Mirror Axis:", gaszSculptMirrorAxes, SCULPT_NUM_MIRROR_AXES, SculptIndexOf(gaiSculptMirrorAxes, SCULPT_NUM_MIRROR_AXES, psOptions->iAxes));
	mpOffset = CreateNumber("", psOptions->fOffset);
	mpDialog->AddEditor("Offset:", mpOffset);
	mpClone = mpDialog->AddComboBox("Clone Selection:", gaszSculptMirrorClones, psOptions->bCanInstance ? 3 : 2, psOptions->eClone);
	PostInit();
}


void CSculptMirrorDialog::Class(void)
{
	CSculptToolDialog::Class();
	M_Pointer(mpAxes);
	M_Pointer(mpOffset);
	M_Pointer(mpClone);
}


void CSculptMirrorDialog::Free(void) { CSculptToolDialog::Free(); }


void CSculptMirrorDialog::Get(SSculptMirrorOptions* psOptions)
{
	psOptions->iAxes = gaiSculptMirrorAxes[mpAxes->GetSelected()];
	psOptions->fOffset = (float32)mpOffset->GetValue();
	psOptions->eClone = (ESculptMirrorClone)mpClone->GetSelected();
}


Ptr<CComboBox> CSculptMirrorDialog::GetAxesBox(void) const { return mpAxes; }
Ptr<CNumberField> CSculptMirrorDialog::GetOffsetField(void) const { return mpOffset; }
Ptr<CComboBox> CSculptMirrorDialog::GetCloneBox(void) const { return mpClone; }


//////////////////////////////////////////////////////////////////////////
//
// Max's Array, with its steps' Incremental side alone.
//
//////////////////////////////////////////////////////////////////////////
void CSculptArrayDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptArrayOptions* psOptions)
{
	SFloat32Vec3	sDegrees;
	SFloat32Vec3	sPercent;

	PreInit();
	CSculptToolDialog::Init(pOwner, psLook, "Array");
	mpDialog->SetApprover(this, &CSculptArrayDialog::Approve);
	mapMove.Init();
	mapTurn.Init();
	mapScale.Init();
	mapRowOffset.Init();
	mapLayerOffset.Init();
	sDegrees = psOptions->sStep.sTurn * (180.0f / N_PI);
	sPercent = psOptions->sStep.sScale * 100.0f;
	mpDialog->AddDivider("Each from the last");
	AddNumbers("Move:", &mapMove, &psOptions->sStep.sMove);
	AddNumbers("Rotate:", &mapTurn, &sDegrees);
	AddNumbers("Scale %:", &mapScale, &sPercent);
	mpReorient = mpDialog->AddCheckBox("Re-Orient", psOptions->sStep.bReorient);
	mpDialog->AddDivider("How many");
	mpCount = AddCount("1D Count:", psOptions->iCount);
	mpRows = AddCount("2D Count:", psOptions->iRows);
	AddNumbers("Row Offset:", &mapRowOffset, &psOptions->sRowOffset);
	mpLayers = AddCount("3D Count:", psOptions->iLayers);
	AddNumbers("Layer Offset:", &mapLayerOffset, &psOptions->sLayerOffset);
	mpKind = AddKind(psOptions->bCanInstance, psOptions->bInstance);
	PostInit();
}


void CSculptArrayDialog::Class(void)
{
	CSculptToolDialog::Class();
	M_Embedded(mapMove);
	M_Embedded(mapTurn);
	M_Embedded(mapScale);
	M_Pointer(mpReorient);
	M_Pointer(mpCount);
	M_Pointer(mpRows);
	M_Embedded(mapRowOffset);
	M_Pointer(mpLayers);
	M_Embedded(mapLayerOffset);
	M_Pointer(mpKind);
}


void CSculptArrayDialog::Free(void) { CSculptToolDialog::Free(); }


//OK closes it only with as many as there can be.
bool CSculptArrayDialog::Approve(void)
{
	SSculptArrayOptions	sOptions;
	int32				iClones;

	sOptions.Init();
	Get(&sOptions);
	iClones = sOptions.NumClones();
	return (iClones >= 1) && (iClones <= SCULPT_CLONES_MOST);
}


void CSculptArrayDialog::Get(SSculptArrayOptions* psOptions)
{
	GetNumbers(&mapMove, &psOptions->sStep.sMove);
	GetNumbers(&mapTurn, &psOptions->sStep.sTurn);
	psOptions->sStep.sTurn *= N_PI / 180.0f;
	GetNumbers(&mapScale, &psOptions->sStep.sScale);
	psOptions->sStep.sScale *= 0.01f;
	psOptions->sStep.bReorient = mpReorient->IsTicked();
	psOptions->iCount = (int32)mpCount->GetValue();
	psOptions->iRows = (int32)mpRows->GetValue();
	GetNumbers(&mapRowOffset, &psOptions->sRowOffset);
	psOptions->iLayers = (int32)mpLayers->GetValue();
	GetNumbers(&mapLayerOffset, &psOptions->sLayerOffset);
	GetKind(mpKind, &psOptions->bInstance);
}


CArray<CNumberField>* CSculptArrayDialog::GetMoveFields(void) { return &mapMove; }
CArray<CNumberField>* CSculptArrayDialog::GetTurnFields(void) { return &mapTurn; }
CArray<CNumberField>* CSculptArrayDialog::GetScaleFields(void) { return &mapScale; }
Ptr<CCheckBox> CSculptArrayDialog::GetReorientBox(void) const { return mpReorient; }
Ptr<CNumberField> CSculptArrayDialog::GetCountField(void) const { return mpCount; }
Ptr<CNumberField> CSculptArrayDialog::GetRowsField(void) const { return mpRows; }
CArray<CNumberField>* CSculptArrayDialog::GetRowOffsetFields(void) { return &mapRowOffset; }
Ptr<CNumberField> CSculptArrayDialog::GetLayersField(void) const { return mpLayers; }
CArray<CNumberField>* CSculptArrayDialog::GetLayerOffsetFields(void) { return &mapLayerOffset; }
Ptr<CComboBox> CSculptArrayDialog::GetKindBox(void) const { return mpKind; }


//////////////////////////////////////////////////////////////////////////
//
// Max's Align Selection, for the position.
//
//////////////////////////////////////////////////////////////////////////
void CSculptAlignDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptAlignOptions* psOptions)
{
	static const char*	aszAxes[] = { "X Position", "Y Position", "Z Position" };
	int32				i;

	PreInit();
	CSculptToolDialog::Init(pOwner, psLook, "Align");
	mapAxes.Init();
	mpDialog->AddDivider("Along the world's axes");
	for (i = 0; i < 3; i++)
	{
		mapAxes.Add(mpDialog->AddCheckBox(aszAxes[i], psOptions->abAxes[i]));
	}
	mpDialog->AddDivider("By their");
	mpCurrent = mpDialog->AddComboBox("Current Object:", gaszSculptAlignPoints, 4, psOptions->eCurrent);
	mpTarget = mpDialog->AddComboBox("Target Object:", gaszSculptAlignPoints, 4, psOptions->eTarget);
	mpAsOne = NULL;
	if (psOptions->bCanBeOne)
	{
		mpAsOne = mpDialog->AddCheckBox("Move as One", psOptions->bAsOne);
	}
	PostInit();
}


void CSculptAlignDialog::Class(void)
{
	CSculptToolDialog::Class();
	M_Embedded(mapAxes);
	M_Pointer(mpCurrent);
	M_Pointer(mpTarget);
	M_Pointer(mpAsOne);
}


void CSculptAlignDialog::Free(void) { CSculptToolDialog::Free(); }


void CSculptAlignDialog::Get(SSculptAlignOptions* psOptions)
{
	int32	i;

	for (i = 0; i < 3; i++)
	{
		psOptions->abAxes[i] = mapAxes.Get(i)->IsTicked();
	}
	psOptions->eCurrent = (ESculptAlignPoint)mpCurrent->GetSelected();
	psOptions->eTarget = (ESculptAlignPoint)mpTarget->GetSelected();
	psOptions->bAsOne = mpAsOne.IsNotNull() && mpAsOne->IsTicked();
}


Ptr<CCheckBox> CSculptAlignDialog::GetAxisBox(int32 iAxis) { return mapAxes.Get(iAxis); }
Ptr<CComboBox> CSculptAlignDialog::GetCurrentBox(void) const { return mpCurrent; }
Ptr<CComboBox> CSculptAlignDialog::GetTargetBox(void) const { return mpTarget; }
Ptr<CCheckBox> CSculptAlignDialog::GetAsOneBox(void) const { return mpAsOne; }


//////////////////////////////////////////////////////////////////////////
//
// Shown once the file is chosen, as whether it can have normals is by the
// file's kind.
//
//////////////////////////////////////////////////////////////////////////
void CSculptExportDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle, SSculptExportOptions* psOptions)
{
	int32	iNumImages;

	PreInit();
	CSculptToolDialog::Init(pOwner, psLook, szTitle);
	iNumImages = SCULPT_NUM_EXPORT_IMAGES - (psOptions->bCanHaveNormals ? 0 : 1);
	mpImages = mpDialog->AddComboBox("Images:", gaszSculptExportImages, iNumImages, SculptIndexOf(gaiSculptExportImages, iNumImages, psOptions->eShow));
	PostInit();
}


void CSculptExportDialog::Class(void)
{
	CSculptToolDialog::Class();
	M_Pointer(mpImages);
}


void CSculptExportDialog::Free(void) { CSculptToolDialog::Free(); }
void CSculptExportDialog::Get(SSculptExportOptions* psOptions) { psOptions->eShow = (ESculptShow)gaiSculptExportImages[mpImages->GetSelected()]; }
Ptr<CComboBox> CSculptExportDialog::GetImagesBox(void) const { return mpImages; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptMapsDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptMapsOptions* psOptions)
{
	int32	iSelected;
	int32	i;

	PreInit();
	CSculptToolDialog::Init(pOwner, psLook, "Export Maps");
	mapMaps.Init();
	for (iSelected = 0; (iSelected < SCULPT_NUM_MAPS_SIZES - 1) && ((SCULPT_SMALLEST_MAPS << iSelected) < psOptions->iSize); iSelected++) {}
	mpSize = mpDialog->AddComboBox("Size:", gaszSculptMapsSizes, SCULPT_NUM_MAPS_SIZES, iSelected);
	for (i = 0; i < SMP_NumMaps; i++)
	{
		mapMaps.Add(mpDialog->AddCheckBox(CSculptMapsExport::GetMapName((ESculptMap)i), psOptions->abMaps[i]));
	}
	PostInit();
}


void CSculptMapsDialog::Class(void)
{
	CSculptToolDialog::Class();
	M_Pointer(mpSize);
	M_Embedded(mapMaps);
}


void CSculptMapsDialog::Free(void) { CSculptToolDialog::Free(); }


void CSculptMapsDialog::Get(SSculptMapsOptions* psOptions)
{
	int32	i;

	psOptions->iSize = SCULPT_SMALLEST_MAPS << mpSize->GetSelected();
	for (i = 0; i < SMP_NumMaps; i++)
	{
		psOptions->abMaps[i] = mapMaps.Get(i)->IsTicked();
	}
}


Ptr<CComboBox> CSculptMapsDialog::GetSizeBox(void) const { return mpSize; }
Ptr<CCheckBox> CSculptMapsDialog::GetMapBox(ESculptMap eMap) { return mapMaps.Get(eMap); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPropertiesDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, Ptr<CSculptProperties> pProperties, bool bOne)
{
	PreInit();
	CSculptToolDialog::Init(pOwner, psLook, "Object Properties");
	if (bOne)
	{
		mpName = mpDialog->AddTextField("Name:", pProperties->mszName.Text());
	}
	mpColour = OTMalloc<CColourField>(mpDialog->GetWindow(), psLook->pcTheme, "", 0.0f, 0.0f, 0.0f);
	CSculptNameRow::ShowColour(mpColour, pProperties->muiColour);
	mpDialog->AddEditor("Object Colour:", mpColour);
	mpDialog->AddDivider("Interactivity");
	mpHidden = mpDialog->AddCheckBox("Hide", pProperties->mbHidden);
	mpFrozen = mpDialog->AddCheckBox("Freeze", pProperties->mbFrozen);
	mpDialog->AddDivider("Rendering");
	mpReceiveShadows = mpDialog->AddCheckBox("Receive Shadows", pProperties->mbReceiveShadows);
	mpCastShadows = mpDialog->AddCheckBox("Cast Shadows", pProperties->mbCastShadows);
	if (!bOne)
	{
		mpDialog->GetForm()->AddText("What's changed is changed for all that are selected.", true);
	}
	PostInit();
}


void CSculptPropertiesDialog::Class(void)
{
	CSculptToolDialog::Class();
	M_Pointer(mpName);
	M_Pointer(mpColour);
	M_Pointer(mpHidden);
	M_Pointer(mpFrozen);
	M_Pointer(mpCastShadows);
	M_Pointer(mpReceiveShadows);
}


void CSculptPropertiesDialog::Free(void) { CSculptToolDialog::Free(); }


void CSculptPropertiesDialog::Get(Ptr<CSculptProperties> pProperties)
{
	GetName(mpName, &pProperties->mszName);
	pProperties->muiColour = CSculptNameRow::ColourOf(mpColour);
	pProperties->mbHidden = mpHidden->IsTicked();
	pProperties->mbFrozen = mpFrozen->IsTicked();
	pProperties->mbCastShadows = mpCastShadows->IsTicked();
	pProperties->mbReceiveShadows = mpReceiveShadows->IsTicked();
}


Ptr<CTextField> CSculptPropertiesDialog::GetNameField(void) const { return mpName; }
Ptr<CColourField> CSculptPropertiesDialog::GetColourField(void) const { return mpColour; }
Ptr<CCheckBox> CSculptPropertiesDialog::GetHiddenBox(void) const { return mpHidden; }
Ptr<CCheckBox> CSculptPropertiesDialog::GetFrozenBox(void) const { return mpFrozen; }
Ptr<CCheckBox> CSculptPropertiesDialog::GetCastShadowsBox(void) const { return mpCastShadows; }
Ptr<CCheckBox> CSculptPropertiesDialog::GetReceiveShadowsBox(void) const { return mpReceiveShadows; }

