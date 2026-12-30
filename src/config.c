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
// customizable settings

#include "viv.h"

static void _config_load_settings_by_location(const wchar_t *path,int is_root);
static void _config_write_int(HANDLE h,const char *ascii_key,int value);
static void _config_write_string(HANDLE h,const char *ascii_key,const wchar_t *s);
static void _config_write_utf8(HANDLE h,const utf8_t *s);
static void _config_save_settings_by_location(const wchar_t *path,int is_root);

BYTE config_appdata = 0; // store settings in %APPDATA%\voidimageviewer or in the same location as voidimageviewer.exe
BYTE config_keep_centered = 1; // when zooming out, don't recenter the image. (keep cursor under the same pixel)
int config_x = 0;
int config_y = 0;
int config_wide = 0;
int config_high = 0;
BYTE config_maximized = 0;
int config_slideshow_rate = 5000;
BYTE config_allow_shrinking = 1; // prevent resizing an image below 100%
BYTE config_shrink_blit_mode = CONFIG_SHRINK_BLIT_MODE_HALFTONE; // shrink filter
BYTE config_mag_filter = CONFIG_MAG_FILTER_COLORONCOLOR; // magnify filter
BYTE config_nav_sort = CONFIG_NAV_SORT_DATE_MODIFIED; // current navigation sort.
BYTE config_nav_sort_ascending = 0; // sort navigation ascending or descending.
BYTE config_keep_aspect_ratio = 1; // stretch images with the original aspect ratio.
BYTE config_fill_window = 1; // stretch the image to fill the window
BYTE config_fullscreen_fill_window = 1; // same as fill_window, except this setting is used when we are fullscreen
BYTE config_auto_zoom = 1; // automatically resize the window to fit the newly loaded image
BYTE config_auto_zoom_type = 1; // 0 = 50%, 1 = 100%, 2 = 200%
BYTE config_fit_window_to_image = 1; // 1 = 窗口自动贴合图片实际显示大小，消除白边（默认开启）
int config_auto_fit_wide_mul = 3;
int config_auto_fit_wide_div = 5;
int config_auto_fit_high_mul = 3;
int config_auto_fit_high_div = 5;
BYTE config_frame_minus = 0; // show frame counter or remaining frames in status bar
BYTE config_multiple_instances = 0; // all multiple instances or use a single instance.
BYTE config_show_status = 0;       // 无边框改造：状态栏默认隐藏
BYTE config_show_controls = 0;     // 无边框改造：工具栏默认隐藏
BYTE config_prevent_sleep = 1;
BYTE config_loop_animations_once = 1;
BYTE config_mouse_wheel_action = 0; // 0 = zoom, 1 = next/prev, 2=prev/next
BYTE config_ctrl_mouse_wheel_action = 0; // 0 = zoom, 1 = next/prev, 2=prev/next
BYTE config_left_click_action = 0; // 0 = scroll, 1 = play/pause slideshow, 2 = play/pause animation, 3=zoom in, 4=next, 5=1:1 scroll, 6=move-window
BYTE config_right_click_action = 0; // 0 = context menu, 1=zoom out, 2=prev, 
BYTE config_xbutton_action = 2; // 1=zoom, 2=next
BYTE config_windowed_background_color_r = 0;
BYTE config_windowed_background_color_g = 0;
BYTE config_windowed_background_color_b = 0;
BYTE config_fullscreen_background_color_r = 0;
BYTE config_fullscreen_background_color_g = 0;
BYTE config_fullscreen_background_color_b = 0;
BYTE config_options_last_page = 0;
int config_short_jump = 500;
int config_medium_jump = 1000;
int config_long_jump = 2000;
BYTE config_shuffle = 0;
BYTE config_browse_file_open_dialog = 1;
BYTE config_ontop = 0; // 0 = never, 1 = always, 2 = while slideshow or animating.
int config_slideshow_custom_rate = 3; // custom slideshow rate (see type below)
BYTE config_slideshow_custom_rate_type = 1; // 0 = milliseconds, 1 = seconds, 2 = minutes
BYTE config_slideshow_use_animation_duration = 0; // 1 = use the animated image's own loop duration as the slideshow rate; falls back to config_slideshow_rate for static images.
BYTE config_transition_type = 1;     // 0 = none, 1 = fade
int  config_transition_duration = 300; // milliseconds
BYTE config_hover_show_ui = 0;        // 1 = show UI on mouse hover, hide on mouse leave
BYTE config_scroll_window = 1;
BYTE config_preload_next = 1;
BYTE config_cache_last = 1;
BYTE config_icm = 1;
BYTE config_show_menu = 0;         // 无边框改造：菜单栏默认隐藏（改用右键菜单）
BYTE config_show_caption = 0;      // 无边框改造：系统标题栏默认隐藏
BYTE config_show_thickframe = 0;   // 无边框改造：系统粗边框默认隐藏
BYTE config_toolbar_move_window = 1;
BYTE config_windowed_hide_cursor = 1;
BYTE config_pixel_info = 0;
BYTE config_orientation = 1;
BYTE config_title_bar_format = 1; // 0=full path, 1=filename, 2=none
int config_add_command_line_timeout = 500; // in milliseconds
int config_language = -1; // -1 = auto detect, 0-9 = specific language

