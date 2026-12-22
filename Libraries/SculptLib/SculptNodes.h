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
#include "SculptField.h"
#include "SculptGraph.h"
#include "SculptRamp.h"
#include "SculptValue.h"


#define SCULPT_NODES_COLUMN_GAP		60	//Between a column of nodes and the next, when they're arranged.
#define SCULPT_NODES_ROW_GAP		20	//Between a node and the one under it.
#define SCULPT_NODES_COPY_OFFSET	30	//Right and down from a node to its copy.
#define SCULPT_NODES_UNDO_PAUSE		500	//Milliseconds: settings changed closer together than this are undone as one, so a drag is one step.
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
//Under a box's output are its texture's settings, a row for each field its Class() names that a node can show
//(CSculptField): a number field for a number, three for a vector, a tick for a bool, a combo box for an enum.  A ramp's
//keys, which are an array and no field of that kind, are a colour ramp bar (CSculptRamp).  A setting changed is put in the
//texture and the change event called.
//
//An input shows its own value while nothing is linked to it (CSculptValue): a colour, or a number for a factor.  A value
//changed is the material's too.
//
//Nodes are added from an Add menu (MakeAddMenu), a menu of the kinds of node with the classes of each under it, as
//Blender's is: the editor's own, which Shift+A (or the right button) opens under the pointer, and any other made, for
//a menu bar say.  A node added is a new texture linked to nothing, where the pointer was or in the middle of the editor.
//X or Delete removes the selected nodes (never the output), each input they fed having its own value again; Shift+D
//copies them, a little to the right and down, the copies sharing the originals' inputs.
//
//Every change is kept for undoing (Control+Z, and Control+Shift+Z to redo): the graph as it was after each, a copy
//(CSculptGraph::Copy), the first being the graph as it was given.  Undo shows a copy of the one before, so GetGraph is
//then another graph.  A setting dragged changes many times a second: changes of settings closer together than
//SCULPT_NODES_UNDO_PAUSE are one step, timed from when the last was handled (SettingHandled, after the change event
//for a setting of the graph's), not from when it was kept, as the time the program took to show it isn't the user's:
//without a queue's thread a change is meshed and baked before the next comes, up to seconds.  A change after an undo
//forgets what was undone.
//
//What else a program undoes with the graph it keeps beside the history: the kept event is called when a step is kept
//(GetHistoryIndex is which, and any after it are forgotten), the shown event when one is shown by an undo or a redo,
//before the change event.  A change of the program's own is kept as a step by KeepChange, as a setting's if it's one
//of a setting of the program's, so that one dragged is a step (the program calls SettingHandled once it has shown
//it); ChangeGraph gives the editor another graph as a change to undo, where SetGraph starts the history again.
//
//The Output node has the material's Displacement, as Blender's material has "Displacement and Bump" (SculptPlan.txt M4):
//how many times its height the surface is moved (CShapeDisplaced), 0 for its bump alone.  It's a field of the output
//node (CSculptNode), so a graph has it and each step of the history has it with the graph; its box's number field sets
//it as a setting.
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
	CArray<CSculptField>			mapFields;  //The settings the boxes show.
	CArray<CSculptValue>			mapValues;  //The inputs' own values.
	CArray<CSculptRamp>				mapRamps;  //The ramps' keys.
	CArray<CSculptGraph>			mapHistory;  //The graph after each change, the first as it was given.
	Ptr<CNumberField>				mpDisplacement;  //The Output node's Displacement's field, in its box.
	size							muiHistory;  //Which of them the graph now is.
	int64							miSettingTime;  //When a setting last changed, 0 if the last change wasn't one.
	Ptr<CInputAction>				mpUndoAction;  //The editor's undo and redo commands.
	Ptr<CInputAction>				mpRedoAction;
	CArraySculptAddItem				masAddItems;  //Of every Add menu made.
	Ptr<CMenuContainer>				mpAddMenu;  //The editor's context menu.
	SInt32Vec2						msAddPosition;  //Where the next node added goes, in the editor's space.
	bool							mbAddAtPointer;  //It's where Shift+A was pressed; otherwise the middle of the editor.
	CComponentEvent<CSculptNodes>	mcChanged;
	CComponentEvent<CSculptNodes>	mcKept;
	CComponentEvent<CSculptNodes>	mcShown;

public:
	void							Init(Ptr<CNodeEditor> pEditor);
	void							Class(void) override;
	void							Free(void) override;

	void							SetGraph(Ptr<CSculptGraph> pGraph);
	float32							GetDisplacement(void);  //The Output node's.
	void							SetDisplacement(float32 fDisplacement);  //A change of the graph's to undo, as a setting's.
	Ptr<CNumberField>				GetDisplacementField(void) const;
	void							ChangeGraph(Ptr<CSculptGraph> pGraph);
	Ptr<CSculptGraph>				GetGraph(void) const;
	Ptr<CNodeEditor>				GetEditor(void) const;
	CComponentEvent<CSculptNodes>*	GetChangeEvent(void);
	CComponentEvent<CSculptNodes>*	GetKeptEvent(void);
	CComponentEvent<CSculptNodes>*	GetShownEvent(void);

	Ptr<CNodeBox>					FindBox(CSculptNode* pcNode);
	static CSculptNode*				GetNode(CNodeBox* pcBox);
	void							Arrange(void);
	void							Rebuild(void);

	Ptr<CMenuContainer>				MakeAddMenu(void);
	void							AddMenuItemClicked(CMenuItem* pcItem);
	Ptr<CSculptNode>				AddNodeOf(size uiShow);
	void							FieldChanged(void);
	void							DisplacementChanged(CNumberField* pcField);
	void							KeepChange(bool bSetting = false);
	void							SettingHandled(void);
	size							GetHistoryIndex(void) const;
	bool							Undo(void);
	bool							Redo(void);
	bool							CanUndo(void);
	bool							CanRedo(void);
	void							UndoCommand(void);
	void							RedoCommand(void);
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
	void							MakeSettings(Ptr<CNodeBox> pBox, Ptr<CSolidTexture> pTexture);
	Ptr<CSculptField>				AddField(Ptr<CSolidTexture> pTexture, CUnmanagedField* pcField, size uiElement);
	void							Keep(bool bSetting);
	void							ShowHistory(void);
	void							MakeLinks(void);
};


#endif // __SCULPT_NODES_H__

