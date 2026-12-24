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
#ifndef __SCULPT_NODES_H__
#define __SCULPT_NODES_H__
#include "BaseLib/ArrayFloat32.h"
#include "StandardLib/Object.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/NodeEditor.h"
#include "SculptGraph.h"
#include "SculptNodeRows.h"


#define SCULPT_NODES_COLUMN_GAP		60	//Between a column of nodes and the next, when they're arranged.
#define SCULPT_NODES_ROW_GAP		20	//Between a node and the one under it.
#define SCULPT_NODES_COPY_OFFSET	30	//Right and down from a node to its copy.
#define SCULPT_DISPLACEMENT_MAX		50.0f	//The Output node's Displacement field's largest: the materials' heights are a thousandth or so.


//An item of an Add menu, and which class of texture (SolidShow.h's table) it adds.
struct SSculptAddItem
{
	CMenuItem*	pcItem;  //Its menu holds it.
	size		uiShow;
};

typedef CArrayTemplate<SSculptAddItem>	CArraySculptAddItem;


//A material's graph (CSculptGraph) in a node editor (WindowLib's CNodeEditor): a box for each of the graph's nodes and
//a link for each input that's fed by one.  It is the editor's listener: a link made, taken off or not allowed, and a node
//moved, are the graph's.  Its change event is called whenever the material would be baked differently.
//
//Under a box's output are its texture's settings (CSculptNodeRows), and an input shows its own value while nothing is
//linked to it: a colour, or a number for a factor.  A setting or a value changed is put in the texture and the change
//event called.
//
//The Material tab (CSculptMaterialForm) shows the same graph as rows.  It's told when the graph shown is another or is
//linked otherwise (the graph shown event) and when a setting or the image's size is (the values shown event), and what
//it changes is an edit of these nodes' (FieldChanged, SetDisplacement, SetImageSize, SetTwoSided).
//
//Nodes are added from an Add menu (MakeAddMenu), a menu of the kinds of node with the classes of each under it, as
//Blender's is: the editor's own, which Shift+A (or the right button) opens under the pointer, and any other made, for
//a menu bar say.  A node added is a new texture linked to nothing, where the pointer was or in the middle of the editor.
//X or Delete removes the selected nodes (never the output), each input they fed having its own value again; Shift+D
//copies them, a little to the right and down, the copies sharing the originals' inputs.
//
//Every change is an edit for the page's history: the edit event is called after each, with its name
//(GetEditName, which Edit's Undo says) and whether it was a setting's (IsSettingEdit: a field of a node, a ramp's key or
//the Displacement), which the history makes one step of while one is dragged.  The change event is called when the
//material is another, to be baked again: not for nodes moved, or a node added or copied, which feed nothing.  The
//editor keeps no history of its own: ShowGraph gives it a graph as an undo does, telling no one, ChangeGraph another as
//an edit, and SetGraph one to show from the start, framed; NULL for none, with which the editor is empty and adds nothing.
//
//The Output node has the material's Displacement, as Blender's material has "Displacement and Bump":
//how many times its height the surface is moved (CShapeDisplaced), 0 for its bump alone.  It's a field of the output
//node (CSculptNode), so a graph has it and each step of the history has it with the graph; its box's number field sets
//it as a setting.  A note stands under it when it doesn't move the object the material is shown for (ShowNote).
//
//It has too how large the image baked of the material is, its texels to a unit and the most a side, and whether the material is two sided
//("2-Sided"), which are the material's (CSculptMaterial) and no part of the graph: the editor is told them (ShowImageSize,
//ShowTwoSided), and calls the output set event when one is set, for its owner to give the material.
//
//A box's data is its node (the graph holds it).  Nodes that haven't been placed are arranged by SupportLib's
//CGraphLayout in columns by their longest path to the output, the output on the right, as Blender's graphs read.
class CSculptNodes : public CObject, public CNodeEditorListener
{
CONSTRUCTABLE(CSculptNodes);
DESTRUCTABLE(CSculptNodes);
protected:
	Ptr<CNodeEditor>				mpEditor;
	Ptr<CSculptGraph>				mpGraph;
	Ptr<CSculptNodeRows>			mpRows;  //The settings and the inputs' own values the boxes show.
	Ptr<CNumberField>				mpDisplacement;  //The Output node's Displacement's field, in its box.
	Ptr<CNumberField>				mpTexelsPerUnit;  //Under it, the material's image's texels to a unit
	Ptr<CNumberField>				mpLargestImage;  //and most a side.
	Ptr<CCheckBox>					mpTwoSided;  //Whether the material is, under those.
	float32							mfTexelsPerUnit;
	int32							miLargestImage;
	bool							mbTwoSided;
	CChars							mszNote;  //Under the Displacement, empty for none.
	CChars							mszEdit;  //The last edit's name,
	bool							mbSettingEdit;  //and whether it was a setting's.
	CArraySculptAddItem				masAddItems;  //Of every Add menu made.
	Ptr<CMenuContainer>				mpAddMenu;  //The editor's context menu.
	SInt32Vec2						msAddPosition;  //Where the next node added goes, in the editor's space.
	bool							mbAddAtPointer;  //It's where Shift+A was pressed; otherwise the middle of the editor.
	CComponentEvent<CSculptNodes>	mcChanged;
	CComponentEvent<CSculptNodes>	mcEdited;
	CComponentEvent<CSculptNodes>	mcOutputSet;
	CComponentEvent<CSculptNodes>	mcGraphShown;
	CComponentEvent<CSculptNodes>	mcValuesShown;

public:
	void							Init(Ptr<CNodeEditor> pEditor);
	void							Class(void) override;
	void							Free(void) override;

