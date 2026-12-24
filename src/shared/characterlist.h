/* Distributed under the terms in COPYING (GPL version 3 or later, with id Software's additional terms). */

#ifndef CONVERTER_CHARACTERLIST_H
#define CONVERTER_CHARACTERLIST_H

// Maximum character entries in a multiplayer type (mptype.dll) or an AI type (aitype.dll).
#ifdef MPTYPE_EXPORTS
#define MAX_CHARACTERS 50
#else
#define MAX_CHARACTERS 8
#endif

#endif
