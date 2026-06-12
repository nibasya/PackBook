#include "stdafx.h"
#include "GetLastErrorToString.h"

GetLastErrorToString::operator CString()
{
	CreateMsg();
	return m_msg;
}

GetLastErrorToString::operator LPCTSTR()
{
	CreateMsg();
	return (LPCTSTR)m_msg;
}

void GetLastErrorToString::CreateMsg()
{
	LPTSTR *buff;
	m_ID = GetLastError();
	FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, m_ID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPTSTR)&buff, 10, NULL);
	m_msg.Format(_T("%s"), buff);
	LocalFree(buff);
	_RPTW2(_CRT_WARN, _T("Error ID: %d Msg: %s"), m_ID, m_msg);
}
