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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SculptNodes.h"
#include "SculptOutputRows.h"
#include "SculptScene.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOutputRows::Init(CSculptNodes* pcNodes)
{
	PreInit();
	mpcNodes = pcNodes;
	PostInit();
}


void CSculptOutputRows::Class(void)
{
	Transient();
	U_Pointer(mpcNodes);
	M_Pointer(mpDisplacement);
	M_Pointer(mpTexelsPerUnit);
	M_Pointer(mpLargestImage);
	M_Pointer(mpTwoSided);
}


void CSculptOutputRows::Free(void) { Forget(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSculptOutputRows::Make(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	mpDisplacement = MakeNumber(pWindow, pTheme, "Displacement", mpcNodes->GetDisplacement(), 0.0, SCULPT_DISPLACEMENT_MAX, &CSculptOutputRows::DisplacementChanged);
	mpTexelsPerUnit = MakeNumber(pWindow, pTheme, "Texels per Unit", mpcNodes->GetTexelsPerUnit(), SCULPT_DENSITY_LEAST, SCULPT_DENSITY_MOST, &CSculptOutputRows::ImageSizeChanged);
	mpLargestImage = MakeNumber(pWindow, pTheme, "Largest Image", mpcNodes->GetLargestImage(), SCULPT_IMAGE_LEAST, SCULPT_IMAGE_MOST, &CSculptOutputRows::ImageSizeChanged);
	mpLargestImage->SetWhole(true);
	mpTwoSided = OTMalloc<CCheckBox>(pWindow, pTheme, "2-Sided", mpcNodes->IsTwoSided());
	mpTwoSided->GetChangeEvent()->Add(this, &CSculptOutputRows::TwoSidedTicked);
}


Ptr<CNumberField> CSculptOutputRows::MakeNumber(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szLabel, float64 fValue, float64 fLeast, float64 fMost, void (CSculptOutputRows::*fChanged)(CNumberField*))
{
	Ptr<CNumberField>	pNumber;

	pNumber = OTMalloc<CNumberField>(pWindow, pTheme, szLabel, fValue);
	pNumber->SetRange(fLeast, fMost);
	pNumber->GetChangeEvent()->Add(this, fChanged);
	return pNumber;
}


//They may outlive this in what they were put in.
void CSculptOutputRows::Forget(void)
{
	if (mpDisplacement.IsNotNull())
	{
		mpDisplacement->GetChangeEvent()->Remove(this);
		mpTexelsPerUnit->GetChangeEvent()->Remove(this);
		mpLargestImage->GetChangeEvent()->Remove(this);
		mpTwoSided->GetChangeEvent()->Remove(this);
	}
	mpDisplacement = NULL;
	mpTexelsPerUnit = NULL;
	mpLargestImage = NULL;
	mpTwoSided = NULL;
}


void CSculptOutputRows::ShowValues(void)
{
	if (mpDisplacement.IsNotNull())
	{
		mpDisplacement->SetValue(mpcNodes->GetDisplacement());
		mpTexelsPerUnit->SetValue(mpcNodes->GetTexelsPerUnit());
		mpLargestImage->SetValue(mpcNodes->GetLargestImage());
		mpTwoSided->SetTicked(mpcNodes->IsTwoSided());
	}
}


Ptr<CNumberField> CSculptOutputRows::GetDisplacement(void) const { return mpDisplacement; }
Ptr<CNumberField> CSculptOutputRows::GetTexelsPerUnit(void) const { return mpTexelsPerUnit; }
Ptr<CNumberField> CSculptOutputRows::GetLargestImage(void) const { return mpLargestImage; }
Ptr<CCheckBox> CSculptOutputRows::GetTwoSided(void) const { return mpTwoSided; }
void CSculptOutputRows::DisplacementChanged(CNumberField* pcField) { mpcNodes->SetDisplacement((float32)pcField->GetValue()); }
void CSculptOutputRows::ImageSizeChanged(CNumberField* pcField) { mpcNodes->SetImageSize((float32)mpTexelsPerUnit->GetValue(), (int32)mpLargestImage->GetValue()); }
void CSculptOutputRows::TwoSidedTicked(CCheckBox* pcBox) { mpcNodes->SetTwoSided(pcBox->IsTicked()); }

