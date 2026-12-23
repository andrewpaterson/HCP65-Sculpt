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
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshBake.h"
#include "SculptPanel.h"


//How far from 1 a light's length can be and it's a unit: a few of a float's last bits.
#define SCULPT_UNIT_LIGHT	0.000001f


const char* gaszSculptShows[SSH_NumShows] = { "Baked", "Colour", "Height", "Shine", "Gloss", "Glow", "Lit Bumps", "Normals" };
const char* gaszSculptLight[3] = { "Light X", "Light Y", "Light Z" };


//////////////////////////////////////////////////////////////////////////
//
// A sphere, baked, with the settings a CMeshBake starts with.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	SFloat32Vec3	sLight;
	size			i;

	PreInit();

	CGridContainer::Init(pWindow);
	miNumRows = 0;
	mcChanged.Init();
	mcViewChanged.Init();

	AddHeading(pTheme, "Shape");
	mpShape = OTMalloc<CComboBox>(pWindow, pTheme);
	for (i = 0; i < SS_NumShapes; i++)
	{
		mpShape->AddItem(gaszSculptShapes[i]);
	}
	mpShape->Select(SS_Sphere);
	mpShape->GetSelectionEvent()->Add(this, &CSculptPanel::Chosen);
	AddRow(mpShape);

	AddHeading(pTheme, "Show");
	mpShow = OTMalloc<CComboBox>(pWindow, pTheme);
	for (i = 0; i < SSH_NumShows; i++)
	{
		mpShow->AddItem(gaszSculptShows[i]);
	}
	mpShow->Select(SSH_Baked);
	mpShow->GetSelectionEvent()->Add(this, &CSculptPanel::Chosen);
	AddRow(mpShow);

	AddHeading(pTheme, "Bake");
	mpSamples = AddNumber(pTheme, "Samples", 1, MESH_BAKE_SAMPLES);
	mpSamples->SetWhole(true);
	mpRelief = AddNumber(pTheme, "Relief", 0, 2);
	for (i = 0; i < 3; i++)
	{
		mapLight[i] = AddNumber(pTheme, gaszSculptLight[i], -1, 1);
	}
	sLight.Init(MESH_BAKE_LIGHT_X, MESH_BAKE_LIGHT_Y, MESH_BAKE_LIGHT_Z);
	SetBake(MESH_BAKE_SAMPLES, 1.0f, &sLight);

	AddHeading(pTheme, "View");
	mpLookSpeed = AddNumber(pTheme, "Look speed", SCULPT_LOOK_SPEED_MINIMUM, SCULPT_LOOK_SPEED_MAXIMUM);
	mpLookSpeed->SetValue(1.0);

	//What room is left is under the rows, not shared out between them.
	AddComponent(OTMalloc<CLabel>(pWindow, pTheme->GetFont(), ""), 0, miNumRows, 1, 1, 1, 1);

	SetInsets(4, 6, 4, 6);
	SetDesiredSize(SCULPT_PANEL_WIDTH, -1);
	SetAlignment(CSH_Right, CSV_Stretch);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpShape);
	M_Pointer(mpShow);
	M_Pointer(mpSamples);
	M_Pointer(mpRelief);
	M_Pointer(mapLight[0]);
	M_Pointer(mapLight[1]);
	M_Pointer(mapLight[2]);
	M_Pointer(mpLookSpeed);
	U_Int32(miNumRows);
	U_Unknown(CComponentEvent<CSculptPanel>, mcChanged);
	U_Unknown(CComponentEvent<CSculptPanel>, mcViewChanged);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::Free(void)
{
	mcViewChanged.Kill();
	mcChanged.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A row under the last, as wide as the panel.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::AddRow(Ptr<CComponent> pComponent)
{
	pComponent->SetAlignment(CSH_Stretch, CSV_Center);
	AddComponent(pComponent, 0, miNumRows, 1, 1, 1, 0);
	miNumRows++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::AddHeading(Ptr<CWindowTheme> pTheme, const char* szText)
{
	AddRow(OTMalloc<CLabel>(mpWindow, pTheme->GetFont(), szText));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNumberField> CSculptPanel::AddNumber(Ptr<CWindowTheme> pTheme, const char* szName, float64 fMinimum, float64 fMaximum)
{
	Ptr<CNumberField>	pNumber;

	pNumber = OTMalloc<CNumberField>(mpWindow, pTheme, szName, fMinimum);
	pNumber->SetRange(fMinimum, fMaximum);
	pNumber->GetChangeEvent()->Add(this, &CSculptPanel::NumberChanged);
	AddRow(pNumber);
	return pNumber;
}


ESculptShape CSculptPanel::GetShape(void) { return (ESculptShape)mpShape->GetSelected(); }
void CSculptPanel::SetShape(ESculptShape eShape) { mpShape->Select(eShape); }
ESculptShow CSculptPanel::GetShow(void) { return (ESculptShow)mpShow->GetSelected(); }
void CSculptPanel::SetShow(ESculptShow eShow) { mpShow->Select(eShow); }
int32 CSculptPanel::GetSamples(void) { return (int32)mpSamples->GetValue(); }
float32 CSculptPanel::GetRelief(void) { return (float32)mpRelief->GetValue(); }
CComponentEvent<CSculptPanel>* CSculptPanel::GetChangeEvent(void) { return &mcChanged; }
float32 CSculptPanel::GetLookSpeed(void) { return (float32)mpLookSpeed->GetValue(); }
void CSculptPanel::SetLookSpeed(float32 fSpeed) { mpLookSpeed->SetValue(fSpeed); }
CComponentEvent<CSculptPanel>* CSculptPanel::GetViewChangeEvent(void) { return &mcViewChanged; }


//////////////////////////////////////////////////////////////////////////
//
// Where the light is from the surface, as its three numbers have it: not
// a unit.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::GetLight(SFloat32Vec3* psLight)
{
	psLight->Init((float32)mapLight[0]->GetValue(), (float32)mapLight[1]->GetValue(), (float32)mapLight[2]->GetValue());
}


//////////////////////////////////////////////////////////////////////////
//
// The light made a unit, or false if its three numbers are all 0.  One
// that's a unit already, as a new scene's is, is left as it is: made one
// again it may move by its last bit, or not, as the compiler orders the
// sums (/fp:fast, Common.props), and what's baked with it.
//
//////////////////////////////////////////////////////////////////////////
bool CSculptPanel::GetUnitLight(SFloat32Vec3* psLight)
{
	float32		fLength;

	GetLight(psLight);
	fLength = psLight->Magnitude();
	if (fLength <= 0.0f)
	{
		return false;
	}
	if (fabsf(fLength - 1.0f) > SCULPT_UNIT_LIGHT)
	{
		psLight->Normalize();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The bake's settings shown, without calling the change event.
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::SetBake(int32 iSamples, float32 fRelief, SFloat32Vec3* psLight)
{
	mpSamples->SetValue(iSamples);
	mpRelief->SetValue(fRelief);
	mapLight[0]->SetValue(psLight->x);
	mapLight[1]->SetValue(psLight->y);
	mapLight[2]->SetValue(psLight->z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::Chosen(CComboBox* pcChoice)
{
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptPanel::NumberChanged(CNumberField* pcNumber)
{
	if (pcNumber == &mpLookSpeed)
	{
		mcViewChanged.Call(this);
	}
	else
	{
		mcChanged.Call(this);
	}
}

