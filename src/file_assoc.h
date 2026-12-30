// Windows file association & Default Apps registration helpers.
// Kept standalone (mirrors src/left_drag.h, src/filter_logic.h, src/update_check.h)
// so tests/test_file_assoc.c can exercise real registry writes safely via
// RegOverridePredefKey without touching the user's real HKCU hive.

#ifndef VIV_FILE_ASSOC_H
#define VIV_FILE_ASSOC_H

#include <windows.h>
#include <shlwapi.h>
#include <shlobj.h>

#define VIV_ASSOC_APP_NAME L"void Image Viewer"
#define VIV_ASSOC_PROGID_PREFIX L"voidImageViewer."
#define VIV_ASSOC_BACKUP_VALUE L"voidImageViewer.Backup"
#define VIV_ASSOC_CAPABILITIES_KEY L"SOFTWARE\\voidImageViewer\\Capabilities"
#define VIV_ASSOC_FILE_ASSOC_KEY L"SOFTWARE\\voidImageViewer\\Capabilities\\FileAssociations"
#define VIV_ASSOC_REGISTERED_APPS_KEY L"SOFTWARE\\RegisteredApplications"
#define VIV_ASSOC_REGISTERED_APP_NAME L"voidImageViewer"
#define VIV_ASSOC_APPLICATIONS_KEY L"SOFTWARE\\Classes\\Applications\\voidImageViewer.exe"
#define VIV_ASSOC_APPLICATIONS_CMD_KEY L"SOFTWARE\\Classes\\Applications\\voidImageViewer.exe\\shell\\open\\command"
#define VIV_ASSOC_APPLICATIONS_TYPES_KEY L"SOFTWARE\\Classes\\Applications\\voidImageViewer.exe\\SupportedTypes"
#define VIV_ASSOC_UNINSTALL_KEY L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\voidImageViewer"

static int _viv_assoc_wlen(const wchar_t *s)
{
	int n = 0;
	while(s[n]) n++;
	return n;
}

static int _viv_assoc_fmt_command(wchar_t *out,size_t out_cap,const wchar_t *exe_path)
{
	if (!out || !exe_path || !exe_path[0]) return 0;
	if ((size_t)_viv_assoc_wlen(exe_path) + 7 >= out_cap) return 0;
	return wsprintfW(out,L"\"%s\" \"%%1\"",exe_path) > 0;
}

static int _viv_assoc_fmt_icon(wchar_t *out,size_t out_cap,const wchar_t *exe_path)
{
	if (!out || !exe_path || !exe_path[0]) return 0;
	if ((size_t)_viv_assoc_wlen(exe_path) + 3 >= out_cap) return 0;
	return wsprintfW(out,L"%s,0",exe_path) > 0;
}

static int _viv_assoc_ascii_to_wide(const char *src,wchar_t *dst,size_t dst_cap)
{
	size_t i = 0;
	if (!src || !dst || dst_cap == 0) return 0;
	while(src[i])
	{
		if (i + 1 >= dst_cap)
		{
			dst[0] = 0;
			return 0;
		}
		dst[i] = (wchar_t)(unsigned char)src[i];
		i++;
	}
	dst[i] = 0;
	return 1;
}

static int _viv_assoc_utf8_to_wide(const char *src,wchar_t *dst,size_t dst_cap)
{
	int n;
	if (!src || !dst || dst_cap == 0) return 0;
	n = MultiByteToWideChar(CP_UTF8,0,src,-1,dst,(int)dst_cap);
	if (n <= 0)
	{
		dst[0] = 0;
		return 0;
	}
	return 1;
}

