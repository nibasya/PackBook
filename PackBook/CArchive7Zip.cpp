#include "stdafx.h"

#pragma comment(lib, "../7zip/CPP/7zip/bundles/format7zf/o/7z.lib")

#include <stdio.h>

#include "../7zip/CPP/7zip/UI/Client7z/../../../Common/MyWindows.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Common/MyInitGuid.h"

#include "../7zip/CPP/7zip/UI/Client7z/../../../Common/Defs.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Common/IntToString.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Common/StringConvert.h"

#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/DLL.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/FileDir.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/FileFind.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/FileName.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/NtCheck.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/PropVariant.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../Windows/PropVariantConv.h"

#include "../7zip/CPP/7zip/UI/Client7z/../../Common/FileStreams.h"

#include "../7zip/CPP/7zip/UI/Client7z/../../Archive/IArchive.h"

#include "../7zip/CPP/7zip/UI/Client7z/../../IPassword.h"
#include "../7zip/CPP/7zip/UI/Client7z/../../../../C/7zVersion.h"

#include "CArchive7Zip.h"
#include "RPTT.h"
#include "MultiThread.h"

#ifdef _WIN32
extern
HINSTANCE g_hInstance;
HINSTANCE g_hInstance = NULL;
#endif

Z7_DIAGNOSTIC_IGNORE_CAST_FUNCTION

// You can find full list of all GUIDs supported by 7-Zip in Guid.txt file.
// 7z format GUID: {23170F69-40C1-278A-1000-000110070000}

#define DEFINE_GUID_ARC(name, id) Z7_DEFINE_GUID(name, \
  0x23170F69, 0x40C1, 0x278A, 0x10, 0x00, 0x00, 0x01, 0x10, id, 0x00, 0x00);

Func_CreateObject CArchive7Zip::f_CreateObject;
bool CArchive7Zip::m_fLoadDll;
NWindows::NDLL::CLibrary s_lib;

enum
{
    kId_Zip = 1,
    kId_BZip2 = 2,
    kId_7z = 7,
    kId_Xz = 0xC,
    kId_Tar = 0xEE,
    kId_GZip = 0xEF
};

// use another id, if you want to support other formats (zip, Xz, ...).
// DEFINE_GUID_ARC (CLSID_Format, kId_Zip)
// DEFINE_GUID_ARC (CLSID_Format, kId_BZip2)
// DEFINE_GUID_ARC (CLSID_Format, kId_Xz)
// DEFINE_GUID_ARC (CLSID_Format, kId_Tar)
// DEFINE_GUID_ARC (CLSID_Format, kId_GZip)
DEFINE_GUID_ARC(CLSID_Format, kId_7z)

using namespace NWindows;
using namespace NFile;
using namespace NDir;

#ifdef _WIN32
#define kDllName "7z.dll"
#else
#define kDllName "7z.so"
#endif

static const char* const kCopyrightString =
"\n"
"7-Zip"
" (" kDllName " client)"
" " MY_VERSION
" : " MY_COPYRIGHT_DATE
"\n";

static const char* const kHelpString =
"Usage: 7zcl.exe [a | l | x] archive.7z [fileName ...]\n"
"Examples:\n"
"  7zcl.exe a archive.7z f1.txt f2.txt  : compress two files to archive.7z\n"
"  7zcl.exe l archive.7z   : List contents of archive.7z\n"
"  7zcl.exe x archive.7z   : eXtract files from archive.7z\n";


static void Convert_UString_to_AString(const UString& s, AString& temp)
{
    int codePage = CP_OEMCP;
    /*
    int g_CodePage = -1;
    int codePage = g_CodePage;
    if (codePage == -1)
      codePage = CP_OEMCP;
    if (codePage == CP_UTF8)
      ConvertUnicodeToUTF8(s, temp);
    else
    */
    UnicodeStringToMultiByte2(temp, s, (UINT)codePage);
}

static FString CmdStringToFString(const char* s)
{
    return us2fs(GetUnicodeString(s));
}

CString FStringToCString(const UString uString) {
#ifdef UNICODE
    return uString.Ptr();
#else
    return CW2A(uString);
#endif
}

CString FStringToCString(const AString aString) {
#ifndef UNICODE
    return aString.Ptr();
#else
    return CString(CA2W(aString.Ptr()));
#endif
}

void CArchive7Zip::Print(const CString& msg)
{
    m_msg += msg;
}

void CArchive7Zip::Print(const char* msg)
{
    Print(CString(CA2T(msg)));
}

void CArchive7Zip::Print(const wchar_t* msg)
{
    Print(CString(CW2A(msg)));
}

