//
// Copyright 2025 voidtools / David Carpenter
// 
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
// fixed sized wchar string functions

#include "viv.h"

static const utf8_t *_string_get_utf8_char(const utf8_t *s,int *pch);

uintptr_t string_get_length(const wchar_t *text)
{
	const wchar_t *p;
	
	p = text;
	
	while(*p)
	{
		p++;
	}
	
	return (uintptr_t)(p - text);
}

wchar_t *string_alloc(const wchar_t *s)
{
	uintptr_t wlen;
	wchar_t *p;
	
	wlen = string_get_length(s);
	p = (wchar_t *)mem_alloc((wlen + 1) * sizeof(wchar_t));
	
	CopyMemory(p,s,(wlen + 1) * sizeof(wchar_t));
		
	return p;
}

wchar_t *string_alloc_utf8(const utf8_t *s)
{
	uintptr_t wlen;
	wchar_t *p;
	
	wlen = MultiByteToWideChar(CP_UTF8,0,s,-1,0,0);
	
	p = (wchar_t *)mem_alloc((wlen + 1) * sizeof(wchar_t));
	p[0] = 0;
	
	if (wlen > 0)
	{
		if (MultiByteToWideChar(CP_UTF8,0,s,-1,p,(int)(wlen + 1)) <= 0)
		{
			p[0] = 0;
		}
	}
		
	return p;
}

void string_copy(wchar_t *d,const wchar_t *s)
{
	uintptr_t size;
	
	size = STRING_SIZE - 1;
	
	while(*s)
	{
		if (!size) 
		{
			break;
		}
		
		size--;
		*d++ = *s++;
	}
	
	*d = 0;
}

void string_copy_with_bufsize(wchar_t *d,SIZE_T bufsize,const wchar_t *s)
{
	uintptr_t size;
	
	// bufsize 是无符号数。若传 0，bufsize-1 会下溢成极大值，
	// 下面的循环就永远填不满，一直写到源串末尾 —— 必然越界。
	if (!bufsize)
	{
		return;
	}
	
	size = bufsize - 1;
	
	while(*s)
	{
		if (!size) 
		{
			break;
		}
		
		size--;
		*d++ = *s++;
	}
	
	*d = 0;
}

void string_copy_utf8_string(wchar_t *buf,const utf8_t *s)
{
	int length;

	length = MultiByteToWideChar(CP_UTF8,0,s,-1,buf,STRING_SIZE);

	// MultiByteToWideChar truncates without a terminator when the buffer
	// is too small (or fails on invalid sequences); force a terminator so
	// buf is always a valid NUL-terminated string.
	if (length <= 0)
	{
		// 失败/超长时缓冲区内容未定义，必须以 buf[0] 置空串，保证是有效字符串。
		buf[0] = 0;
	}
}

void string_cat(wchar_t *buf,const wchar_t *s)
{
	wchar_t *d;
	uintptr_t size;
	
	size = STRING_SIZE;
	
	size--;
	
	d = buf;
	while(*d)
	{
		d++;
		size--;
	}
	
	while(*s)
	{
		if (!size) break;
		
		size--;
		*d++ = *s;
		s++;
	}
	
	*d = 0;
}

void string_cat_utf8(wchar_t *buf,const utf8_t *s)
{
	wchar_t s_wbuf[STRING_SIZE];
	
	string_copy_utf8_string(s_wbuf,s);
	
	string_cat(buf,s_wbuf);
}

void string_cat_path_separator(wchar_t *buf)
{
	uintptr_t len;
	
	len = string_get_length(buf);
	
	if ((len) && (buf[len-1] == '\\'))
	{
		return;
	}
	
	string_cat(buf,L"\\");
}

int string_compare(const wchar_t *s1,const wchar_t *s2)
{
	const wchar_t *p1;
	const wchar_t *p2;
	int c;
	
	p1 = s1;
	p2 = s2;
	
	for(;;)
	{
		c = *p1 - *p2;
		if (c) return c;
		
		if (!*p1) break;
		if (!*p2) break;
		
		p1++;
		p2++;
	}
	
	return 0;
}

int string_istartwith_lowercase_ascii(const wchar_t *s1,const char *lowercase_ascii_s2)
{
	const wchar_t *p1;
	const char *p2;
	
	p1 = s1;
	p2 = lowercase_ascii_s2;
	
	while(*p2)
	{
		if (wchar_lowercase_ascii(*p2) != *p1)
		{
			return 0;
		}
		
		p1++;
		p2++;
	}
	
	return 1;
}