static int _viv_assoc_reg_get_sz(HKEY hkey,const wchar_t *name,wchar_t *buf,DWORD buf_chars)
{
	DWORD type = 0;
	DWORD cb = 0;
	if (!buf || buf_chars == 0) return 0;
	cb = (buf_chars - 1) * sizeof(wchar_t);
	if (RegQueryValueExW(hkey,name,0,&type,(BYTE *)buf,&cb) == ERROR_SUCCESS)
	{
		if ((type == REG_SZ) || (type == REG_EXPAND_SZ))
		{
			DWORD chars = cb / sizeof(wchar_t);
			if (chars >= buf_chars) chars = buf_chars - 1;
			buf[chars] = 0;
			return 1;
		}
	}
	return 0;
}

static int _viv_assoc_reg_set_sz(HKEY hkey,const wchar_t *name,const wchar_t *val)
{
	DWORD cb = (DWORD)((_viv_assoc_wlen(val) + 1) * sizeof(wchar_t));
	return RegSetValueExW(hkey,name,0,REG_SZ,(const BYTE *)val,cb) == ERROR_SUCCESS;
}

static int _viv_assoc_reg_value_exists(HKEY hkey,const wchar_t *name)
{
	DWORD type = 0;
	DWORD cb = 0;
	return RegQueryValueExW(hkey,name,0,&type,NULL,&cb) == ERROR_SUCCESS;
}

static int _viv_assoc_build_ext_names(const char *ext,wchar_t *dot_ext,size_t dot_cap,wchar_t *progid,size_t progid_cap)
{
	wchar_t ext_w[64];
	if (!_viv_assoc_ascii_to_wide(ext,ext_w,64)) return 0;
	if (!ext_w[0] || dot_cap < 4 || progid_cap < 20) return 0;
	if ((size_t)_viv_assoc_wlen(ext_w) + 2 >= dot_cap) return 0;
	if ((size_t)_viv_assoc_wlen(ext_w) + 18 >= progid_cap) return 0;
	wsprintfW(dot_ext,L".%s",ext_w);
	wsprintfW(progid,L"%s%s",VIV_ASSOC_PROGID_PREFIX,ext_w);
	return 1;
}

static void _viv_assoc_sync_app_globals(const wchar_t *exe_path)
{
	HKEY hkey;
	wchar_t buf[1024];

	if (!exe_path || !exe_path[0]) return;
	if (_viv_assoc_wlen(exe_path) >= 1000) return;

	// Update Applications\voidImageViewer.exe so existing UserChoice entries
	// pointing to Applications\voidImageViewer.exe never stay stuck on a dead path.
	if (RegCreateKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,L"FriendlyAppName",VIV_ASSOC_APP_NAME);
		RegCloseKey(hkey);
	}
	if (RegCreateKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_CMD_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		if (_viv_assoc_fmt_command(buf,1024,exe_path))
		{
			_viv_assoc_reg_set_sz(hkey,NULL,buf);
		}
		RegCloseKey(hkey);
	}

	// Register Windows 10/11 Default Apps Capabilities & RegisteredApplications.
	if (RegCreateKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_CAPABILITIES_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,L"ApplicationName",VIV_ASSOC_APP_NAME);
		_viv_assoc_reg_set_sz(hkey,L"ApplicationDescription",VIV_ASSOC_APP_NAME);
		if (_viv_assoc_fmt_icon(buf,1024,exe_path))
		{
			_viv_assoc_reg_set_sz(hkey,L"ApplicationIcon",buf);
		}
		RegCloseKey(hkey);
	}
	if (RegCreateKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_REGISTERED_APPS_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,VIV_ASSOC_REGISTERED_APP_NAME,VIV_ASSOC_CAPABILITIES_KEY);
		RegCloseKey(hkey);
	}
}

