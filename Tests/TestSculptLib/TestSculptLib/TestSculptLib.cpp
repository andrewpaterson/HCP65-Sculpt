// TestSculptLib.cpp : Defines the entry point for the console application.
//
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestSculptGraph(void);
void TestSculptNodes(void);
void TestSculptJob(void);
void TestSculptQueue(void);
void TestSculptBaseline(void);
void TestSculptPage(void);
void TestSculptModifiers(void);
void TestSculptDisplacement(void);
void TestSculptEvolve(void);
void TestSculptScene(void);
void TestSculptBuilder(void);
void TestSculptReads(void);
void TestSculptFiles(void);
void TestSculptHistory(void);
void TestSculptInputs(void);
void TestSculptSelect(void);
void TestSculptTransform(void);
void TestSculptClone(void);
void TestSculptCollapse(void);
void TestSculptCompound(void);
void TestSculptTools(void);
void TestSculptArrange(void);
void TestSculptExport(void);
void TestSculptOperands(void);
void TestSculptMaterials(void);
void TestSculptPrimitive(void);
void TestSculptGenerator(void);
void TestSculptTree(void);
void TestSculptSurrounded(void);
void TestSculptScatter(void);
void TestSculptTileRepeater(void);
void TestSculptTileSays(void);
void TestSculptMapsNumbers(void);
void TestSculptMapsDrawn(void);
void TestSculptMapsSlots(void);
void TestSculptMapsTile(void);
void TestSculptMapsWaits(void);
void TestSculptMaterialFormFollowed(void);
void TestSculptMaterialFormChanged(void);
void TestSculptMaterialFormLinked(void);
void TestSculptMaterialFormSlots(void);
void TestSculptGrown(void);
void TestSculptPresets(void);
void TestSculptSlots(void);
void TestSculptCreate(void);
void TestSculptLayout(void);
void TestSculptToolbar(void);
void TestSculptAutoBackup(void);
void TestSculptViews(void);
void TestSculptExplorer(void);
void TestTransientTools(void);


//A test of the suite, by its name.
struct STestSculpt
{
	const char*	szName;
	void		(*fTest)(void);
};


static STestSculpt	gasTests[] =
{
	{ "TestSculptGraph", TestSculptGraph },
	{ "TestSculptNodes", TestSculptNodes },
	{ "TestSculptJob", TestSculptJob },
	{ "TestSculptQueue", TestSculptQueue },
	{ "TestSculptBaseline", TestSculptBaseline },
	{ "TestSculptPage", TestSculptPage },
	{ "TestSculptModifiers", TestSculptModifiers },
	{ "TestSculptDisplacement", TestSculptDisplacement },
	{ "TestSculptEvolve", TestSculptEvolve },
	{ "TestSculptScene", TestSculptScene },
	{ "TestSculptBuilder", TestSculptBuilder },
	{ "TestSculptReads", TestSculptReads },
	{ "TestSculptFiles", TestSculptFiles },
	{ "TestSculptHistory", TestSculptHistory },
	{ "TestSculptInputs", TestSculptInputs },
	{ "TestSculptSelect", TestSculptSelect },
	{ "TestSculptTransform", TestSculptTransform },
	{ "TestSculptClone", TestSculptClone },
	{ "TestSculptCollapse", TestSculptCollapse },
	{ "TestSculptCompound", TestSculptCompound },
	{ "TestSculptTools", TestSculptTools },
	{ "TestSculptArrange", TestSculptArrange },
	{ "TestSculptExport", TestSculptExport },
	{ "TestSculptOperands", TestSculptOperands },
	{ "TestSculptMaterials", TestSculptMaterials },
	{ "TestSculptPrimitive", TestSculptPrimitive },
	{ "TestSculptGenerator", TestSculptGenerator },
	{ "TestSculptTree", TestSculptTree },
	{ "TestSculptSurrounded", TestSculptSurrounded },
	{ "TestSculptScatter", TestSculptScatter },
	{ "TestSculptTileRepeater", TestSculptTileRepeater },
	{ "TestSculptTileSays", TestSculptTileSays },
	{ "TestSculptMapsNumbers", TestSculptMapsNumbers },
	{ "TestSculptMapsDrawn", TestSculptMapsDrawn },
	{ "TestSculptMapsSlots", TestSculptMapsSlots },
	{ "TestSculptMapsTile", TestSculptMapsTile },
	{ "TestSculptMapsWaits", TestSculptMapsWaits },
	{ "TestSculptMaterialFormFollowed", TestSculptMaterialFormFollowed },
	{ "TestSculptMaterialFormChanged", TestSculptMaterialFormChanged },
	{ "TestSculptMaterialFormLinked", TestSculptMaterialFormLinked },
	{ "TestSculptMaterialFormSlots", TestSculptMaterialFormSlots },
	{ "TestSculptGrown", TestSculptGrown },
	{ "TestSculptPresets", TestSculptPresets },
	{ "TestSculptSlots", TestSculptSlots },
	{ "TestSculptCreate", TestSculptCreate },
	{ "TestSculptLayout", TestSculptLayout },
	{ "TestSculptToolbar", TestSculptToolbar },
	{ "TestSculptAutoBackup", TestSculptAutoBackup },
	{ "TestSculptViews", TestSculptViews },
	{ "TestSculptExplorer", TestSculptExplorer },
	{ "TestTransientTools", TestTransientTools },
};


//////////////////////////////////////////////////////////////////////////
//
// Every test, or only those named (TestSculptLib.exe TestSculptPage
// TestSculptJob), so that several runs, each in a folder of its own, can
// share the suite.  A name that's no test's fails.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	int		iResult;
	int		iRun;
	int		i;
	size	uiTest;
	bool	bRun;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	NumberInit();

	iRun = 0;
	for (uiTest = 0; uiTest < sizeof(gasTests) / sizeof(gasTests[0]); uiTest++)
	{
		bRun = (argc <= 1);
		for (i = 1; i < argc; i++)
		{
			bRun |= (strcmp(argv[i], gasTests[uiTest].szName) == 0);
		}
		if (bRun)
		{
			gasTests[uiTest].fTest();
			iRun++;
		}
	}

	NumberKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	if ((argc > 1) && (iRun != argc - 1))
	{
		printf("%d tests were named and %d run.\n", argc - 1, iRun);
		return 1;
	}
	return iResult;
}

