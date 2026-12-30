// v3.7: Real unit tests for playlist name filtering (includes src/filter_logic.h
// directly so tests exercise production matching logic rather than a duplicate).

#include <stdio.h>
#include <wchar.h>
#include <windows.h>
#include <shlwapi.h>

#include "../src/filter_logic.h"

static int failure_count;

static void expect(const char *name,int condition)
{
	if (condition)
	{
		printf("pass %s\n",name);
	}
	else
	{
		failure_count++;
		printf("FAIL %s\n",name);
	}
}

// Mirrors _viv_next shuffle scan: start at next item, wrap at most once.
static int shuffle_seek(const wchar_t *names[],int count,int current_index,int direction,const wchar_t *text,int *out_index)
{
	int index;
	int scan;

	if (count <= 0) return 0;

	index = current_index + direction;
	if (index < 0) index = count - 1;
	if (index >= count) index = 0;

	for(scan=0;scan<count;scan++)
	{
		if (filter_logic_match(1,text,names[index],names[index]))
		{
			*out_index = index;
			return 1;
		}

		index += direction;
		if (index < 0) index = count - 1;
		if (index >= count) index = 0;
	}

	return 0;
}

int main(void)
{
	const wchar_t *names[5];
	int index;

	setvbuf(stdout,NULL,_IONBF,0);

	expect("inactive filter always matches",filter_logic_match(0,L"moon",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("empty filter matches",filter_logic_match(1,L"",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("null filter matches",filter_logic_match(1,NULL,L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("null haystack returns 0 when active",filter_logic_match(1,L"sun",NULL,NULL) == 0);
	expect("case-insensitive filename match",filter_logic_match(1,L"SUN",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("substring match",filter_logic_match(1,L"set",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("no match",filter_logic_match(1,L"moon",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 0);
	expect("path mode backslash matches folder",filter_logic_match(1,L"photos\\sun",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("path mode slash detected",filter_logic_is_path_query(L"photos/sun") == 1);
	expect("path mode drive colon matches",filter_logic_match(1,L"C:",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 1);
	expect("name mode ignores folder",filter_logic_match(1,L"photos",L"sunset.jpg",L"C:\\photos\\sunset.jpg") == 0);

	names[0] = L"a.jpg";
	names[1] = L"b.png";
	names[2] = L"cat.gif";
	names[3] = L"dog.webp";
	names[4] = L"zebra.tif";

	expect("shuffle seek wraps forward",shuffle_seek(names,5,4,1,L"a",&index) == 1 && index == 0);
	expect("shuffle seek wraps backward",shuffle_seek(names,5,0,-1,L"z",&index) == 1 && index == 4);
	expect("shuffle seek no match",shuffle_seek(names,5,0,1,L"no-such",&index) == 0);

	expect("should_blank false when filter active and 0 matches",filter_logic_should_blank(1,0) == 0);
	expect("should_blank true when filter inactive and 0 matches",filter_logic_should_blank(0,0) == 1);
	expect("should_blank false when matches exist",filter_logic_should_blank(0,2) == 0);

	printf("%s: %d assertion(s) failed\n",failure_count ? "FAILURE" : "SUCCESS",failure_count);
	return failure_count ? 1 : 0;
}