void CArchive7Zip::PrintNewLine()
{
    Print("\n");
}

void CArchive7Zip::PrintStringLn(const char* s)
{
    PrintStringLn(CA2W(s));
}

void CArchive7Zip::PrintStringLn(const wchar_t* s)
{
    Print(s);
    PrintNewLine();
}

void CArchive7Zip::PrintError(const CString& message)
{
    Print("Error: ");
    PrintNewLine();
    Print(message);
    PrintNewLine();
}

void CArchive7Zip::PrintError(const char* msg)
{
    PrintError(CString(CA2T(msg)));
}

void CArchive7Zip::PrintError(const CString& message, const FString& name)
{
    PrintError(message);
    Print(FStringToCString(name));
}

void CArchive7Zip::PrintError(const char* msg, const FString& name)
{
    PrintError(CString(CA2T(msg)), name);
}

CString& CArchive7Zip::GetMessage()
{
    return m_msg;
}

void CArchive7Zip::SetStatus(CString& stat)
{
    SendMessage(m_hParent, WM_SETSTATUS, NULL, reinterpret_cast<LPARAM>(& stat));
}


static HRESULT IsArchiveItemProp(IInArchive* archive, UInt32 index, PROPID propID, bool& result)
{
    NCOM::CPropVariant prop;
    RINOK(archive->GetProperty(index, propID, &prop))
        if (prop.vt == VT_BOOL)
            result = VARIANT_BOOLToBool(prop.boolVal);
        else if (prop.vt == VT_EMPTY)
            result = false;
        else
            return E_FAIL;
    return S_OK;
}

static HRESULT IsArchiveItemFolder(IInArchive* archive, UInt32 index, bool& result)
{
    return IsArchiveItemProp(archive, index, kpidIsDir, result);
}


static const wchar_t* const kEmptyFileAlias = L"[Content]";


//////////////////////////////////////////////////////////////
// Archive Open callback class


class CArchiveOpenCallback Z7_final :
    public IArchiveOpenCallback,
    public ICryptoGetTextPassword,
    public CMyUnknownImp
{
    Z7_IFACES_IMP_UNK_2(IArchiveOpenCallback, ICryptoGetTextPassword)
public:

    bool PasswordIsDefined;
    UString Password;
    CArchiveOpenCallback(CArchive7Zip* parent) : PasswordIsDefined(false), m_pParent(parent) {}
private:
    CArchive7Zip* m_pParent;
};

Z7_COM7F_IMF(CArchiveOpenCallback::SetTotal(const UInt64* /* files */, const UInt64* /* bytes */))
{
    return S_OK;
}

Z7_COM7F_IMF(CArchiveOpenCallback::SetCompleted(const UInt64* /* files */, const UInt64* /* bytes */))
{
    return S_OK;
}

Z7_COM7F_IMF(CArchiveOpenCallback::CryptoGetTextPassword(BSTR* password))
{
    if (!PasswordIsDefined)
    {
        // You can ask real password here from user
#if 0
        RINOK(GetPassword_HRESULT(&g_StdOut, Password))
            PasswordIsDefined = true;
#else
        m_pParent->PrintError("Password is not defined");
        return E_ABORT;
#endif
    }
    return StringToBstr(Password, password);
}


struct CArcTime
{
    FILETIME FT;
    UInt16 Prec;
    Byte Ns100;
    bool Def;

    CArcTime()
    {
        Clear();
    }

    void Clear()
    {
        FT.dwHighDateTime = FT.dwLowDateTime = 0;
        Prec = 0;
        Ns100 = 0;
        Def = false;
    }

    bool IsZero() const
    {
        return FT.dwLowDateTime == 0 && FT.dwHighDateTime == 0 && Ns100 == 0;
    }

    int GetNumDigits() const
    {
        if (Prec == k_PropVar_TimePrec_Unix ||
            Prec == k_PropVar_TimePrec_DOS)
            return 0;
        if (Prec == k_PropVar_TimePrec_HighPrec)
            return 9;
        if (Prec == k_PropVar_TimePrec_0)
            return 7;
        int digits = (int)Prec - (int)k_PropVar_TimePrec_Base;
        if (digits < 0)
            digits = 0;
        return digits;
    }

    void Write_To_FiTime(CFiTime& dest) const
    {
#ifdef _WIN32
        dest = FT;
#else
        if (FILETIME_To_timespec(FT, dest))
            if ((Prec == k_PropVar_TimePrec_Base + 8 ||
                Prec == k_PropVar_TimePrec_Base + 9)
                && Ns100 != 0)
            {
                dest.tv_nsec += Ns100;
            }
#endif
    }