	void							SetGraph(Ptr<CSculptGraph> pGraph);
	float32							GetDisplacement(void);  //The Output node's.
	void							SetDisplacement(float32 fDisplacement);  //A change of the graph's to undo, as a setting's.
	Ptr<CNumberField>				GetDisplacementField(void) const;
	void							ShowNote(const char* szNote);
	const char*						GetNote(void);
	void							ShowImageSize(float32 fTexelsPerUnit, int32 iLargestImage);
	void							SetImageSize(float32 fTexelsPerUnit, int32 iLargestImage);
	float32							GetTexelsPerUnit(void) const;
	int32							GetLargestImage(void) const;
	void							ShowTwoSided(bool bTwoSided);
	void							SetTwoSided(bool bTwoSided);
	bool							IsTwoSided(void) const;
	Ptr<CNumberField>				GetTexelsPerUnitField(void) const;
	Ptr<CNumberField>				GetLargestImageField(void) const;
	Ptr<CCheckBox>					GetTwoSidedBox(void) const;
	void							ChangeGraph(Ptr<CSculptGraph> pGraph, const char* szName);
	void							ShowGraph(Ptr<CSculptGraph> pGraph);
	Ptr<CSculptGraph>				GetGraph(void) const;
	Ptr<CNodeEditor>				GetEditor(void) const;
	CComponentEvent<CSculptNodes>*	GetChangeEvent(void);
	CComponentEvent<CSculptNodes>*	GetEditEvent(void);
	CComponentEvent<CSculptNodes>*	GetOutputSetEvent(void);
	CComponentEvent<CSculptNodes>*	GetGraphShownEvent(void);
	CComponentEvent<CSculptNodes>*	GetValuesShownEvent(void);
	const char*						GetEditName(void);
	bool							IsSettingEdit(void) const;

	Ptr<CNodeBox>					FindBox(CSculptNode* pcNode);
	static CSculptNode*				GetNode(CNodeBox* pcBox);
	void							Arrange(void);
	void							Rebuild(void);

	Ptr<CMenuContainer>				MakeAddMenu(void);
	void							AddMenuItemClicked(CMenuItem* pcItem);
	Ptr<CSculptNode>				AddNodeOf(size uiShow);
	void							FieldChanged(void);
	void							DisplacementChanged(CNumberField* pcField);
	void							ImageSizeChanged(CNumberField* pcField);
	void							TwoSidedTicked(CCheckBox* pcBox);
	size							NumFields(void);
	Ptr<CSculptField>				GetField(size uiIndex);
	Ptr<CSculptValue>				FindValue(CSculptNode* pcNode, size uiInput);
	Ptr<CSculptRamp>				FindRamp(CSolidTexture* pcTexture);

	bool							CanLink(CNodeBox* pcFrom, size uiOutput, CNodeBox* pcTo, size uiInput) override;
	void							Linked(CNodeBox* pcFrom, size uiOutput, CNodeBox* pcTo, size uiInput) override;
	void							Unlinked(CNodeBox* pcFrom, size uiOutput, CNodeBox* pcTo, size uiInput) override;
	void							NodesMoved(void) override;
	void							DeleteSelected(void) override;
	void							DuplicateSelected(void) override;
	void							AddNode(int32 x, int32 y) override;

protected:
	Ptr<CNodeBox>					MakeBox(Ptr<CSculptNode> pNode);
	void							Edited(const char* szName, bool bSetting);
	void							MakeLinks(void);
};


#endif // __SCULPT_NODES_H__

