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
#ifndef __SCULPT_PANEL_H__
#define __SCULPT_PANEL_H__
#include "BaseLib/Float32Vec3.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/NumberField.h"
#include "WindowLib/WindowTheme.h"
#include "SceneViewLib/ModifierStackPanel.h"


#define SCULPT_PANEL_WIDTH			350	//Of the command panel this is a tab of: the titles of its five tabs fit.
#define SCULPT_LOOK_SPEED_MINIMUM	0.1		//The look speed's range: of what orbiting turns for a drag.
#define SCULPT_LOOK_SPEED_MAXIMUM	4.0


//The settings beside Sculpt's views that aren't the materials' or the objects': how a material is baked (the most samples each way in a texel, how strongly its height shades it, and where the light that
//shades it is).  Its change event is called when any of those is changed with it.  Under View is how fast looking
//about turns while walking (CSceneView::SetLookSpeed), whose change calls the view change event instead: it bakes
//nothing.
class CSculptPanel : public CGridContainer
{
CONSTRUCTABLE(CSculptPanel);
DESTRUCTABLE(CSculptPanel);
protected:
	Ptr<CNumberField>				mpSamples;
	Ptr<CNumberField>				mpRelief;
	Ptr<CNumberField>				mapLight[3];
	Ptr<CNumberField>				mpLookSpeed;
	int32							miNumRows;
	CComponentEvent<CSculptPanel>	mcChanged;
	CComponentEvent<CSculptPanel>	mcViewChanged;

public:
	void							Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme);
	void							Class(void) override;
	void							Free(void) override;

	int32							GetSamples(void);
	float32							GetRelief(void);
	void							GetLight(SFloat32Vec3* psLight);
	bool							GetUnitLight(SFloat32Vec3* psLight);
	void							SetBake(int32 iSamples, float32 fRelief, SFloat32Vec3* psLight);
	CComponentEvent<CSculptPanel>*	GetChangeEvent(void);
	float32							GetLookSpeed(void);
	void							SetLookSpeed(float32 fSpeed);
	CComponentEvent<CSculptPanel>*	GetViewChangeEvent(void);

	void							NumberChanged(CNumberField* pcNumber);

protected:
	void							AddHeading(Ptr<CWindowTheme> pTheme, const char* szText);
	void							AddRow(Ptr<CComponent> pComponent);
	Ptr<CNumberField>				AddNumber(Ptr<CWindowTheme> pTheme, const char* szName, float64 fMinimum, float64 fMaximum);
};


#endif // __SCULPT_PANEL_H__

