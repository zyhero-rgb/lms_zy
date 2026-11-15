#include "add_fleet_win.h"
#include "control.h"
#include "fleet.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <windows.h>
#include "popupwin.h"
// 绘制添加车辆司机界面的标题、标签和提示
static void draw_add_fleet_frame(const WINDOW_T* win)
{
	const int formX = win->x + 40;
	const int formY = win->y + 60;
	const int formW = 640;
	const int formH = 300;

	setlinecolor(RGB(90, 110, 140));
	setlinestyle(PS_SOLID, 1);
	rectangle(formX, formY, formX + formW, formY + formH);

	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("添加车辆司机");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	settextcolor(RGB(210, 224, 242));
	settextstyle(18, 0, _T("Microsoft YaHei"));

	outtextxy(win->x + 60, win->y + 90, _T("车牌号"));
	outtextxy(win->x + 60, win->y + 150, _T("司机姓名"));
	outtextxy(win->x + 60, win->y + 210, _T("司机电话"));
	outtextxy(win->x + 60, win->y + 270, _T("可承运类型"));

	settextcolor(RGB(120, 200, 255));
	settextstyle(16, 0, _T("Microsoft YaHei"));
	outtextxy(win->x + 390, win->y + 272,
		_T("0普通 1易碎 2冷链 3危险 4贵重 5大件"));
}

// 判断字符串是否全部为数字
static bool is_all_digits(const char* text)
{
	if (text == NULL || text[0] == '\0')
	{
		return false;
	}

	for (int i = 0; text[i] != '\0'; i++)
	{
		if (!isdigit((unsigned char)text[i]))
		{
			return false;
		}
	}

	return true;
}

// 校验添加车辆司机的输入
static bool validate_fleet_input(const char* plate,const char* driver,const char* phone,const char* type_text,char* error, int error_size)
{
	size_t plate_len = strlen(plate);
	size_t driver_len = strlen(driver);
	size_t phone_len = strlen(phone);

	if (plate_len == 0 || driver_len == 0 || phone_len == 0 || type_text[0] == '\0')
	{
		strcpy_s(error, error_size, "车牌号、司机姓名、电话和类型不能为空");
		return false;
	}

	if (plate_len < 7 || plate_len > 8)
	{
		strcpy_s(error, error_size, "车牌号长度不正确，应为 7 或 8 个字符");
		return false;
	}

	if (driver_len < 2 || driver_len > 9)
	{
		strcpy_s(error, error_size, "司机姓名长度不正确，应为 2-9 个字符");
		return false;
	}

	if (phone_len != 11 || !is_all_digits(phone))
	{
		strcpy_s(error, error_size, "司机电话必须是 11 位数字");
		return false;
	}

	int type = atoi(type_text);
	if (type < 0 || type > 5)
	{
		strcpy_s(error, error_size, "车辆类型必须是 0-5");
		return false;
	}

	return true;
}

int add_fleet_win()
{
	const int winWid = 720;
	const int winHgh = 480;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);
	const COLORREF editColor = RGB(245, 248, 252);
	const COLORREF editFocusColor = RGB(214, 232, 250);
	const COLORREF editTextColor = RGB(24, 34, 52);

	WINDOW_T fleet_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_add_fleet_frame
	};

	const int editH = 42;

	CONTROL_T plate_edit = {
		.x = win_x + 180,
		.y = win_y + 80,
		.width = 380,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	CONTROL_T driver_edit = {
		.x = win_x + 180,
		.y = win_y + 140,
		.width = 380,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	CONTROL_T phone_edit = {
		.x = win_x + 180,
		.y = win_y + 200,
		.width = 380,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	CONTROL_T type_edit = {
		.x = win_x + 180,
		.y = win_y + 260,
		.width = 180,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	CONTROL_T add_button = {
		.x = win_x + 100,
		.y = win_y + 370,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(add_button.text, sizeof(add_button.text), "添加");

	CONTROL_T clear_button = {
		.x = win_x + 270,
		.y = win_y + 370,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(clear_button.text, sizeof(clear_button.text), "清空");

	CONTROL_T back_button = {
		.x = win_x + 440,
		.y = win_y + 370,
		.width = 160,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	win_add_ctrl(&fleet_win, &plate_edit);    // 0 车牌号
	win_add_ctrl(&fleet_win, &driver_edit);	  // 1 司机姓名
	win_add_ctrl(&fleet_win, &phone_edit);    // 2 司机电话
	win_add_ctrl(&fleet_win, &type_edit);     // 3 车辆运货类型
	win_add_ctrl(&fleet_win, &add_button);    // 4 添加
	win_add_ctrl(&fleet_win, &clear_button);  // 5 清除输入
	win_add_ctrl(&fleet_win, &back_button);   // 6 返回上级
	
	while (true)
	{
		fleet_win = window_run(&fleet_win);

		// 添加
		if (fleet_win.current == 4)
		{
			char error[128] = { 0 };
			// 校验输入的信息
			if (!validate_fleet_input(fleet_win.controls[0].text,fleet_win.controls[1].text,fleet_win.controls[2].text,fleet_win.controls[3].text,
				error, sizeof(error)))
			{
				add_fleet_popup_win(false, error);
				continue;
			}
			bool ok = add_driver_vehicle(fleet_win.controls[1].text,fleet_win.controls[0].text,
				fleet_win.controls[2].text,atoi(fleet_win.controls[3].text));
			create_popup_win(ok);
			for (int i = 0; i < 4; i++)
			{
				fleet_win.controls[i].text[0] = '\0';
			}
		}
		// 清空
		else if (fleet_win.current == 5)
		{
			for (int i = 0; i < 4; i++)
			{
				fleet_win.controls[i].text[0] = '\0';
			}
		}
		// 返回调度员工作台
		else if (fleet_win.current == 6)
		{
			return 8;
		}
	}
	
	return 0;
}