static void _viv_assoc_cleanup_app_globals_if_empty(const wchar_t *exe_path)
{
	HKEY hkey;
	DWORD subkeys = 0;
	DWORD values = 0;
	int assoc_empty = 1;
	int types_empty = 1;

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_FILE_ASSOC_KEY,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		if (RegQueryInfoKeyW(hkey,NULL,NULL,NULL,&subkeys,NULL,NULL,&values,NULL,NULL,NULL,NULL) == ERROR_SUCCESS)
		{
			if (values > 0) assoc_empty = 0;
		}
		RegCloseKey(hkey);
	}

	if (assoc_empty)
	{
		if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_REGISTERED_APPS_KEY,0,KEY_SET_VALUE,&hkey) == ERROR_SUCCESS)
		{
			RegDeleteValueW(hkey,VIV_ASSOC_REGISTERED_APP_NAME);
			RegCloseKey(hkey);
		}
		SHDeleteKeyW(HKEY_CURRENT_USER,VIV_ASSOC_CAPABILITIES_KEY);
		if (RegOpenKeyExW(HKEY_CURRENT_USER,L"SOFTWARE\\voidImageViewer",0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
		{
			subkeys = 0;
			values = 0;
			if (RegQueryInfoKeyW(hkey,NULL,NULL,NULL,&subkeys,NULL,NULL,&values,NULL,NULL,NULL,NULL) == ERROR_SUCCESS)
			{
				RegCloseKey(hkey);
				if (subkeys == 0 && values == 0)
				{
					SHDeleteKeyW(HKEY_CURRENT_USER,L"SOFTWARE\\voidImageViewer");
				}
			}
			else
			{
				RegCloseKey(hkey);
			}
		}
	}

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_TYPES_KEY,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		values = 0;
		if (RegQueryInfoKeyW(hkey,NULL,NULL,NULL,NULL,NULL,NULL,&values,NULL,NULL,NULL,NULL) == ERROR_SUCCESS)
		{
			if (values > 0) types_empty = 0;
		}
		RegCloseKey(hkey);
	}

	if (types_empty && assoc_empty)
	{
		int can_delete = 1;
		// Only remove Applications\voidImageViewer.exe if it points to this exe
		// or to a missing file, so a separate portable copy isn't clobbered.
		if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_CMD_KEY,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
		{
			wchar_t cur_cmd[1024];
			wchar_t expected_cmd[1024];
			if (_viv_assoc_reg_get_sz(hkey,NULL,cur_cmd,1024) && cur_cmd[0])
			{
				if (exe_path && _viv_assoc_fmt_command(expected_cmd,1024,exe_path) && StrCmpIW(cur_cmd,expected_cmd) == 0)
				{
					can_delete = 1;
				}
				else
				{
					wchar_t cmd_exe[1024];
					const wchar_t *p = cur_cmd;
					int n = 0;
					if (*p == L'"')
					{
						p++;
						while(*p && *p != L'"' && n < 1023) cmd_exe[n++] = *p++;
					}
					else
					{
						while(*p && *p != L' ' && n < 1023) cmd_exe[n++] = *p++;
					}
					cmd_exe[n] = 0;
					if (cmd_exe[0] && GetFileAttributesW(cmd_exe) != INVALID_FILE_ATTRIBUTES)
					{
						can_delete = 0;
					}
				}
			}
			RegCloseKey(hkey);
		}
		if (can_delete)
		{
			SHDeleteKeyW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_KEY);
		}
	}
}