    void Set_From_Prop(const PROPVARIANT& prop)
    {
        FT = prop.filetime;
        unsigned prec = 0;
        unsigned ns100 = 0;
        const unsigned prec_Temp = prop.wReserved1;
        if (prec_Temp != 0
            && prec_Temp <= k_PropVar_TimePrec_1ns
            && prop.wReserved3 == 0)
        {
            const unsigned ns100_Temp = prop.wReserved2;
            if (ns100_Temp < 100)
            {
                ns100 = ns100_Temp;
                prec = prec_Temp;
            }
        }
        Prec = (UInt16)prec;
        Ns100 = (Byte)ns100;
        Def = true;
    }
};


//////////////////////////////////////////////////////////////
// Archive Creating callback class

struct CDirItem : public NWindows::NFile::NFind::CFileInfoBase
{
    UString Path_For_Handler;
    FString FullPath; // for filesystem

    CDirItem(const NWindows::NFile::NFind::CFileInfo& fi) :
        CFileInfoBase(fi)
    {}
};

class CArchiveUpdateCallback Z7_final :
    public IArchiveUpdateCallback2,
    public ICryptoGetTextPassword2,
    public CMyUnknownImp
{
    Z7_IFACES_IMP_UNK_2(IArchiveUpdateCallback2, ICryptoGetTextPassword2)
        Z7_IFACE_COM7_IMP(IProgress)
        Z7_IFACE_COM7_IMP(IArchiveUpdateCallback)

    void GetStream2(const wchar_t* name);
public:
    CRecordVector<UInt64> VolumesSizes;
    UString VolName;
    UString VolExt;

    FString DirPrefix;
    const CObjectVector<CDirItem>* DirItems;

    bool PasswordIsDefined;
    UString Password;
    bool AskPassword;

    bool m_NeedBeClosed;

    FStringVector FailedFiles;
    CRecordVector<HRESULT> FailedCodes;
    CArchive7Zip* m_pParent;
    CArchiveUpdateCallback(CArchive7Zip *parent) :
        DirItems(NULL),
        PasswordIsDefined(false),
        AskPassword(false),
        m_pParent(parent),
        m_NeedBeClosed(false)
    {}

    ~CArchiveUpdateCallback() { Finilize(); }
    HRESULT Finilize();

    void Init(const CObjectVector<CDirItem>* dirItems)
    {
        DirItems = dirItems;
        m_NeedBeClosed = false;
        FailedFiles.Clear();
        FailedCodes.Clear();
    }
    UInt64 m_Completed;
    UInt64 m_Total;
  
    HRESULT GetRet() { return (m_pParent->m_Cancel) ? E_ABORT : S_OK; };
};

/// <summary>
/// Called when amount of target data is updated; maybe.
/// </summary>
/// <param name="bytes"></param>
/// <returns>E_ABORT or S_OK</returns>
Z7_COM7F_IMF(CArchiveUpdateCallback::SetTotal(UInt64 size))
{
    m_Total = size;
    _RPTTN(_T("total:%d\n"), m_Total);
    m_pParent->SetCompTotal((DWORD)m_Total);
    return GetRet();
}

/// <summary>
/// Called when amount of compressed data is updated; maybe.
/// </summary>
/// <param name="bytes"></param>
/// <returns>E_ABORT or S_OK</returns>
Z7_COM7F_IMF(CArchiveUpdateCallback::SetCompleted(const UInt64* bytes))
{
    static UInt64 prevVal;
    const int step = 1 * 1048576;  // update every 10M
    if ((prevVal == *bytes) || (*bytes - m_Completed > step)) {
        m_Completed = *bytes;
        //_RPTTN(_T("Completed:%d\n"), m_Completed);
        m_pParent->SetCompCurrent((DWORD)m_Completed);
    }
    prevVal = m_Completed;
    return GetRet();
}

Z7_COM7F_IMF(CArchiveUpdateCallback::GetUpdateItemInfo(UInt32 /* index */,
    Int32* newData, Int32* newProperties, UInt32* indexInArchive))
{
    if (newData)
        *newData = BoolToInt(true);
    if (newProperties)
        *newProperties = BoolToInt(true);
    if (indexInArchive)
        *indexInArchive = (UInt32)(Int32)-1;
    //_RPTT0(_T("GetUpdateItemInfo\n"));
    return GetRet();
}

