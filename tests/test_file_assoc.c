// Unit test for src/file_assoc.h using RegOverridePredefKey so the user's
// real HKCU hive is never touched.

#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdio.h>
#include "../src/file_assoc.h"

static int g_pass = 0;
static int g_fail = 0;

static void check(int cond,const char *name)
{
	if (cond)
	{
		g_pass++;
		printf("PASS: %s\n",name);
	}
	else
	{
		g_fail++;
		printf("FAIL: %s\n",name);
	}
}

static int read_sz(const wchar_t *subkey,const wchar_t *name,wchar_t *out,DWORD out_chars)
{
	HKEY hk;
	int ok = 0;
	if (RegOpenKeyExW(HKEY_CURRENT_USER,subkey,0,KEY_QUERY_VALUE,&hk) == ERROR_SUCCESS)
	{
		ok = _viv_assoc_reg_get_sz(hk,name,out,out_chars);
		RegCloseKey(hk);
	}
	return ok;
}

static int value_exists(const wchar_t *subkey,const wchar_t *name)
{
	HKEY hk;
	int ok = 0;
	if (RegOpenKeyExW(HKEY_CURRENT_USER,subkey,0,KEY_QUERY_VALUE,&hk) == ERROR_SUCCESS)
	{
		ok = _viv_assoc_reg_value_exists(hk,name);
		RegCloseKey(hk);
	}
	return ok;
}

static void write_sz(const wchar_t *subkey,const wchar_t *name,const wchar_t *val)
{
	HKEY hk;
	if (RegCreateKeyExW(HKEY_CURRENT_USER,subkey,0,0,0,KEY_SET_VALUE,0,&hk,0) == ERROR_SUCCESS)
	{
		_viv_assoc_reg_set_sz(hk,name,val);
		RegCloseKey(hk);
	}
}

