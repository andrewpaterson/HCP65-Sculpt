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
#include "SculptPage.h"


//CSculptPage's functions for its commands, and the line of help.


//////////////////////////////////////////////////////////////////////////
//
// One of AddCommands' table.  A view's own has its keys, NULL for none, read
// over the view alone: its context is set before it's given any, as they'd
// be every place's otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCommand(Ptr<CCommandSet> pCommands, const SSculptCommand* psCommand)
{
	Ptr<CCommand>	pCommand;
	Ptr<CImageCel>	pIcon;

	pIcon = MakeIcon(psCommand->szName);
	if ((psCommand->eKind == SCC_Posted) || (psCommand->eKind == SCC_PostedInView))
	{
		pCommand = pCommands->AddPosted(psCommand->szName, psCommand->szText, NULL, pIcon, this, psCommand->fRun);
	}
	else
	{
		pCommand = pCommands->Add(psCommand->szName, psCommand->szText, NULL, pIcon, this, psCommand->fRun);
	}
	if ((psCommand->eKind == SCC_View) || (psCommand->eKind == SCC_PostedInView))
	{
		pCommand->SetContext(SCENE_VIEW_CONTEXT);
		pCommand->AddDefaultKeys(psCommand->szKeys);
	}
	if (psCommand->fIsEnabled != NULL)
	{
		pCommand->SetEnabledCheck(this, psCommand->fIsEnabled);
	}
	if (psCommand->fIsChecked != NULL)
	{
		pCommand->SetCheckedCheck(this, psCommand->fIsChecked);
	}
}


Ptr<CImageCel> CSculptPage::MakeIcon(const char* szCommand)
{
	return CreateSculptCommandIcon(mpWindow, szCommand, mpsLook->pcTheme->GetColour(TC_Icon));
}


