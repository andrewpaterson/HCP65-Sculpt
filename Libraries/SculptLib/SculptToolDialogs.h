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
#ifndef __SCULPT_TOOL_DIALOGS_H__
#define __SCULPT_TOOL_DIALOGS_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/ColourField.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/NumberField.h"
#include "SculptHistory.h"
#include "SculptMaps.h"
#include "SculptShow.h"
#include "SculptTransform.h"


//What Mirror does with the objects: mirrors them, or copies or instances of them.
enum ESculptMirrorClone
{
	SMC_None,
	SMC_Copy,
	SMC_Instance,
};


//What Mirror is asked for.
struct SSculptMirrorOptions
{
	int32				iAxes;  //As CSculptTransform::Mirror has them: 1 for x, 2 for y and 4 for z.
	float32				fOffset;
	ESculptMirrorClone	eClone;
	bool				bCanInstance;

	void	Init(void);
};


//What Array is asked for: iCount in a row, each sStep from the last; iRows of those, each sRowOffset from the last; and iLayers of
//those.  All of them have the objects themselves for the first.
struct SSculptArrayOptions
{
	SSculptRepeat	sStep;
	int32			iCount;
	int32			iRows;
	SFloat32Vec3	sRowOffset;
	int32			iLayers;
	SFloat32Vec3	sLayerOffset;
	bool			bInstance;
	bool			bCanInstance;

	void	Init(void);
	int32	NumClones(void);
	void	Describe(int32 iClone, SSculptRepeat* psDest);
};


//What Align is asked for.
struct SSculptAlignOptions
{
	bool				abAxes[3];
	ESculptAlignPoint	eCurrent;
	ESculptAlignPoint	eTarget;
	bool				bAsOne;  //They keep their places to each other.
	bool				bCanBeOne;  //There are several, so it's asked.

	void	Init(void);
};


//What Export is asked for beside the file: which images the objects are written with, one of three of what the Settings tab's Show has.
struct SSculptExportOptions
{
	ESculptShow			eShow;  //SSH_Baked, SSH_Colour or SSH_LitBumps.
	bool				bCanHaveNormals;  //False for an OBJ, which has no place for them.

	void	Init(ESculptShow eSuggested, bool bNormals);
};


//What the dialogs of 3ds Max's tools have, and Export's: rows of numbers over OK and Cancel.  Each shows the options it's given, and changes them only
//when it's asked (Get).
//Design page: Docs/sculpt/design.md
class CSculptToolDialog : public CObject
{
DESTRUCTABLE(CSculptToolDialog);
protected:
	Ptr<CDialog>				mpDialog;

public:
	void						Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle);
	void						Class(void) override;
	void						Free(void) override;

	bool						Show(void);
	Ptr<CDialog>				GetDialog(void) const;

protected:
	Ptr<CNumberField>			CreateNumber(const char* szName, float32 fValue);
	Ptr<CNumberField>			AddCount(const char* szLabel, int32 iValue);
	void						AddNumbers(const char* szLabel, CArray<CNumberField>* papNumbers, SFloat32Vec3* psValue);
	static void					GetNumbers(CArray<CNumberField>* papNumbers, SFloat32Vec3* psDest);
	Ptr<CComboBox>				AddKind(bool bCanInstance, bool bInstance);
	static void					GetKind(Ptr<CComboBox> pKind, bool* pbInstance);
	static void					GetName(Ptr<CTextField> pName, CChars* pszDest);
};


//Which button answered a question.
enum ESculptAsked
{
	SAK_OK,
	SAK_Other,
	SAK_Cancel,
};


//szText in a dialog over pWindow, with szOK, szOther if it isn't NULL, and Cancel for its buttons.
ESculptAsked AskSculptQuestion(Ptr<CWindow> pWindow, SDialogLook* psLook, const char* szTitle, const char* szText, const char* szOK, const char* szOther);


//pDialog, whose own Get takes options like pOptions, is shown.  Whether OK was clicked, which gives pOptions what it says.
template<class DIALOG, class OPTIONS>
bool AskSculptDialog(Ptr<DIALOG> pDialog, OPTIONS pOptions)
{
	if (!pDialog->Show())
	{
		return false;
	}
	pDialog->Get(pOptions);
	return true;
}


class CSculptMirrorDialog : public CSculptToolDialog
{
CONSTRUCTABLE(CSculptMirrorDialog);
DESTRUCTABLE(CSculptMirrorDialog);
protected:
	Ptr<CComboBox>		mpAxes;
	Ptr<CNumberField>	mpOffset;
	Ptr<CComboBox>		mpClone;

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptMirrorOptions* psOptions);
	void				Class(void) override;
	void				Free(void) override;

	void				Get(SSculptMirrorOptions* psOptions);
	Ptr<CComboBox>		GetAxesBox(void) const;
	Ptr<CNumberField>	GetOffsetField(void) const;
	Ptr<CComboBox>		GetCloneBox(void) const;
};


