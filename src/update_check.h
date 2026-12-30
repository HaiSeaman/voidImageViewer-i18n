// Pure C version parsing and GitHub Releases API JSON extractor (v3.8).
// Kept standalone without WinHTTP dependencies so tests/test_update_check.c
// can exercise every edge case cleanly (mirrors src/left_drag.h and src/filter_logic.h).

#ifndef VIV_UPDATE_CHECK_H
#define VIV_UPDATE_CHECK_H

#include <stddef.h>

#define UPDATE_MAX_TAG_LEN 64
#define UPDATE_MAX_JSON_LEN (256 * 1024)

#define UPDATE_PARSE_ERROR   0
#define UPDATE_PARSE_OK      1
#define UPDATE_PARSE_SKIPPED 2

typedef struct
{
	int part[4];
} update_version_t;

typedef struct
{
	char tag[UPDATE_MAX_TAG_LEN];
	update_version_t version;
	int is_draft;
	int is_prerelease;
} update_release_info_t;

static int update_parse_version(const char *tag,update_version_t *out)
{
	const char *p;
	int idx;

	if ((!tag) || (!out))
	{
		return 0;
	}

	out->part[0] = 0;
	out->part[1] = 0;
	out->part[2] = 0;
	out->part[3] = 0;

	p = tag;
	if ((*p == 'v') || (*p == 'V'))
	{
		p++;
	}

	idx = 0;
	for(;;)
	{
		int val = 0;
		int digits = 0;

		while((*p >= '0') && (*p <= '9'))
		{
			if (digits >= 6)
			{
				return 0;
			}
			val = val * 10 + (*p - '0');
			digits++;
			p++;
		}

		if (digits == 0)
		{
			return 0;
		}

		out->part[idx++] = val;

		if (*p == '.')
		{
			if (idx >= 4)
			{
				return 0;
			}
			p++;
			continue;
		}

		// Accept end-of-string or a suffix such as "-i18n" (as used by GitHub tags).
		if ((*p == '\0') || (*p == '-') || (*p == '+'))
		{
			break;
		}

		return 0;
	}

	return (idx >= 2) ? 1 : 0;
}

static int update_compare_versions(const update_version_t *a,const update_version_t *b)
{
	int i;

	for(i=0;i<4;i++)
	{
		if (a->part[i] > b->part[i]) return 1;
		if (a->part[i] < b->part[i]) return -1;
	}

	return 0;
}

static void _update_skip_ws(const char **pp,const char *end)
{
	const char *p = *pp;

	while((p < end) && ((*p == ' ') || (*p == '\t') || (*p == '\r') || (*p == '\n')))
	{
		p++;
	}

	*pp = p;
}

static int _update_read_json_string(const char **pp,const char *end,char *out,size_t out_cap)
{
	const char *p = *pp;
	size_t n = 0;

	if ((p >= end) || (*p != '"'))
	{
		return 0;
	}
	p++;

	while(p < end)
	{
		char ch = *p++;

		if (ch == '"')
		{
			if (out && out_cap > 0)
			{
				out[n] = '\0';
			}
			*pp = p;
			return 1;
		}

		if (ch == '\\')
		{
			if (p >= end)
			{
				return 0;
			}
			ch = *p++;
			if (ch == 'u')
			{
				// Skip 4 hex digits; release tags only use ASCII characters.
				if ((end - p) < 4) return 0;
				p += 4;
				ch = '?';
			}
			else if (ch == 'n') ch = '\n';
			else if (ch == 'r') ch = '\r';
			else if (ch == 't') ch = '\t';
			else if (ch == 'b') ch = '\b';
			else if (ch == 'f') ch = '\f';
			else if ((ch != '"') && (ch != '\\') && (ch != '/'))
			{
				return 0;
			}
		}
		else if ((unsigned char)ch < 0x20)
		{
			return 0;
		}

		if (out && out_cap > 0)
		{
			if (n + 1 >= out_cap)
			{
				return 0;
			}
			out[n++] = ch;
		}
	}

	return 0;
}

