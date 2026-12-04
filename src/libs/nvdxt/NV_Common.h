/*********************************************************************NVMH2****
Path:  D:\Dev\devrel\Nvsdk\Common\include
File:  NV_Common.h

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:


******************************************************************************/

#line 18
#ifndef	__NV_COMMON_H
#define	__NV_COMMON_H

#define INLINE __forceinline


#ifndef MULTI_THREAD
#include <windows.h>
#endif
#include <assert.h>

#include "NV_Error.h"


/*
 * nvDXT 7.8x revision (reconstruction; the base text is NVIDIA's public NVSDK Common/include copy, which also defines the
 * INLINE (__forceinline) of the Utility ul headers): every object that includes this header has its
 * own static report flag (_gbNVCReportReleaseInfo in the .bss of all 7.83 library objects) and SAFE_DELETE reports through
 * FMsg when it is set (the 7.83 NormalMapMaker destructors).
 */
static bool gbNVCReportReleaseInfo = false;

#line 43
#ifndef ASSERT_IF_FAILED
#define ASSERT_IF_FAILED( hres )	\
{									\
	if( FAILED(hres) )				\
	   assert( false );				\
}
#endif

#ifndef	ASSERT_AND_RET_IF_FAILED
#define ASSERT_AND_RET_IF_FAILED(hres)	\
{										\
	if( FAILED(hres) )					\
	{									\
		assert( false );				\
		return( hres );					\
	}									\
}
#endif


#ifndef FAIL_IF_NULL
#define FAIL_IF_NULL( x )  { if( x==NULL ) { assert(false); return(E_FAIL); } }
#endif


	// FDebug defined in NV_Error.h
#ifndef ASSERT_MSG
	#define ASSERT_MSG( var, msg )	\
	{									\
		if( !(var) )					\
		{								\
			FDebug( msg );				\
		}								\
		assert(var);					\
	}
#endif

#ifndef SAFE_ARRAY_DELETE
#define SAFE_ARRAY_DELETE(p)  { if(p) { delete [] (p);  p=NULL; } }
#endif

#ifndef SAFE_DELETE
#define SAFE_DELETE(p)  { if( gbNVCReportReleaseInfo ) { FMsg( "SAFE_DELETE: %35s = 0x%8.8X\n", #p, p ); } \
                         if(p) { delete (p);     (p)=NULL; } }
#endif

#ifndef SAFE_RELEASE
#define SAFE_RELEASE(p) { if(p) { (p)->Release(); (p)=NULL; } }
#endif
  
///////////////////////////////////////////////////////////////


#define ifnot(x)  if (!(x))
#define until(x) while(!(x))
#define ever          (;;)
#define wait        do {}
#define nothing     {}


///////////////////////////////////////////////////////////////
// @@ extract more of these from ulCommon.h

typedef unsigned short		USHORT;
typedef unsigned short		ushort;


#endif
