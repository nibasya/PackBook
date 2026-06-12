#pragma once
#include <vector>
#include "../7zip/CPP/7zip/UI/Client7z/../../../Common/MyString.h"

class CArchive7Zip
{
public:
	CArchive7Zip(HWND hParent)
		:m_hParent(hParent), m_Cancel(false) {};
	virtual ~CArchive7Zip() {};

	/// <summary>
	/// 
	/// </summary>
	/// <param name="commands"></param>
	/// <returns></returns>
	int CommandLine(std::vector<CString> const &commands);
	int Compress(const CString& output, std::vector<CString> const &inputs);
	/// <summary>
	/// Loads 7z.dll
	/// </summary>
	/// <param name="msg">out: error message</param>
	/// <returns>Returns 0 if success. -1 if failed to load dll. -2 if failed to obtain function.</returns>
	static int LoadDll(CString& msg);

	void Print(const CString& msg);
	void Print(const char* msg);
	void Print(const wchar_t* msg);
	void PrintNewLine();
	void PrintStringLn(const char* msg);
	void PrintStringLn(const wchar_t* msg);
	void PrintError(const CString& msg);
	void PrintError(const char* msg);
	void PrintError(const CString& msg, const FString& name);
	void PrintError(const char* msg, const FString& name);
	CString& GetMessage();

	void SetCompTotal(DWORD total);
	void SetCompCurrent(DWORD current);
	void Cancel();
	bool m_Cancel;
private:
	static bool m_fLoadDll;
	static HMODULE m_hDll;

	typedef HRESULT(WINAPI* Func_CreateObject)(const GUID* clsID, const GUID* iid, void** outObject);
	static Func_CreateObject f_CreateObject;
	CString m_ArchiveName;
	CString m_msg;
	HWND m_hParent;

	void SetStatus(CString& stat);
};

