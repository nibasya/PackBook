// PackBookDlg.h : ヘッダー ファイル
//

#pragma once
#include "afxwin.h"
#include "InfoProgressCtrl.h"

class CMyArchive;

// CPackBookDlg ダイアログ
class CPackBookDlg : public CDialog
{
// コンストラクション
public:
	CPackBookDlg(CWnd* pParent = NULL);	// 標準コンストラクタ

// ダイアログ データ
	enum { IDD = IDD_PACKBOOK_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV サポート


// 実装
protected:
	HICON m_hIcon;

	// 生成された、メッセージ割り当て関数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	CEdit m_CtrlEditDir;
	CButton m_CtrlButtonExec;
	afx_msg void OnBnClickedButtonInput();
	afx_msg void OnBnClickedButtonExec();
	CEdit m_CtrlEditExt;
	CEdit m_CtrlEditElimNum;
	CEdit m_CtrlEditOutput;
	afx_msg void OnBnClickedButtonOutput();
	afx_msg void OnDestroy();
	void GetDirName(CEdit* pEdit);
	void MoveFile(const CString & fromDir, const CString & fromFile, const CString & toDir);
	CInfoProgressCtrl m_CtrlPrgTarget;
	CEdit m_CtrlEditArc;
	CInfoProgressCtrl m_CtrlPrgComp;
	CEdit m_CtrlEditStatus;
	afx_msg LRESULT OnThreadCompleted(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnPropertyUpdated(WPARAM wParam, LPARAM lParam);
	CString m_CurrentDir;
	CMyArchive* m_pArc;
};