int main(void)
{
	const wchar_t *sandbox_subkey = L"SOFTWARE\\voidImageViewer_UnitTest_Sandbox";
	const wchar_t *old_exe = L"D:\\MissingOldPath\\voidImageViewer.exe";
	const wchar_t *new_exe = L"C:\\Program Files\\voidImageViewer\\voidImageViewer.exe";
	HKEY real_hkcu = NULL;
	HKEY sandbox_key = NULL;
	wchar_t buf[1024];
	LONG rc;

	// Save real HKCU handle before overriding, and start from a clean sandbox.
	SHDeleteKeyW(HKEY_CURRENT_USER,sandbox_subkey);
	rc = RegCreateKeyExW(HKEY_CURRENT_USER,sandbox_subkey,0,0,0,KEY_ALL_ACCESS,0,&sandbox_key,0);
	if (rc != ERROR_SUCCESS)
	{
		printf("FATAL: cannot create sandbox key (%ld)\n",rc);
		return 2;
	}
	rc = RegOpenCurrentUser(KEY_ALL_ACCESS,&real_hkcu);
	if (rc != ERROR_SUCCESS)
	{
		RegCloseKey(sandbox_key);
		SHDeleteKeyW(HKEY_CURRENT_USER,sandbox_subkey);
		printf("FATAL: cannot open real HKCU (%ld)\n",rc);
		return 2;
	}
	rc = RegOverridePredefKey(HKEY_CURRENT_USER,sandbox_key);
	if (rc != ERROR_SUCCESS)
	{
		RegCloseKey(real_hkcu);
		RegCloseKey(sandbox_key);
		SHDeleteKeyW(real_hkcu,sandbox_subkey);
		printf("FATAL: RegOverridePredefKey failed (%ld)\n",rc);
		return 2;
	}

	// Simulate pre-existing user state: .jpg owned by jpegfile, stale Applications command pointing to dead path.
	write_sz(L"SOFTWARE\\Classes\\.jpg",NULL,L"jpegfile");
	write_sz(VIV_ASSOC_APPLICATIONS_CMD_KEY,NULL,L"\"D:\\MissingOldPath\\voidImageViewer.exe\" \"%1\"");

	check(!viv_assoc_is_registered("jpg",new_exe),"jpg not registered initially");
	check(!viv_assoc_is_modern_complete("jpg",new_exe),"jpg modern registration incomplete initially");

	// Install .jpg and .png (notify=0 to avoid broadcasting during unit test)
	viv_assoc_install_ext("jpg","JPEG 图像",NULL,new_exe,0);
	viv_assoc_install_ext("png","PNG 图像",NULL,new_exe,0);

	check(viv_assoc_is_registered("jpg",new_exe),"jpg registered after install");
	check(viv_assoc_is_modern_complete("jpg",new_exe),"jpg modern complete after install");
	check(viv_assoc_is_modern_complete("png",new_exe),"png modern complete after install");

	check(read_sz(L"SOFTWARE\\Classes\\.jpg",VIV_ASSOC_BACKUP_VALUE,buf,1024) && wcscmp(buf,L"jpegfile") == 0,"jpg backup preserves jpegfile");
	check(read_sz(L"SOFTWARE\\Classes\\voidImageViewer.jpg",NULL,buf,1024) && wcscmp(buf,L"JPEG \u56fe\u50cf") == 0,"jpg description stored as UTF-16");
	check(read_sz(L"SOFTWARE\\Classes\\voidImageViewer.jpg\\Application",L"ApplicationName",buf,1024) && wcscmp(buf,VIV_ASSOC_APP_NAME) == 0,"ProgID ApplicationName set");
	check(value_exists(L"SOFTWARE\\Classes\\.jpg\\OpenWithProgids",L"voidImageViewer.jpg"),"OpenWithProgids contains voidImageViewer.jpg");
	check(read_sz(VIV_ASSOC_REGISTERED_APPS_KEY,VIV_ASSOC_REGISTERED_APP_NAME,buf,1024) && wcscmp(buf,VIV_ASSOC_CAPABILITIES_KEY) == 0,"RegisteredApplications points to Capabilities");
	check(read_sz(VIV_ASSOC_FILE_ASSOC_KEY,L".jpg",buf,1024) && wcscmp(buf,L"voidImageViewer.jpg") == 0,"Capabilities FileAssociations has .jpg");
	check(read_sz(VIV_ASSOC_APPLICATIONS_CMD_KEY,NULL,buf,1024) && wcscmp(buf,L"\"C:\\Program Files\\voidImageViewer\\voidImageViewer.exe\" \"%1\"") == 0,"stale Applications command replaced with new exe");
	check(value_exists(VIV_ASSOC_APPLICATIONS_TYPES_KEY,L".jpg"),"SupportedTypes has .jpg");
	check(!viv_assoc_is_modern_complete("jpg",old_exe),"old exe no longer considered complete");

	// Re-installing over self must NOT overwrite backup with voidImageViewer.jpg.
	viv_assoc_install_ext("jpg","JPEG 图像",NULL,new_exe,0);
	check(read_sz(L"SOFTWARE\\Classes\\.jpg",VIV_ASSOC_BACKUP_VALUE,buf,1024) && wcscmp(buf,L"jpegfile") == 0,"reinstall keeps original jpegfile backup");

	// Partial uninstall (.jpg only) must keep global Capabilities/RegisteredApplications for .png.
	viv_assoc_uninstall_ext("jpg",new_exe,0);
	_viv_assoc_cleanup_app_globals_if_empty(new_exe);
	check(read_sz(L"SOFTWARE\\Classes\\.jpg",NULL,buf,1024) && wcscmp(buf,L"jpegfile") == 0,"partial uninstall restores jpegfile");
	check(!value_exists(L"SOFTWARE\\Classes\\.jpg",VIV_ASSOC_BACKUP_VALUE),"backup value deleted");
	check(!value_exists(L"SOFTWARE\\Classes\\.jpg\\OpenWithProgids",L"voidImageViewer.jpg"),"jpg removed from OpenWithProgids");
	check(!viv_assoc_has_any_entry("jpg"),"jpg has no leftover entries");
	check(viv_assoc_is_modern_complete("png",new_exe),"png stays intact after partial uninstall");
	check(value_exists(VIV_ASSOC_REGISTERED_APPS_KEY,VIV_ASSOC_REGISTERED_APP_NAME),"RegisteredApplications kept while .png active");

	// Full uninstall (.png) must clean up Capabilities, RegisteredApplications, and Applications key.
	viv_assoc_uninstall_ext("png",new_exe,0);
	_viv_assoc_cleanup_app_globals_if_empty(new_exe);
	check(!viv_assoc_has_any_entry("png"),"png has no leftover entries");
	check(!value_exists(VIV_ASSOC_REGISTERED_APPS_KEY,VIV_ASSOC_REGISTERED_APP_NAME),"RegisteredApplications removed after full uninstall");
	check(!read_sz(VIV_ASSOC_APPLICATIONS_CMD_KEY,NULL,buf,1024),"Applications command removed after full uninstall");
	check(!read_sz(L"SOFTWARE\\Classes\\.png",NULL,buf,1024),"png default cleared when no prior backup");

	// Simulate user moving exe to a new folder; reinstall repairs stale ProgID & Applications command.
	write_sz(L"SOFTWARE\\Classes\\.gif",NULL,L"voidImageViewer.gif");
	write_sz(L"SOFTWARE\\Classes\\voidImageViewer.gif\\shell\\open\\command",NULL,L"\"D:\\MissingOldPath\\voidImageViewer.exe\" \"%1\"");
	write_sz(VIV_ASSOC_APPLICATIONS_CMD_KEY,NULL,L"\"D:\\MissingOldPath\\voidImageViewer.exe\" \"%1\"");
	viv_assoc_install_ext("gif","GIF",NULL,new_exe,0);
	check(read_sz(L"SOFTWARE\\Classes\\voidImageViewer.gif\\shell\\open\\command",NULL,buf,1024) && wcscmp(buf,L"\"C:\\Program Files\\voidImageViewer\\voidImageViewer.exe\" \"%1\"") == 0,"upgrade repairs stale gif command");
	check(!value_exists(L"SOFTWARE\\Classes\\.gif",VIV_ASSOC_BACKUP_VALUE) || (read_sz(L"SOFTWARE\\Classes\\.gif",VIV_ASSOC_BACKUP_VALUE,buf,1024) && wcscmp(buf,L"voidImageViewer.gif") != 0),"never backs up self ProgID");

	// Restore real HKCU and delete sandbox completely.
	RegOverridePredefKey(HKEY_CURRENT_USER,NULL);
	SHDeleteKeyW(real_hkcu,sandbox_subkey);
	RegCloseKey(sandbox_key);
	RegCloseKey(real_hkcu);

	printf("\nRESULT: %d passed, %d failed\n",g_pass,g_fail);
	return g_fail ? 1 : 0;
}