//////////////////////////////////////////////////////////////////////////
//
// The page's commands and its views' (CSceneViews::AddCommands) are added
// to pCommands: Edit's Delete, Select All, Select None, Select Invert,
// Selection Lock and Isolate Selection have Max's keys over the view.
// Bind the set's keys after, in a component input with the view's
// contexts (CSceneView::AddContexts).
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::AddCommands(Ptr<CCommandSet> pCommands)
{
	static const SSculptCommand	asCommands[] =
	{
		{ SCC_View,         "Edit.Delete",           "Delete",               "Delete",    &CSculptPage::DeleteCommand,          &CSculptPage::HasSelection,       NULL },
		{ SCC_PostedInView, "Edit.Clone",            "Clone...",             "Control+V", &CSculptPage::CloneCommand,           &CSculptPage::HasSelection,       NULL },
		{ SCC_View,         "Edit.MakeUnique",       "Make Unique",          NULL,        &CSculptPage::MakeUniqueCommand,      &CSculptPage::HasInstances,       NULL },
		{ SCC_View,         "Edit.Unlink",           "Unlink Selection",     NULL,        &CSculptPage::UnlinkCommand,          &CSculptPage::HasLinked,          NULL },
		{ SCC_Posted,       "Edit.MakeCompound",     "Make Compound",        NULL,        &CSculptPage::CompoundCommand,        &CSculptPage::HasSelection,       NULL },
		{ SCC_Posted,       "Edit.Scatter",          "Scatter",              NULL,        &CSculptPage::ScatterCommand,         &CSculptPage::HasSelection,       NULL },
		{ SCC_View,         "Edit.ExtractOperand",   "Extract Operand",      NULL,        &CSculptPage::ExtractCommand,         &CSculptPage::HasOperand,         NULL },
		{ SCC_Posted,       "Edit.CollapseTo",       "Collapse To",          NULL,        &CSculptPage::CollapseToCommand,      &CSculptPage::CanCollapseTo,      NULL },
		{ SCC_Posted,       "Edit.CollapseAll",      "Collapse All",         NULL,        &CSculptPage::CollapseAllCommand,     &CSculptPage::CanCollapseAll,     NULL },
		{ SCC_Posted,       "Edit.Mirror",           "Mirror...",            NULL,        &CSculptPage::MirrorCommand,          &CSculptPage::HasSelection,       NULL },
		{ SCC_Posted,       "Edit.Array",            "Array...",             NULL,        &CSculptPage::ArrayCommand,           &CSculptPage::HasSelection,       NULL },
		{ SCC_View,         "Edit.Align",            "Align",                "Alt+A",     &CSculptPage::AlignCommand,           &CSculptPage::HasSelection,       &CSculptPage::IsAligning },
		{ SCC_Posted,       "Edit.ResetXForm",       "Reset XForm",          NULL,        &CSculptPage::ResetXFormCommand,      &CSculptPage::CanResetXForm,      NULL },
		{ SCC_View,         "Edit.SelectAll",        "Select All",           "Control+A", &CSculptPage::SelectAll,              &CSculptPage::HasObjects,         NULL },
		{ SCC_View,         "Edit.SelectNone",       "Select None",          "Control+D", &CSculptPage::SelectNone,             &CSculptPage::HasSelection,       NULL },
		{ SCC_View,         "Edit.SelectInvert",     "Select Invert",        "Control+I", &CSculptPage::SelectInvert,           &CSculptPage::HasObjects,         NULL },
		{ SCC_View,         "Edit.SelectObject",     "Select Object",        "Q",         &CSculptPage::SelectCommand,          NULL,                             &CSculptPage::IsSelecting },
		{ SCC_View,         "Edit.Move",             "Move",                 "W",         &CSculptPage::MoveCommand,            NULL,                             &CSculptPage::IsMoving },
		{ SCC_View,         "Edit.Rotate",           "Rotate",               "E",         &CSculptPage::RotateCommand,          NULL,                             &CSculptPage::IsRotating },
		{ SCC_View,         "Edit.Scale",            "Scale",                "R",         &CSculptPage::ScaleCommand,           NULL,                             &CSculptPage::IsScaling },
		{ SCC_View,         "Edit.SelectionLock",    "Selection Lock",       "Space",     &CSculptPage::LockCommand,            &CSculptPage::HasSelection,       &CSculptPage::IsSelectionLocked },
		{ SCC_View,         "Edit.Isolate",          "Isolate Selection",    "Alt+Q",     &CSculptPage::IsolateCommand,         &CSculptPage::CanIsolate,         &CSculptPage::IsIsolated },
		{ SCC_View,         "Edit.Hide",             "Hide Selection",       NULL,        &CSculptPage::HideCommand,            &CSculptPage::HasSelection,       NULL },
		{ SCC_View,         "Edit.UnhideAll",        "Unhide All",           NULL,        &CSculptPage::UnhideAllCommand,       &CSculptPage::HasHidden,          NULL },
		{ SCC_View,         "Edit.Freeze",           "Freeze Selection",     NULL,        &CSculptPage::FreezeCommand,          &CSculptPage::HasSelection,       NULL },
		{ SCC_View,         "Edit.UnfreezeAll",      "Unfreeze All",         NULL,        &CSculptPage::UnfreezeAllCommand,     &CSculptPage::HasFrozen,          NULL },
		{ SCC_Posted,       "Edit.ObjectProperties", "Object Properties...", NULL,        &CSculptPage::PropertiesCommand,      &CSculptPage::HasSelection,       NULL },
		{ SCC_Posted,       "Material.Assign",       "Assign to Selection",  NULL,        &CSculptPage::AssignMaterialCommand,  &CSculptPage::CanAssignMaterial,  NULL },
		{ SCC_Posted,       "Material.TakeOff",      "Take Off Selection",   NULL,        &CSculptPage::TakeMaterialOffCommand, &CSculptPage::CanTakeMaterialOff, NULL },
		{ SCC_Plain,        "Material.Copy",         "Copy Material",        NULL,        &CSculptPage::CopyMaterialCommand,    &CSculptPage::HasMaterial,        NULL },
		{ SCC_Plain,        "Material.Delete",       "Delete Material",      NULL,        &CSculptPage::DeleteMaterialCommand,  &CSculptPage::HasMaterial,        NULL },
	};
	Ptr<CCommand>		pCommand;
	Ptr<CMenuContainer>	pMenu;
	size				i;

	//Undo and Redo's keys give the standard commands, which whatever has the keys takes: the page, or a field its own.
	pCommand = pCommands->Add("Edit.Undo", "Undo", "Control+Z", MakeIcon("Edit.Undo"), this, &CSculptPage::UndoCommand);
	pCommand->SetStandardCommand(CIC_Undo);
	pCommand->SetGivesStandard(true);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanUndo);
	pCommand = pCommands->Add("Edit.Redo", "Redo", "Control+Shift+Z", MakeIcon("Edit.Redo"), this, &CSculptPage::RedoCommand);
	pCommand->SetStandardCommand(CIC_Redo);
	pCommand->SetGivesStandard(true);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanRedo);
	pCommand = pCommands->Add("Edit.UndoStep", "Undo Step", "Control+Alt+Z", Ptr<CImageCel>(), this, &CSculptPage::UndoStepCommand);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanUndoStep);
	pCommand = pCommands->Add("Edit.RedoStep", "Redo Step", "Control+Alt+Shift+Z", Ptr<CImageCel>(), this, &CSculptPage::RedoStepCommand);
	pCommand->SetEnabledCheck(this, &CSculptPage::CanRedoStep);
	mpViews->AddCommands(pCommands);
	AddShowCommands(pCommands);
	for (i = 0; i < sizeof(asCommands) / sizeof(asCommands[0]); i++)
	{
		AddCommand(pCommands, &asCommands[i]);
	}
	mpLayout->AddCommands(pCommands);
	mpExplorer->AddMenu(pCommands);
	mpMaterialList->AddMenu(pCommands);
	pMenu = mpModify->GetStack()->CreateListMenu();
	pMenu->AddItem(pCommands->Find("Edit.CollapseTo"));
	pMenu->AddItem(pCommands->Find("Edit.CollapseAll"));
	AddViewMenus(pCommands);
	mwCommands = pCommands;
}


