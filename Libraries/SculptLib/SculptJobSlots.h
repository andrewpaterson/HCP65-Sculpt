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
#ifndef __SCULPT_JOB_SLOTS_H__
#define __SCULPT_JOB_SLOTS_H__
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/SolidTexture.h"
#include "ProceduralLib/MeshGenerator.h"


class CSculptJob;


//What one material slot of a job's object is baked with, for an object of several (CSculptJob::mapSlots).
class CSculptJobSlot : public CObject
{
CONSTRUCTABLE(CSculptJobSlot);
DESTRUCTABLE(CSculptJobSlot);
public:
	Ptr<CSolidTexture>	mpTexture;  //NULL for a slot with no material.
	Ptr<CSolidTexture>	mpDisplacing;  //Its material's surface, whose height a Displace modifier moves its faces by.
	float32				mfTexelsPerUnit;  //As CSculptJob's, and so is its largest image.
	int32				miLargestImage;
	bool				mbTwoSided;

	void	Init(Ptr<CSolidTexture> pTexture, Ptr<CSolidTexture> pDisplacing, float32 fTexelsPerUnit, int32 iLargestImage, bool bTwoSided);
	void	Class(void) override;
	void	Free(void) override;
};


//A job another reads what's made by (CSculptJob::mapRead), for one of the reads of its base.
class CSculptRead : public CObject
{
CONSTRUCTABLE(CSculptRead);
DESTRUCTABLE(CSculptRead);
public:
	Ptr<CSculptJob>	mpJob;
	size			muiRead;  //Which of its base's reads (CSculptBase::GetRead).
	SFloat4x4		msPlace;  //From its mesh's space to the reader's, for an SR_Placed one; nothing's moved for another.

	void	Init(Ptr<CSculptJob> pJob, size uiRead, SFloat4x4* psPlace);
	void	Class(void) override;
	void	Free(void) override;
};


//The faces of a mesh that are of one slot, as a mesh of their own to unwrap and bake: their corners and corner normals, in the
//mesh's order, and which face of the mesh each is.
//Design page: Docs/sculpt/design.md
class CSculptSlotPart : public CObject
{
CONSTRUCTABLE(CSculptSlotPart);
DESTRUCTABLE(CSculptSlotPart);
protected:
	Ptr<CMesh>		mpPart;
	CArrayInt		maiFaces;

public:
	void			Init(void);
	void			Init(CMesh* pcMesh, int32 iSlot);
	void			Class(void) override;
	void			Free(void) override;

	Ptr<CMesh>		GetMesh(void) const;
	void			GiveUVs(CMesh* pcMesh, CMesh* pcUnwrapped);  //pcMesh's faces have pcUnwrapped's UVs: the part with some.
	void			TakeUVs(CMesh* pcMesh);  //The part's faces have those pcMesh's have, which has some.

	//Every face is of a slot: the first, if it's of none or of one there isn't.  One of a sheet of pcGenerator's (NULL for none) stays
	//of it, or its UVs in it lost, is of the sheet's slot.
	static void		MakeSlots(CMesh* pcMesh, int32 iNumSlots, CMeshGenerator* pcGenerator);
	static void		UseFirstSlot(CMesh* pcMesh);  //Every face is of it.

protected:
	void			CopyNormals(CMesh* pcMesh);
};


#endif // __SCULPT_JOB_SLOTS_H__