static void viv_assoc_install_ext(const char *ext,const char *description_utf8,const char *icon_location_utf8,const wchar_t *exe_path,int notify)
{
	HKEY hkey;
	wchar_t dot_ext[64];
	wchar_t progid[128];
	wchar_t key[256];
	wchar_t val[1024];

	if (!exe_path || !exe_path[0] || _viv_assoc_wlen(exe_path) >= 1000) return;
	if (!_viv_assoc_build_ext_names(ext,dot_ext,64,progid,128)) return;

	// ProgID root + description
	wsprintfW(key,L"SOFTWARE\\Classes\\%s",progid);
	if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		if (description_utf8 && _viv_assoc_utf8_to_wide(description_utf8,val,1024))
		{
			_viv_assoc_reg_set_sz(hkey,NULL,val);
		}
		RegCloseKey(hkey);
	}

	// ProgID\Application
	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\Application",progid);
	if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,L"ApplicationName",VIV_ASSOC_APP_NAME);
		RegCloseKey(hkey);
	}

	// ProgID\DefaultIcon
	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\DefaultIcon",progid);
	if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		if (icon_location_utf8 && _viv_assoc_utf8_to_wide(icon_location_utf8,val,1024))
		{
			_viv_assoc_reg_set_sz(hkey,NULL,val);
		}
		else if (_viv_assoc_fmt_icon(val,1024,exe_path))
		{
			_viv_assoc_reg_set_sz(hkey,NULL,val);
		}
		RegCloseKey(hkey);
	}

	// ProgID\shell\open\command
	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\shell\\open\\command",progid);
	if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		if (_viv_assoc_fmt_command(val,1024,exe_path))
		{
			_viv_assoc_reg_set_sz(hkey,NULL,val);
		}
		RegCloseKey(hkey);
	}

	// HKCU\SOFTWARE\Classes\.ext (preserve existing non-self default as backup)
	wsprintfW(key,L"SOFTWARE\\Classes\\%s",dot_ext);
	if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,0,0,KEY_QUERY_VALUE|KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		wchar_t cur[1024];
		if (!_viv_assoc_reg_get_sz(hkey,VIV_ASSOC_BACKUP_VALUE,cur,1024))
		{
			if (!_viv_assoc_reg_get_sz(hkey,NULL,cur,1024))
			{
				cur[0] = 0;
			}
			// Never record our own ProgID as the backup target.
			if (StrCmpIW(cur,progid) != 0)
			{
				_viv_assoc_reg_set_sz(hkey,VIV_ASSOC_BACKUP_VALUE,cur);
			}
		}
		_viv_assoc_reg_set_sz(hkey,NULL,progid);
		RegCloseKey(hkey);
	}

	// OpenWithProgids (REG_NONE empty value per Microsoft documentation)
	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\OpenWithProgids",dot_ext);
	if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		RegSetValueExW(hkey,progid,0,REG_NONE,NULL,0);
		RegCloseKey(hkey);
	}

	// Applications\voidImageViewer.exe\SupportedTypes
	if (RegCreateKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_TYPES_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,dot_ext,L"");
		RegCloseKey(hkey);
	}

	// Capabilities\FileAssociations
	if (RegCreateKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_FILE_ASSOC_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,dot_ext,progid);
		RegCloseKey(hkey);
	}

	_viv_assoc_sync_app_globals(exe_path);

	// Also support partial uninstalls and post-install upgrade checks:
	// expose a thin wrapper so batch callers notify the shell only once.
	if (notify)
	{
		SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,NULL,NULL);
	}
}

static void viv_assoc_notify_changed(void)
{
	SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,NULL,NULL);
}

static void viv_assoc_uninstall_ext(const char *ext,const wchar_t *exe_path,int notify)
{
	HKEY hkey;
	wchar_t dot_ext[64];
	wchar_t progid[128];
	wchar_t key[256];

	if (!_viv_assoc_build_ext_names(ext,dot_ext,64,progid,128)) return;

	wsprintfW(key,L"SOFTWARE\\Classes\\%s",dot_ext);
	if (RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_QUERY_VALUE|KEY_SET_VALUE,&hkey) == ERROR_SUCCESS)
	{
		wchar_t backup[1024];
		wchar_t cur[1024];
		if (_viv_assoc_reg_get_sz(hkey,VIV_ASSOC_BACKUP_VALUE,backup,1024))
		{
			if (_viv_assoc_reg_get_sz(hkey,NULL,cur,1024) && StrCmpIW(cur,progid) == 0)
			{
				if (backup[0])
				{
					_viv_assoc_reg_set_sz(hkey,NULL,backup);
				}
				else
				{
					RegDeleteValueW(hkey,NULL);
				}
			}
			RegDeleteValueW(hkey,VIV_ASSOC_BACKUP_VALUE);
		}
		RegCloseKey(hkey);
	}

	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\OpenWithProgids",dot_ext);
	if (RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_SET_VALUE,&hkey) == ERROR_SUCCESS)
	{
		RegDeleteValueW(hkey,progid);
		RegCloseKey(hkey);
	}

	wsprintfW(key,L"SOFTWARE\\Classes\\%s",progid);
	SHDeleteKeyW(HKEY_CURRENT_USER,key);

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_FILE_ASSOC_KEY,0,KEY_SET_VALUE,&hkey) == ERROR_SUCCESS)
	{
		RegDeleteValueW(hkey,dot_ext);
		RegCloseKey(hkey);
	}

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_TYPES_KEY,0,KEY_SET_VALUE,&hkey) == ERROR_SUCCESS)
	{
		RegDeleteValueW(hkey,dot_ext);
		RegCloseKey(hkey);
	}

	if (notify)
	{
		_viv_assoc_cleanup_app_globals_if_empty(exe_path);
		SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,NULL,NULL);
	}
}

