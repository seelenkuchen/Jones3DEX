// Windows-only check of the VERSIONINFO resource embedded in Jones3D.exe. Prints every
// mismatch to stderr and returns 1 on any mismatch or missing entry, 0 otherwise.

#include <windows.h>
#include <winver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct VersionString
{
    const char* pKey;
    const char* pExpected;
} VersionString;

static int ParseVersionPart(const char* pText, DWORD* pOut)
{
    char* pEnd = NULL;
    unsigned long num = 0;

    if ( pText == NULL || pText[0] == '\0' )
    {
        return 0;
    }
    num = strtoul(pText, &pEnd, 10);
    if ( pEnd == pText || *pEnd != '\0' || num > 0xFFFFUL )
    {
        return 0;
    }
    *pOut = (DWORD)num;
    return 1;
}

static int CheckFixedInfo(const VS_FIXEDFILEINFO* pFixed, DWORD expectedMS, DWORD expectedLS)
{
    int allOk = 1;

    if ( pFixed->dwSignature != VS_FFI_SIGNATURE )
    {
        fprintf(stderr, "VS_FIXEDFILEINFO signature: expected %08lX, got %08lX\n",
            (unsigned long)VS_FFI_SIGNATURE, (unsigned long)pFixed->dwSignature);
        allOk = 0;
    }
    if ( pFixed->dwFileVersionMS != expectedMS || pFixed->dwFileVersionLS != expectedLS )
    {
        fprintf(stderr, "FILEVERSION: expected %u,%u,%u,0; got %u,%u,%u,%u\n",
            (unsigned)(expectedMS >> 16), (unsigned)(expectedMS & 0xFFFFUL),
            (unsigned)(expectedLS >> 16),
            (unsigned)(pFixed->dwFileVersionMS >> 16), (unsigned)(pFixed->dwFileVersionMS & 0xFFFFUL),
            (unsigned)(pFixed->dwFileVersionLS >> 16), (unsigned)(pFixed->dwFileVersionLS & 0xFFFFUL));
        allOk = 0;
    }
    if ( pFixed->dwProductVersionMS != expectedMS || pFixed->dwProductVersionLS != expectedLS )
    {
        fprintf(stderr, "PRODUCTVERSION: expected %u,%u,%u,0; got %u,%u,%u,%u\n",
            (unsigned)(expectedMS >> 16), (unsigned)(expectedMS & 0xFFFFUL),
            (unsigned)(expectedLS >> 16),
            (unsigned)(pFixed->dwProductVersionMS >> 16), (unsigned)(pFixed->dwProductVersionMS & 0xFFFFUL),
            (unsigned)(pFixed->dwProductVersionLS >> 16), (unsigned)(pFixed->dwProductVersionLS & 0xFFFFUL));
        allOk = 0;
    }
    return allOk;
}

static int CheckTranslation(LPCVOID pBlock)
{
    WORD* pTranslation = NULL;
    UINT translationLen = 0;
    WORD expectedLanguage = 0x0409;
    WORD expectedCodePage = 1200;

    if ( !VerQueryValueA(pBlock, "\\VarFileInfo\\Translation", (LPVOID*)&pTranslation, &translationLen)
        || pTranslation == NULL || translationLen != sizeof(WORD) * 2 )
    {
        fprintf(stderr, "Translation: missing or malformed\n");
        return 0;
    }
    if ( pTranslation[0] != expectedLanguage || pTranslation[1] != expectedCodePage )
    {
        fprintf(stderr, "Translation: expected 0409,1200; got %04X,%u\n",
            (unsigned)pTranslation[0], (unsigned)pTranslation[1]);
        return 0;
    }
    return 1;
}

