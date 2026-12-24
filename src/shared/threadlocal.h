/*
===========================================================================
Call of Duty: World at War converter tools.

One object per calling thread, created on first use.
===========================================================================
*/

#ifndef THREADLOCAL_H
#define THREADLOCAL_H

#include <windows.h>
#include <intrin.h>
#include <assert.h>
#include <vector>

/*
=============
CriticalSection
=============
*/
class CriticalSection {
public:
	CriticalSection() {
		InitializeCriticalSection( &criticalSection );
	}
	~CriticalSection() {
		DeleteCriticalSection( &criticalSection );
	}

	void Enter() {
		EnterCriticalSection( &criticalSection );
	}
	void Leave() {
		LeaveCriticalSection( &criticalSection );
	}

private:
	CRITICAL_SECTION criticalSection;
};

/*
=============
CriticalSectionLock

Holds a critical section for the lifetime of the object.
=============
*/
class CriticalSectionLock {
public:
	CriticalSectionLock( CriticalSection *section ) {
		criticalSection = section;
		criticalSection->Enter();
	}
	~CriticalSectionLock() {
		criticalSection->Leave();
	}

private:
	CriticalSection *criticalSection;
};

/*
=============
ThreadLocal

One object of type T per calling thread, created on first use.
=============
*/
template<class T>
class ThreadLocal {
public:
	T *operator->() {
		T *value = Get();
		assert( value );
		return value;
	}

	operator T *() {
		return Find();
	}

	void Lock() {
		criticalSection.Enter();
	}

	void Unlock() {
		criticalSection.Leave();
	}

	T *Get() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				return values[index];
			}
		}
		return Create();
	}

	T *Find() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				return values[index];
			}
		}
		return 0;
	}

	T *Set( T *value ) {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				values[index] = value;
				return value;
			}
		}
		threadIds.push_back( threadId );
		values.push_back( value );
		return value;
	}

	T *Create() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				return values[index];
			}
		}
		T *value = new T;
		threadIds.push_back( threadId );
		values.push_back( value );
		return value;
	}

	void Remove() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				if ( threadIds.size() > 1 && index != threadIds.size() - 1 ) {
					threadIds[index] = threadIds[threadIds.size() - 1];
					values[index] = values[threadIds.size() - 1];
				}
				values.pop_back();
				threadIds.pop_back();
				return;
			}
		}
	}

	void Destroy() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				delete values[index];
				if ( threadIds.size() > 1 && index != threadIds.size() - 1 ) {
					threadIds[index] = threadIds[threadIds.size() - 1];
					values[index] = values[threadIds.size() - 1];
				}
				values.pop_back();
				threadIds.pop_back();
				return;
			}
		}
	}

private:

	std::vector<DWORD> threadIds;
	std::vector<T *> values;
	CriticalSection criticalSection;
};

/*
=============
ThreadLocal<T[N]>

One array of N elements of type T per calling thread, created on first use
and freed with the object.
=============
*/
template<class T, int N>
class ThreadLocal<T[N]> {
public:
	~ThreadLocal() {
		CriticalSectionLock lock( &criticalSection );
		while ( values.size() ) {
			delete[] values.back();
			values.pop_back();
		}
	}

	operator T *() {
		return Get();
	}

	T *Get() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				return values[index];
			}
		}
		return Create();
	}

	T *Create() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				return values[index];
			}
		}
		T *value = new T[N];
		threadIds.push_back( threadId );
		values.push_back( value );
		return value;
	}

	void Destroy() {
		CriticalSectionLock lock( &criticalSection );
		DWORD threadId = GetCurrentThreadId();
		for ( unsigned int index = 0; index < threadIds.size(); index++ ) {
			if ( threadIds[index] == threadId ) {
				delete[] values[index];
				if ( threadIds.size() > 1 && index != threadIds.size() - 1 ) {
					threadIds[index] = threadIds[threadIds.size() - 1];
					values[index] = values[threadIds.size() - 1];
				}
				values.pop_back();
				threadIds.pop_back();
				return;
			}
		}
	}

private:

	std::vector<DWORD> threadIds;
	std::vector<T *> values;
	CriticalSection criticalSection;
};

#endif
