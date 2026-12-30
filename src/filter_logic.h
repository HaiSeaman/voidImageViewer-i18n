// Pure matching helpers for playlist name filtering (v3.7).
// Kept in a standalone header so tests/test_filter_logic.c exercises the exact
// same logic without requiring the Win32 main window (mirrors src/left_drag.h).

#ifndef VIV_FILTER_LOGIC_H
#define VIV_FILTER_LOGIC_H

#include <windows.h>
#include <shlwapi.h>

static int filter_logic_is_path_query(const wchar_t *query)
{
	const wchar_t *p;

	if (!query)
	{
		return 0;
	}

	for(p=query;*p;p++)
	{
		if ((*p == L'\\') || (*p == L'/') || (*p == L':'))
		{
			return 1;
		}
	}

	return 0;
}

static int filter_logic_match(int active,const wchar_t *query,const wchar_t *filename,const wchar_t *full_path)
{
	const wchar_t *haystack;

	if ((!active) || (!query) || (!query[0]))
	{
		return 1;
	}

	haystack = filter_logic_is_path_query(query) ? full_path : filename;
	if (!haystack)
	{
		return 0;
	}

	return StrStrIW(haystack,query) ? 1 : 0;
}

static int filter_logic_should_blank(int active,int match_count)
{
	return (!active) && (match_count == 0);
}

#endif