int string_icompare_lowercase_ascii(const wchar_t *s1,const char *lowercase_ascii_s2)
{
	const wchar_t *p1;
	const char *p2;
	int c;
	
	p1 = s1;
	p2 = lowercase_ascii_s2;
	
	for(;;)
	{
		c = wchar_lowercase_ascii(*p1) - *p2;
		if (c) return c;
		
		if (!*p1) break;
		if (!*p2) break;
		
		p1++;
		p2++;
	}
	
	return 0;
}


int string_compare_ascii(const wchar_t *s1,const char *ascii_s2)
{
	const wchar_t *p1;
	const char *p2;
	int c;
	
	p1 = s1;
	p2 = ascii_s2;
	
	for(;;)
	{
		c = *p1 - *p2;
		if (c) return c;
		
		if (!*p1) break;
		if (!*p2) break;
		
		p1++;
		p2++;
	}
	
	return 0;
}

int string_to_int(wchar_t *s)
{
	int i;
	int sign;
	
	sign = 1;
	i = 0;
	
	if (*s == '-')
	{
		sign = -1;
		s++;
	}
	
	while(*s)
	{
		if ((*s >= '0') && (*s <= '9'))
		{
			i *= 10;
			i += *s - '0';
		}
		
		s++;
	}
	
	return i * sign;
}

// %s = utf8, %S = wchar, %f == 0.3f
void string_vprintf(wchar_t *wbuf,const char *format,va_list argptr)
{
	const char *fp;
	wchar_t *d;
	wchar_t *e;
	
	fp = format;
	d = wbuf;
	e = wbuf + STRING_SIZE - 1;
	
	while(*fp)
	{
		if (*fp == '%')
		{
			int leading_zero;
			//int dp;
			
			fp++;
			
			leading_zero = 0;
			//dp = 6;
			
			if (*fp == '0')
			{
				leading_zero = 1;
				fp++;
			}
			
			if (*fp == '.')
			{
				fp++;
				if ((*fp >= '0') && (*fp <= '9'))
				{
			//		dp = *fp - '0';
					fp++;
				}
			}
			
			switch(*fp)
			{
				case '%':
					if (d < e)
					{
						*d++ = '%';
					}
					break;

				case 'd':
				case 'u':
					{
						int num;
						wchar_t numbuf[64];
						const wchar_t *s;

						num = va_arg(argptr,int);

						string_format_number(numbuf,num);
						
						s = numbuf;
						
						while(*s)
						{
							if (d < e)
							{
								*d++ = *s;
							}
							
							s++;
						}
					}
					break;
			
				case 'c':
					{
						int ch;

						// ASCII ch
						ch = va_arg(argptr,int);

						if (d < e)
						{
							*d++ = ch;
						}
					}
					break;
								
				case 'C':
					{
						int ch;

						// wchar
						ch = va_arg(argptr,int);

						if (d < e)
						{
							*d++ = ch;
						}
					}
					break;
								
				case 'p':
					{
						uintptr_t num;
						wchar_t numbuf[64];
						const wchar_t *s;

						num = va_arg(argptr,uintptr_t);

						string_format_number(numbuf,num);
						
						s = numbuf;
						
						while(*s)
						{
							if (d < e)
							{
								*d++ = *s;
							}
							
							s++;
						}
					}
					break;

				case 'f':
					{
						double dv;
						int num;
						wchar_t numbuf[64];
						const wchar_t *s;
						uintptr_t lz;

						dv = va_arg(argptr,double);
						if (dv != dv) dv = 0.0;
						if (dv > 2000000.0) dv = 2000000.0;
						if (dv < -2000000.0) dv = -2000000.0;
						if (dv < 0.0)
						{
							num = (int)(-dv * 1000.0 + 0.5);
							if (num && (d < e))
							{
								*d++ = '-';
							}
						}
						else
						{
							num = (int)(dv * 1000.0 + 0.5);
						}

						string_format_number(numbuf,num / 1000);
						
						s = numbuf;
						
						while(*s)
						{
							if (d < e)
							{
								*d++ = *s;
							}
							
							s++;
						}

						if (d < e)
						{
							*d++ = '.';
						}

						string_format_number(numbuf,num % 1000);
						
						if (string_get_length(numbuf) <= 3)
						{
							for(lz=0;lz<3-string_get_length(numbuf);lz++)
							{
								if (d < e)
								{
									*d++ = '0';
								}
							}
						}

						s = numbuf;
						
						while(*s)
						{
							if (d < e)
							{
								*d++ = *s;
							}
							
							s++;
						}
					}
					break;

				case 's':
					{
						const utf8_t *utf8_string;
						wchar_t converted_s[STRING_SIZE];
						wchar_t *s;
						
						utf8_string = va_arg(argptr,const utf8_t *);
						if (!utf8_string) utf8_string = (const utf8_t *)"";
						
						string_copy_utf8_string(converted_s,utf8_string);
						s = converted_s;
						
						while(*s)
						{
							if (d < e)
							{
								*d++ = *s;
							}
							
							s++;
						}
					}
					break;

				case 'S':
					{
						const wchar_t *s;
						
						s = va_arg(argptr,const wchar_t *);
						if (!s) s = L"";
						
						while(*s)
						{
							if (d < e)
							{
								*d++ = *s;
							}
							
							s++;
						}
					}
					break;
			}

			fp++;
		}
		else
		{
			int ch;
			
			fp = _string_get_utf8_char(fp,&ch);
			
			if (ch > 0xFFFF && ch <= 0x10FFFF)
			{
				ch -= 0x10000;
				if (d + 1 < e)
				{
					*d++ = (wchar_t)(0xD800 + (ch >> 10));
					*d++ = (wchar_t)(0xDC00 + (ch & 0x3FF));
				}
			}
			else
			if (d < e)
			{
				*d++ = (wchar_t)ch;
			}
		}
	}
	
	*d = 0;
}

