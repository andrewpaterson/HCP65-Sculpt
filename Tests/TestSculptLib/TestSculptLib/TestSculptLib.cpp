// TestSculptLib.cpp : Defines the entry point for the console application.
//
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestSculptGraph(void);
void TestSculptNodes(void);
void TestSculptBake(void);
void TestSculptPage(void);
void TestSculptUpgrade(void);
void TestSculptModifiers(void);
void TestSculptDisplacement(void);
void TestSculptInputs(void);


int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	TestSculptGraph();
	TestSculptNodes();
	TestSculptBake();
	TestSculptPage();
	TestSculptUpgrade();
	TestSculptModifiers();
	TestSculptDisplacement();
	TestSculptInputs();

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