// 图片信息窗口几何（v3.7）
int config_info_x = 0;
int config_info_y = 0;
int config_info_wide = 0;
int config_info_high = 0;

// 最近打开 / 收藏夹（v3.7）
typedef struct _config_path_list_s
{
	wchar_t **items;
	int count;
	int allocated;
}config_path_list_t;

static config_path_list_t _config_recent_list;
static config_path_list_t _config_favorite_list;

static int _config_path_list_find(const config_path_list_t *list,const wchar_t *path)
{
	int i;
	
	for(i=0;i<list->count;i++)
	{
		if (StrCmpIW(list->items[i],path) == 0)
		{
			return i;
		}
	}
	
	return -1;
}

static void _config_path_list_clear(config_path_list_t *list)
{
	int i;
	
	for(i=0;i<list->count;i++)
	{
		mem_free(list->items[i]);
	}
	
	if (list->items)
	{
		mem_free(list->items);
	}
	
	list->items = 0;
	list->count = 0;
	list->allocated = 0;
}

static void _config_path_list_remove_at(config_path_list_t *list,int index)
{
	if ((index >= 0) && (index < list->count))
	{
		mem_free(list->items[index]);
		
		os_move_memory(
			list->items + index,
			list->items + index + 1,
			(list->count - index - 1) * sizeof(wchar_t *));
		
		list->count--;
	}
}

static int _config_path_list_insert(config_path_list_t *list,int index,const wchar_t *path)
{
	uintptr_t length;
	wchar_t *copy;
	
	if (!path)
	{
		return 0;
	}
	
	length = string_get_length(path);
	if ((!length) || (length >= STRING_SIZE))
	{
		return 0;
	}
	
	if (list->count >= list->allocated)
	{
		int new_allocated;
		wchar_t **new_items;
		
		new_allocated = list->allocated ? (list->allocated * 2) : 8;
		new_items = (wchar_t **)mem_alloc(new_allocated * sizeof(wchar_t *));
		
		if (list->count)
		{
			os_copy_memory(new_items,list->items,list->count * sizeof(wchar_t *));
		}
		
		if (list->items)
		{
			mem_free(list->items);
		}
		
		list->items = new_items;
		list->allocated = new_allocated;
	}
	
	copy = (wchar_t *)mem_alloc((length + 1) * sizeof(wchar_t));
	string_copy(copy,path);
	
	if (index < 0)
	{
		index = 0;
	}
	
	if (index > list->count)
	{
		index = list->count;
	}
	
	if (index < list->count)
	{
		os_move_memory(
			list->items + index + 1,
			list->items + index,
			(list->count - index) * sizeof(wchar_t *));
	}
	
	list->items[index] = copy;
	list->count++;
	
	return 1;
}

int config_recent_count(void)
{
	return _config_recent_list.count;
}