//////////////////////////////////////////////////////////////////////////
//
// The line of help says the keys the commands (AddCommands) have now and
// what the tool's left button does, and so does the view's status while it walks: call it once they're
// bound, and again whenever a keymap changes them.  Without commands it
// says only the mouse.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::KeysChanged(void)
{
	ShowHelp();
	GetView()->KeysChanged();
}


void CSculptPage::ShowHelp(void)
{
	CChars	szHelp;

	mszPrompt = mpTool->GetPrompt(this);
	szHelp.Init(mszNotice);
	szHelp.Append(mszPrompt);
	szHelp.Append("  ");
	GetView()->AppendHelp(&szHelp);
	mpStatusBar->GetHelp()->SetText(szHelp.Text());
	szHelp.Kill();
}


const char* CSculptPage::GetHelp(void) { return mpStatusBar->GetHelp()->GetText(); }


//////////////////////////////////////////////////////////////////////////
//
// The line of help says szNotice first, until it's told another or "": what
// went wrong with something the user didn't ask for, which no dialog says.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowNotice(const char* szNotice)
{
	CChars	szBefore;

	szBefore.Init(szNotice);
	if (!szBefore.Empty())
	{
		szBefore.Append("  ");
	}
	if (!szBefore.Equals(mszNotice))
	{
		mszNotice.Set(szBefore.Text());
		ShowHelp();
	}
	szBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tool may be at another step than the line of help says.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPage::ShowPrompt(void)
{
	if (mpTool->GetPrompt(this) != mszPrompt)
	{
		ShowHelp();
	}
}

