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
#ifndef __SCULPT_SCENE_H__
#define __SCULPT_SCENE_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/ColourARGB32.h"
#include "SceneViewLib/Turntable.h"
#include "SculptBase.h"
#include "SculptGraph.h"
#include "SculptModifiers.h"


#define SCULPT_SCENE_NAME		"Sculpt"	//What the object a Sculpt file holds, the scene, is called.
#define SCULPT_TEXELS_PER_UNIT	128.0f		//How dense a baked image is, a new material's too.
#define SCULPT_LARGEST_IMAGE	2048		//A new material's largest image, texels a side.
#define SCULPT_DENSITY_LEAST	0.01f		//The Output node's Texels per Unit is from this
#define SCULPT_DENSITY_MOST		4096.0f		//to this,
#define SCULPT_IMAGE_LEAST		128			//and its Largest Image from this: a page of an unwrap's layout, and a little.
#define SCULPT_IMAGE_MOST		8192		//At most 716 MB, with its bump image and smaller sizes.
#define SCULPT_OBJECT_COLOURS	12			//How many colours new objects are given in turn (SculptObjectColour).
#define SCULPT_VIEWS			4			//A scene's views: Max's Top, Front, Left and Perspective, from the top left, across.
#define SCULPT_VIEW_FIRST		3			//The one that's active to begin with, the Perspective.  Both are as the page's CSceneViews have them (SculptPageViews.cpp).
#define SCULPT_MATERIAL_FILE	" Material.DRG"	//What Export Material suggests, after the Sculpt file's name.

//The schema Sculpt's files, and the materials' files it exports, are of (StandardLib's objects.md, "Files hold their
//schema"; SetSculptSchemaIdentity).  The major version is the classes': raise it with any change to a class a file may
//hold (a field gained, lost, moved or changed, a Save's version, or what a field means), and write the database
//evolver's rule with it, as a file of another major version fails to open.  The minor version is Sculpt's own: raise
//it when Sculpt does something else with the same classes; a file of another minor version still opens.
#define SCULPT_SCHEMA_NAME		"Sculpt"
#define SCULPT_SCHEMA_MAJOR		10	//2: the Displacement moved onto the Output node.  3: the scene's classes.  4: colours, pivots and images' sizes.  5: a cavity has no shape of its own.  6: compounds take the place of the panel's four shapes.  7: an object has a material for each of its slots.  8: a material may be two sided, and a leaf has its faces once.  9: a scene has four views.  10: a collection has no subroot flag.
#define SCULPT_SCHEMA_MINOR		0


//A material: a name, its graph (its nodes where they were, its Displacement on its Output node), and how large the
//image baked of it for an object is: so many texels a unit, or as many as fit if that's more than so many a side.  2-Sided, as Max's
//is, draws the backs of its faces too: a leaf's are whatever it says (CSculptBase::IsSheetTwoSided).
class CSculptMaterial : public CObject
{
CONSTRUCTABLE(CSculptMaterial);
DESTRUCTABLE(CSculptMaterial);
public:
	CChars				mszName;
	Ptr<CSculptGraph>	mpGraph;
	float32				mfTexelsPerUnit;
	int32				miLargestImage;
	bool				mbTwoSided;

	void	Init(const char* szName, Ptr<CSculptGraph> pGraph);
	void	Class(void) override;
	void	Free(void) override;
};


//What objects share, Max's object to its node: a base, the user's modifiers stacked on it (values never changed once
//made, as a base's aren't) and its materials.  Two CSculptInstances of one CSculptObject are Max's instances.
//
//It has a material for each of its base's slots (CSculptBase::NumSlots), most having one.  The list is as long as its last slot
//with a material, NULL for one before it with none, and is left as it is if the base is given fewer slots.
class CSculptObject : public CObject
{
CONSTRUCTABLE(CSculptObject);
DESTRUCTABLE(CSculptObject);
public:
	Ptr<CSculptBase>				mpBase;
	Ptr<CSculptModifiers>			mpModifiers;
	Ptr<CArray<CSculptMaterial>>	mpMaterials;  //Pointed to, as CSculptScene's lists are.

	void	Init(void);
	void	Init(Ptr<CSculptBase> pBase, Ptr<CSculptModifiers> pModifiers, Ptr<CSculptMaterial> pMaterial);  //pMaterial is the first slot's.
	void	Class(void) override;
	void	Free(void) override;

	Ptr<CSculptObject>		Copy(void);
	int32					NumSlots(void);
	Ptr<CSculptMaterial>	GetMaterial(int32 iSlot = 0);  //NULL for none.
	void					SetMaterial(int32 iSlot, Ptr<CSculptMaterial> pMaterial);
	bool					HasMaterial(CSculptMaterial* pcMaterial);  //In some slot.
	bool					HasAnyMaterial(void);
};


class CSculptInstance;


//Where a CSculptInstance is and its pivot: the five of its fields a transform changes, of which a step keeps two
//(CSculptPlaceEdit).
struct SSculptPlace
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sRotation;
	SFloat32Vec3	sScale;
	SFloat32Vec3	sPivotPosition;
	SFloat32Vec3	sPivotRotation;

	void	Get(CSculptInstance* pcInstance);
	void	Set(CSculptInstance* pcInstance);
	bool	IsSame(SSculptPlace* psOther);
};


