// PackBookDlg.cpp : 実装ファイル
//

#include "stdafx.h"
#include "PackBook.h"
#include "PackBookDlg.h"
#include <set>
#include "GetLastErrorToString.h"
#include "CMyArchive.h"
#include "RPTT.h"
#include "MultiThread.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const TCHAR* REGAPPNAME=_T("PackBook");

// アプリケーションのバージョン情報に使われる CAboutDlg ダイアログ

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// ダイアログ データ
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV サポート

// 実装
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


// CPackBookDlg ダイアログ




CPackBookDlg::CPackBookDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPackBookDlg::IDD, pParent), m_pArc(NULL)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CPackBookDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_TARGETDIR, m_CtrlEditDir);
	DDX_Control(pDX, IDC_BUTTON_EXEC, m_CtrlButtonExec);
	DDX_Control(pDX, IDC_EDIT_EXT, m_CtrlEditExt);
	DDX_Control(pDX, IDC_EDIT_ELIMNUM, m_CtrlEditElimNum);
	DDX_Control(pDX, IDC_EDIT_OUTPUTDIR, m_CtrlEditOutput);
	DDX_Control(pDX, IDC_PROGRESS_SUMMARY, m_CtrlPrgTarget);
	DDX_Control(pDX, IDC_EDIT_ARCHIVING, m_CtrlEditArc);
	DDX_Control(pDX, IDC_PROGRESS_COMPRESS, m_CtrlPrgComp);
	DDX_Control(pDX, IDC_EDIT_STATUS, m_CtrlEditStatus);
}

BEGIN_MESSAGE_MAP(CPackBookDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_MESSAGE(WM_THREAD_COMPLETED, CPackBookDlg::OnThreadCompleted)
	ON_MESSAGE(WM_PROPERTY_UPDATED, CPackBookDlg::OnPropertyUpdated)
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDC_BUTTON_INPUT, &CPackBookDlg::OnBnClickedButtonInput)
	ON_BN_CLICKED(IDC_BUTTON_EXEC, &CPackBookDlg::OnBnClickedButtonExec)
	ON_BN_CLICKED(IDC_BUTTON_OUTPUT, &CPackBookDlg::OnBnClickedButtonOutput)
	ON_WM_DESTROY()
END_MESSAGE_MAP()


// CPackBookDlg メッセージ ハンドラ

BOOL CPackBookDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// "バージョン情報..." メニューをシステム メニューに追加します。

	// IDM_ABOUTBOX は、システム コマンドの範囲内になければなりません。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// このダイアログのアイコンを設定します。アプリケーションのメイン ウィンドウがダイアログでない場合、
	//  Framework は、この設定を自動的に行います。
	SetIcon(m_hIcon, TRUE);			// 大きいアイコンの設定
	SetIcon(m_hIcon, FALSE);		// 小さいアイコンの設定

	// TODO: 初期化をここに追加します。
	if(CoInitialize(NULL) != S_OK)
		MessageBox(_T("不幸発生"));

	TCHAR currentDirectory[_MAX_PATH];
	GetCurrentDirectory(_MAX_PATH, currentDirectory);
	m_CurrentDir = currentDirectory;
	m_CtrlPrgComp.SetSmoothMove(false);
	m_CtrlPrgTarget.SetSmoothMove(false);

	// 7zip DLLのロード&チェック
	CString msg;
	if(CMyArchive::LoadDll(msg) != 0){
		MessageBox(_T("7z.dllを読み込めませんでした"));
		MessageBox(msg);
		return FALSE;
	}

	CString buff;
	buff=theApp.GetProfileString(REGAPPNAME, _T("InputDirectry"), _T(""));
	m_CtrlEditDir.SetWindowText(buff);
	buff=theApp.GetProfileString(REGAPPNAME, _T("OutputDirectry"), _T(""));
	m_CtrlEditOutput.SetWindowText(buff);
	buff = theApp.GetProfileString(REGAPPNAME, _T("Ext"), _T("jpg"));
	m_CtrlEditExt.SetWindowText(buff);
	buff = theApp.GetProfileString(REGAPPNAME, _T("ElimNum"), _T("8"));
	m_CtrlEditElimNum.SetWindowText(buff);

	return TRUE;  // フォーカスをコントロールに設定した場合を除き、TRUE を返します。
}

void CPackBookDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// ダイアログに最小化ボタンを追加する場合、アイコンを描画するための
//  下のコードが必要です。ドキュメント/ビュー モデルを使う MFC アプリケーションの場合、
//  これは、Framework によって自動的に設定されます。

void CPackBookDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 描画のデバイス コンテキスト

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// クライアントの四角形領域内の中央
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// アイコンの描画
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// ユーザーが最小化したウィンドウをドラッグしているときに表示するカーソルを取得するために、
//  システムがこの関数を呼び出します。
HCURSOR CPackBookDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CPackBookDlg::GetDirName(CEdit* pEdit)
{
	IFileDialog *pDialog = NULL;
	HRESULT hr;
	DWORD options;
	CString buff;
	IShellItem *pItem = NULL;

	// インスタンス生成
	hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDialog));
	if (FAILED(hr))
		return;

	// 設定の初期化
	pDialog->GetOptions(&options);
	pDialog->SetOptions(options | FOS_PICKFOLDERS);
	pEdit->GetWindowText(buff);
	hr = ::SHCreateItemFromParsingName(buff, NULL, IID_PPV_ARGS(&pItem));
	if(SUCCEEDED(hr))
		pDialog->SetFolder(pItem);
	else {
		MessageBox(_T("Failed to create dialog. something wrong has happened."));
		return;
	}

	// フォルダ選択ダイアログを表示
	hr = pDialog->Show(NULL);
	pItem->Release();
	pItem = NULL;

	// 結果取得
	if (SUCCEEDED(hr)) {
		PWSTR pPath = NULL;

		hr = pDialog->GetResult(&pItem);
		if (SUCCEEDED(hr)) {
			hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pPath);
			if (SUCCEEDED(hr)) {
				// pPathを用いて所定の処理をする
				pEdit->SetWindowText(pPath);
				pEdit->SetSel(0, -1, FALSE);
				// pPathのメモリを開放する
				CoTaskMemFree(pPath);
			}
		}
	}
	pDialog->Release();
}

void CPackBookDlg::MoveFile(const CString & fromDir, const CString & fromFile, const CString & toDir)
{
	WIN32_FIND_DATA fd;
	HANDLE hff;

	hff = FindFirstFile(fromFile, &fd);
	if (hff == INVALID_HANDLE_VALUE) {
		MessageBox(CString(_T("ファイルを検索できません。"))+fromFile);
		return;
	}

	int ret;
	CString movefrom, moveto;
	do {
		movefrom = fromDir + _T("\\") + fd.cFileName;
		moveto = toDir + _T("\\") + fd.cFileName;
		if (_wrename(movefrom, moveto) != 0) {
			MessageBox((CString)GetLastErrorToString() + movefrom + _T("\n") + moveto);
		}
		ret = FindNextFile(hff, &fd);
	} while (ret != 0 && ret != ERROR_NO_MORE_FILES);
	FindClose(hff);
}

LRESULT CPackBookDlg::OnThreadCompleted(WPARAM wParam, LPARAM lParam)
{
	switch (wParam) {
	case S_OK:
		m_CtrlEditStatus.SetWindowText(_T("圧縮完了"));
		break;
	case E_InputFolderNotFound:
		m_CtrlEditStatus.SetWindowText(_T("入力ファイルのフォルダが見つかりません"));
		break;
	case E_TargetIsEmpty:
		m_CtrlEditStatus.SetWindowText(_T("圧縮対象ファイルが見つかりませんでした"));
		break;
	case E_TargetAlreadyExists:
		m_CtrlEditStatus.SetWindowText(_T("圧縮対象がすでに存在します"));
		break;
	case E_FailedToCreateInputList:
		m_CtrlEditStatus.SetWindowText(_T("入力ファイル一覧の生成に失敗しました"));
		break;
	case E_FailedToSearchFolder:
		m_CtrlEditStatus.SetWindowText(_T("入力ファイルの検索に失敗しました"));
		break;
	case E_FailedToCreateThread:
		m_CtrlEditStatus.SetWindowText(_T("圧縮スレッドの生成に失敗しました"));
		break;
	case E_DllNotLoaded:
		m_CtrlEditStatus.SetWindowText(_T("DLLをロードしていません"));
		break;
	case E_InputFileNotFound:
		m_CtrlEditStatus.SetWindowText(_T("入力ファイルが見つかりません"));
		break;
	case E_CannotCreateOutput:
		m_CtrlEditStatus.SetWindowText(_T("出力ファイルの作成に失敗しました"));
		break;
	case E_CannotCreateClassObj:
		m_CtrlEditStatus.SetWindowText(_T("クラスオブジェクトの生成に失敗しました"));
		break;
	case E_FailedToCompress:
		m_CtrlEditStatus.SetWindowText(_T("圧縮に失敗しました"));
		break;
	default:
		m_CtrlEditStatus.SetWindowText(_T("不明なエラーにより終了"));
		break;
	}
	SetCurrentDirectory(m_CurrentDir);
	if (!m_pArc->WaitThreadComplete(3000)) {
		MessageBox(_T("スレッドが終了しないです"));
		return 1;
	}
	delete m_pArc;
	m_pArc = NULL;

	m_CtrlButtonExec.SetWindowText(_T("実行"));

	return 0;
}

