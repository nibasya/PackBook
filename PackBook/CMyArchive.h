#pragma once
#include <vector>
#include <set>

class CArchive7Zip;

class CMyArchive
{
public:
	CMyArchive(CDialog* parent);
	~CMyArchive();
	static int LoadDll(CString& msg);
	CWinThread* Archive();
	CString& GetMessage();
	static UINT Thread(LPVOID pData);
	UINT Main();
	/// <summary>
	/// Waits for the thread to end.
	/// </summary>
	/// <param name="t">time in milli-second.</param>
	/// <returns>true if ended. false if timeout.</returns>
	bool WaitThreadComplete(int t);
	void Cancel();

	CString m_InputDir;
	CString m_OutDir;
	CString m_ExtName;
	int m_Eliminate;
	CString m_Msg;
private:

	CArchive7Zip* m_pArc;
	CWinThread* m_pThread;
	CDialog* m_pParent;
	HWND m_hParent;
	bool m_ExitThread;

	std::set<CString> m_ZipList;
	int m_TotalFileNum;
	int m_TotalZipNum;
	std::vector<CString> m_InputList;

	/// <summary>
	/// 作成するzipの一覧を作成する。
	/// 同時に、ファイルの総数を取得する。
	/// </summary>
	/// <returns>
	/// S_OK: 成功
	/// E_InputFolderNotFound: フォルダが見つからなかった
	/// E_TargetIsEmpty: zipにできる数が0だった
	/// E_TargetAlreadyExists: 圧縮対象はすでに存在している(m_Msgに当該ファイル名を格納)
	/// </returns>
	int CreateZipList();

	/// <summary>
	/// zipに保存するファイルの一覧を作成する
	/// </summary>
	/// <param name="file">一覧生成対象。ワイルドカードを含めること。</param>
	/// <returns>
	/// S_OK: 成功
	/// </returns>
	int CreateInputList(const CString &file);

	void MessageBox(const CString& msg);

	void SetArcTotal(int total);
	void SetArcCurrent(int current);
	void SetArcName(const CString& name);
};

