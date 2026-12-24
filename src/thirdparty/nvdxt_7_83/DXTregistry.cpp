/* NVIDIA DDS Utilities. Registry accessors from the encoder library.
   Local names and control flow are from the public 7.83 DXTregistry.obj debug records. */
#include <iostream>
#include <windows.h>
#include <dds/nvdxt_options.h>
#include "PICA2PSErrorMap.h"
#include "NV_Common.h"

bool SetRegistryDWORD( HKEY hKeyMain, const char *lpszSection, const char *lpValueName, DWORD lpData )
{
	DWORD disposition;
	HKEY hSectionKey;
	LONG Err;
	RegCreateKeyEx( hKeyMain, lpszSection, 0, "", REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hSectionKey, &disposition );
	if ( hSectionKey )
	{
		Err = RegSetValueEx( hSectionKey, lpValueName, 0, REG_DWORD, (const BYTE *)&lpData, sizeof( lpData ) );
		RegCloseKey( hSectionKey );
		return Err == ERROR_SUCCESS;
	}
	return false;
}

int GetRegistryDWORD( HKEY hKeyMain, const char *lpSectionKey, const char *lpValueName, DWORD nDefault )
{
	HKEY hSectionKey;
	DWORD nType, nSize;
	DWORD nInt = nDefault;
	LONG r = RegOpenKeyEx( hKeyMain, lpSectionKey, 0, KEY_ALL_ACCESS, &hSectionKey );
	if ( r != ERROR_SUCCESS )
		return nInt;

	r = RegQueryValueEx( hSectionKey, lpValueName, 0, &nType, 0, &nSize );
	if ( r == ERROR_FILE_NOT_FOUND )
	{
		DWORD dwZero = nInt;
		r = RegSetValueEx( hSectionKey, lpValueName, 0, REG_DWORD, (BYTE *)&dwZero, sizeof(dwZero) );
		if ( r != ERROR_SUCCESS )
			return nInt;
		nSize = sizeof(DWORD);
	}
	else if ( r != ERROR_SUCCESS || nType != REG_DWORD )
		return nInt;

	r = RegQueryValueEx( hSectionKey, lpValueName, 0, &nType, (BYTE *)&nInt, &nSize );
	if ( r != ERROR_SUCCESS || nType != REG_DWORD )
		return nInt;

	RegCloseKey( hSectionKey );
	return nInt;
}

bool SetRegistryString( HKEY hKeyMain, const char *lpszSection, const char *lpValueName, const char *lpDataStr )
{
	DWORD disposition;
	HKEY hSectionKey;
	LONG Err;
	RegCreateKeyEx( hKeyMain, lpszSection, 0, "", REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hSectionKey, &disposition );
	if ( hSectionKey )
	{
		Err = RegSetValueEx( hSectionKey, lpValueName, 0, REG_SZ, (const BYTE *)lpDataStr, strlen( lpDataStr ) + 1 );
		RegCloseKey( hSectionKey );
		return Err == ERROR_SUCCESS;
	}
	return false;
}

const char *GetRegistryStringOld( HKEY hKeyMain, const char *lpSectionKey, const char *lpValueName, const char *nDefaultStr )
{
	HKEY hSectionKey;
	DWORD nType, nSize;
	const char *nInt = nDefaultStr;
	LONG r = RegOpenKeyEx( hKeyMain, lpSectionKey, 0, KEY_ALL_ACCESS, &hSectionKey );
	if ( r != ERROR_SUCCESS )
		return nInt;

	r = RegQueryValueEx( hSectionKey, lpValueName, 0, &nType, 0, &nSize );
	if ( r == ERROR_FILE_NOT_FOUND )
	{
		DWORD dwZero = 0;
		r = RegSetValueEx( hSectionKey, lpValueName, 0, REG_SZ, (BYTE *)&dwZero, strlen( nDefaultStr ) );
		if ( r != ERROR_SUCCESS )
			return nInt;
		nSize = strlen( nDefaultStr );
	}
	else if ( r != ERROR_SUCCESS || nType != REG_SZ )
		return nInt;

	r = RegQueryValueEx( hSectionKey, lpValueName, 0, &nType, (BYTE *)&nInt, &nSize );
	if ( r != ERROR_SUCCESS || nType != REG_SZ )
		return nInt;

	RegCloseKey( hSectionKey );
	return nInt;
}

void GetRegistryString( HKEY hKeyMain, const char *lpSectionKey, const char *lpValueName, const char *nDefaultStr, char *target )
{
	HKEY hSectionKey;
	DWORD nType, nSize;
	const char *nInt = nDefaultStr;
	LONG r = RegOpenKeyEx( hKeyMain, lpSectionKey, 0, KEY_ALL_ACCESS, &hSectionKey );
	if ( r != ERROR_SUCCESS )
	{
		strcpy( target, nInt );
		return;
	}

	r = RegQueryValueEx( hSectionKey, lpValueName, 0, &nType, 0, &nSize );
	if ( r == ERROR_FILE_NOT_FOUND )
	{
		DWORD dwZero = 0;
		r = RegSetValueEx( hSectionKey, lpValueName, 0, REG_SZ, (BYTE *)&dwZero, strlen( nDefaultStr ) );
		if ( r != ERROR_SUCCESS )
		{
			strcpy( target, nInt );
			return;
		}
		nSize = strlen( nDefaultStr );
	}
	else if ( r != ERROR_SUCCESS || nType != REG_SZ )
	{
		strcpy( target, nInt );
		return;
	}

	r = RegQueryValueEx( hSectionKey, lpValueName, 0, &nType, (BYTE *)target, &nSize );
	if ( r != ERROR_SUCCESS || nType != REG_SZ )
	{
		strcpy( target, nInt );
		return;
	}

	RegCloseKey( hSectionKey );
}

int GetDXTRegistry( const char *name, DWORD nDefault )
{
	int nItems = GetRegistryDWORD( HKEY_CURRENT_USER, "Software\\NVIDIA Corporation\\Tools\\", name, nDefault );
	return nItems;
}

void SetDXTRegistry( const char *name, DWORD b )
{
	int nItems = SetRegistryDWORD( HKEY_CURRENT_USER, "Software\\NVIDIA Corporation\\Tools\\", name, b );
}

float GetDXTRegistryFloat( const char *name, float nDefault )
{
	DWORD dwDefault = *(DWORD *)&nDefault;
	int nItems = GetRegistryDWORD( HKEY_CURRENT_USER, "Software\\NVIDIA Corporation\\Tools\\", name, dwDefault );
	float ret = *(float *)&nItems;
	return ret;
}

void SetDXTRegistryFloat( const char *name, float b )
{
	DWORD dw = *(DWORD *)&b;
	int nItems = SetRegistryDWORD( HKEY_CURRENT_USER, "Software\\NVIDIA Corporation\\Tools\\", name, dw );
}

void GetDXTRegistryString( const char *name, const char *nDefaultStr, char *ptr )
{
	GetRegistryString( HKEY_CURRENT_USER, "Software\\NVIDIA Corporation\\Tools\\", name, nDefaultStr, ptr );
}

void SetDXTRegistryString( const char *name, const char *b )
{
	int nItems = SetRegistryString( HKEY_CURRENT_USER, "Software\\NVIDIA Corporation\\Tools\\", name, b );
}
