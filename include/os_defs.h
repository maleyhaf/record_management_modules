#ifndef __OS_DETECTION_DEFS_HEADER__
#define __OS_DETECTION_DEFS_HEADER__

/* System include files. */
#ifndef MAKEDEPEND
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#endif


/*
 * Compilation Environment Identification
 */
#if defined( __NetBSD__ ) || defined( __OpenBSD__ ) || defined( __FreeBSD__ )

#   define OS_BSD

#elif defined ( __linux__ ) || defined ( __linux ) || defined( linux )

#   define OS_LINUX

#elif defined ( __APPLE__ ) && defined ( __MACH__ )

#   define OS_DARWIN

// windows is not implemented since not marked
// but i added here for completeness
#elif defined ( _WIN32 ) || defined ( _WIN64 ) || defined ( __WIN32__ ) || defined ( __TOS_WIN__ ) // not implemented

#   define OS_WINDOWS

#else
#   error Unknown operating system -- need more defines in os_defs.h!
#endif



/** if we are on one of the Unix type platforms, define OS_UNIX */
#if defined( OS_FREEBSD ) || defined( OS_LINUX ) || defined( OS_DARWIN )

#  define OS_UNIX

#endif


#endif /* __OS_DETECTION_DEFS_HEADER__ */