class CSculptArrayDialog : public CSculptToolDialog
{
CONSTRUCTABLE(CSculptArrayDialog);
DESTRUCTABLE(CSculptArrayDialog);
protected:
	CArray<CNumberField>	mapMove;
	CArray<CNumberField>	mapTurn;  //In degrees.
	CArray<CNumberField>	mapScale;  //In percent.
	Ptr<CCheckBox>			mpReorient;
	Ptr<CNumberField>		mpCount;
	Ptr<CNumberField>		mpRows;
	CArray<CNumberField>	mapRowOffset;
	Ptr<CNumberField>		mpLayers;
	CArray<CNumberField>	mapLayerOffset;
	Ptr<CComboBox>			mpKind;  //NULL if they can only be copies.

public:
	void					Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptArrayOptions* psOptions);
	void					Class(void) override;
	void					Free(void) override;

	void					Get(SSculptArrayOptions* psOptions);
	bool					Approve(void);
	CArray<CNumberField>*	GetMoveFields(void);
	CArray<CNumberField>*	GetTurnFields(void);
	CArray<CNumberField>*	GetScaleFields(void);
	Ptr<CCheckBox>			GetReorientBox(void) const;
	Ptr<CNumberField>		GetCountField(void) const;
	Ptr<CNumberField>		GetRowsField(void) const;
	CArray<CNumberField>*	GetRowOffsetFields(void);
	Ptr<CNumberField>		GetLayersField(void) const;
	CArray<CNumberField>*	GetLayerOffsetFields(void);
	Ptr<CComboBox>			GetKindBox(void) const;
};


class CSculptAlignDialog : public CSculptToolDialog
{
CONSTRUCTABLE(CSculptAlignDialog);
DESTRUCTABLE(CSculptAlignDialog);
protected:
	CArray<CCheckBox>	mapAxes;
	Ptr<CComboBox>		mpCurrent;
	Ptr<CComboBox>		mpTarget;
	Ptr<CCheckBox>		mpAsOne;  //NULL for one object.

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptAlignOptions* psOptions);
	void				Class(void) override;
	void				Free(void) override;

	void				Get(SSculptAlignOptions* psOptions);
	Ptr<CCheckBox>		GetAxisBox(int32 iAxis);
	Ptr<CComboBox>		GetCurrentBox(void) const;
	Ptr<CComboBox>		GetTargetBox(void) const;
	Ptr<CCheckBox>		GetAsOneBox(void) const;
};


class CSculptExportDialog : public CSculptToolDialog
{
CONSTRUCTABLE(CSculptExportDialog);
DESTRUCTABLE(CSculptExportDialog);
protected:
	Ptr<CComboBox>		mpImages;

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle, SSculptExportOptions* psOptions);
	void				Class(void) override;
	void				Free(void) override;

	void				Get(SSculptExportOptions* psOptions);
	Ptr<CComboBox>		GetImagesBox(void) const;
};


//Which of a material's maps are to be written, and their size.
class CSculptMapsDialog : public CSculptToolDialog
{
CONSTRUCTABLE(CSculptMapsDialog);
DESTRUCTABLE(CSculptMapsDialog);
protected:
	Ptr<CComboBox>		mpSize;
	CArray<CCheckBox>	mapMaps;  //By ESculptMap.

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, SSculptMapsOptions* psOptions);
	void				Class(void) override;
	void				Free(void) override;

	void				Get(SSculptMapsOptions* psOptions);
	Ptr<CComboBox>		GetSizeBox(void) const;
	Ptr<CCheckBox>		GetMapBox(ESculptMap eMap);
};


//Max's Object Properties, for one object or, without the name, several.
class CSculptPropertiesDialog : public CSculptToolDialog
{
CONSTRUCTABLE(CSculptPropertiesDialog);
DESTRUCTABLE(CSculptPropertiesDialog);
protected:
	Ptr<CTextField>		mpName;  //NULL for several.
	Ptr<CColourField>	mpColour;
	Ptr<CCheckBox>		mpHidden;
	Ptr<CCheckBox>		mpFrozen;
	Ptr<CCheckBox>		mpCastShadows;
	Ptr<CCheckBox>		mpReceiveShadows;

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, Ptr<CSculptProperties> pProperties, bool bOne);
	void				Class(void) override;
	void				Free(void) override;

	void				Get(Ptr<CSculptProperties> pProperties);
	Ptr<CTextField>		GetNameField(void) const;
	Ptr<CColourField>	GetColourField(void) const;
	Ptr<CCheckBox>		GetHiddenBox(void) const;
	Ptr<CCheckBox>		GetFrozenBox(void) const;
	Ptr<CCheckBox>		GetCastShadowsBox(void) const;
	Ptr<CCheckBox>		GetReceiveShadowsBox(void) const;
};


#endif // __SCULPT_TOOL_DIALOGS_H__

