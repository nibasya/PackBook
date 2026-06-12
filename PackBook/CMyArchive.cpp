#include "stdafx.h"
#include "CMyArchive.h"
#include "CArchive7Zip.h"
#include "RPTT.h"
#include "GetLastErrorToString.h"
#include "MultiThread.h"

CMyArchive::CMyArchive(CDialog* parent)
    : m_pArc(NULL), m_pThread(NULL), m_pParent(parent)
{
	m_hParent = m_pParent->m_hWnd;
    m_pArc = new CArchive7Zip(m_hParent);
}

CMyArchive::~CMyArchive()
{
    delete m_pArc;
    if (m_pThread) {
        m_ExitThread = true;
        DWORD res;
        while (GetExitCodeThread(*m_pThread, &res) != 0) {
            if (res != STILL_ACTIVE) {
                break;
            }
        };
        delete m_pThread;
        m_pThread = NULL;
    }
}

int CMyArchive::LoadDll(CString& msg)
{
    return CArchive7Zip::LoadDll(msg);
}


CWinThread* CMyArchive::Archive()
{
    m_pThread = AfxBeginThread(Thread, this, 0, 0, CREATE_SUSPENDED);
	if (m_pThread == NULL) {
		PostMessage(m_hParent, WM_THREAD_COMPLETED, E_FailedToCreateThread, reinterpret_cast<LPARAM>(&(m_pArc->GetMessage())));
		return NULL;
	}
	m_pThread->m_bAutoDelete = false;
	m_pThread->ResumeThread();
    return m_pThread;
}

UINT CMyArchive::Thread(LPVOID pData)
{
	CMyArchive* pThis = static_cast<CMyArchive*>(pData);
	int ret = pThis->Main();
	PostMessage(pThis->m_hParent, WM_THREAD_COMPLETED, ret, reinterpret_cast<LPARAM>(&(pThis->m_pArc->GetMessage())));
	return ret;
}

CString& CMyArchive::GetMessage()
{
    return m_pArc->GetMessage();
}

UINT CMyArchive::Main()
{
	int ret = S_OK;

	ret = CreateZipList();
	if(ret != S_OK) {
		return ret;
	}

	//	リスト一覧を表示
	OutputDebugString(_T("Zip list:\n"));
	for (auto it : m_ZipList) {
		_RPTTN(_T("%s\n"), it);
	}

	SetArcTotal(m_ZipList.size());
	int count = 0;
	for (auto it : m_ZipList) {
		SetArcName(it+_T(".7z"));
		CString inputFile = m_InputDir + _T("\\") + it + _T("*.") + m_ExtName;
		if (CreateInputList(inputFile) != S_OK) {
			MessageBox(_T("対象ファイル一覧の生成に失敗しました"));
			return E_FailedToCreateInputList;
		}
		ret = m_pArc->Compress(m_OutDir + _T("\\") + it + _T(".7z"), m_InputList);
		if(ret != S_OK) {
			MessageBox(m_pArc->GetMessage());
			return ret;
		}
		count++;
		SetArcCurrent(count);
	}
	SetArcCurrent(m_ZipList.size());
	return ret;
}

bool CMyArchive::WaitThreadComplete(int t)
{
	int current = 0;
	DWORD ret = WAIT_FAILED;
	const int step = 100;

	while (current < t) {
		ret = WaitForSingleObject(m_pThread->m_hThread, step);
		if (ret == WAIT_OBJECT_0) {
			break;
		}
		if (ret == WAIT_FAILED) {
			_RPTTN(_T("%s\n"), CString(GetLastErrorToString()));
			Sleep(step);
		}
		current += step;
	}
	if (ret != WAIT_OBJECT_0) {
		_RPTT0(_T("Timeout or fail in WaitThreadComplete\n"));
		return false;
	}
	return true;
}

void CMyArchive::Cancel()
{
	m_pArc->Cancel();
}

int CMyArchive::CreateZipList()
{
	// 初期化
	m_ZipList.clear();
	m_TotalFileNum = 0;
	m_TotalZipNum = 0;

	// 検索用フォルダ名作成
	CString tgt = m_InputDir + _T("\\*.") + m_ExtName;

	// ファイル名調査
	WIN32_FIND_DATA fd;
	HANDLE hff;

	hff = FindFirstFile(tgt, &fd);
	if (hff == INVALID_HANDLE_VALUE) {
		MessageBox(_T("フォルダが見つかりませんでした"));
		return E_InputFolderNotFound;
	}

	int ret;
	int length;
	CString buff;
	do {
		buff = fd.cFileName;
		length = buff.GetLength() - m_Eliminate;
		buff = buff.Left(length);
		if (buff.GetLength() > 0) {
			m_ZipList.insert(buff);
			m_TotalFileNum++;
		}
		ret = FindNextFile(hff, &fd);
	} while (ret != 0 && ret != ERROR_NO_MORE_FILES);
	FindClose(hff);

	std::set < CString > ::iterator it;
	if (m_ZipList.find(CString(_T("."))) != m_ZipList.end()) {
		m_ZipList.erase(m_ZipList.find(CString(_T("."))));
		m_TotalFileNum--;
	}
	if (m_ZipList.find(CString(_T(".."))) != m_ZipList.end()){
		m_ZipList.erase(m_ZipList.find(CString(_T(".."))));
		m_TotalFileNum--;
	}

	m_TotalZipNum = m_ZipList.size();
	if (m_TotalZipNum == 0) {
		MessageBox(_T("圧縮対象が見つかりませんでした"));
		return E_TargetIsEmpty;
	}

	// 圧縮先が存在するか確認
	for (it = m_ZipList.begin(); it != m_ZipList.end(); it++) {
		buff = m_OutDir + _T("\\") + *it + _T(".7z");
		if (PathFileExists(buff) == TRUE) {
			m_Msg = buff;
			MessageBox(CString(_T("圧縮対象がすでに存在しています: ")) + buff);
			return E_TargetAlreadyExists;
		}
	}

	return S_OK;
}

int CMyArchive::CreateInputList(const CString &filename)
{
	WIN32_FIND_DATA fd;
	HANDLE hff;
	m_InputList.clear();
	int ret;

	// 圧縮するファイル一式取得
	hff = FindFirstFile(filename, &fd);
	if (hff == INVALID_HANDLE_VALUE) {
		MessageBox(_T("ファイルを検索できません。"));
		return E_FailedToSearchFolder;
	}
	do {
		m_InputList.push_back(fd.cFileName);
		ret = FindNextFile(hff, &fd);
	} while (ret != 0 && ret != ERROR_NO_MORE_FILES);
	FindClose(hff);

	return S_OK;
}

void CMyArchive::MessageBox(const CString& msg)
{
	::MessageBox(m_hParent, msg, _T("PackBook"), MB_OK);
}

void CMyArchive::SetArcTotal(int total)
{
	PostMessage(m_hParent, WM_PROPERTY_UPDATED, EArcStat::ArcTotal, total);
}

void CMyArchive::SetArcCurrent(int current)
{
	PostMessage(m_hParent, WM_PROPERTY_UPDATED, EArcStat::ArcCurrent, current);
}

void CMyArchive::SetArcName(const CString& name)
{
	PostMessage(m_hParent, WM_PROPERTY_UPDATED, EArcStat::ArcName, reinterpret_cast<LPARAM>(name.GetString()));
}
