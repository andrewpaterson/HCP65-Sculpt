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
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Canvas.h"
#include "ProceduralLib/MeshGrown.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/TreeSpecies.h"
#include "SculptTestJobs.h"
#include "SculptTestStack.h"
#include "TestLib/Assert.h"


//The iPreset'th is clicked in the box's list.
static void TestSculptPresetsChoose(Ptr<CSculptPresetForm> pForm, int32 iPreset)
{
	Ptr<CComboBox>	pBox;

	pBox = pForm->GetBox();
	AssertInt(-1, pBox->GetSelected());
	pBox->PopupItemClicked(pBox->GetMenu(), pBox->GetMenu()->GetItem(iPreset));
	AssertInt(iPreset, pForm->GetChosen());
	AssertInt(-1, pBox->GetSelected());
}


//The object has the settings pSame has once it's been given the preset too, and the preset's materials.
static void TestSculptPresetsAre(Ptr<CSculptInstance> pObject, int32 iPreset, Ptr<CMeshGenerator> pSame)
{
	Ptr<CMeshModifier>	pSettings;
	CChars				szName;
	int32				i;

	pSettings = pObject->mpObject->mpBase->MakeSource(LT_Transient);
	pSame->UsePreset(iPreset);
	AssertInt(pSame->NumParameters(), pSettings->NumParameters());
	for (i = 0; i < pSettings->NumParameters(); i++)
	{
		AssertDouble(pSame->GetParameterValue(i), pSettings->GetParameterValue(i), 5);
	}
	for (i = 0; i < pSame->NumSlots(); i++)
	{
		if (pSame->MakePresetMaterial(LT_Transient, iPreset, i).IsNull())
		{
			continue;
		}
		AssertTrue(pObject->mpObject->GetMaterial(i).IsNotNull());
		if (pObject->mpObject->GetMaterial(i).IsNotNull())
		{
			szName.Init(pSame->GetPresetName(iPreset));
			szName.Append(' ');
			szName.Append(pSame->GetSlotName(i));
			AssertString(szName.Text(), pObject->mpObject->GetMaterial(i)->mszName.Text());
			szName.Kill();
		}
	}
}


//The object's a tree of the species, iAge years old, and has its bark and its leaf.
static void TestSculptPresetsCheck(Ptr<CSculptInstance> pObject, int32 iSpecies, int32 iAge)
{
	Ptr<CMeshGenerator>	pSame;

	pSame = OTMalloc<CMeshTree>();
	pSame->SetParameterValue(MTS_Age, iAge);
	TestSculptPresetsAre(pObject, iSpecies, pSame);
}


//Create's button for what's typed makes a tree, of the settings.
static Ptr<CSculptInstance> TestSculptPresetsMake(STestSculptStack* ps)
{
	ps->pPage->GetCreatePanel()->GetCreateTypedButton()->Click();
	return ps->pPage->GetCurrent();
}


