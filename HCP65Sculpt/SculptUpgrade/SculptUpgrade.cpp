/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65Sculpt

Codaphela HCP65Sculpt is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65Sculpt is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65Sculpt.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "SculptLib/SculptUpgrade.h"


//////////////////////////////////////////////////////////////////////////
//
// SculptUpgrade <file>...: each Sculpt file or material's written before
// y was up (HCP65-Sculpt's EditorPlan.txt F7 and F8) is turned to y up
// and written again, the file as it was kept beside it with ".zup" after
// its name.  A file written since, or that isn't one, is left as it is.
// Each file is read with nothing else in memory.  The exit code is how
// many files failed.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	ESculptUpgrade	eResult;
	CChars			szMessage;
	int				i;
	int				iFailed;

	if (argc < 2)
	{
		printf("SculptUpgrade <file>...\n");
		printf("Turns each Sculpt file or material written before y was up to y up and writes it again; as it was, it's kept as its name and " SCULPT_UPGRADE_KEPT ".\n");
		return 1;
	}

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	iFailed = 0;
	for (i = 1; i < argc; i++)
	{
		ObjectsInit();
		eResult = SculptUpgradeFile(argv[i], &szMessage);
		printf("%s\n", szMessage.Text());
		szMessage.Kill();
		ObjectsFlush();
		ObjectsKill();
		if ((eResult == SU_Failed) || (eResult == SU_NotSculpt))
		{
			iFailed++;
		}
	}

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	return iFailed;
}

