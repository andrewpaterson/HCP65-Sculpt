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
#ifndef __SCULPT_LAYOUT_H__
#define __SCULPT_LAYOUT_H__
#include "StandardLib/Pointer.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/DockManager.h"


class CCommandSet;
class CMenuContainer;


#define SCULPT_NODES_HEIGHT		300		//Of the node editor's panel, until the user makes it another size.
#define SCULPT_MATERIALS_HEIGHT	230		//And of the materials', under the Scene Explorer.


//The panels about the views.
enum ESculptPane
{
	SPN_Explorer,
	SPN_Materials,
	SPN_Command,  //The command panel: the Create, Modify, Hierarchy, Material and Settings tabs.
	SPN_Nodes,

	SPN_Count,
};


//Where Sculpt's panels are: the four views in the middle, which stay there, the Scene Explorer over the materials at the left, the
//command panel at the right and the node editor under the views, until the user drags them elsewhere, floats, hides or closes them
//(WindowLib's CDockManager).  GetArea is the component that holds them all.
//
//Each panel has a command that shows it and hides it, ticked while it's shown, and Reset Layout puts them all back.  GetShownEvent is
//called when a panel that wasn't shown is, however that came about.  Save and Load are the user's layout file (GetSculptLayoutFile);
//Load is false, and changes nothing, for one that isn't there or can't be read.
//Design page: Docs/sculpt/design.md
class CSculptLayout : public CObject, public CDockManagerListener
{
CONSTRUCTABLE(CSculptLayout);
DESTRUCTABLE(CSculptLayout);
protected:
	Ptr<CDockManager>				mpDock;
	Ptr<CDockPane>					mpViews;
	Ptr<CDockPane>					mapPanes[SPN_Count];
	bool							mabShown[SPN_Count];  //As they were at the last LayoutChanged.
	CComponentEvent<CSculptLayout>	mcShown;

public:
	void							Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CComponent> pViews, Ptr<CComponent> pExplorer, Ptr<CComponent> pMaterials, Ptr<CComponent> pCommand, Ptr<CComponent> pNodes, Ptr<CFont> pTurnedFont);
	void							Class(void) override;
	void							Free(void) override;

	Ptr<CDockArea>					GetArea(void);
	Ptr<CDockManager>				GetDock(void) const;
	Ptr<CDockPane>					GetPane(ESculptPane ePane);
	CComponentEvent<CSculptLayout>*	GetShownEvent(void);

	bool							IsShown(ESculptPane ePane);
	void							Show(ESculptPane ePane, bool bShown);
	void							Reset(void);
	bool							Save(const char* szFile);
	bool							Load(const char* szFile);

	void							AddCommands(Ptr<CCommandSet> pCommands);
	static void						AddItems(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands);
	template<ESculptPane PANE>
	bool							IsPaneShown(void) { return IsShown(PANE); }
	template<ESculptPane PANE>
	void							TogglePane(void) { Show(PANE, !IsShown(PANE)); }

	bool							PaneClosing(CDockPane* pcPane) override;
	void							LayoutChanged(void) override;

protected:
	void							AddPane(ESculptPane ePane, Ptr<CComponent> pContent, SDockPlace* psPlace);
};


#endif // __SCULPT_LAYOUT_H__