//////////////////////////////////////////////////////////////////////////
//
// A species chosen in Create is what's made next, its materials with it,
// and one undo takes all of that away.  Chosen again while what was made is
// current, it's that one that changes.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPresetsCreate(void)
{
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptCreatePanel>		pPanel;
		Ptr<CSculptInstance>		pTree;
		size						uiObjects;

		s.Init();
		uiObjects = s.pPage->GetScene()->NumObjects();
		pPanel = s.pPage->GetCreatePanel();
		pPanel->ShowKind(SculptGeneratorKind(SG_Rock));
		AssertTrue(pPanel->GetPresetForm()->GetBox().IsNull());
		AssertTrue(pPanel->GetPresetForm()->GetParent().IsNull());
		pPanel->ShowKind(SculptGeneratorKind(SG_Tree));
		AssertSize(NumTreeSpecies(), pPanel->GetPresetForm()->GetBox()->NumItems());
		AssertString("Willow", pPanel->GetPresetForm()->GetBox()->GetItemText(3));
		AssertInt(-1, pPanel->GetPreset());
		pPanel->SetSetting(MTS_Age, 5);
		pPanel->SetTyping(true);

		TestSculptPresetsChoose(pPanel->GetPresetForm(), 1);
		AssertInt(1, pPanel->GetPreset());
		AssertFalse(s.pPage->GetHistory()->CanUndo());
		pTree = TestSculptPresetsMake(&s);
		TestSculptPresetsCheck(pTree, 1, 5);
		AssertSize(uiObjects + 1, s.pPage->GetScene()->NumObjects());
		AssertSize(2, s.pPage->GetScene()->NumMaterials());
		AssertTrue(s.pPage->Undo());
		AssertSize(uiObjects, s.pPage->GetScene()->NumObjects());
		AssertSize(0, s.pPage->GetScene()->NumMaterials());
		AssertFalse(s.pPage->GetHistory()->CanUndo());
		AssertTrue(s.pPage->Redo());
		AssertSize(2, s.pPage->GetScene()->NumMaterials());
		AssertTrue(s.pPage->Undo());

		//The next of the same species has the same materials.
		pTree = TestSculptPresetsMake(&s);
		pTree = TestSculptPresetsMake(&s);
		TestSculptPresetsCheck(pTree, 1, 5);
		AssertSize(2, s.pPage->GetScene()->NumMaterials());

		TestSculptPresetsChoose(pPanel->GetPresetForm(), 4);
		TestSculptPresetsCheck(pTree, 4, 5);
		AssertSize(4, s.pPage->GetScene()->NumMaterials());
		AssertTrue(s.pPage->Undo());
		TestSculptPresetsCheck(pTree, 1, 5);
		AssertSize(2, s.pPage->GetScene()->NumMaterials());

		pPanel = NULL;
		pTree = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A species chosen in the Modify tab is every selected tree's, in one step
// that's undone whole, and is in a file.  The list is there only for a
// tree.
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPresetsModify(void)
{
	CFileUtil	cFileUtil;
	const char	szDirectory[] = "Output" _FS_ "SculptPresets";
	const char	szFile[] = "Output" _FS_ "SculptPresets" _FS_ "Species.DRG";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptCreatePanel>		pPanel;
		Ptr<CSculptPresetForm>		pForm;
		Ptr<CSculptInstance>		pSphere;
		Ptr<CSculptInstance>		pFirst;
		Ptr<CSculptInstance>		pSecond;
		Ptr<CSculptBase>			pBefore;
		size						uiSphere;

		s.Init();
		pForm = s.pPage->GetModifyPanel()->GetPresetForm();
		uiSphere = s.pPage->GetScene()->NumObjects();
		pSphere = s.pPage->AddObject(NULL, OPMalloc<CSculptObject>(MakeSculptBase(SP_Sphere), OPMalloc<CSculptModifiers>(), Ptr<CSculptMaterial>()), Ptr<CSculptInstance>());
		s.Select(pSphere);
		AssertTrue(pForm->GetParent().IsNull());
		pPanel = s.pPage->GetCreatePanel();
		pPanel->ShowKind(SculptGeneratorKind(SG_Tree));
		pPanel->SetSetting(MTS_Age, 5);
		pPanel->SetTyping(true);
		pFirst = TestSculptPresetsMake(&s);
		AssertTrue(pForm->GetParent().IsNotNull());
		AssertSize(0, s.pPage->GetScene()->NumMaterials());
		pSecond = TestSculptPresetsMake(&s);
		pBefore = pFirst->mpObject->mpBase;

		s.Select(pFirst, pSecond);
		TestSculptPresetsChoose(pForm, 2);
		TestSculptPresetsCheck(pFirst, 2, 5);
		TestSculptPresetsCheck(pSecond, 2, 5);
		AssertPointer(&pFirst->mpObject->GetMaterial(1), &pSecond->mpObject->GetMaterial(1));
		AssertSize(2, s.pPage->GetScene()->NumMaterials());
		AssertTrue(s.pPage->Undo());
		AssertPointer(&pBefore, &pFirst->mpObject->mpBase);
		AssertTrue(pFirst->mpObject->GetMaterial(0).IsNull());
		AssertTrue(pSecond->mpObject->GetMaterial(1).IsNull());
		AssertSize(0, s.pPage->GetScene()->NumMaterials());
		AssertTrue(s.pPage->Redo());
		TestSculptPresetsCheck(pSecond, 2, 5);

		//Chosen again, there's nothing to change: undo is still of the first.
		TestSculptPresetsChoose(pForm, 2);
		AssertTrue(s.pPage->Undo());
		AssertSize(0, s.pPage->GetScene()->NumMaterials());
		AssertTrue(s.pPage->Redo());

		AssertTrue(s.pPage->Save(szFile));
		pBefore = NULL;
		pSphere = NULL;
		pFirst = NULL;
		pSecond = NULL;
		AssertTrue(s.pPage->Open(szFile));
		TestSculptPresetsCheck(s.pPage->GetScene()->GetObjectAt(uiSphere + 1), 2, 5);
		TestSculptPresetsCheck(s.pPage->GetScene()->GetObjectAt(uiSphere + 2), 2, 5);
		AssertSize(2, s.pPage->GetScene()->NumMaterials());

		pPanel = NULL;
		pForm = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind of plant, or of climber, chosen in Create and made there, is
// that kind with its materials: a stem's and a leaf's, and a flower's if it
// has them.  Its sheets are drawn with those.  Choosing another kind is
// undone.  All are the same from a file.  A picture of them is written to
// the file szPicture's environment variable names.
//
//////////////////////////////////////////////////////////////////////////
static void TestSculptPresetsKinds(ESculptGenerator eGenerator, const char* szPicture)
{
	CFileUtil	cFileUtil;
	const char	szDirectory[] = "Output" _FS_ "SculptPlants";
	const char	szFile[] = "Output" _FS_ "SculptPlants" _FS_ "Plants.DRG";

	AssertTrue(cFileUtil.MakeDirs(true, szDirectory, NULL));
	ObjectsInit();
	{
		STestSculptStack			s;
		Ptr<CSculptCreatePanel>		pPanel;
		Ptr<CSculptInstance>		pPlant;
		Ptr<CMeshGenerator>			pSame;
		Ptr<CMesh>					pMesh;
		size						uiFirst;
		size						uiMaterials;
		uint64						auiHashes[16];
		int32						iKind;
		int32						iNumKinds;
		bool						bFlowers;

		s.Init();
		pSame = GetSculptKind(SculptGeneratorKind(eGenerator))->fMakeSource(LT_Transient);
		iNumKinds = pSame->NumPresets();
		AssertTrue(iNumKinds <= 16);
		uiFirst = s.pPage->GetScene()->NumObjects();
		uiMaterials = 0;
		pPanel = s.pPage->GetCreatePanel();
		pPanel->ShowKind(SculptGeneratorKind(eGenerator));
		pPanel->SetTyping(true);
		AssertSize(iNumKinds, pPanel->GetPresetForm()->GetBox()->NumItems());
		for (iKind = 0; iKind < iNumKinds; iKind++)
		{
			s.pPage->SetCurrent(Ptr<CSculptInstance>());
			TestSculptPresetsChoose(pPanel->GetPresetForm(), iKind);
			pPanel->GetPlaceField(0)->SetValue(iKind * 1.5 - 3.0);
			pPlant = TestSculptPresetsMake(&s);
			TestSculptPresetsAre(pPlant, iKind, pSame);
			bFlowers = pSame->MakePresetMaterial(LT_Transient, iKind, PSL_Petal).IsNotNull();
			uiMaterials += bFlowers ? 4 : 2;
			AssertSize(uiMaterials, s.pPage->GetScene()->NumMaterials());
			AssertBool(bFlowers, pPlant->mpObject->GetMaterial(PSL_Petal).IsNotNull());
			s.pPage->GetBaker()->BakeFine();
			pMesh = s.pPage->GetMeshEditor()->GetOutput();
			AssertTrue(pMesh->NumFaces() > 500);
			auiHashes[iKind] = TestSculptBaselineMeshHash(&pMesh);
			AssertBool(bFlowers, pMesh->mcMaterials.mapMaterials.Get(PSL_NumSlots + MGH_Petals)->GetImage(MI_Diffuse)->mpImage.IsNotNull());
		}
		if (getenv(szPicture) != NULL)
		{
			s.pPage->GetView()->GetDraw()->ZoomExtents();
			s.pWindow->Show();
			SavePNG(s.pWindow->GetCanvas()->ReadPixels(), getenv(szPicture));
		}

		//The last again, as another kind.
		TestSculptPresetsChoose(s.pPage->GetModifyPanel()->GetPresetForm(), 0);
		TestSculptPresetsAre(pPlant, 0, pSame);
		AssertTrue(s.pPage->Undo());
		TestSculptPresetsAre(pPlant, iNumKinds - 1, pSame);

		AssertTrue(s.pPage->Save(szFile));
		pPlant = NULL;
		pMesh = NULL;
		AssertTrue(s.pPage->Open(szFile));
		for (iKind = 0; iKind < iNumKinds; iKind++)
		{
			pPlant = s.pPage->GetScene()->GetObjectAt(uiFirst + iKind);
			TestSculptPresetsAre(pPlant, iKind, pSame);
			s.pPage->SetCurrent(pPlant);
			s.pPage->GetBaker()->BakeFine();
			pMesh = s.pPage->GetMeshEditor()->GetOutput();
			AssertTrue(auiHashes[iKind] == TestSculptBaselineMeshHash(&pMesh));
		}

		pPlant = NULL;
		pMesh = NULL;
		pSame = NULL;
		pPanel = NULL;
		s.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSculptPresets(void)
{
	BeginTests();

	TestSculptPresetsCreate();
	TestSculptPresetsModify();
	TestSculptPresetsKinds(SG_Plant, "SCULPT_PLANT_PICTURE");
	TestSculptPresetsKinds(SG_Climber, "SCULPT_CLIMBERS_PICTURE");

	TestStatistics();
}

