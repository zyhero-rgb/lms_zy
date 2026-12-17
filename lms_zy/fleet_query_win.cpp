#include "fleet_query_win.h"
#include "control.h"
#include "fleet.h"
#include "popup_win.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static FLEET_T* fleets[601];
static int fleets_count = 0;
static int all_pages = 0;
static int cur_page = 0;
static const int per_page = 5;

// 车牌号、司机姓名、可承运类型、状态查询
static bool fleets_query(const char* plate = "",
						 const char* d_name = "",
						 const int g_type = -1,
						 const int status = -1)
{
	fleets_count = 0;
	all_pages = 0;
	cur_page = 0;

	if (fleet_list == NULL)
	{
		return false;
	}

	if (plate == NULL) plate = "";
	if (d_name == NULL) d_name = "";

	LNode* temp = fleet_list->next;

	while (temp != NULL)
	{
		FLEET_T* fleet = (FLEET_T*)temp->data;

		if (fleet != NULL)
		{
			bool plate_ok =
				(plate[0] == '\0' ||
				 strstr(fleet->plate, plate) != NULL);

			bool name_ok =
				(d_name[0] == '\0' ||
				 strstr(fleet->driver_name, d_name) != NULL);

			bool type_ok =
				(g_type == -1 || fleet->goods_type == g_type);

			bool status_ok =
				(status == -1 || fleet->vehicle_status == status);

			if (plate_ok && name_ok && type_ok && status_ok)
			{
				if (fleets_count < 601)
				{
					fleets[fleets_count++] = fleet;
				}
			}
		}

		temp = temp->next;
	}

	all_pages = (fleets_count + per_page - 1) / per_page;
	return fleets_count > 0;
}

// 货物类型文字
static const char* fleet_type_text(int type)
{
	switch (type)
	{
	case 0: return "普通货物";
	case 1: return "易碎品";
	case 2: return "冷链货物";
	case 3: return "危险品";
	case 4: return "贵重物品";
	case 5: return "大件货物";
	default: return "未知";
	}
}

// 绘制车辆司机查询界面
static void draw_fleet_query(const WINDOW_T* win)
{
	// 标题
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("车辆司机查询");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	// 条件标签
	settextcolor(RGB(210, 224, 242));
	settextstyle(18, 0, _T("Microsoft YaHei"));

	outtextxy(win->x + 50, win->y + 90, _T("车牌号"));
	outtextxy(win->x + 420, win->y + 90, _T("司机姓名"));
	outtextxy(win->x + 50, win->y + 150, _T("可承运类型"));
	outtextxy(win->x + 350, win->y + 150, _T("状态"));

	// 类型和状态输入提示
	settextstyle(14, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(120, 200, 255));
	outtextxy(win->x + 50, win->y + 190,
		_T("类型：0普通 1易碎 2冷链 3危险 4贵重 5大件    状态：0空闲 1占用"));

	// 结果面板
	const int x = win->x + 40;
	const int y = win->y + 210;
	const int w = 820;
	const int h = 360;

	setfillcolor(RGB(245, 248, 252));
	solidrectangle(x, y, x + w, y + h);

	setlinecolor(RGB(120, 140, 170));
	setlinestyle(PS_SOLID, 1);
	rectangle(x, y, x + w, y + h);

	settextcolor(RGB(24, 34, 52));
	settextstyle(20, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	outtextxy(x + 16, y + 10, _T("查询结果"));

	if (fleets_count == 0)
	{
		settextstyle(20, 0, _T("Microsoft YaHei"));
		settextcolor(RGB(120, 135, 155));
		const char* tip = "没有找到车辆司机";
		outtextxy(x + (w - textwidth(tip)) / 2,
			y + (h - textheight(tip)) / 2, tip);
		return;
	}

	int page = cur_page;
	if (page < 0) page = 0;
	if (page >= all_pages) page = all_pages - 1;

	char page_text[64] = { 0 };
	sprintf_s(page_text, sizeof(page_text),
		"第 %d / %d 页", page + 1, all_pages);

	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 105, 125));
	outtextxy(x + w - textwidth(page_text) - 16, y + 14, page_text);

	// 表格
	const int header_h = 38;
	const int row_h = 52;
	const int table_top = y + 44;
	const int table_bottom = table_top + header_h + per_page * row_h;

	setfillcolor(RGB(225, 235, 248));
	solidrectangle(x + 1, table_top, x + w - 1, table_top + header_h);

	setlinecolor(RGB(150, 165, 185));
	line(x, table_top, x + w, table_top);
	line(x, table_top + header_h, x + w, table_top + header_h);

	for (int i = 1; i <= per_page; i++)
	{
		line(x, table_top + header_h + i * row_h,
			x + w, table_top + header_h + i * row_h);
	}

	const int col_w[5] = { 200, 150, 180, 150, 120 };
	int line_x = x;

	for (int i = 0; i <= 5; i++)
	{
		line(line_x, table_top, line_x, table_bottom);
		if (i < 5)
		{
			line_x += col_w[i];
		}
	}

	const char* headers[5] = { "车牌号", "司机", "电话", "可承运类型", "状态" };

	settextstyle(17, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	settextcolor(RGB(24, 34, 52));

	int header_x = x;
	for (int i = 0; i < 5; i++)
	{
		int tx = header_x + (col_w[i] - textwidth(headers[i])) / 2;
		int ty = table_top + (header_h - textheight(headers[i])) / 2;
		outtextxy(tx, ty, headers[i]);
		header_x += col_w[i];
	}

	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(24, 34, 52));

	int start = page * per_page;

	for (int i = 0; i < per_page; i++)
	{
		int index = start + i;
		if (index < 0 || index >= fleets_count)
		{
			continue;
		}

		FLEET_T* fleet = fleets[index];
		if (fleet == NULL)
		{
			continue;
		}

		int row_y = table_top + header_h + i * row_h;
		int text_y = row_y + (row_h - textheight("A")) / 2;

		outtextxy(x + 8, text_y, fleet->plate);
		outtextxy(x + col_w[0] + 8, text_y, fleet->driver_name);
		outtextxy(x + col_w[0] + col_w[1] + 8, text_y, fleet->driver_phone);
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + 8,
			text_y, fleet_type_text(fleet->goods_type));
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + col_w[3] + 8,
			text_y, fleet->vehicle_status == 0 ? "空闲" : "占用");
	}
}

