#include "BaseLib/Chars.h"
#include "StandardLib/Objects.h"
#include "SculptLib/SculptBaker.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("The tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: Sculpt's bake thread.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();
	ObjectsInit();

	szWrong.Init();
	CheckTransientClass<CSculptBaker>("CSculptBaker", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	TestStatistics();
}
