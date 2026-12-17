#include "control.h"
#include "dispatch_order_query_win.h"
#include "dispatch_order.h"
#include "popup_win.h"
#include <string.h>
#include <stdio.h>

static DISPATCH_T* dispatchs[200];
static int dpt_count = 0;
static const int page_count = 4;
static int cur_page = 0;

// 按调度单号查询；空字符串表示查询全部
static int dispatch_order_query(const char* dispatch_id, int max_count)
{
	dpt_count = 0;

	if (dispatch_list == NULL)
	{
		return 0;
	}

	LNode* temp = dispatch_list->next;

	while (temp != NULL)
	{
		DISPATCH_T* dpt = (DISPATCH_T*)temp->data;

		if (dpt != NULL && dpt_count < max_count)
		{
			if (strlen(dispatch_id) == 0 ||
				strstr(dpt->dispatch_id, dispatch_id) != NULL)
			{
				dispatchs[dpt_count] = dpt;
				dpt_count++;
			}
		}

		temp = temp->next;
	}

	return dpt_count;
}

// 进入调度单查询界面时，加载全部调度单
static void load_all_dispatch()
{
	dpt_count = 0;
	cur_page = 0;

	if (dispatch_list == NULL)
	{
		return;
	}

	LNode* temp = dispatch_list->next;

	while (temp != NULL)
	{
		DISPATCH_T* dpt = (DISPATCH_T*)temp->data;

		if (dpt != NULL && dpt_count < 200)
		{
			dispatchs[dpt_count] = dpt;
			dpt_count++;
		}

		temp = temp->next;
	}
}

// 绘制调度单查询结果
static void draw_dispatch_query_frame(const WINDOW_T* win)
{
	// 标题
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("调度单查询");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	// 查询条件标签
	settextcolor(RGB(210, 224, 242));
	settextstyle(20, 0, _T("Microsoft YaHei"));
	outtextxy(win->x + 60, win->y + 100, _T("调度单号"));

	// 结果面板
	const int x = win->x + 50;
	const int y = win->y + 180;
	const int w = 860;
	const int h = 360;

	setfillcolor(RGB(245, 248, 252));
	solidrectangle(x, y, x + w, y + h);
	setlinecolor(RGB(120, 140, 170));
	setlinestyle(PS_SOLID, 1);
	rectangle(x, y, x + w, y + h);

	settextcolor(RGB(24, 34, 52));
	settextstyle(20, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	outtextxy(x + 20, y + 10, _T("查询结果"));

	// 无显示内容
	if (dpt_count == 0)
	{
		settextstyle(20, 0, _T("Microsoft YaHei"));
		settextcolor(RGB(120, 135, 155));
		const char* tip = "没有找到调度单";
		outtextxy(x + (w - textwidth(tip)) / 2,
			y + (h - textheight(tip)) / 2, tip);
		return;
	}

	// 总的页数
	int total_pages = (dpt_count + page_count - 1) / page_count; 
	int page = cur_page;
	if (page < 0)
	{
		page = 0;
	}
	if (page >= total_pages)
	{
		page = total_pages - 1;
	}

	// 页码提示
	char page_text[64] = { 0 };
	sprintf_s(page_text, sizeof(page_text),"第 %d / %d 页", page + 1, total_pages);
	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 105, 125));
	outtextxy(x + w - textwidth(page_text) - 20, y + 14, page_text);

	// 表格布局
	const int header_h = 42;
	const int row_h = 58;
	const int table_top = y + 44;
	const int table_bottom = table_top + header_h + page_count * row_h;

	setfillcolor(RGB(225, 235, 248));
	solidrectangle(x + 1, table_top, x + w - 1, table_top + header_h);

	setlinecolor(RGB(150, 165, 185));
	line(x, table_top, x + w, table_top);
	line(x, table_top + header_h, x + w, table_top + header_h);

	for (int i = 1; i <= page_count; i++)
	{
		int line_y = table_top + header_h + i * row_h;
		line(x, line_y, x + w, line_y);
	}

	int col_w[5] = { 190, 180, 130, 100, 260 };
	int line_x = x;

	for (int i = 0; i <= 5; i++)
	{
		line(line_x, table_top, line_x, table_bottom);
		if (i < 5)
		{
			line_x += col_w[i];
		}
	}

	const char* headers[5] = { "调度单号", "订单号", "车辆", "司机", "线路" };
	settextstyle(18, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	settextcolor(RGB(24, 34, 52));

	int header_x = x;
	for (int i = 0; i < 5; i++)
	{
		int tx = header_x + (col_w[i] - textwidth(headers[i])) / 2;
		int ty = table_top + (header_h - textheight(headers[i])) / 2;
		outtextxy(tx, ty, headers[i]);
		header_x += col_w[i];
	}

	settextstyle(18, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(24, 34, 52));

	// 每一页起始的位置
	int start = page * page_count; 
	if (start < 0)
	{
		start = 0;
	}
	for (int i = 0; i < page_count; i++)
	{
		int index = start + i;
		if (index >= dpt_count)
		{
			break;
		}

		DISPATCH_T* d = dispatchs[index];
		if (d == NULL)
		{
			continue;
		}

		int row_y = table_top + header_h + i * row_h;
		int text_y = row_y + (row_h - textheight("A")) / 2;

		outtextxy(x + 10, text_y, d->dispatch_id);
		outtextxy(x + col_w[0] + 10, text_y, d->order_id);
		outtextxy(x + col_w[0] + col_w[1] + 10, text_y, d->vehicle);
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + 10, text_y, d->driver);
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + col_w[3] + 10,
			text_y, d->route);
	}
}

