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
void TestTransientTools(void);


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
	TestSculptJob();
	TestSculptQueue();
	TestSculptBaseline();
	TestSculptPage();
	TestSculptModifiers();
	TestSculptDisplacement();
	TestSculptEvolve();
	TestSculptScene();
	TestSculptBuilder();
	TestSculptReads();
	TestSculptFiles();
	TestSculptHistory();
	TestSculptInputs();
	TestTransientTools();

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

