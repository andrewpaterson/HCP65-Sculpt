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
#include "BaseLib/Logger.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "SculptLib/SculptScene.h"
#include "SculptLib/SculptEvolve.h"


//////////////////////////////////////////////////////////////////////////
//
// SculptEvolver <file>...: Sculpt's database evolver program (StandardLib's
// evolver.md, "Making an evolver program").  Each Sculpt file, or material
// Sculpt exported, of the major version before Sculpt's is evolved to it
// in place, the file as it was kept beside it (EvolveSculptFile).  Each
// is evolved with nothing else in memory.  The exit code is how many
// files weren't evolved, or 255 for more, as a POSIX one is a byte.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	CChars	szMessage;
	int		i;
	int		iFailed;

	if (argc < 2)
	{
		printf("SculptEvolver <file>...\n");
		printf("Evolves each Sculpt file, or material Sculpt exported, from version %d to version %d, keeping it as it was as its name and .v%d.\n", SCULPT_SCHEMA_MAJOR - 1, SCULPT_SCHEMA_MAJOR, SCULPT_SCHEMA_MAJOR - 1);
		return 1;
	}

	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	iFailed = 0;
	for (i = 1; i < argc; i++)
	{
		if (!EvolveSculptFile(argv[i], &szMessage))
		{
			iFailed++;
		}
		printf("%s: %s\n", argv[i], szMessage.Text());
		szMessage.Kill();
	}

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
	return (iFailed > 255) ? 255 : iFailed;
}