//An object of the scene, what Max calls a node and the interface calls an object: a name, which
//two may share, its CSculptObject, its parent (NULL for the world), where it is (a position, a rotation as three
//angles in radians, Max's Euler XYZ, and a scale, kept as typed rather than as a matrix, as Max keeps them), its
//flags, the colour it's drawn in with no material, and its pivot, a position and a rotation in the object's own space:
//what the transform tools turn and scale it about, and its own axes (CSculptTransform).  Nothing drawn reads the pivot.
class CSculptInstance : public CObject
{
CONSTRUCTABLE(CSculptInstance);
DESTRUCTABLE(CSculptInstance);
public:
	CChars					mszName;
	Ptr<CSculptObject>		mpObject;
	Ptr<CSculptInstance>	mpParent;
	SFloat32Vec3			msPosition;
	SFloat32Vec3			msRotation;
	SFloat32Vec3			msScale;
	bool					mbHidden;
	bool					mbFrozen;
	bool					mbCastShadows;
	bool					mbReceiveShadows;
	ARGB32					muiColour;
	SFloat32Vec3			msPivotPosition;
	SFloat32Vec3			msPivotRotation;

	void	Init(const char* szName, Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent);
	void	Class(void) override;
	void	Free(void) override;

	Ptr<CSculptInstance>	CopyAs(Ptr<CSculptObject> pObject, Ptr<CSculptInstance> pParent);  //One like it, its name with it, of pObject and under pParent.
	bool	IsAtOrUnder(CSculptInstance* pcOther);  //It is pcOther, or hangs from it, however far down.
	void	GetLocalMatrix(SFloat4x4* psDest);
	void	GetWorldMatrix(SFloat4x4* psDest);
	void	SetPlace(SFloat4x4* psLocal);
	bool	PlaceUnder(Ptr<CSculptInstance> pParent);  //Placed from pParent, or from the world for NULL, where it is in the world.  False, and as it was, for a parent that's flat.
};


//One of the scene's views, as Max's viewports are: where it is and its kind, how what's in it is drawn, and whether it shows
//its grid.
class CSculptView : public CObject
{
CONSTRUCTABLE(CSculptView);
DESTRUCTABLE(CSculptView);
public:
	STurntable	msView;
	int32		miShading;  //An ERenderShading: 0 is lit, as an object with its material is.
	bool		mbEdges;  //Its meshes' edges are drawn over them.
	bool		mbGrid;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//What the Settings tab shows of a scene.  The page's own are set in the scene as it's saved.
struct SSculptShown
{
	int32			iShow;  //An ESculptShow.
	int32			iSamples;
	float32			fRelief;
	SFloat32Vec3	sLight;

	bool	IsSame(SSculptShown* psOther);
};


//What a Sculpt file holds and the editor saves: the objects, in the order they were made, and the
//materials; and what is the scene's until a later step gives it a home, the Settings tab's Show, Samples, Relief and
//light, and its SCULPT_VIEWS views.  It's the named object of the file (WriteNamedObjectFile), held by the root: the page keeps one
//from the start, and a file read takes its place.  A file of another major version doesn't open until SculptEvolver
//brings it over.  A file that holds a material alone (ProceduralLib's WriteSolidMaterial) is opened too, as a graph
//to arrange.  The lists are pointed to, not embedded, so a scene the evolver makes from an older file has them made
//as any scene's are.
class CSculptScene : public CObject
{
CONSTRUCTABLE(CSculptScene);
DESTRUCTABLE(CSculptScene);
public:
	Ptr<CArray<CSculptInstance>>	mpObjects;
	Ptr<CArray<CSculptMaterial>>	mpMaterials;
	int32							miShow;  //An ESculptShow.
	int32							miSamples;
	float32							mfRelief;
	SFloat32Vec3					msLight;
	Ptr<CArray<CSculptView>>		mpViews;  //None until MakeViews.
	int32							miActiveView;
	bool							mbOneView;  //The active one fills the window, as Alt+W has it.

	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;

	size					NumObjects(void);
	Ptr<CSculptInstance>	GetObjectAt(size uiIndex);  //NULL past the last.
	CSculptInstance*		GetPlainAt(size uiIndex);  //The same, held by nothing but the scene: for a walk over every object.
	void					GetAll(CArray<CSculptInstance>* papAll);  //The objects, and their compounds' operands, each after its compound.
	size					NumMaterials(void);
	Ptr<CSculptMaterial>	GetMaterialAt(size uiIndex);
	size					FindMaterial(Ptr<CSculptMaterial> pMaterial);  //ARRAY_ELEMENT_NOT_FOUND for one that isn't.
	Ptr<CSculptMaterial>	GetMaterialNamed(const char* szName);  //The first, NULL for none.
	void					GetShown(SSculptShown* psDest);
	void					SetShown(SSculptShown* psShown);
	void					MakeViews(STurntable* psView);
	void					NewObjectName(const char* szKind, CChars* pszDest);
	void					NewObjectNameLike(const char* szName, CChars* pszDest);
	void					NewMaterialName(const char* szKind, CChars* pszDest);
	void					NewMaterialNameLike(const char* szName, CChars* pszDest);
};


ARGB32	SculptObjectColour(size uiIndex);  //The colour of the object made when a scene has uiIndex of them, the palette's in turn.
void	AddSculptConstructors(void);  //For every class a Sculpt file may hold.
void	SetSculptSchemaIdentity(void);  //Before a Sculpt file or one of its materials' is read or written: a page's Init calls it.
void	SculptExportFilename(const char* szSculptFile, CChars* pszDest, const char* szWhat = SCULPT_MATERIAL_FILE);


#endif // __SCULPT_SCENE_H__

