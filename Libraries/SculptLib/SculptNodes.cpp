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
#include "StandardLib/Class.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/GraphLayout.h"
#include "SolidShow.h"
#include "SculptNodes.h"
#include "SculptScene.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Init(Ptr<CNodeEditor> pEditor)
{
	PreInit();

	mpEditor = pEditor;
	mpRows = OTMalloc<CSculptNodeRows>(mpEditor->GetWindow(), mpEditor->GetTheme());
	mpRows->GetChangeEvent()->Add(this, &CSculptNodes::FieldChanged);
	mszNote.Init();
	mszEdit.Init();
	mbSettingEdit = false;
	masAddItems.Init();
	msAddPosition.Init(0, 0);
	mbAddAtPointer = false;
	mcChanged.Init();
	mcEdited.Init();
	mcOutputSet.Init();
	mcGraphShown.Init();
	mcValuesShown.Init();
	mfTexelsPerUnit = SCULPT_TEXELS_PER_UNIT;
	miLargestImage = SCULPT_LARGEST_IMAGE;
	mbTwoSided = false;
	mpEditor->SetListener(this);
	mpAddMenu = MakeAddMenu();
	mpEditor->SetContextMenu(mpAddMenu);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpEditor);
	M_Pointer(mpGraph);
	M_Pointer(mpRows);
	M_Pointer(mpDisplacement);
	M_Pointer(mpTexelsPerUnit);
	M_Pointer(mpLargestImage);
	M_Pointer(mpTwoSided);
	U_Float32(mfTexelsPerUnit);
	U_Int32(miLargestImage);
	U_Bool(mbTwoSided);
	U_String(mszNote);
	U_String(mszEdit);
	U_Bool(mbSettingEdit);
	U_Unknown(CArraySculptAddItem, masAddItems);
	M_Pointer(mpAddMenu);
	U_2Int32(msAddPosition);
	U_Bool(mbAddAtPointer);
	U_Unknown(CComponentEvent<CSculptNodes>, mcChanged);
	U_Unknown(CComponentEvent<CSculptNodes>, mcEdited);
	U_Unknown(CComponentEvent<CSculptNodes>, mcOutputSet);
	U_Unknown(CComponentEvent<CSculptNodes>, mcGraphShown);
	U_Unknown(CComponentEvent<CSculptNodes>, mcValuesShown);
}


//////////////////////////////////////////////////////////////////////////
//
// The editor may outlive this: it's no longer listened to.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Free(void)
{
	if (mpEditor.IsNotNull())
	{
		mpEditor->SetListener(NULL);
		mpEditor->SetContextMenu(Ptr<CMenuContainer>());
	}
	if (mpRows.IsNotNull())
	{
		mpRows->GetChangeEvent()->Remove(this);
	}
	masAddItems.Kill();
	mcChanged.Kill();
	mcEdited.Kill();
	mcOutputSet.Kill();
	mcGraphShown.Kill();
	mcValuesShown.Kill();
	mszNote.Kill();
	mszEdit.Kill();
}


Ptr<CSculptGraph> CSculptNodes::GetGraph(void) const { return mpGraph; }
Ptr<CNodeEditor> CSculptNodes::GetEditor(void) const { return mpEditor; }
CComponentEvent<CSculptNodes>* CSculptNodes::GetChangeEvent(void) { return &mcChanged; }
CComponentEvent<CSculptNodes>* CSculptNodes::GetEditEvent(void) { return &mcEdited; }
CComponentEvent<CSculptNodes>* CSculptNodes::GetOutputSetEvent(void) { return &mcOutputSet; }
CComponentEvent<CSculptNodes>* CSculptNodes::GetGraphShownEvent(void) { return &mcGraphShown; }
CComponentEvent<CSculptNodes>* CSculptNodes::GetValuesShownEvent(void) { return &mcValuesShown; }
const char* CSculptNodes::GetEditName(void) { return mszEdit.Text(); }
bool CSculptNodes::IsSettingEdit(void) const { return mbSettingEdit; }
Ptr<CNumberField> CSculptNodes::GetDisplacementField(void) const { return mpDisplacement; }
CSculptNode* CSculptNodes::GetNode(CNodeBox* pcBox) { return (CSculptNode*)pcBox->GetData(); }
size CSculptNodes::NumFields(void) { return mpRows->NumFields(); }
Ptr<CSculptField> CSculptNodes::GetField(size uiIndex) { return mpRows->GetField(uiIndex); }
Ptr<CSculptValue> CSculptNodes::FindValue(CSculptNode* pcNode, size uiInput) { return mpRows->FindValue(pcNode, uiInput); }
Ptr<CSculptRamp> CSculptNodes::FindRamp(CSolidTexture* pcTexture) { return mpRows->FindRamp(pcTexture); }