const wchar_t *config_recent_get(int index)
{
	if ((index < 0) || (index >= _config_recent_list.count))
	{
		return 0;
	}
	
	return _config_recent_list.items[index];
}

void config_recent_add(const wchar_t *path)
{
	int index;
	
	if (!path)
	{
		return;
	}
	
	index = _config_path_list_find(&_config_recent_list,path);
	if (index >= 0)
	{
		_config_path_list_remove_at(&_config_recent_list,index);
	}
	
	if (!_config_path_list_insert(&_config_recent_list,0,path))
	{
		return;
	}
	
	while(_config_recent_list.count > CONFIG_RECENT_MAX)
	{
		_config_path_list_remove_at(&_config_recent_list,_config_recent_list.count - 1);
	}
}

void config_recent_remove(const wchar_t *path)
{
	int index;
	
	if (!path)
	{
		return;
	}
	
	index = _config_path_list_find(&_config_recent_list,path);
	if (index >= 0)
	{
		_config_path_list_remove_at(&_config_recent_list,index);
	}
}

void config_recent_clear(void)
{
	_config_path_list_clear(&_config_recent_list);
}

int config_favorite_count(void)
{
	return _config_favorite_list.count;
}

const wchar_t *config_favorite_get(int index)
{
	if ((index < 0) || (index >= _config_favorite_list.count))
	{
		return 0;
	}
	
	return _config_favorite_list.items[index];
}

int config_favorite_contains(const wchar_t *path)
{
	if (!path)
	{
		return 0;
	}
	
	return _config_path_list_find(&_config_favorite_list,path) >= 0;
}

int config_favorite_add(const wchar_t *path)
{
	if (!path)
	{
		return 0;
	}
	
	if (config_favorite_contains(path))
	{
		return 0;
	}
	
	if (_config_favorite_list.count >= CONFIG_FAVORITE_MAX)
	{
		return 0;
	}
	
	return _config_path_list_insert(&_config_favorite_list,_config_favorite_list.count,path);
}

int config_favorite_remove(const wchar_t *path)
{
	int index;
	
	if (!path)
	{
		return 0;
	}
	
	index = _config_path_list_find(&_config_favorite_list,path);
	if (index < 0)
	{
		return 0;
	}
	
	_config_path_list_remove_at(&_config_favorite_list,index);
	
	return 1;
}

void config_favorite_clear(void)
{
	_config_path_list_clear(&_config_favorite_list);
}

static void _config_load_path_list(ini_t *ini,const char *prefix,config_path_list_t *list,int max_count)
{
	char key[64];
	int i;
	int count;
	
	_config_path_list_clear(list);
	
	wsprintfA(key,"%s_count",prefix);
	count = ini_get_int(ini,(const utf8_t *)key,0);
	if (count < 0)
	{
		count = 0;
	}
	
	if (count > max_count)
	{
		count = max_count;
	}
	
	for(i=0;i<count;i++)
	{
		const utf8_t *value;
		wchar_t path[STRING_SIZE];
		
		wsprintfA(key,"%s_%d",prefix,i);
		
		value = ini_get_string(ini,(const utf8_t *)key);
		if (!value)
		{
			break;
		}
		
		path[0] = 0;
		if (MultiByteToWideChar(CP_UTF8,0,(const char *)value,-1,path,STRING_SIZE) <= 0)
		{
			continue;
		}
		
		// 防御性去重：同一路径只保留第一次出现。
		if (_config_path_list_find(list,path) >= 0)
		{
			continue;
		}
		
		if (!_config_path_list_insert(list,list->count,path))
		{
			break;
		}
	}
}

