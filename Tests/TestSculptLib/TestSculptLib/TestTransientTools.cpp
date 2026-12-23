#include "BaseLib/Chars.h"
#include "StandardLib/Objects.h"
#include "SculptLib/SculptQueue.h"
#include "SculptLib/SculptSelection.h"
#include "SculptLib/SculptTool.h"
#include "SculptLib/SculptTransformTool.h"
#include "SculptLib/SculptCloneDialog.h"
#include "SculptLib/SculptClones.h"
#include "SculptLib/SculptBuilder.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("Tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: Sculpt's queue and the builder of its drawn scene.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();
	ObjectsInit();

	szWrong.Init();
	CheckTransientClass<CSculptQueue>("CSculptQueue", &szWrong);
	CheckTransientClass<CSculptBuilder>("CSculptBuilder", &szWrong);
	CheckTransientClass<CSculptBuilt>("CSculptBuilt", &szWrong);
	CheckTransientClass<CSculptPlaced>("CSculptPlaced", &szWrong);
	CheckTransientClass<CSculptSelection>("CSculptSelection", &szWrong);
	CheckTransientClass<CSculptSelectTool>("CSculptSelectTool", &szWrong);
	CheckTransientClass<CSculptTransformTool>("CSculptTransformTool", &szWrong);
	CheckTransientClass<CSculptTransform>("CSculptTransform", &szWrong);
	CheckTransientClass<CSculptClones>("CSculptClones", &szWrong);
	CheckTransientClass<CSculptCloneDialog>("CSculptCloneDialog", &szWrong);
	CheckTransientClass<CSculptOperandTool>("CSculptOperandTool", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	TestStatistics();
}
