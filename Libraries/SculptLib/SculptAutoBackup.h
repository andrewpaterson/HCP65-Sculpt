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
#ifndef __SCULPT_AUTO_BACKUP_H__
#define __SCULPT_AUTO_BACKUP_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SculptGeneralPage.h"
#include "SculptPage.h"


#define SCULPT_BACKUP_NAME		"AutoBackup"	//The files are AutoBackup01.DRG, the newest, AutoBackup02.DRG...
#define SCULPT_BACKUP_BUSY		500				//Milliseconds until it looks again at a tool that was part way through something.


//Backs up unsaved work, as Max's Auto Backup does: a copy of the scene in the user's folder (SUF_Backups) at every interval, the
//newest few kept.  The scene stays unsaved, and its own file isn't touched.
//
//Tick is given the time, in milliseconds, and says how long until it's to be called again, -1 if there's nothing to wait for.  The interval
//is from when there was first something to back up, so none is written of a scene with nothing changed since the last.  It waits while a tool
//is part way through something.
//
//The newest is always 01: each is written under a name of its own, and only then do the others move along one, the oldest going.  So
//there's nothing to remember between runs, and one that can't be written takes none of the others with it.  That's said on the page's
//line of help (CSculptPage::ShowNotice), and it's tried again at the next interval.
//Design page: Docs/sculpt/design.md
class CSculptAutoBackup : public CObject
{
CONSTRUCTABLE(CSculptAutoBackup);
DESTRUCTABLE(CSculptAutoBackup);
protected:
	Ptr<CSculptPage>	mpPage;
	CChars				mszFolder;  //Empty for nowhere: there are none.
	bool				mbOn;
	int32				miFiles;
	int32				miMinutes;
	int64				miSince;  //When there was first something to back up, or the last that couldn't be written; -1 for nothing.
	bool				mbWritten;  //One has been,
	int64				miChanges;  //of the history's changes then (CSculptHistory::GetChanges),
	SSculptShown		msShown;  //and what was shown.

public:
	void	Init(Ptr<CSculptPage> pPage, const char* szFolder);
	void	Class(void) override;
	void	Free(void) override;

	void	SetSettings(SSculptSettings* psSettings);
	int32	Tick(int64 iNow);

protected:
	bool	IsWanted(void);
	int32	GetInterval(void) const;  //In milliseconds.
	bool	Write(void);
	void	GetFile(int32 iFile, CChars* pszDest);
};


#endif // __SCULPT_AUTO_BACKUP_H__