Z7_COM7F_IMF(CArchiveUpdateCallback::GetProperty(UInt32 index, PROPID propID, PROPVARIANT* value))
{
    NCOM::CPropVariant prop;

    if (propID == kpidIsAnti)
    {
        prop = false;
        prop.Detach(value);
        return S_OK;
    }

    {
        const CDirItem& di = (*DirItems)[index];
        switch (propID)
        {
        case kpidPath:  prop = di.Path_For_Handler; break;
        case kpidIsDir:  prop = di.IsDir(); break;
        case kpidSize:  prop = di.Size; break;
        case kpidCTime:  PropVariant_SetFrom_FiTime(prop, di.CTime); break;
        case kpidATime:  PropVariant_SetFrom_FiTime(prop, di.ATime); break;
        case kpidMTime:  PropVariant_SetFrom_FiTime(prop, di.MTime); break;
        case kpidAttrib:  prop = (UInt32)di.GetWinAttrib(); break;
        case kpidPosixAttrib: prop = (UInt32)di.GetPosixAttrib(); break;
        }
    }
    prop.Detach(value);
    return GetRet();
}

HRESULT CArchiveUpdateCallback::Finilize()
{
    if (m_NeedBeClosed)
    {
        m_pParent->PrintNewLine();
        m_NeedBeClosed = false;
    }
    return GetRet();
}

void CArchiveUpdateCallback::GetStream2(const wchar_t* name)
{
    if (name[0] == 0)
        name = kEmptyFileAlias;
    m_pParent->Print(name);
//    _RPTTN(_T("Reading %s\n"), name);
}

Z7_COM7F_IMF(CArchiveUpdateCallback::GetStream(UInt32 index, ISequentialInStream** inStream))
{
    RINOK(Finilize())

        const CDirItem& dirItem = (*DirItems)[index];
    GetStream2(dirItem.Path_For_Handler);

    if (dirItem.IsDir())
        return GetRet();

    {
        CInFileStream* inStreamSpec = new CInFileStream;
        CMyComPtr<ISequentialInStream> inStreamLoc(inStreamSpec);
        FString path = DirPrefix + dirItem.FullPath;
        if (!inStreamSpec->Open(path))
        {
            const DWORD sysError = ::GetLastError();
            FailedCodes.Add(HRESULT_FROM_WIN32(sysError));
            FailedFiles.Add(path);
            // if (systemError == ERROR_SHARING_VIOLATION)
            {
                m_pParent->PrintNewLine();
                m_pParent->PrintError("WARNING: can't open file");
                // Print(NError::MyFormatMessageW(systemError));
                return S_FALSE;
            }
            // return sysError;
        }
        *inStream = inStreamLoc.Detach();
    }
    return GetRet();
}

Z7_COM7F_IMF(CArchiveUpdateCallback::SetOperationResult(Int32 /* operationResult */))
{
    m_NeedBeClosed = true;
    //_RPTT0(_T("SetOperationResult\n"));
    return GetRet();
}

Z7_COM7F_IMF(CArchiveUpdateCallback::GetVolumeSize(UInt32 index, UInt64* size))
{
    if (VolumesSizes.Size() == 0)
        return S_FALSE;
    if (index >= (UInt32)VolumesSizes.Size())
        index = VolumesSizes.Size() - 1;
    *size = VolumesSizes[index];
    _RPTT0(_T("GetVolumeSize\n"));
    return GetRet();
}

Z7_COM7F_IMF(CArchiveUpdateCallback::GetVolumeStream(UInt32 index, ISequentialOutStream** volumeStream))
{
    wchar_t temp[16];
    ConvertUInt32ToString(index + 1, temp);
    UString res = temp;

    _RPTT0(_T("GetVolumeStream\n"));
    while (res.Len() < 2)
        res.InsertAtFront(L'0');
    UString fileName = VolName;
    fileName.Add_Dot();
    fileName += res;
    fileName += VolExt;
    COutFileStream* streamSpec = new COutFileStream;
    CMyComPtr<ISequentialOutStream> streamLoc(streamSpec);
    if (!streamSpec->Create_NEW(us2fs(fileName)))
        return GetLastError_noZero_HRESULT();
    *volumeStream = streamLoc.Detach();
    return GetRet();
}

Z7_COM7F_IMF(CArchiveUpdateCallback::CryptoGetTextPassword2(Int32* passwordIsDefined, BSTR* password))
{
    if (!PasswordIsDefined)
    {
        if (AskPassword)
        {
#if 0
            RINOK(GetPassword_HRESULT(&g_StdOut, Password))
                PasswordIsDefined = true;
#else
            m_pParent->PrintError("Password is not defined");
            return E_ABORT;
#endif
        }
    }
    *passwordIsDefined = BoolToInt(PasswordIsDefined);
    return StringToBstr(Password, password);
}