LRESULT CPackBookDlg::OnPropertyUpdated(WPARAM wParam, LPARAM lParam)
{
	static DWORD arcTotal, arcCurrent, compTotal, compCurrent;

	CString buff;
	switch (wParam) {
	case EArcStat::ArcTotal:
		m_CtrlPrgTarget.SetRange32(0, lParam);
		arcTotal = lParam;
		buff.Format(_T("%d / %d"), arcCurrent, arcTotal);
		m_CtrlPrgTarget.SetWindowText(buff);
		break;
	case EArcStat::ArcCurrent:
		m_CtrlPrgTarget.SetPos(lParam);
		arcCurrent = lParam;
		buff.Format(_T("%d / %d"), arcCurrent, arcTotal);
		m_CtrlPrgTarget.SetWindowText(buff);
		break;
	case EArcStat::ArcName:
		m_CtrlEditArc.SetWindowText(reinterpret_cast<LPTSTR>(lParam));
		break;
	case EArcStat::CompTotal:
		m_CtrlPrgComp.SetRange32(0, lParam);
		compTotal = lParam;
		buff.Format(_T("%d / %d"), compCurrent, compTotal);
		m_CtrlPrgComp.SetWindowText(buff);
		break;
	case EArcStat::CompCurrent:
		m_CtrlPrgComp.SetPos(lParam);
		compCurrent = lParam;
		buff.Format(_T("%d / %d"), compCurrent, compTotal);
		m_CtrlPrgComp.SetWindowText(buff);
		break;
	default:
		_RPTTN(_T("Unknown wParam given to OnPropertyUpdated(): %d\n"), wParam);
		break;
	}
	return S_OK;
}


void CPackBookDlg::OnBnClickedButtonInput()
{
	CString buff;
	GetDirName(&m_CtrlEditDir);
	m_CtrlEditDir.SetSel(0,-1, FALSE);
}

void CPackBookDlg::OnBnClickedButtonOutput()
{
	CString buff;
	GetDirName(&m_CtrlEditOutput);
	m_CtrlEditOutput.SetSel(0, -1, FALSE);
}

void CPackBookDlg::OnBnClickedButtonExec()
{
	CString buff;

	// 中断の場合
	if (m_pArc != NULL) {
		m_pArc->Cancel();
		return;
	}

	m_CtrlEditStatus.SetWindowText(_T(""));

	m_pArc = new CMyArchive(this);
	CString inDir;

	// 情報あつめ
	m_CtrlEditDir.GetWindowText(buff);
	m_pArc->m_InputDir = buff;
	inDir = buff;
	m_CtrlEditExt.GetWindowText(buff);
	m_pArc->m_ExtName = buff;
	m_CtrlEditOutput.GetWindowText(buff);
	m_pArc->m_OutDir = buff;
	m_CtrlEditElimNum.GetWindowText(buff);
	m_pArc->m_Eliminate = _ttoi(buff);

//	m_CtrlButtonExec.EnableWindow(FALSE);
	m_CtrlButtonExec.SetWindowText(_T("中止"));
	SetCurrentDirectory(inDir);

	// 圧縮開始
	if (m_pArc->Archive() == NULL) {
		SendMessage(WM_THREAD_COMPLETED, 1, 0);
	};
}


void CPackBookDlg::OnDestroy()
{
	CDialog::OnDestroy();

	CString buff;
	m_CtrlEditDir.GetWindowText(buff);
	theApp.WriteProfileString(REGAPPNAME, _T("InputDirectry"), buff);
	m_CtrlEditOutput.GetWindowText(buff);
	theApp.WriteProfileString(REGAPPNAME, _T("OutputDirectry"), buff);
	m_CtrlEditExt.GetWindowText(buff);
	theApp.WriteProfileString(REGAPPNAME, _T("Ext"), buff);
	m_CtrlEditElimNum.GetWindowText(buff);
	theApp.WriteProfileString(REGAPPNAME, _T("ElimNum"), buff);
}