static void _config_load_settings_by_location(const wchar_t *path,int is_root)
{
	ini_t *ini;
	wchar_t filename[STRING_SIZE];
	
	string_path_combine_utf8(filename,path,(const utf8_t *)"voidImageViewer.ini");
	
	ini = ini_open(filename,"voidImageViewer");
	if (ini)
	{
		// appdata 必须先读：它决定最近/收藏列表从哪个 ini 加载。
		if (is_root)
		{
			config_appdata = ini_get_int(ini,(const utf8_t *)"appdata",config_appdata);
		}
		
		config_x = ini_get_int(ini,(const utf8_t *)"x",config_x);
		config_y = ini_get_int(ini,(const utf8_t *)"y",config_y);
		config_wide = ini_get_int(ini,(const utf8_t *)"wide",config_wide);
		config_high = ini_get_int(ini,(const utf8_t *)"high",config_high);
		config_maximized = ini_get_int(ini,(const utf8_t *)"maximized",config_maximized);
		config_slideshow_rate = ini_get_int(ini,(const utf8_t *)"slideshow_rate",config_slideshow_rate);
		config_allow_shrinking = ini_get_int(ini,(const utf8_t *)"allow_shrinking",config_allow_shrinking);
		config_shrink_blit_mode = ini_get_int(ini,(const utf8_t *)"shrink_blit_mode",config_shrink_blit_mode);
		config_mag_filter = ini_get_int(ini,(const utf8_t *)"mag_filter",config_mag_filter);
		config_keep_aspect_ratio = ini_get_int(ini,(const utf8_t *)"keep_aspect_ratio",config_keep_aspect_ratio);
		config_fill_window = ini_get_int(ini,(const utf8_t *)"fill_window",config_fill_window);
		config_fullscreen_fill_window = ini_get_int(ini,(const utf8_t *)"fullscreen_fill_window",config_fullscreen_fill_window);
		config_nav_sort = ini_get_int(ini,(const utf8_t *)"sort",config_nav_sort);
		config_nav_sort_ascending = ini_get_int(ini,(const utf8_t *)"sort_ascending",config_nav_sort_ascending);
		config_multiple_instances = ini_get_int(ini,(const utf8_t *)"multiple_instances",config_multiple_instances);
		config_show_caption = ini_get_int(ini,(const utf8_t *)"show_caption",config_show_caption);
		config_show_thickframe = ini_get_int(ini,(const utf8_t *)"show_thickframe",config_show_thickframe);
		config_show_menu = ini_get_int(ini,(const utf8_t *)"show_menu",config_show_menu);
		config_show_status = ini_get_int(ini,(const utf8_t *)"show_status",config_show_status);
		config_pixel_info = ini_get_int(ini,(const utf8_t *)"statusbar_pixel_info",config_pixel_info);
		config_show_controls = ini_get_int(ini,(const utf8_t *)"show_controls",config_show_controls);
		config_auto_zoom = ini_get_int(ini,(const utf8_t *)"auto_zoom",config_auto_zoom);
		config_auto_zoom_type = ini_get_int(ini,(const utf8_t *)"auto_zoom_type",config_auto_zoom_type);
		config_fit_window_to_image = ini_get_int(ini,(const utf8_t *)"fit_window_to_image",config_fit_window_to_image);
		config_auto_fit_wide_mul = ini_get_int(ini,(const utf8_t *)"auto_fit_wide_mul",config_auto_fit_wide_mul);
		config_auto_fit_wide_div = ini_get_int(ini,(const utf8_t *)"auto_fit_wide_div",config_auto_fit_wide_div);
		config_auto_fit_high_mul = ini_get_int(ini,(const utf8_t *)"auto_fit_high_mul",config_auto_fit_high_mul);
		config_auto_fit_high_div = ini_get_int(ini,(const utf8_t *)"auto_fit_high_div",config_auto_fit_high_div);
		config_frame_minus = ini_get_int(ini,(const utf8_t *)"frame_minus",config_frame_minus);
		config_mouse_wheel_action = ini_get_int(ini,(const utf8_t *)"mouse_wheel_action",config_mouse_wheel_action);
		config_ctrl_mouse_wheel_action = ini_get_int(ini,(const utf8_t *)"ctrl_mouse_wheel_action",config_ctrl_mouse_wheel_action);
		config_left_click_action = ini_get_int(ini,(const utf8_t *)"left_click_action",config_left_click_action);
		config_right_click_action = ini_get_int(ini,(const utf8_t *)"right_click_action",config_right_click_action);
		config_xbutton_action = ini_get_int(ini,(const utf8_t *)"xbutton_action",config_xbutton_action);
		config_keep_centered = ini_get_int(ini,(const utf8_t *)"keep_centered",config_keep_centered);
		config_windowed_background_color_r = ini_get_int(ini,(const utf8_t *)"windowed_background_color_r",config_windowed_background_color_r);
		config_windowed_background_color_g = ini_get_int(ini,(const utf8_t *)"windowed_background_color_g",config_windowed_background_color_g);
		config_windowed_background_color_b = ini_get_int(ini,(const utf8_t *)"windowed_background_color_b",config_windowed_background_color_b);
		config_windowed_hide_cursor = ini_get_int(ini,(const utf8_t *)"windowed_hide_cursor",config_windowed_hide_cursor);
		config_fullscreen_background_color_r = ini_get_int(ini,(const utf8_t *)"fullscreen_background_color_r",config_fullscreen_background_color_r);
		config_fullscreen_background_color_g = ini_get_int(ini,(const utf8_t *)"fullscreen_background_color_g",config_fullscreen_background_color_g);
		config_fullscreen_background_color_b = ini_get_int(ini,(const utf8_t *)"fullscreen_background_color_b",config_fullscreen_background_color_b);
		config_options_last_page = ini_get_int(ini,(const utf8_t *)"options_last_page",config_options_last_page);
		config_short_jump = ini_get_int(ini,(const utf8_t *)"short_jump",config_short_jump);
		config_medium_jump = ini_get_int(ini,(const utf8_t *)"medium_jump",config_medium_jump);
		config_long_jump = ini_get_int(ini,(const utf8_t *)"long_jump",config_long_jump);
		config_loop_animations_once = ini_get_int(ini,(const utf8_t *)"loop_animations_once",config_loop_animations_once);
		config_prevent_sleep = ini_get_int(ini,(const utf8_t *)"prevent_sleep",config_prevent_sleep);
		config_shuffle = ini_get_int(ini,(const utf8_t *)"shuffle",config_shuffle);
		config_browse_file_open_dialog = ini_get_int(ini,(const utf8_t *)"browse_file_open_dialog",config_browse_file_open_dialog);
		config_ontop = ini_get_int(ini,(const utf8_t *)"ontop",config_ontop);
		config_slideshow_custom_rate = ini_get_int(ini,(const utf8_t *)"slideshow_custom_rate",config_slideshow_custom_rate);
		config_slideshow_custom_rate_type = ini_get_int(ini,(const utf8_t *)"slideshow_custom_rate_type",config_slideshow_custom_rate_type);
		config_slideshow_use_animation_duration = ini_get_int(ini,(const utf8_t *)"slideshow_use_animation_duration",config_slideshow_use_animation_duration);
		config_transition_type = ini_get_int(ini,(const utf8_t *)"transition_type",config_transition_type);
		config_transition_duration = ini_get_int(ini,(const utf8_t *)"transition_duration",config_transition_duration);
		if (config_transition_duration < 50) config_transition_duration = 50;
		if (config_transition_duration > 2000) config_transition_duration = 2000;
		config_hover_show_ui = ini_get_int(ini,(const utf8_t *)"hover_show_ui",config_hover_show_ui);
		config_scroll_window = ini_get_int(ini,(const utf8_t *)"scroll_window",config_scroll_window);
		config_preload_next = ini_get_int(ini,(const utf8_t *)"preload_next",config_preload_next);
		config_cache_last = ini_get_int(ini,(const utf8_t *)"cache_last",config_cache_last);
		config_icm = ini_get_int(ini,(const utf8_t *)"icm",config_icm);
		config_orientation = ini_get_int(ini,(const utf8_t *)"orientation",config_orientation);
		config_toolbar_move_window = ini_get_int(ini,(const utf8_t *)"toolbar_move_window",config_toolbar_move_window);
		config_title_bar_format = ini_get_int(ini,(const utf8_t *)"title_bar_format",config_title_bar_format);
		config_add_command_line_timeout = ini_get_int(ini,(const utf8_t *)"add_command_line_timeout",config_add_command_line_timeout);
		config_info_x = ini_get_int(ini,(const utf8_t *)"info_x",config_info_x);
		config_info_y = ini_get_int(ini,(const utf8_t *)"info_y",config_info_y);
		config_info_wide = ini_get_int(ini,(const utf8_t *)"info_wide",config_info_wide);
		config_info_high = ini_get_int(ini,(const utf8_t *)"info_high",config_info_high);
		config_language = ini_get_int(ini,(const utf8_t *)"language",config_language);
		if (config_language < -1 || config_language >= LOCALIZATION_LANGUAGE_COUNT)
		{
			config_language = -1;
		}

		// appdata=1 时，根 ini 只保存 appdata，最近/收藏必须从真正生效的那份 ini 读。
		if ((!is_root) || (!config_appdata))
		{
			_config_load_path_list(ini,"recent",&_config_recent_list,CONFIG_RECENT_MAX);
			_config_load_path_list(ini,"favorite",&_config_favorite_list,CONFIG_FAVORITE_MAX);
		}

		{
			int i;
			
			for(i=0;i<viv_get_command_count();i++)
			{
				utf8_t key_buf[STRING_SIZE];
				
				// get ini key name.
				if (viv_menu_name_to_ini_name(key_buf,i))
				{
					const utf8_t *key_list;
					const utf8_t *p;
					
					key_list = ini_get_string(ini,key_buf);
					
					if (key_list)
					{
						p = key_list;
						
						// clear this key.
						viv_key_clear_all(i);
						
					while(*p)
					{
						const utf8_t *start;
						
						start = p;

						while(*p)
						{
							if (*p == ',')
							{
								p++;
								break;
							}
							
							p++;
						}

						// skip empty fields (eg: leading/trailing/double comma).
						if ((p > start) && (*start != ','))
						{
							viv_key_add(i,utf8_to_int(start));
						}
					}
					}
				}
			}
		}

		ini_close(ini);
	}
}