static int viv_assoc_is_registered(const char *ext,const wchar_t *exe_path)
{
	HKEY hkey;
	wchar_t dot_ext[64];
	wchar_t progid[128];
	wchar_t key[256];
	wchar_t buf[1024];
	wchar_t expected_cmd[1024];
	int ok = 0;

	if (!exe_path || !exe_path[0]) return 0;
	if (!_viv_assoc_build_ext_names(ext,dot_ext,64,progid,128)) return 0;
	if (!_viv_assoc_fmt_command(expected_cmd,1024,exe_path)) return 0;

	wsprintfW(key,L"SOFTWARE\\Classes\\%s",dot_ext);
	if (RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		if (_viv_assoc_reg_get_sz(hkey,NULL,buf,1024) && StrCmpIW(buf,progid) == 0)
		{
			ok++;
		}
		RegCloseKey(hkey);
	}

	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\shell\\open\\command",progid);
	if (RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		if (_viv_assoc_reg_get_sz(hkey,NULL,buf,1024) && StrCmpIW(buf,expected_cmd) == 0)
		{
			ok++;
		}
		RegCloseKey(hkey);
	}

	return ok == 2;
}

static int viv_assoc_is_modern_complete(const char *ext,const wchar_t *exe_path)
{
	HKEY hkey;
	wchar_t dot_ext[64];
	wchar_t progid[128];
	wchar_t key[256];
	wchar_t buf[1024];
	wchar_t expected_cmd[1024];

	if (!exe_path || !exe_path[0]) return 0;
	if (!_viv_assoc_build_ext_names(ext,dot_ext,64,progid,128)) return 0;
	if (!_viv_assoc_fmt_command(expected_cmd,1024,exe_path)) return 0;

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_REGISTERED_APPS_KEY,0,KEY_QUERY_VALUE,&hkey) != ERROR_SUCCESS) return 0;
	if (!_viv_assoc_reg_get_sz(hkey,VIV_ASSOC_REGISTERED_APP_NAME,buf,1024) || StrCmpIW(buf,VIV_ASSOC_CAPABILITIES_KEY) != 0)
	{
		RegCloseKey(hkey);
		return 0;
	}
	RegCloseKey(hkey);

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_FILE_ASSOC_KEY,0,KEY_QUERY_VALUE,&hkey) != ERROR_SUCCESS) return 0;
	if (!_viv_assoc_reg_get_sz(hkey,dot_ext,buf,1024) || StrCmpIW(buf,progid) != 0)
	{
		RegCloseKey(hkey);
		return 0;
	}
	RegCloseKey(hkey);

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_CMD_KEY,0,KEY_QUERY_VALUE,&hkey) != ERROR_SUCCESS) return 0;
	if (!_viv_assoc_reg_get_sz(hkey,NULL,buf,1024) || StrCmpIW(buf,expected_cmd) != 0)
	{
		RegCloseKey(hkey);
		return 0;
	}
	RegCloseKey(hkey);

	if (RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_TYPES_KEY,0,KEY_QUERY_VALUE,&hkey) != ERROR_SUCCESS) return 0;
	if (!_viv_assoc_reg_value_exists(hkey,dot_ext))
	{
		RegCloseKey(hkey);
		return 0;
	}
	RegCloseKey(hkey);

	wsprintfW(key,L"SOFTWARE\\Classes\\%s\\OpenWithProgids",dot_ext);
	if (RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_QUERY_VALUE,&hkey) != ERROR_SUCCESS) return 0;
	if (!_viv_assoc_reg_value_exists(hkey,progid))
	{
		RegCloseKey(hkey);
		return 0;
	}
	RegCloseKey(hkey);

	return 1;
}