// 调度单查询界面
int dispatch_order_query_win()
{
	load_all_dispatch();

	const int winWid = 960;
	const int winHgh = 660;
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
		.draw_table = draw_dispatch_query_frame
	};

	// 调度单号输入框
	CONTROL_T dispatch_id_edit = {
		.x = win_x + 180,
		.y = win_y + 90,
		.width = 380,
		.height = 44,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	// 查询
	CONTROL_T query_button = {
		.x = win_x + 620,
		.y = win_y + 90,
		.width = 120,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(query_button.text, sizeof(query_button.text), "查询");

	// 清空
	CONTROL_T clear_button = {
		.x = win_x + 760,
		.y = win_y + 90,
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

	// 上一页
	CONTROL_T prev_button = {
		.x = win_x + 250,
		.y = win_y + 565,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(prev_button.text, sizeof(prev_button.text), "上一页");

	// 下一页
	CONTROL_T next_button = {
		.x = win_x + 420,
		.y = win_y + 565,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(next_button.text, sizeof(next_button.text), "下一页");

	// 返回
	CONTROL_T back_button = {
		.x = win_x + 590,
		.y = win_y + 565,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	win_add_ctrl(&query_win, &dispatch_id_edit); // 0
	win_add_ctrl(&query_win, &query_button);     // 1
	win_add_ctrl(&query_win, &clear_button);     // 2
	win_add_ctrl(&query_win, &prev_button);      // 3
	win_add_ctrl(&query_win, &next_button);      // 4
	win_add_ctrl(&query_win, &back_button);      // 5

	while (true)
	{
		query_win = window_run(&query_win);

		// 查询
		if (query_win.current == 1)
		{
			int count = dispatch_order_query(query_win.controls[0].text, 200);
			cur_page = 0;
			dispatch_query_popup_win(count > 0);
		}
		// 清空
		else if (query_win.current == 2)
		{
			query_win.controls[0].text[0] = '\0';
			load_all_dispatch();
		}
		// 上一页
		else if (query_win.current == 3)
		{
			if (cur_page > 0)
			{
				cur_page--;
			}
		}
		// 下一页
		else if (query_win.current == 4)
		{
			int total_pages = (dpt_count + page_count - 1) / page_count;
			if (cur_page < total_pages - 1)
			{
				cur_page++;
			}
		}
		// 返回调度员工作台
		else if (query_win.current == 5)
		{
			return 8;
		}
	}

	return 0;
}