static int _update_read_json_bool(const char **pp,const char *end,int *out_val)
{
	const char *p = *pp;

	if (((end - p) >= 4) && (p[0] == 't') && (p[1] == 'r') && (p[2] == 'u') && (p[3] == 'e'))
	{
		*out_val = 1;
		*pp = p + 4;
		return 1;
	}
	if (((end - p) >= 5) && (p[0] == 'f') && (p[1] == 'a') && (p[2] == 'l') && (p[3] == 's') && (p[4] == 'e'))
	{
		*out_val = 0;
		*pp = p + 5;
		return 1;
	}

	return 0;
}

static int _update_str_eq(const char *a,const char *b)
{
	while(*a && *b)
	{
		if (*a != *b) return 0;
		a++;
		b++;
	}
	return (*a == *b);
}

// Parses only top-level "tag_name", "draft", and "prerelease" from GitHub's
// /releases/latest JSON object, safely ignoring nested objects/arrays.
static int update_parse_github_release(const char *json,size_t len,update_release_info_t *out)
{
	const char *p;
	const char *end;
	int depth = 0;
	int expect_key = 0;
	int got_tag = 0;

	if ((!json) || (!out) || (len == 0) || (len > UPDATE_MAX_JSON_LEN))
	{
		return UPDATE_PARSE_ERROR;
	}

	out->tag[0] = '\0';
	out->is_draft = 0;
	out->is_prerelease = 0;
	out->version.part[0] = 0;
	out->version.part[1] = 0;
	out->version.part[2] = 0;
	out->version.part[3] = 0;

	p = json;
	end = json + len;
	_update_skip_ws(&p,end);
	if ((p >= end) || (*p != '{'))
	{
		return UPDATE_PARSE_ERROR;
	}

	while(p < end)
	{
		char ch = *p;

		if (depth == 1 && expect_key)
		{
			_update_skip_ws(&p,end);
			if (p >= end) break;
			if (*p == '}')
			{
				depth--;
				p++;
				break;
			}
			if (*p == '"')
			{
				char key[64];
				if (!_update_read_json_string(&p,end,key,sizeof(key)))
				{
					// Key longer than 63 chars: skip cleanly if valid string.
					return UPDATE_PARSE_ERROR;
				}
				_update_skip_ws(&p,end);
				if ((p >= end) || (*p != ':'))
				{
					return UPDATE_PARSE_ERROR;
				}
				p++;
				_update_skip_ws(&p,end);

				if (_update_str_eq(key,"tag_name"))
				{
					if (!_update_read_json_string(&p,end,out->tag,sizeof(out->tag)))
					{
						return UPDATE_PARSE_ERROR;
					}
					got_tag = 1;
				}
				else if (_update_str_eq(key,"draft"))
				{
					if (!_update_read_json_bool(&p,end,&out->is_draft))
					{
						return UPDATE_PARSE_ERROR;
					}
				}
				else if (_update_str_eq(key,"prerelease"))
				{
					if (!_update_read_json_bool(&p,end,&out->is_prerelease))
					{
						return UPDATE_PARSE_ERROR;
					}
				}
				expect_key = 0;
				continue;
			}
			return UPDATE_PARSE_ERROR;
		}

		if (ch == '"')
		{
			if (!_update_read_json_string(&p,end,NULL,0))
			{
				return UPDATE_PARSE_ERROR;
			}
			continue;
		}

		if ((ch == '{') || (ch == '['))
		{
			depth++;
			p++;
			if ((depth == 1) && (ch == '{'))
			{
				expect_key = 1;
			}
			continue;
		}

		if ((ch == '}') || (ch == ']'))
		{
			if (depth <= 0) return UPDATE_PARSE_ERROR;
			depth--;
			p++;
			if (depth == 0)
			{
				break;
			}
			continue;
		}

		if ((depth == 1) && (ch == ','))
		{
			expect_key = 1;
		}

		p++;
	}

	if ((depth != 0) || (!got_tag))
	{
		return UPDATE_PARSE_ERROR;
	}

	if (out->is_draft || out->is_prerelease)
	{
		return UPDATE_PARSE_SKIPPED;
	}

	if (!update_parse_version(out->tag,&out->version))
	{
		return UPDATE_PARSE_ERROR;
	}

	return UPDATE_PARSE_OK;
}

#endif