// read a single character from a utf8 stream.
// returns the next character in the utf8 stream.
// sets pch to the read character.
static const utf8_t *_string_get_utf8_char(const utf8_t *s,int *pch)
{
	const utf8_t *p;
	
	p = s;
	
	if (*p & 0x80)
	{
		if (((*p & 0xE0) == 0xC0) && (p[1]))
		{
			*pch = ((*p & 0x1f) << 6) | (p[1] & 0x3f);

			p += 2;
		}
		else
		if (((*p & 0xF0) == 0xE0) && (p[1]) && (p[2]))
		{
			*pch = ((*p & 0x0f) << 12) | ((p[1] & 0x3f) << 6) | (p[2] & 0x3f);

			p += 3;
		}
		else
		if (((p[0] & 0xF8) == 0xF0)&& (p[1]) && (p[2]) && (p[3]))
		{
			*pch = ((*p & 0x07) << 18) | ((p[1] & 0x3f) << 12) | ((p[2] & 0x3f) << 6) | (p[3] & 0x3f);

			p += 4;
		}
		else
		{
			*pch = 0xffff;

			p++;
		}
	}
	else
	{
		*pch = *p;
		
		p++;
	}
	
	return p;
}

void string_printf(wchar_t *wbuf,const char *format,...)
{
	va_list args;
	
	va_start(args,format);
	string_vprintf(wbuf,format,args);
	va_end(args);
}

wchar_t *string_format_number(wchar_t *buf,__int64 number)
{
	wchar_t backbuf[MAX_PATH];
	wchar_t *n;
	wchar_t *d;
	unsigned __int64 unum;
	
	d = buf;
	
	if (number < 0)
	{
		unum = (unsigned __int64)(-(number + 1)) + 1;
		*d++ = '-';
	}
	else
	{
		unum = (unsigned __int64)number;
	}

	if (!unum)
	{
		*d++ = '0';
		*d = 0;
		return d;
	}
	
	n = backbuf;
	
	while(unum)
	{
		*n++ = (wchar_t)((unum % 10) + '0');
		unum /= 10;
	}

	while(n > backbuf)
	{
		n--;
		
		*d = *n;
		
		d++;
	}
	*d = 0;
	
	return d;
}

int string_get_appdata_path(wchar_t *buf)
{
	LPITEMIDLIST pidl;
	int ret;
	
	ret = 0;

	if (SUCCEEDED(SHGetSpecialFolderLocation(0,CSIDL_APPDATA,&pidl)))
	{
		if (SHGetPathFromIDList(pidl,buf))
		{
			ret = 1;
		}

		CoTaskMemFree(pidl);
	}
	
	return ret;
}