//////////////////////////////////////////////////////////////////////////
//
// The editor shows pGraph: its nodes as boxes, linked as its textures
// are, those not yet placed arranged, and all of them framed.  Not an
// edit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::SetGraph(Ptr<CSculptGraph> pGraph)
{
	mpGraph = pGraph;
	Rebuild();
	mpEditor->FrameAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node's Displacement: 0 with no graph.
//
//////////////////////////////////////////////////////////////////////////
float32 CSculptNodes::GetDisplacement(void)
{
	if (mpGraph.IsNull())
	{
		return 0.0f;
	}
	return mpGraph->GetOutput()->mfDisplacement;
}


//////////////////////////////////////////////////////////////////////////
//
// The Output node's Displacement, as its field sets it: a setting of
// the graph's, so a change to undo as any other, and the material
// changed.  Nothing with no graph.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::SetDisplacement(float32 fDisplacement)
{
	if (mpGraph.IsNull())
	{
		return;
	}
	mpGraph->GetOutput()->mfDisplacement = fDisplacement;
	if (mpDisplacement.IsNotNull())
	{
		mpDisplacement->SetValue(fDisplacement);
	}
	mcValuesShown.Call(this);
	Edited("Displacement", true);
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::DisplacementChanged(CNumberField* pcField)
{
	SetDisplacement((float32)pcField->GetValue());
}


//////////////////////////////////////////////////////////////////////////
//
// Under the Output node's Displacement, lines parted by line feeds; empty
// for none.  Its box is made again only if it's another.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::ShowNote(const char* szNote)
{
	if (mszNote.Equals(szNote))
	{
		return;
	}
	mszNote.Set(szNote);
	Rebuild();
}


const char* CSculptNodes::GetNote(void) { return mszNote.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// What the Output node says of the material's image.  Not an edit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::ShowImageSize(float32 fTexelsPerUnit, int32 iLargestImage)
{
	mfTexelsPerUnit = fTexelsPerUnit;
	miLargestImage = iLargestImage;
	if (mpTexelsPerUnit.IsNotNull())
	{
		mpTexelsPerUnit->SetValue(fTexelsPerUnit);
		mpLargestImage->SetValue(iLargestImage);
	}
	mcValuesShown.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// What the Output node says of the material's image set, as its fields set
// it: the output set event is called, for the material to be given it.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::SetImageSize(float32 fTexelsPerUnit, int32 iLargestImage)
{
	ShowImageSize(fTexelsPerUnit, iLargestImage);
	mcOutputSet.Call(this);
}


void CSculptNodes::ImageSizeChanged(CNumberField* pcField) { SetImageSize((float32)mpTexelsPerUnit->GetValue(), (int32)mpLargestImage->GetValue()); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the Output node says the material is two sided, shown and set as
// the image's size is.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::ShowTwoSided(bool bTwoSided)
{
	mbTwoSided = bTwoSided;
	if (mpTwoSided.IsNotNull())
	{
		mpTwoSided->SetTicked(bTwoSided);
	}
	mcValuesShown.Call(this);
}


void CSculptNodes::SetTwoSided(bool bTwoSided)
{
	ShowTwoSided(bTwoSided);
	mcOutputSet.Call(this);
}


void CSculptNodes::TwoSidedTicked(CCheckBox* pcBox) { SetTwoSided(pcBox->IsTicked()); }
bool CSculptNodes::IsTwoSided(void) const { return mbTwoSided; }
Ptr<CCheckBox> CSculptNodes::GetTwoSidedBox(void) const { return mpTwoSided; }
float32 CSculptNodes::GetTexelsPerUnit(void) const { return mfTexelsPerUnit; }
int32 CSculptNodes::GetLargestImage(void) const { return miLargestImage; }
Ptr<CNumberField> CSculptNodes::GetTexelsPerUnitField(void) const { return mpTexelsPerUnit; }
Ptr<CNumberField> CSculptNodes::GetLargestImageField(void) const { return mpLargestImage; }


//////////////////////////////////////////////////////////////////////////
//
// The editor shows pGraph in place of the graph it had, as an edit named
// szName (SetGraph is none).  The view isn't moved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::ChangeGraph(Ptr<CSculptGraph> pGraph, const char* szName)
{
	mpGraph = pGraph;
	Rebuild();
	Edited(szName, false);
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The editor shows pGraph in place of the graph it had, as an undo
// gives it one: not an edit, and the material isn't said to be changed,
// as whoever gave it bakes it.  The view isn't moved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::ShowGraph(Ptr<CSculptGraph> pGraph)
{
	mpGraph = pGraph;
	Rebuild();
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's boxes and links are made again from the graph, which has
// more or fewer nodes: each where its node is, those not yet placed
// arranged.  The view isn't moved.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Rebuild(void)
{
	size	i;

	mpEditor->RemoveAllNodes();
	mpRows->Forget();
	mpDisplacement = NULL;
	mpTexelsPerUnit = NULL;
	mpLargestImage = NULL;
	mpTwoSided = NULL;
	if (mpGraph.IsNotNull())
	{
		for (i = 0; i < mpGraph->NumNodes(); i++)
		{
			mpEditor->AddNode(MakeBox(mpGraph->GetNode(i)));
		}
		MakeLinks();
		Arrange();
	}
	mcGraphShown.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// A node's box: its title and kind's colour, its output (the output
// node has none), its texture's settings (the output's Displacement,
// its image's size and 2-Sided) and its inputs, each with its own value to show while nothing is linked to
// it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNodeBox> CSculptNodes::MakeBox(Ptr<CSculptNode> pNode)
{
	CArray<CComponent>	apRows;
	Ptr<CNodeBox>		pBox;
	Ptr<CLabel>			pNote;
	CChars				szText;
	ESolidNodeKind		eKind;
	size				i;

	szText.Init();
	if (pNode->IsOutput())
	{
		eKind = SNK_Output;
		szText.Append("Material Output");
	}
	else
	{
		eKind = SolidNodeKind(&pNode->mpTexture);
		SolidNodeTitle(&szText, &pNode->mpTexture);
	}
	pBox = OTMalloc<CNodeBox>(mpEditor->GetWindow(), mpEditor->GetTheme(), szText.Text(), SolidNodeKindColour(eKind));
	pBox->SetData((int64)(size)&pNode);
	pBox->SetNodePosition(pNode->msPosition.x, pNode->msPosition.y);

	if (!pNode->IsOutput())
	{
		pBox->AddOutput("Texture", SOLID_SOCKET_COLOUR);
		apRows.Init();
		mpRows->MakeSettings(pNode->mpTexture, &apRows);
		for (i = 0; i < apRows.NumElements(); i++)
		{
			pBox->AddRow(apRows.Get(i));
		}
		apRows.Kill();
	}
	else
	{
		mpDisplacement = OTMalloc<CNumberField>(mpEditor->GetWindow(), mpEditor->GetTheme(), "Displacement", (float64)pNode->mfDisplacement);
		mpDisplacement->SetRange(0.0, SCULPT_DISPLACEMENT_MAX);
		mpDisplacement->GetChangeEvent()->Add(this, &CSculptNodes::DisplacementChanged);
		pBox->AddRow(mpDisplacement);
		if (!mszNote.Empty())
		{
			pNote = OTMalloc<CLabel>(mpEditor->GetWindow(), mpEditor->GetTheme()->GetFont(), mszNote.Text());
			pNote->SetMultiLine(true);
			pBox->AddRow(pNote);
		}
		mpTexelsPerUnit = OTMalloc<CNumberField>(mpEditor->GetWindow(), mpEditor->GetTheme(), "Texels per Unit", (float64)mfTexelsPerUnit);
		mpTexelsPerUnit->SetRange(SCULPT_DENSITY_LEAST, SCULPT_DENSITY_MOST);
		mpTexelsPerUnit->GetChangeEvent()->Add(this, &CSculptNodes::ImageSizeChanged);
		pBox->AddRow(mpTexelsPerUnit);
		mpLargestImage = OTMalloc<CNumberField>(mpEditor->GetWindow(), mpEditor->GetTheme(), "Largest Image", (float64)miLargestImage);
		mpLargestImage->SetWhole(true);
		mpLargestImage->SetRange(SCULPT_IMAGE_LEAST, SCULPT_IMAGE_MOST);
		mpLargestImage->GetChangeEvent()->Add(this, &CSculptNodes::ImageSizeChanged);
		pBox->AddRow(mpLargestImage);
		mpTwoSided = OTMalloc<CCheckBox>(mpEditor->GetWindow(), mpEditor->GetTheme(), "2-Sided", mbTwoSided);
		mpTwoSided->GetChangeEvent()->Add(this, &CSculptNodes::TwoSidedTicked);
		pBox->AddRow(mpTwoSided);
	}
	for (i = 0; i < mpGraph->NumInputs(&pNode); i++)
	{
		szText.Clear();
		mpGraph->GetInputLabel(&szText, &pNode, i);
		pBox->AddInput(szText.Text(), SOLID_SOCKET_COLOUR, mpRows->MakeValue(mpGraph, pNode, i, szText.Text()));
	}
	szText.Kill();
	return pBox;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting or a value was changed, by a row of a box or by the Material
// tab's: the material is another.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::FieldChanged(void)
{
	mpRows->ShowValues();
	mcValuesShown.Call(this);
	Edited("Setting", true);
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The graph was edited: the edit event says so, named szName, a
// setting's if bSetting.  The edit is done before it's said.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Edited(const char* szName, bool bSetting)
{
	mszEdit.ReInit();
	mszEdit.Append(szName);
	mbSettingEdit = bSetting;
	mcEdited.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// A link for each input that a node feeds.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::MakeLinks(void)
{
	Ptr<CSculptNode>	pNode;
	Ptr<CSculptNode>	pFrom;
	size				i;
	size				j;

	for (i = 0; i < mpGraph->NumNodes(); i++)
	{
		pNode = mpGraph->GetNode(i);
		for (j = 0; j < mpGraph->NumInputs(&pNode); j++)
		{
			pFrom = mpGraph->GetLinked(&pNode, j);
			if (pFrom.IsNotNull())
			{
				mpEditor->Link(&FindBox(&pFrom), 0, &FindBox(&pNode), j);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box of pcNode: NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNodeBox> CSculptNodes::FindBox(CSculptNode* pcNode)
{
	Ptr<CNodeBox>	pBox;
	size			i;

	for (i = 0; i < mpEditor->NumNodes(); i++)
	{
		pBox = mpEditor->GetNode(i);
		if (GetNode(&pBox) == pcNode)
		{
			return pBox;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes that haven't been placed are put where a layered layout of
// the whole graph puts them (CGraphLayout, ranked from the output): in
// columns a box and a gap apart, each node's column its longest path to
// the output, the output's at x = 0 and the others to its left; in each
// column ordered to cross fewer links and level with what they link to,
// the topmost at y = 0.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Arrange(void)
{
	CGraphLayout		cLayout;
	Ptr<CSculptNode>	pNode;
	Ptr<CSculptNode>	pLinked;
	Ptr<CNodeBox>		pBox;
	SInt32Vec2			sSize;
	SInt32Vec2			sPosition;
	size				i;
	size				j;
	size				k;
	int32				iOffset;

	cLayout.Init();
	cLayout.SetRanking(GR_FromSinks);
	cLayout.SetGaps(SCULPT_NODES_COLUMN_GAP, SCULPT_NODES_ROW_GAP);
	for (i = 0; i < mpGraph->NumNodes(); i++)
	{
		pBox = FindBox(&mpGraph->GetNode(i));
		sSize = CContainer::GetMeasuredSize(pBox);
		cLayout.AddNode(NODE_BOX_WIDTH, sSize.y);
	}
	for (i = 0; i < mpGraph->NumNodes(); i++)
	{
		pNode = mpGraph->GetNode(i);
		for (j = 0; j < mpGraph->NumInputs(&pNode); j++)
		{
			pLinked = mpGraph->GetLinked(&pNode, j);
			for (k = 0; pLinked.IsNotNull() && (k < mpGraph->NumNodes()); k++)
			{
				if (&mpGraph->GetNode(k) == &pLinked)
				{
					cLayout.AddEdge(k, i);
					break;
				}
			}
		}
	}
	cLayout.Layout();

	//The output's column at x = 0.
	iOffset = NODE_BOX_WIDTH - cLayout.GetLayoutSize().x;
	for (i = 0; i < mpGraph->NumNodes(); i++)
	{
		if (mpGraph->GetNode(i)->IsOutput())
		{
			iOffset = -cLayout.GetPosition(i).x;
			break;
		}
	}

	for (i = 0; i < mpGraph->NumNodes(); i++)
	{
		pNode = mpGraph->GetNode(i);
		if (!pNode->mbPlaced)
		{
			sPosition = cLayout.GetPosition(i);
			pNode->Place(sPosition.x + iOffset, sPosition.y);
			FindBox(&pNode)->SetNodePosition(pNode->msPosition.x, pNode->msPosition.y);
		}
	}
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSculptNodes::CanLink(CNodeBox* pcFrom, size uiOutput, CNodeBox* pcTo, size uiInput)
{
	return mpGraph->CanLink(GetNode(pcFrom), GetNode(pcTo), uiInput);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Linked(CNodeBox* pcFrom, size uiOutput, CNodeBox* pcTo, size uiInput)
{
	mpGraph->Link(GetNode(pcFrom), GetNode(pcTo), uiInput);
	mcGraphShown.Call(this);
	Edited("Link", false);
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::Unlinked(CNodeBox* pcFrom, size uiOutput, CNodeBox* pcTo, size uiInput)
{
	Ptr<CSculptValue>	pValue;

	mpGraph->Unlink(GetNode(pcTo), uiInput);
	pValue = FindValue(GetNode(pcTo), uiInput);
	if (pValue.IsNotNull())
	{
		pValue->Show();  //The input has a new value of its own.
	}
	mcGraphShown.Call(this);
	Edited("Unlink", false);
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes are where their boxes now are.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::NodesMoved(void)
{
	Ptr<CNodeBox>	pBox;
	SInt32Vec2		sPosition;
	size			i;

	for (i = 0; i < mpEditor->NumNodes(); i++)
	{
		pBox = mpEditor->GetNode(i);
		sPosition = pBox->GetNodePosition();
		GetNode(&pBox)->Place(sPosition.x, sPosition.y);
	}
	Edited("Move Nodes", false);
}


//////////////////////////////////////////////////////////////////////////
//
// A menu of the kinds of node, each with the classes of that kind that
// can be made new under it.  Its items add a node (AddMenuItemClicked):
// each item's own click event, as a submenu's item click event isn't
// called when it's opened from another menu.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CSculptNodes::MakeAddMenu(void)
{
	Ptr<CMenuContainer>		pMenu;
	Ptr<CMenuContainer>		pKindMenu;
	Ptr<CMenuItem>			pItem;
	SSolidNodeShow*			psShow;
	SSculptAddItem*			psItem;
	size					uiKind;
	size					i;

	pMenu = OTMalloc<CMenuContainer>(mpEditor->GetWindow(), mpEditor->GetTheme());
	for (uiKind = 0; uiKind < SNK_Output; uiKind++)
	{
		pKindMenu = OTMalloc<CMenuContainer>(mpEditor->GetWindow(), mpEditor->GetTheme());
		for (i = 0; i < NumSolidNodeShows(); i++)
		{
			psShow = GetSolidNodeShow(i);
			if (((size)psShow->eKind == uiKind) && (psShow->fMake != NULL))
			{
				pItem = pKindMenu->AddItem(psShow->szTitle);
				pItem->GetClickEvent()->Add(this, &CSculptNodes::AddMenuItemClicked);
				psItem = masAddItems.Add();
				psItem->pcItem = &pItem;
				psItem->uiShow = i;
			}
		}
		pMenu->AddItem(SolidNodeKindName((ESolidNodeKind)uiKind), NULL, pKindMenu);
	}
	return pMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// An Add menu's item was clicked: its class's node is added.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::AddMenuItemClicked(CMenuItem* pcItem)
{
	size	i;

	for (i = 0; i < masAddItems.NumElements(); i++)
	{
		if (masAddItems.Get(i)->pcItem == pcItem)
		{
			AddNodeOf(masAddItems.Get(i)->uiShow);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new texture of the uiShow'th class in SolidShow.h's table, as a node
// linked to nothing: where Shift+A was pressed, or in the middle of the
// editor.  NULL for a class that isn't made new.  Nothing is baked: the
// material is as it was until the node's linked into it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSculptNode> CSculptNodes::AddNodeOf(size uiShow)
{
	Ptr<CSculptNode>	pNode;
	SSolidNodeShow*		psShow;
	SInt32Vec2			sSize;
	SInt32Vec2			sPan;

	psShow = (uiShow < NumSolidNodeShows()) ? GetSolidNodeShow(uiShow) : NULL;
	if (mpGraph.IsNull() || (psShow == NULL) || (psShow->fMake == NULL))
	{
		return NULL;
	}
	if (!mbAddAtPointer)
	{
		sSize = mpEditor->GetActualSize();
		sPan = mpEditor->GetPan();
		msAddPosition.Init(sSize.x / 2 - sPan.x - NODE_BOX_WIDTH / 2, sSize.y / 2 - sPan.y);
	}
	mbAddAtPointer = false;

	pNode = mpGraph->AddNode(psShow->fMake(mpGraph->Lifetime()));
	pNode->Place(msAddPosition.x, msAddPosition.y);
	Edited("Add Node", false);
	Rebuild();
	mpEditor->Select(FindBox(&pNode), false);
	return pNode;
}


//////////////////////////////////////////////////////////////////////////
//
// Shift+A at x, y in the editor's space: the Add menu opens under the
// pointer, and what's chosen from it goes there.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::AddNode(int32 x, int32 y)
{
	SInt32Vec2	sEditor;
	SInt32Vec2	sPan;

	msAddPosition.Init(x, y);
	mbAddAtPointer = true;
	sEditor = mpEditor->GetPosition();
	sPan = mpEditor->GetPan();
	mpEditor->OpenContextMenu(SInt32Vec2(sEditor.x + sPan.x + x, sEditor.y + sPan.y + y));
}


//////////////////////////////////////////////////////////////////////////
//
// The selected nodes go, but for the output: every input they fed has
// its own value again, and the material is baked if it changed.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::DeleteSelected(void)
{
	Ptr<CNodeBox>		pBox;
	Ptr<CSculptNode>	pNode;
	bool				bRemoved;
	size				i;

	bRemoved = false;
	for (i = 0; i < mpEditor->NumNodes(); i++)
	{
		pBox = mpEditor->GetNode(i);
		pNode = GetNode(&pBox);
		if (pBox->IsSelected() && mpGraph->RemoveNode(pNode))
		{
			bRemoved = true;
		}
	}
	if (bRemoved)
	{
		Edited("Delete Nodes", false);
		Rebuild();
		mcChanged.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of each selected node whose class can be made new, a little
// right and down of it, fed by what feeds it.  The copies are then the
// selected nodes.
//
//////////////////////////////////////////////////////////////////////////
void CSculptNodes::DuplicateSelected(void)
{
	CArrayTemplate<CSculptNode*>	apcCopies;  //The graph holds them.
	Ptr<CNodeBox>		pBox;
	Ptr<CSculptNode>	pNode;
	Ptr<CSculptNode>	pCopy;
	Ptr<CSolidTexture>	pTexture;
	size				i;

	apcCopies.Init();
	for (i = 0; i < mpEditor->NumNodes(); i++)
	{
		pBox = mpEditor->GetNode(i);
		pNode = GetNode(&pBox);
		if (pBox->IsSelected() && !pNode->IsOutput())
		{
			pTexture = SolidCopy(mpGraph->Lifetime(), &pNode->mpTexture);
			if (pTexture.IsNotNull())
			{
				pCopy = mpGraph->AddNode(pTexture);
				pCopy->Place(pNode->msPosition.x + SCULPT_NODES_COPY_OFFSET, pNode->msPosition.y + SCULPT_NODES_COPY_OFFSET);
				*apcCopies.Add() = &pCopy;
			}
		}
	}
	if (apcCopies.NumElements() > 0)
	{
		Edited("Duplicate Nodes", false);
		Rebuild();
		mpEditor->SelectNone();
		for (i = 0; i < apcCopies.NumElements(); i++)
		{
			mpEditor->Select(FindBox(*apcCopies.Get(i)), true);
		}
	}
	apcCopies.Kill();
}

