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
#ifndef __SCULPT_MATERIAL_FORM_H__
#define __SCULPT_MATERIAL_FORM_H__
#include "BaseLib/ArrayChars.h"
#include "StandardLib/Array.h"
#include "WindowLib/Form.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/NumberField.h"
#include "WindowLib/ScrollPane.h"
#include "SculptNodeRows.h"
#include "SculptSlotList.h"


#define SCULPT_MATERIAL_INDENT	10	//Right from a section's title to what's in it.


class CSculptNodes;
class CSculptMaterial;


//A section of the Material tab: an input of a node that another node feeds, or the output's own settings.  Its title is a row of
//the form its node's rows are in, and what's in it is a form of its own, a little to the right, filled when it's first opened.
class CSculptMaterialSection : public CObject
{
CONSTRUCTABLE(CSculptMaterialSection);
DESTRUCTABLE(CSculptMaterialSection);
public:
	Ptr<CForm>			mpForm;  //Its title is in this,
	int32				miRow;  //at this row,
	Ptr<CForm>			mpInside;  //and its rows are in this.
	Ptr<CSculptNode>	mpNode;  //Which they're of.
	CChars				mszPath;  //The inputs followed from the output to it, as "0.2.".
	bool				mbFilled;

	void	Init(Ptr<CForm> pForm, int32 iRow, Ptr<CForm> pInside, Ptr<CSculptNode> pNode, const char* szPath);
	void	Class(void) override;
	void	Free(void) override;
};


//The command panel's Material tab: the current object's material as rollouts, as Blender's Material tab shows one.  It's another
//look at the graph the node editor shows (CSculptNodes), and changes it through that, so what's changed here is undone the same.
//
//Under the material's name, and the object's slots while it has several (CSculptSlotList, as the Modify tab has), is the Surface: the
//node linked to the output, its settings in the rows its box has (CSculptNodeRows).  Each of its inputs is its own value,
//or while a node feeds it a section titled with the input and the node, which opens to that node's settings and inputs, and so on.
//Last is the output's own, its Displacement, the image's size and 2-Sided.
//
//A section is kept open while the same material is shown, whatever an undo or the node editor does to the graph; the Surface and
//the output's are open to begin with (CloseAll).  Nodes that feed nothing aren't here, and links are made in the node editor.
//Design page: Docs/sculpt/design.md
class CSculptMaterialForm : public CGridContainer
{
CONSTRUCTABLE(CSculptMaterialForm);
DESTRUCTABLE(CSculptMaterialForm);
protected:
	SDialogLook*					mpsLook;
	Ptr<CSculptNodes>				mpNodes;
	Ptr<CLabel>						mpName;  //The material's.
	Ptr<CSculptSlotList>			mpSlots;  //There while the object has several slots.
	Ptr<CForm>						mpForm;  //What scrolls.
	Ptr<CSculptNodeRows>			mpRows;
	CArray<CSculptMaterialSection>	mapSections;
	CArrayChars						maszOpen;  //The paths of the sections that are open, or will be when what they're in is.
	Ptr<CNumberField>				mpDisplacement;  //The output's settings, NULL with no material.
	Ptr<CNumberField>				mpTexelsPerUnit;
	Ptr<CNumberField>				mpLargestImage;
	Ptr<CCheckBox>					mpTwoSided;

public:
	void							Init(Ptr<CWindow> pWindow, SDialogLook* psLook, CSculptPage* pcPage, Ptr<CSculptNodes> pNodes);
	void							Class(void) override;
	void							Free(void) override;

	void							ShowName(Ptr<CSculptMaterial> pMaterial);
	void							ShowSlots(Ptr<CSculptInstance> pObject, int32 iSlot);
	void							CloseAll(void);

	Ptr<CLabel>						GetNameLabel(void) const;
	Ptr<CSculptSlotList>			GetSlots(void) const;
	Ptr<CSculptNodeRows>			GetRows(void) const;
	size							NumSections(void);
	Ptr<CSculptMaterialSection>		GetSection(size uiIndex);
	Ptr<CSculptMaterialSection>		FindSection(const char* szPath);
	const char*						GetSectionTitle(const char* szPath);  //NULL for none.
	bool							IsSectionOpen(const char* szPath);
	Ptr<CNumberField>				GetDisplacementField(void) const;
	Ptr<CNumberField>				GetTexelsPerUnitField(void) const;
	Ptr<CNumberField>				GetLargestImageField(void) const;
	Ptr<CCheckBox>					GetTwoSidedBox(void) const;

	void							GraphShown(void);
	void							ValuesShown(void);
	void							RowChanged(void);
	void							SectionClicked(CForm* pcForm);
	void							DisplacementChanged(CNumberField* pcField);
	void							ImageSizeChanged(CNumberField* pcField);
	void							TwoSidedTicked(CCheckBox* pcBox);

protected:
	void							RemoveRows(void);
	void							AddInput(Ptr<CForm> pForm, Ptr<CSculptNode> pNode, size uiInput, const char* szPath);
	void							AddSection(Ptr<CForm> pForm, const char* szTitle, Ptr<CSculptNode> pNode, const char* szPath);
	void							FillSection(Ptr<CSculptMaterialSection> pSection);
	void							AddOutput(Ptr<CForm> pForm);
	Ptr<CNumberField>				AddNumber(Ptr<CForm> pForm, const char* szLabel, float64 fValue, float64 fLeast, float64 fMost);
};


#endif // __SCULPT_MATERIAL_FORM_H__