void config_load_settings(void)
{
	wchar_t path[STRING_SIZE];

	string_get_exe_path(path);

	_config_load_settings_by_location(path,1);

	if (config_appdata)
	{
		if (string_get_appdata_voidimageviewer_path(path))
		{
			_config_load_settings_by_location(path,0);
		}
	}

	// 无边框模式默认配置已在全局变量声明处初始化。
	// 用户在 INI 中的自定义配置在此处保留，不受强制覆盖。
}


static void _config_write_int(HANDLE h,const char *ascii_key,int value)
{
	wchar_t wbuf[STRING_SIZE];
	
	string_format_number(wbuf,value);
	
	_config_write_string(h,ascii_key,wbuf);
}

static void _config_write_string(HANDLE h,const char *ascii_key,const wchar_t *s)
{
	utf8_t buf[STRING_SIZE*4 + 1];
	int length;

	// 先置空：WideCharToMultiByte 失败时不会写任何内容，
	// 若不清空，下面的写入会把未初始化的栈数据当作字符串写进 ini。
	buf[0] = 0;

	// STRING_SIZE wchars can encode up to STRING_SIZE*4 UTF-8 bytes
	// (plus the NUL terminator); truncate safely if the buffer is ever
	// too small instead of passing a non-terminated buffer on.
	length = WideCharToMultiByte(CP_UTF8,0,s,-1,(char *)buf,(int)sizeof(buf),0,0);
	if (length <= 0)
	{
		buf[0] = 0;
	}
	
	_config_write_utf8(h,(const utf8_t *)ascii_key);
	_config_write_utf8(h,(const utf8_t *)"=");
	_config_write_utf8(h,buf);
	_config_write_utf8(h,(const utf8_t *)"\r\n");
}