const wchar_t *string_get_filename_part(const wchar_t *s)
{
	const wchar_t *p;
	const wchar_t *last;
	
	p = s;
	last = s;
	
	while(*p)	
	{
		if (*p == '\\')
		{
			last = p + 1;
		}
		
		p++;
	}
	
	return last;
}

void string_path_combine_utf8(wchar_t *wbuf,const wchar_t *path,const utf8_t *filename)
{
	wchar_t subpath[STRING_SIZE];
	
	string_copy_utf8_string(subpath,filename);
	
	string_path_combine(wbuf,path,subpath);
}

// if path is null the current directory is used.
void string_path_combine(wchar_t *wbuf,const wchar_t *path,const wchar_t *filename)
{
	PathCombine(wbuf,path,filename);
}

void string_get_path_part(wchar_t *wbuf,const wchar_t *s)
{
	const wchar_t *p;
	const wchar_t *last;
	
	p = s;
	last = s;
	
	while(*p)	
	{
		if (*p == '\\')
		{
			last = p;
		}
		
		p++;
	}
	
	os_copy_memory(wbuf,s,(char *)last - (char *)s);
	wbuf[last - s] = 0;
}

void string_get_exe_path(wchar_t *wbuf)
{
	wchar_t exe_filename[STRING_SIZE];

	GetModuleFileNameW(0,exe_filename,STRING_SIZE);
	string_get_path_part(wbuf,exe_filename);
}

// buf must have size STRING_SIZE + 1
void string_copy_double_null(wchar_t *buf,wchar_t *s)
{
	wchar_t *d;
	wchar_t *p;
	
	d = buf;
	p = s;
	
	while(*p)
	{
		*d++ = *p++;
	}

	*d++ = 0;
	*d = 0;	
}

// assumes buf is a filename only (no path)
void string_remove_extension(wchar_t *buf)
{
	wchar_t *p;
	wchar_t *last;
	
	last = 0;
	
	p = buf;
	while(*p)
	{
		if (*p == '.')
		{
			last = p;
		}
		
		p++;
	}
	
	if (last)
	{
		*last = 0;
	}
}

// does not include the dot.
// returns an empty string if no extension.
wchar_t *string_get_extension(const wchar_t *s)
{
	const wchar_t *p;
	const wchar_t *last;
	
	last = L"";
	
	p = s;
	while(*p)
	{
		if (*p == '.')
		{
			last = p + 1;
		}
		
		p++;
	}

	return (wchar_t *)last;	
}

wchar_t *string_skip_ws(const wchar_t *p)
{
	while(*p)
	{
		if (!wchar_is_ws(*p))
		{
			break;
		}
		
		p++;
	}
	
	return (wchar_t *)p;
}

wchar_t *string_get_word(wchar_t *p,wchar_t *buf,int bufsize)
{
	wchar_t *d;
	int is_quote;
	
	d = buf;
	is_quote = 0;

	while(*p)
	{
		if ((*p == '"') && (p[1] == '"'))
		{
			p += 2;
			if (bufsize > 1)
			{
				*d++ = '"';
				bufsize--;
			}
		}
		else
		if (*p == '"')
		{
			is_quote = !is_quote;
			p++;
		}
		else
		if ((!is_quote) && (wchar_is_ws(*p)))
		{
			break;
		}
		else
		{
			// once the buffer is full, keep skipping the rest of the
			// word so the caller continues at the next word.
			if (bufsize > 1)
			{
				*d++ = *p;
				bufsize--;
			}
			p++;
		}
	}
	
	*d = 0;
	
	return p;
}

int string_get_appdata_voidimageviewer_path(wchar_t *wbuf)
{
	wchar_t appdata_wbuf[STRING_SIZE];
	
	if (string_get_appdata_path(appdata_wbuf))
	{
		string_path_combine_utf8(wbuf,appdata_wbuf,(const utf8_t *)"voidImageViewer");

		return 1;
	}
	
	return 0;
}

BOOL string_is_dot(const wchar_t *s)
{
	const wchar_t *p;
	
	p = s;
	
	while(*p)
	{
		if (*p == '.')
		{
			return TRUE;
		}
		
		p++;
	}
	
	return FALSE;
}
