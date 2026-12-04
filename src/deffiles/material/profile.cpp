#include <windows.h>
#include <mmsystem.h>

// Material converter profiling labels, in the order of the 69 .data relocations.
// The original profiling translation unit name is unknown.
static const char *s_profileNames[] =
{
	"PROF_TOTAL",
	"PROF_PREPROCESS",
	"PROF_COMPILE",
	"PROF_WRITE_MATERIAL",
	"PROF_IMAGE_LOAD",
	"PROF_CONVERT",
	"PROF_IMAGE_LOAD_CACHE_FILE",
	"PROF_WRITE_REQUIRED_IMAGES",
	"PROF_ASSEMBLE_SOURCE_TEXT",
	"PROF_IMAGE_SAVE_CACHE_FILE",
	"PROF_IMAGE_FREE_ALL",
	"PROF_EXTERNAL",
	"PROF_PARSE_SINGLE_TECHNIQUE",
	"PROF_DX9_PASS",
	"PROF_OGL_PASS",
	"PROF_OGL_WRITE_MATERIAL",
	"PROF_COPY_SOURCE_FILE",
	"PROF_DX9_STAGE",
	"PROF_PARSE_GET_TOKEN",
	"PROF_UPDATE_TARGET_FILE_TIME",
	"PROF_IMAGE_MAP_SOURCE",
	"PROF_IMAGE_SAVE_SOURCE",
	"PROF_PICK_COMPRESSED_SAVE_FORMAT",
	"PROF_PICK_UNCOMPRESSED_SAVE_FORMAT",
	"PROF_IMAGE_SAVE_TARGET_INFO",
	"PROF_IMAGE_TARGET_STILL_VALID",
	"PROF_IMAGE_OPEN_FILE_TO_SAVE",
	"PROF_IMAGE_SAVE",
	"PROF_IMAGE_PERFORM_COMPOSITE",
	"PROF_EVAL_SOLVE",
	"PROF_ASSEMBLE_FILENAME",
	"PROF_DX9_CACHED_COMPILE_FOR_TARGET",
	"PROF_D3DX_COMPILE_SHADER",
	"PROF_D3DX_ASSEMBLE_SHADER",
	"PROF_DX9_COMPILE_FOR_TARGET",
	"PROF_PARSE_CODE_CONSTANT_SOURCE",
	"PROF_DX_PARSE_SAMPLER",
	"PROF_DX_COMPOSITE_TEX_SPEC",
	"PROF_DX_COMPOSITE_TEX_LIST",
	"PROF_DX9_PARSE_CONSTANT_SOURCE",
	"PROF_DX_TEXTURE_FUNCTION",
	"PROF_DX9_PARSE_SHADER_ARGS",
	"PROF_DX9_PARSE_SHADER",
	"PROF_EMIT_STRING_REFERENCE",
	"PROF_EVAL_PREPROCESSOR_CONDITION",
	"PROF_EVAL_PREPROCESSOR_IFDEF",
	"PROF_EVAL_PREPROCESSOR_INCLUDE",
	"PROF_EVAL_PREPROCESSOR_DEFINE",
	"PROF_EVAL_PREPROCESSOR_UNDEFINE",
	"PROF_EVAL_PREPROCESSOR_LOOP",
	"PROF_EVAL_PREPROCESSOR_ENDLOOP",
	"PROF_IMAGE_FIND_EXISTING",
	"PROF_IMAGE_LOAD_INTERNAL",
	"PROF_IMAGE_LOAD_CACHE_FILE_OPEN",
	"PROF_IMAGE_LOAD_CACHE_FILE_READ_AND_CLOSE",
	"PROF_PARSE_UNGET",
	"PROF_FIND_CACHED_TEMPLATE",
	"PROF_FIND_CACHED_TEMPLATE_OPEN",
	"PROF_FIND_CACHED_TEMPLATE_READ_CLOSE",
	"PROF_TRANSLATE_AND_EMIT_STRING",
	"PROF_EVAL_REPLACE_LABELS",
	"PROF_IMAGE_ALLOC",
	"PROF_IMAGE_GENERATE_MIPMAPS",
	"PROF_IMAGE_LOAD_TEXTURE",
	"PROF_CUBE_MAP_FLIP",
	"PROF_IMAGE_SAVE_BITMAP",
	"PROF_IMAGE_SAVE_DXTC",
	"PROF_IMAGE_COMPRESS_DXTC",
	"PROF_NV_DXT_COMPRESS",
};

#define PROF_DEPTH 16
// Dead-code reconstruction (not original source)
// Record layout and timer behavior follow the released PC converter; source names, bodies and the Profile_ReadCycles boundary are inferred.
// Their presence in material is inferred from its 69 retained labels, corresponding private storage and WinMM footprint.
struct ProfileRecord
{
	unsigned __int64 startCycles;
	unsigned __int64 totalCycles;
	unsigned __int64 selfCycles;
	int index;
};

static ProfileRecord s_profileRecords[sizeof( s_profileNames ) / sizeof( s_profileNames[0] )];
static int s_profileStack[PROF_DEPTH];
static int g_prof_depth;
static DWORD s_profileStartTime;
static DWORD s_profileElapsedTime;

/*
=============
Profile_ReadCycles
=============
*/
static unsigned __int64 Profile_ReadCycles()
{
	unsigned int lowPart, highPart;
	__asm
	{
		push eax
		push edx
		rdtsc
		mov lowPart, eax
		mov highPart, edx
		pop edx
		pop eax
	}
	return ( (unsigned __int64)highPart << 32 ) + lowPart;
}

/*
=============
Profile_Pause
=============
*/
void Profile_Pause()
{
	unsigned __int64 cycles = Profile_ReadCycles();
	s_profileElapsedTime += timeGetTime() - s_profileStartTime;
	for ( int i = 0; i < g_prof_depth; i++ )
	{
		ProfileRecord &record = s_profileRecords[s_profileStack[i]];
		unsigned __int64 delta = cycles - record.startCycles;
		record.totalCycles += delta;
		record.selfCycles += delta;
		if ( i )
			s_profileRecords[s_profileStack[i - 1]].selfCycles -= delta;
	}
}

/*
=============
Profile_Resume
=============
*/
void Profile_Resume()
{
	s_profileStartTime = timeGetTime();
	unsigned __int64 cycles = Profile_ReadCycles();
	for ( int i = 0; i < g_prof_depth; i++ )
		s_profileRecords[s_profileStack[i]].startCycles = cycles;
}