static void _config_write_utf8(HANDLE h,const utf8_t *s)
{
	DWORD num_written;
	
	WriteFile(h,s,utf8_length(s),&num_written,0);
}

static void _config_save_path_list(HANDLE h,const char *prefix,const config_path_list_t *list)
{
	char key[64];
	int i;
	
	wsprintfA(key,"%s_count",prefix);
	_config_write_int(h,key,list->count);
	
	for(i=0;i<list->count;i++)
	{
		wsprintfA(key,"%s_%d",prefix,i);
		_config_write_string(h,key,list->items[i]);
	}
}

static void _config_save_settings_by_location(const wchar_t *path,int is_root)
{
	HANDLE h;
	wchar_t tempname[STRING_SIZE];
	wchar_t filename[STRING_SIZE];
	
	string_path_combine_utf8(filename,path,(const utf8_t *)"voidImageViewer.ini");

	string_copy(tempname,filename);
	string_cat_utf8(tempname,(const utf8_t *)".tmp");

	h = CreateFile(tempname,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
	if (h != INVALID_HANDLE_VALUE)
	{
		_config_write_utf8(h,(const utf8_t *)"[voidImageViewer]\r\n");
		
		if ((is_root) && (config_appdata))
		{
			_config_write_int(h,"appdata",config_appdata);
		}
		else
		{
			_config_write_int(h,"x",config_x);
			_config_write_int(h,"y",config_y);
			_config_write_int(h,"wide",config_wide);
			_config_write_int(h,"high",config_high);
			_config_write_int(h,"maximized",config_maximized);
			_config_write_int(h,"slideshow_rate",config_slideshow_rate);
			_config_write_int(h,"allow_shrinking",config_allow_shrinking);
			_config_write_int(h,"shrink_blit_mode",config_shrink_blit_mode);
			_config_write_int(h,"mag_filter",config_mag_filter);
			_config_write_int(h,"keep_aspect_ratio",config_keep_aspect_ratio);
			_config_write_int(h,"fill_window",config_fill_window);
			_config_write_int(h,"fullscreen_fill_window",config_fullscreen_fill_window);
			_config_write_int(h,"sort",config_nav_sort);
			_config_write_int(h,"sort_ascending",config_nav_sort_ascending);
			_config_write_int(h,"multiple_instances",config_multiple_instances);
			_config_write_int(h,"show_caption",config_show_caption);
			_config_write_int(h,"show_thickframe",config_show_thickframe);
			_config_write_int(h,"show_menu",config_show_menu);
			_config_write_int(h,"show_status",config_show_status);
			_config_write_int(h,"statusbar_pixel_info",config_pixel_info);
			_config_write_int(h,"show_controls",config_show_controls);
			_config_write_int(h,"auto_zoom",config_auto_zoom);
			_config_write_int(h,"auto_zoom_type",config_auto_zoom_type);
			_config_write_int(h,"fit_window_to_image",config_fit_window_to_image);
			_config_write_int(h,"auto_fit_wide_mul",config_auto_fit_wide_mul);
			_config_write_int(h,"auto_fit_wide_div",config_auto_fit_wide_div);
			_config_write_int(h,"auto_fit_high_mul",config_auto_fit_high_mul);
			_config_write_int(h,"auto_fit_high_div",config_auto_fit_high_div);
			_config_write_int(h,"frame_minus",config_frame_minus);
			_config_write_int(h,"mouse_wheel_action",config_mouse_wheel_action);
			_config_write_int(h,"ctrl_mouse_wheel_action",config_ctrl_mouse_wheel_action);
			_config_write_int(h,"left_click_action",config_left_click_action);
			_config_write_int(h,"right_click_action",config_right_click_action);
			_config_write_int(h,"xbutton_action",config_xbutton_action);
			_config_write_int(h,"keep_centered",config_keep_centered);
			_config_write_int(h,"windowed_background_color_r",config_windowed_background_color_r);
			_config_write_int(h,"windowed_background_color_g",config_windowed_background_color_g);
			_config_write_int(h,"windowed_background_color_b",config_windowed_background_color_b);
			_config_write_int(h,"windowed_hide_cursor",config_windowed_hide_cursor);
			_config_write_int(h,"fullscreen_background_color_r",config_fullscreen_background_color_r);
			_config_write_int(h,"fullscreen_background_color_g",config_fullscreen_background_color_g);
			_config_write_int(h,"fullscreen_background_color_b",config_fullscreen_background_color_b);
			_config_write_int(h,"options_last_page",config_options_last_page);
			_config_write_int(h,"short_jump",config_short_jump);
			_config_write_int(h,"medium_jump",config_medium_jump);
			_config_write_int(h,"long_jump",config_long_jump);
			_config_write_int(h,"loop_animations_once",config_loop_animations_once);
			_config_write_int(h,"prevent_sleep",config_prevent_sleep);
			_config_write_int(h,"shuffle",config_shuffle);
			_config_write_int(h,"browse_file_open_dialog",config_browse_file_open_dialog);
			_config_write_int(h,"ontop",config_ontop);
			_config_write_int(h,"slideshow_custom_rate",config_slideshow_custom_rate);
			_config_write_int(h,"slideshow_custom_rate_type",config_slideshow_custom_rate_type);
			_config_write_int(h,"slideshow_use_animation_duration",config_slideshow_use_animation_duration);
			_config_write_int(h,"transition_type",config_transition_type);
			_config_write_int(h,"transition_duration",config_transition_duration);
			_config_write_int(h,"hover_show_ui",config_hover_show_ui);
			_config_write_int(h,"scroll_window",config_scroll_window);
			_config_write_int(h,"preload_next",config_preload_next);
			_config_write_int(h,"cache_last",config_cache_last);
			_config_write_int(h,"icm",config_icm);
			_config_write_int(h,"orientation",config_orientation);
			_config_write_int(h,"toolbar_move_window",config_toolbar_move_window);
			_config_write_int(h,"title_bar_format",config_title_bar_format);
			_config_write_int(h,"add_command_line_timeout",config_add_command_line_timeout);
			_config_write_int(h,"info_x",config_info_x);
			_config_write_int(h,"info_y",config_info_y);
			_config_write_int(h,"info_wide",config_info_wide);
			_config_write_int(h,"info_high",config_info_high);
			_config_write_int(h,"language",config_language);
			
			_config_save_path_list(h,"recent",&_config_recent_list);
			_config_save_path_list(h,"favorite",&_config_favorite_list);
					
			// save keys
			{
				int i;
				
				for(i=0;i<viv_get_command_count();i++)
				{
					utf8_t key_buf[STRING_SIZE];
					
					if (viv_menu_name_to_ini_name(key_buf,i))
					{
						wchar_t keylist[STRING_SIZE];
						config_key_t *key;
						
						// get ini key name.
						
						key = viv_key_get_start(i);
						*keylist = 0;
						
						while(key)
						{
							wchar_t keyidbuf[STRING_SIZE];
							
							string_printf(keyidbuf,"%d",key->key);

							if (*keylist)							
							{
								string_cat_utf8(keylist,(const utf8_t *)",");
							}

							string_cat(keylist,keyidbuf);
						
							key = key->next;
						}

						_config_write_string(h,key_buf,keylist);
					}
				}
			}	

			// save context menu items
//			_config_write_int(h,"context_menu_items",);
		}

		CloseHandle(h);

		if (!MoveFileExW(tempname,filename,MOVEFILE_REPLACE_EXISTING))
		{
			if (CopyFile(tempname,filename,FALSE))
			{
				DeleteFile(tempname);
			}
		}
	}
}

void config_save_settings(int appdata)
{
	if (appdata)
	{
		wchar_t path[STRING_SIZE];

		if (string_get_appdata_path(path))
		{
			wchar_t appdata_wbuf[STRING_SIZE];
			
			string_path_combine_utf8(appdata_wbuf,path,(const utf8_t *)"voidImageViewer");
			
			CreateDirectory(appdata_wbuf,NULL);

			_config_save_settings_by_location(appdata_wbuf,0);
		}
	}
	else
	{
		wchar_t path[STRING_SIZE];
		
		string_get_exe_path(path);
		
		_config_save_settings_by_location(path,1);
	}
}
