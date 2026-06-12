#include "stdafx.h"
#define API
#include "..\zip30\zip.h"
#include "..\zip30\api.h"
#include "CZip.h"

extern int WINAPI DummyPassword(LPSTR p, int n, LPCSTR m, LPCSTR name);
extern int WINAPI DummyPrint(char far *buf, unsigned long size);
extern int WINAPI DummyComment(char far *szBuf);

CZip::CZip()
{
	hZUF = GlobalAlloc(GPTR, (DWORD)sizeof(ZIPUSERFUNCTIONS));
	if (!hZUF)
	{
		return;
	}
	lpZipUserFunctions = (LPZIPUSERFUNCTIONS)GlobalLock(hZUF);

	if (!lpZipUserFunctions)
	{
		GlobalFree(hZUF);
	}
	lpZipUserFunctions->print = &DummyPrint;
	lpZipUserFunctions->password = &DummyPassword;
	lpZipUserFunctions->comment = &DummyComment;

	ZpInit(lpZipUserFunctions);

	ZpOpt.fSuffix = FALSE;        /* include suffixes (not yet implemented) */
	ZpOpt.fEncrypt = FALSE;       /* true if encryption wanted */
	ZpOpt.fSystem = FALSE;        /* true to include system/hidden files */
	ZpOpt.fVolume = FALSE;        /* true if storing volume label */
	ZpOpt.fExtra = FALSE;         /* true if including extra attributes */
	ZpOpt.fNoDirEntries = FALSE;  /* true if ignoring directory entries */
	ZpOpt.fVerbose = FALSE;       /* true if full messages wanted */
	ZpOpt.fQuiet = FALSE;         /* true if minimum messages wanted */
	ZpOpt.fCRLF_LF = FALSE;       /* true if translate CR/LF to LF */
	ZpOpt.fLF_CRLF = FALSE;       /* true if translate LF to CR/LF */
	ZpOpt.fJunkDir = FALSE;       /* true if junking directory names */
	ZpOpt.fGrow = FALSE;          /* true if allow appending to zip file */
	ZpOpt.fForce = FALSE;         /* true if making entries using DOS names */
	ZpOpt.fMove = FALSE;          /* true if deleting files added or updated */
	ZpOpt.fUpdate = FALSE;        /* true if updating zip file--overwrite only
								  if newer */
	ZpOpt.fFreshen = FALSE;       /* true if freshening zip file--overwrite only */
	ZpOpt.fJunkSFX = FALSE;       /* true if junking sfx prefix*/
	ZpOpt.fLatestTime = FALSE;    /* true if setting zip file time to time of
								  latest file in archive */
	ZpOpt.fComment = FALSE;       /* true if putting comment in zip file */
	ZpOpt.fOffsets = FALSE;       /* true if updating archive offsets for sfx
								  files */
	ZpOpt.fDeleteEntries = FALSE; /* true if deleting files from archive */
	ZpOpt.fRecurse = 0;           /* subdir recursing mode: 1 = "-r", 2 = "-R" */
	ZpOpt.fRepair = 0;            /* archive repair mode: 1 = "-F", 2 = "-FF" */
	ZpOpt.Date = NULL;            /* Not using, set to NULL pointer */
}


CZip::~CZip()
{
	FreeUpMemory();;
}

void CZip::FreeUpMemory(void)
{
	if (hZUF)
	{
		GlobalUnlock(hZUF);
		GlobalFree(hZUF);
	}
}




/* Password entry routine - see password.c in the wiz directory for how
this is actually implemented in Wiz. If you have an encrypted file,
this will probably give you great pain. Note that none of the
parameters are being used here, and this will give you warnings.
*/
int WINAPI DummyPassword(LPSTR p, int n, LPCSTR m, LPCSTR name)
{
	return 1;
}

/* Dummy "print" routine that simply outputs what is sent from the dll */
int WINAPI DummyPrint(char far *buf, unsigned long size)
{
	printf("%s", buf);
	return (unsigned int)size;
}


/* Dummy "comment" routine. See comment.c in the wiz directory for how
this is actually implemented in Wiz. This will probably cause you
great pain if you ever actually make a call into it.
*/
int WINAPI DummyComment(char far *szBuf)
{
	szBuf[0] = '\0';
	return TRUE;
}