static int CheckString(LPCVOID pBlock, const char* pKey, const char* pExpected)
{
    char query[128];
    LPVOID pValue = NULL;
    UINT valueLen = 0;
    const char* pActual = NULL;
    int written = snprintf(query, sizeof(query), "\\StringFileInfo\\040904B0\\%s", pKey);

    if ( written <= 0 || (size_t)written >= sizeof(query) )
    {
        fprintf(stderr, "%s: query too long\n", pKey);
        return 0;
    }
    if ( !VerQueryValueA(pBlock, query, &pValue, &valueLen) || pValue == NULL || valueLen == 0 )
    {
        fprintf(stderr, "%s: missing\n", pKey);
        return 0;
    }
    pActual = (const char*)pValue;
    if ( strcmp(pActual, pExpected) != 0 )
    {
        fprintf(stderr, "%s: expected \"%s\", got \"%s\"\n", pKey, pExpected, pActual);
        return 0;
    }
    return 1;
}

static int CheckVersionInfo(LPCVOID pBlock, const char* pVersionText, DWORD major, DWORD minor, DWORD patch)
{
    static const VersionString strings[] =
    {
        { "CompanyName", "Jones3D EX project" },
        { "FileDescription", "Jones3D EX" },
        { "InternalName", "Jones3D" },
        { "LegalCopyright", "Copyright (C) OpenJones3D contributors. Licensed under the GNU AGPL v3." },
        { "OriginalFilename", "Jones3D.exe" },
        { "ProductName", "Jones3D EX" }
    };
    const VS_FIXEDFILEINFO* pFixed = NULL;
    UINT fixedLen = 0;
    DWORD expectedMS = (major << 16) | minor;
    DWORD expectedLS = patch << 16;
    int allOk = 1;
    size_t i = 0;

    if ( !VerQueryValueA(pBlock, "\\", (LPVOID*)&pFixed, &fixedLen)
        || pFixed == NULL || fixedLen < sizeof(VS_FIXEDFILEINFO) )
    {
        fprintf(stderr, "VS_FIXEDFILEINFO: missing\n");
        return 0;
    }
    if ( !CheckFixedInfo(pFixed, expectedMS, expectedLS) )
    {
        allOk = 0;
    }
    if ( !CheckTranslation(pBlock) )
    {
        allOk = 0;
    }
    for ( i = 0; i < sizeof(strings) / sizeof(strings[0]); i++ )
    {
        if ( !CheckString(pBlock, strings[i].pKey, strings[i].pExpected) )
        {
            allOk = 0;
        }
    }
    if ( !CheckString(pBlock, "FileVersion", pVersionText) )
    {
        allOk = 0;
    }
    if ( !CheckString(pBlock, "ProductVersion", pVersionText) )
    {
        allOk = 0;
    }
    return allOk;
}

int main(int argc, char* argv[])
{
    const char* pExePath = NULL;
    const char* pVersionText = NULL;
    DWORD major = 0;
    DWORD minor = 0;
    DWORD patch = 0;
    DWORD handle = 0;
    DWORD size = 0;
    BYTE* pBuffer = NULL;
    int result = 1;

    if ( argc != 6 )
    {
        fprintf(stderr, "usage: %s <exe> <version-text> <major> <minor> <patch>\n", argv[0]);
        return 1;
    }
    pExePath = argv[1];
    pVersionText = argv[2];
    if ( !ParseVersionPart(argv[3], &major)
        || !ParseVersionPart(argv[4], &minor)
        || !ParseVersionPart(argv[5], &patch) )
    {
        fprintf(stderr, "invalid expected version: %s %s %s\n", argv[3], argv[4], argv[5]);
        return 1;
    }
    size = GetFileVersionInfoSizeA(pExePath, &handle);
    if ( size == 0 )
    {
        fprintf(stderr, "%s: no VERSIONINFO resource (%lu)\n", pExePath, (unsigned long)GetLastError());
        return 1;
    }
    pBuffer = (BYTE*)malloc(size);
    if ( pBuffer == NULL )
    {
        fprintf(stderr, "out of memory for %lu bytes\n", (unsigned long)size);
        return 1;
    }
    if ( !GetFileVersionInfoA(pExePath, 0, size, pBuffer) )
    {
        fprintf(stderr, "%s: GetFileVersionInfoA failed (%lu)\n", pExePath, (unsigned long)GetLastError());
        free(pBuffer);
        return 1;
    }
    result = CheckVersionInfo(pBuffer, pVersionText, major, minor, patch) ? 0 : 1;
    free(pBuffer);
    return result;
}
