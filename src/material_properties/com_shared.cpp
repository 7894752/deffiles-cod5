/*
Dead-code reconstruction (not original source).
Filter, hash, time and memory helpers of the shared universal/com_shared.cpp
unit. Com_RealTime calls _time64 and _localtime64, which link the runtime's
64-bit arithmetic helpers into this DLL. The functions follow the published
Quake III Arena qcommon/common.c and the Call of Duty 2 converter source.
In this PC build Com_Filter calls I_strstr, a small wrapper around the
runtime strstr, when the third argument is nonzero and the runtime strstr
directly otherwise.
I_strstr is a descriptive name; the case-insensitive I_stristr of later
engine builds is not present here.
Memory routine assembly below is verbatim published Quake III Arena text,
code/qcommon/common.c lines 2845-3054 and 3094-3135.

*/
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <assert.h>

const char *I_strstr( const char *s0, const char *substr );

typedef struct qtime_s {
	int tm_sec;
	int tm_min;
	int tm_hour;
	int tm_mday;
	int tm_mon;
	int tm_year;
	int tm_wday;
	int tm_yday;
	int tm_isdst;
} qtime_t;

/*
============
Com_Filter
============
*/
bool Com_Filter( const char *filter, const char *name, int casesensitive )
{
	char buf[1024];
	const char *ptr;
	int i, found;

	while(*filter) {
		if (*filter == '*') {
			filter++;
			for (i = 0; *filter; i++) {
				if (*filter == '*' || *filter == '?') break;
				buf[i] = *filter;
				filter++;
			}
			buf[i] = '\0';
			if (strlen(buf)) {
				if (casesensitive)
                    ptr = I_strstr(name, buf);
                else
                    ptr = strstr(name, buf);
				if (!ptr) return false;
				name = ptr + strlen(buf);
			}
		}
		else if (*filter == '?') {
			filter++;
			name++;
		}
		else if (*filter == '[' && *(filter+1) == '[') {
			filter++;
		}
		else if (*filter == '[') {
			filter++;
			found = false;
			while(*filter && !found) {
				if (*filter == ']' && *(filter+1) != ']') break;
				if (*(filter+1) == '-' && *(filter+2) && (*(filter+2) != ']' || *(filter+3) == ']')) {
					if (casesensitive) {
						if (*name >= *filter && *name <= *(filter+2)) found = true;
					}
					else {
						if (toupper(*name) >= toupper(*filter) &&
							toupper(*name) <= toupper(*(filter+2))) found = true;
					}
					filter += 3;
				}
				else {
					if (casesensitive) {
						if (*filter == *name) found = true;
					}
					else {
						if (toupper(*filter) == toupper(*name)) found = true;
					}
					filter++;
				}
			}
			if (!found) return false;
			while(*filter) {
				if (*filter == ']' && *(filter+1) != ']') break;
				filter++;
			}
			filter++;
			name++;
		}
		else {
			if (casesensitive) {
				if (*filter != *name) return false;
			}
			else {
				if (toupper(*filter) != toupper(*name)) return false;
			}
			filter++;
			name++;
		}
	}
	return true;
}

/*
============
Com_FilterPath
============
*/
bool Com_FilterPath( const char *filter, const char *name, int casesensitive )
{
	int i;
	char new_filter[64];
	char new_name[64];

	for (i = 0; i < 64-1 && filter[i]; i++) {
		if ( filter[i] == '\\' || filter[i] == ':' ) {
			new_filter[i] = '/';
		}
		else {
			new_filter[i] = filter[i];
		}
	}
	new_filter[i] = '\0';
	for (i = 0; i < 64-1 && name[i]; i++) {
		if ( name[i] == '\\' || name[i] == ':' ) {
			new_name[i] = '/';
		}
		else {
			new_name[i] = name[i];
		}
	}
	new_name[i] = '\0';
	return Com_Filter(new_filter, new_name, casesensitive);
}