static int viv_assoc_has_any_entry(const char *ext)
{
	HKEY hkey;
	wchar_t dot_ext[64];
	wchar_t progid[128];
	wchar_t key[256];
	int found = 0;

	if (!_viv_assoc_build_ext_names(ext,dot_ext,64,progid,128)) return 0;

	wsprintfW(key,L"SOFTWARE\\Classes\\%s",progid);
	if (RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		found = 1;
		RegCloseKey(hkey);
	}
	if (!found && RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_FILE_ASSOC_KEY,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		if (_viv_assoc_reg_value_exists(hkey,dot_ext)) found = 1;
		RegCloseKey(hkey);
	}
	if (!found && RegOpenKeyExW(HKEY_CURRENT_USER,VIV_ASSOC_APPLICATIONS_TYPES_KEY,0,KEY_QUERY_VALUE,&hkey) == ERROR_SUCCESS)
	{
		if (_viv_assoc_reg_value_exists(hkey,dot_ext)) found = 1;
		RegCloseKey(hkey);
	}
	return found;
}

static void viv_assoc_register_uninstall(const wchar_t *install_path,const wchar_t *version_str)
{
	HKEY hkey;
	wchar_t exe_path[1024];
	wchar_t uninst_path[1024];
	wchar_t buf[1024];
	DWORD one = 1;

	if (!install_path || !install_path[0] || _viv_assoc_wlen(install_path) >= 960) return;

	if (RegCreateKeyExW(HKEY_LOCAL_MACHINE,VIV_ASSOC_UNINSTALL_KEY,0,0,0,KEY_SET_VALUE,0,&hkey,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hkey,L"DisplayName",VIV_ASSOC_APP_NAME);
		if (version_str && version_str[0])
		{
			_viv_assoc_reg_set_sz(hkey,L"DisplayVersion",version_str);
		}
		_viv_assoc_reg_set_sz(hkey,L"Publisher",L"voidtools");
		_viv_assoc_reg_set_sz(hkey,L"InstallLocation",install_path);

		if (PathCombineW(exe_path,install_path,L"voidImageViewer.exe") && _viv_assoc_fmt_icon(buf,1024,exe_path))
		{
			_viv_assoc_reg_set_sz(hkey,L"DisplayIcon",buf);
		}

		if (PathCombineW(uninst_path,install_path,L"Uninstall.exe") && ((size_t)_viv_assoc_wlen(uninst_path) + 3 < 1024))
		{
			wsprintfW(buf,L"\"%s\"",uninst_path);
			_viv_assoc_reg_set_sz(hkey,L"UninstallString",buf);
		}

		RegSetValueExW(hkey,L"NoModify",0,REG_DWORD,(const BYTE *)&one,sizeof(one));
		RegSetValueExW(hkey,L"NoRepair",0,REG_DWORD,(const BYTE *)&one,sizeof(one));
		RegCloseKey(hkey);
	}
}

static void viv_assoc_unregister_uninstall(void)
{
	SHDeleteKeyW(HKEY_LOCAL_MACHINE,VIV_ASSOC_UNINSTALL_KEY);
}

#endif
