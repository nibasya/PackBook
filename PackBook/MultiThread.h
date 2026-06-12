#pragma once

const WORD WM_SETSTATUS = WM_APP + 10;
const WORD WM_PROPERTY_UPDATED = WM_APP + 11;
const WORD WM_THREAD_COMPLETED = WM_APP + 12;	// WPARAM=result, LPARAM=msg result: S_OK: 成功 1: スレッド開始に失敗

enum EArcStat {
	ArcTotal,		// 圧縮ファイルの総数
	ArcCurrent,		// 圧縮し終わったファイルの総数
	ArcName,		// 圧縮ファイル名
	CompTotal,		// 圧縮対象の小計(バイト)
	CompCurrent,	// 圧縮し終わった対象の小計(バイト)
};

enum {
	E_InputFolderNotFound = 1,	// 入力ファイルのフォルダが見つからなかった
	E_TargetIsEmpty,		// zipにできる数が0だった
	E_TargetAlreadyExists,	// 圧縮対象はすでに存在している
	E_FailedToCreateInputList,	// 対象ファイル一覧の生成に失敗しました
	E_FailedToSearchFolder,	// ファイルの検索に失敗しました
	E_FailedToCreateThread,	// スレッドの生成に失敗しました
	E_DllNotLoaded,			// DLLをロードしていません
	E_InputFileNotFound,	// 入力ファイルが見つかりません
	E_CannotCreateOutput,	// 出力ファイルの作成に失敗しました
	E_CannotCreateClassObj,	// クラスオブジェクトの生成に失敗しました
	E_FailedToCompress,		// 圧縮に失敗しました

};