/*
============
Com_HashKey
============
*/
int Com_HashKey( char *string, int maxlen ) {
	int hash, i;

	hash = 0;
	for (i = 0; i < maxlen && string[i] != '\0'; i++) {
		hash += string[i] * (119 + i);
	}
	hash = (hash ^ (hash >> 10) ^ (hash >> 20));
	return hash;
}


/*
=============
Com_RealTime
=============
*/
int Com_RealTime( qtime_t *qtime ) {
	time_t t;
	struct tm *tms;

	t = time( NULL );
	if ( !qtime ) {
		return t;
	}
	tms = localtime( &t );
	if ( tms ) {
		qtime->tm_sec = tms->tm_sec;
		qtime->tm_min = tms->tm_min;
		qtime->tm_hour = tms->tm_hour;
		qtime->tm_mday = tms->tm_mday;
		qtime->tm_mon = tms->tm_mon;
		qtime->tm_year = tms->tm_year;
		qtime->tm_wday = tms->tm_wday;
		qtime->tm_yday = tms->tm_yday;
		qtime->tm_isdst = tms->tm_isdst;
	}
	return t;
}


typedef enum { PRE_READ, PRE_WRITE, PRE_READ_WRITE } e_prefetch;
void Com_Prefetch( const void *s, const unsigned int bytes, e_prefetch type );

void _copyDWord (unsigned int* dest, const unsigned int constant, const unsigned int count) {
	for ( unsigned int i = 0; i < count; i++ ) {
		dest[i] = constant;
	}
}


void Com_Memset (void* dest, const int val, const int count)
{
	unsigned int fillval = (unsigned int)(val & 0xFF);
	fillval |= fillval << 8;
	fillval |= fillval << 16;
	int words = count >> 2;
	if ( words > 0 ) {
		_copyDWord( (unsigned int *)dest, fillval, (unsigned int)words );
	}
	unsigned char *tail = (unsigned char *)dest + (words << 2);
	int rem = count & 3;
	if ( rem >= 2 ) {
		*(unsigned short *)tail = (unsigned short)fillval;
		tail += 2;
		rem -= 2;
	}
	if ( rem > 0 ) {
		*tail = (unsigned char)fillval;
	}
}

/* Compare blocks with a four-word fast path, then handle the trailing bytes. */
int Com_Memcmp( const void *src0, const void *src1, const unsigned int count ) {
	unsigned int i;

	if ( count >= 16 ) {
		const unsigned int *dw = (const unsigned int *)src0;
		const unsigned int *sw = (const unsigned int *)src1;
		unsigned int nm2 = count / 16;

		for ( i = 0; i < nm2; i += 4 ) {
			unsigned int tmp = ( dw[i + 0] - sw[i + 0] )
				| ( dw[i + 1] - sw[i + 1] )
				| ( dw[i + 2] - sw[i + 2] )
				| ( dw[i + 3] - sw[i + 3] );
			if ( tmp ) {
				return 0;
			}
		}
	}
	if ( count & 15 ) {
		const unsigned char *d = (const unsigned char *)src0;
		const unsigned char *s = (const unsigned char *)src1;

		for ( i = count & 0xfffffff0; i < count; i++ ) {
			if ( d[i] != s[i] ) {
				return 0;
			}
		}
	}
	return 1;
}

void Com_Prefetch (const void *s, const unsigned int bytes, e_prefetch type)
{
	if ( type == PRE_WRITE || !s || !bytes ) {
		return;
	}
	const unsigned char *p = (const unsigned char *)s;
	unsigned int limit = bytes > 4096 ? 4096 : bytes;
	unsigned int acc = 0;
	for ( unsigned int i = 0; i < limit; i += 32 ) {
		acc += p[i];
	}
	(void)acc;
}

void Com_Memcpy (void* dest, const void* src, const int count) {
	memcpy( dest, src, count );
}