// 车辆信息查看与查询窗口
int fleet_query_win()
{
	fleets_query();

	const int winWid = 900;
	const int winHgh = 650;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);
	const COLORREF editColor = RGB(245, 248, 252);
	const COLORREF editFocusColor = RGB(214, 232, 250);
	const COLORREF editTextColor = RGB(24, 34, 52);

	WINDOW_T query_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_fleet_query
	};

	CONTROL_T plate_edit = {
		.x = win_x + 160, .y = win_y + 80,
		.width = 220, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T driver_edit = {
		.x = win_x + 530, .y = win_y + 80,
		.width = 200, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T type_edit = {
		.x = win_x + 160, .y = win_y + 140,
		.width = 150, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T status_edit = {
		.x = win_x + 480, .y = win_y + 140,
		.width = 150, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T query_button = {
		.x = win_x + 650, .y = win_y + 140,
		.width = 100, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(query_button.text, sizeof(query_button.text), "查询");

	CONTROL_T clear_button = {
		.x = win_x + 760, .y = win_y + 140,
		.width = 100, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(clear_button.text, sizeof(clear_button.text), "清空");

	CONTROL_T prev_button = {
		.x = win_x + 200, .y = win_y + 590,
		.width = 140, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(prev_button.text, sizeof(prev_button.text), "上一页");

	CONTROL_T next_button = {
		.x = win_x + 420, .y = win_y + 590,
		.width = 140, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(next_button.text, sizeof(next_button.text), "下一页");

	CONTROL_T back_button = {
		.x = win_x + 640, .y = win_y + 590,
		.width = 160, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	win_add_ctrl(&query_win, &plate_edit);   // 0
	win_add_ctrl(&query_win, &driver_edit);  // 1
	win_add_ctrl(&query_win, &type_edit);    // 2
	win_add_ctrl(&query_win, &status_edit);  // 3
	win_add_ctrl(&query_win, &query_button); // 4
	win_add_ctrl(&query_win, &clear_button); // 5
	win_add_ctrl(&query_win, &prev_button);  // 6
	win_add_ctrl(&query_win, &next_button);  // 7
	win_add_ctrl(&query_win, &back_button);  // 8

	while (true)
	{
		query_win = window_run(&query_win);

		// 查询
		if (query_win.current == 4)
		{
			int type = -1;
			int status = -1;

			if (query_win.controls[2].text[0] != '\0')
			{
				type = atoi(query_win.controls[2].text);
				if (type < 0 || type > 5)
				{
					fleet_query_popup_win(false, "可承运类型必须是 0-5");
					continue;
				}
			}

			if (query_win.controls[3].text[0] != '\0')
			{
				status = atoi(query_win.controls[3].text);
				if (status != 0 && status != 1)
				{
					fleet_query_popup_win(false, "状态只能是 0 或 1");
					continue;
				}
			}

			bool ok = fleets_query(
				query_win.controls[0].text,
				query_win.controls[1].text,
				type,
				status);

			fleet_query_popup_win(ok);
		}
		// 清空
		else if (query_win.current == 5)
		{
			for (int i = 0; i < 4; i++)
			{
				query_win.controls[i].text[0] = '\0';
			}

			fleets_query();
		}
		// 上一页
		else if (query_win.current == 6)
		{
			if (cur_page > 0)
			{
				cur_page--;
			}
		}
		// 下一页
		else if (query_win.current == 7)
		{
			if (cur_page < all_pages - 1)
			{
				cur_page++;
			}
		}
		// 返回调度员工作台
		else if (query_win.current == 8)
		{
			return 8;
		}
	}

	return 0;
}
