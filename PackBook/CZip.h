#pragma once
class CZip
{
public:
	CZip();
	~CZip();
	void FreeUpMemory(void);

	LPZIPUSERFUNCTIONS lpZipUserFunctions;
	HANDLE hZUF = (HANDLE)NULL;
	ZPOPT ZpOpt;
};

