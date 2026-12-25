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
#ifndef __SCULPT_MAPS_H__
#define __SCULPT_MAPS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Jobs.h"
#include "StandardLib/Array.h"
#include "SupportLib/Image.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/SolidTexture.h"
#include "SculptExport.h"


#define SCULPT_MAPS_FILE	"PNG"	//The images' extension.


//An image of a material on an object, for another program to make the material of.
enum ESculptMap
{
	SMP_Colour,
	SMP_Height,		//16 bits, black the lowest there is and white the highest.
	SMP_Normals,	//As CMeshBake's: x, y and z, each from -1 at 0 to 1 at 255.
	SMP_Shine,
	SMP_Gloss,
	SMP_Glow,

	SMP_NumMaps,
};


//Which maps Export Maps writes, and how many texels their longer side is.
struct SSculptMapsOptions
{
	int32	iSize;
	bool	abMaps[SMP_NumMaps];

	void	Init(void);  //All of them, 1024.
	bool	HasAny(void) const;
};


//What one image is baked from: a mesh whose UV layer 0 covers the image, and the texture on it.  An object has one for each of its
//slots that has a material and faces, and for each of its sheets (CSculptJob::DescribeMaps).
class CSculptMapsPart : public CObject
{
CONSTRUCTABLE(CSculptMapsPart);
DESTRUCTABLE(CSculptMapsPart);
public:
	Ptr<CMesh>			mpMesh;
	Ptr<CSolidTexture>	mpTexture;
	int32				miMeshSlot;  //Whose it is (CSculptBase::NumMeshSlots).
	int32				miAcross;  //The image is this much across for this much down.
	int32				miDown;

	void	Init(Ptr<CMesh> pMesh, Ptr<CSolidTexture> pTexture, int32 iMeshSlot, int32 iAcross, int32 iDown);
	void	Class(void) override;
	void	Free(void) override;
};


//What File's Export Maps writes: one object's materials as images, a PNG each, at a size of their own.  They're baked again for it, from the
//mesh the object is drawn with, through that mesh's UVs, so they fit the object if it's exported too.  A tile's are of the tile
//(ProceduralLib's CMeshTile), covering the whole image.
//
//The page keeps it as it does a CSculptExport, until everything's made whole.
//
//A file's name is what was chosen, then the slot's name for an object of several, then the map's: Oak_Bark_Colour.png (GetMapFilename).
//Beside the heights is a text file of what their black and white are.
//Design page: Docs/sculpt/design.md
class CSculptMapsExport : public CSculptExport
{
CONSTRUCTABLE(CSculptMapsExport);
DESTRUCTABLE(CSculptMapsExport);
protected:
	Ptr<CSculptInstance>	mpInstance;
	SSculptMapsOptions		msOptions;
	CJobs*					mpcJobs;  //What bakes the rows, NULL for the caller's thread.  They outlive it.

public:
	void			Init(const char* szFilename, Ptr<CSculptInstance> pInstance, SSculptMapsOptions* psOptions, ESculptShow eShow, CJobs* pcJobs);
	void			Class(void) override;
	void			Free(void) override;

	bool			Write(CSculptBuilder* pcBuilder, CSculptScene* pcScene) override;

	static const char*	GetMapName(ESculptMap eMap);
	static void		GetMapFilename(CChars* pszDest, const char* szChosen, CSculptBase* pcBase, int32 iMeshSlot, ESculptMap eMap);  //iMeshSlot may have no image.
	static void		GetHeightsFilename(CChars* pszDest, const char* szChosen, CSculptBase* pcBase);
	static void		FindFiles(CArrayChars* paszDest, const char* szChosen, CSculptBase* pcBase, SSculptMapsOptions* psOptions);  //Those it may write that are there already.

protected:
	bool			WritePart(CSculptMapsPart* pcPart, CSculptBase* pcBase, CChars* pszHeights);
	void			GetPartSize(CSculptMapsPart* pcPart, int32* piWidth, int32* piHeight);
	bool			WriteColourAndNormals(CSculptMapsPart* pcPart, CSculptBase* pcBase, int32 iWidth, int32 iHeight);
	bool			WriteNumbers(CSculptMapsPart* pcPart, CSculptBase* pcBase, int32 iWidth, int32 iHeight);
	bool			WriteHeights(CSculptMapsPart* pcPart, CSculptBase* pcBase, int32 iWidth, int32 iHeight, CChars* pszHeights);
	bool			WriteImage(Ptr<CImage> pImage, CSculptBase* pcBase, int32 iMeshSlot, ESculptMap eMap);
	Ptr<CImage>		BakeHeights(CSculptMapsPart* pcPart, int32 iWidth, int32 iHeight, float32* pfLowest, float32* pfHighest);
};


#endif // __SCULPT_MAPS_H__

