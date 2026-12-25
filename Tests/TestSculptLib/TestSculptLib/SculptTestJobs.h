/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSculptLib

Codaphela TestSculptLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSculptLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSculptLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SCULPT_TEST_JOBS_H__
#define __SCULPT_TEST_JOBS_H__
#include "SupportLib/Image.h"
#include "SupportLib/Material.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshModifier.h"
#include "SupportLib/SolidTexture.h"
#include "SculptLib/SculptJob.h"


//How many times longer the tests wait for a thread: under ThreadSanitizer (BASELIB_TSAN, GCC's __SANITIZE_THREAD__) a
//displaced job at the smallest cell, 8 s in Release, outlasted a wait of 300.
#if defined(__SANITIZE_THREAD__)
#define TEST_SCULPT_WAIT_SCALE		100
#else
#define TEST_SCULPT_WAIT_SCALE		1
#endif


//Jobs described as Sculpt's page describes them, and what they make, for TestSculptJob.cpp's tests and
//TestSculptQueue.cpp's (the bodies are TestSculptJob.cpp's, the hashes TestSculptBaseline.cpp's).
Ptr<CSculptJob>		TestSculptJobDescribed(Ptr<CSolidTexture> pTexture, float32 fTexelsPerUnit, float32 fRelief = 1.0f, ESculptBakeNormals eNormals = SBN_None);
Ptr<CSculptJob>		TestSculptJobDisplaced(Ptr<CSolidTexture> pTexture, float32 fAmount, float32 fSmallest);
Ptr<CSculptJob>		TestSculptJobUnion(Ptr<CSolidTexture> pTexture);
Ptr<CImage>			TestSculptJobImage(Ptr<CSculptJob> pBake, EMaterialImage eImage = MI_Diffuse);
bool				TestSculptJobSameImage(Ptr<CImage> pFirst, Ptr<CImage> pSecond);
bool				TestSculptJobBegun(Ptr<CSculptJob> pBake);  //Waits for a maker to have begun it.  False if none has in ten seconds, TEST_SCULPT_WAIT_SCALE times that.
bool				TestSculptJobWait(Ptr<CSculptJob> pBake);
Ptr<CMeshModifier>	TestSculptJobListed(const char* szClassName, float64 fSize);
uint64				TestSculptBaselineMeshHash(CMesh* pcMesh);
uint64				TestSculptBaselineImageHash(Ptr<CImage> pImage);


#endif // __SCULPT_TEST_JOBS_H__