// Main function

#if defined(_UNICODE) && !defined(_WIN64) && !defined(UNDER_CE)
#define NT_CHECK_FAIL_ACTION PrintError("Unsupported Windows version"); return 1;
#endif

int CArchive7Zip::CommandLine(std::vector<CString> const &commands)
{
    CObjectVector<CDirItem> dirItems;
    unsigned i;
    for (i = 0; i < commands.size(); i++)
    {
        const CString& name = commands[i];

        NFind::CFileInfo fi;
        if (!fi.Find(name))
        {
            PrintError(CString(_T("Can't find file: "))+name);
            return 1;
        }

        CDirItem di(fi);

        di.Path_For_Handler = fs2us(name);
        di.FullPath = name;
        dirItems.Add(di);
    }
    return 0;
}

int CArchive7Zip::Compress(const CString& output, std::vector<CString> const& inputs)
{
    CObjectVector<CDirItem> dirItems;
    if (m_fLoadDll == FALSE) {
        MessageBox(NULL, _T("Compress is called without loading DLL"), _T("PackBook"), MB_OK);
        return E_DllNotLoaded;
    }

    unsigned i;
    _RPTTN(_T("Compressing: %s\nInputs:\n"), output);
    for (i = 0; i < inputs.size(); i++)
    {
        const CString& name = inputs[i];

        NFind::CFileInfo fi;
        if (!fi.Find(name))
        {
            PrintError(CString(_T("Can't find file: ")) + name);
            return E_InputFileNotFound;
        }

        CDirItem di(fi);

        di.Path_For_Handler = fs2us(name);
        di.FullPath = name;
        _RPTTN(_T("input: %s\n"), name);
        dirItems.Add(di);
    }

    COutFileStream* outFileStreamSpec = new COutFileStream;
    CMyComPtr<IOutStream> outFileStream = outFileStreamSpec;
    if (!outFileStreamSpec->Create_NEW(output))
    {
        PrintError("can't create archive file: ", FString(output));
        return E_CannotCreateOutput;
    }

    CMyComPtr<IOutArchive> outArchive;
    if (f_CreateObject(&CLSID_Format, &IID_IOutArchive, (void**)&outArchive) != S_OK)
    {
        PrintError("Cannot get class object");
        return E_CannotCreateClassObj;
    }

    CArchiveUpdateCallback* updateCallbackSpec = new CArchiveUpdateCallback(this);
    CMyComPtr<IArchiveUpdateCallback2> updateCallback(updateCallbackSpec);
    updateCallbackSpec->Init(&dirItems);
    updateCallbackSpec->PasswordIsDefined = false;
    updateCallbackSpec->Password = "";

    HRESULT result = outArchive->UpdateItems(outFileStream, dirItems.Size(), updateCallback);

    updateCallbackSpec->Finilize();

    if (result != S_OK)
    {
        PrintError("Update Error");
        return E_FailedToCompress;
    }

    FOR_VECTOR(i, updateCallbackSpec->FailedFiles)
    {
        PrintNewLine();
        PrintError("Error for file", updateCallbackSpec->FailedFiles[i]);
    }

    if (updateCallbackSpec->FailedFiles.Size() != 0)
        return E_FailedToCompress;
    return S_OK;
}

int CArchive7Zip::LoadDll(CString& msg)
{
    if (m_fLoadDll) {
        MessageBox(NULL, _T("Tried to load DLL more than once"), _T("PackBook"), MB_OK);
        return -3;
    }

    FString dllPrefix;

    dllPrefix = NDLL::GetModuleDirPrefix();

    if (!s_lib.Load(dllPrefix + FTEXT(kDllName)))
    {
        msg = CString("Cannot load 7-zip library");
        return -1;
    }

    Z7_DIAGNOSTIC_IGNORE_CAST_FUNCTION

    f_CreateObject = Z7_GET_PROC_ADDRESS(
            Func_CreateObject, s_lib.Get_HMODULE(),
            "CreateObject");
    if (!f_CreateObject)
    {
        msg = CString("Cannot get CreateObject");
        return -2;
    }
    m_fLoadDll = true;
    return 0;
}

void CArchive7Zip::SetCompTotal(DWORD total)
{
    PostMessage(m_hParent, WM_PROPERTY_UPDATED, EArcStat::CompTotal, total);
}

void CArchive7Zip::SetCompCurrent(DWORD current)
{
    PostMessage(m_hParent, WM_PROPERTY_UPDATED, EArcStat::CompCurrent, current);
}

void CArchive7Zip::Cancel()
{
    m_Cancel = true;
}

