#include "inventory_query_win.h"
#include "control.h"
#include "inventory.h"
#include "popupwin.h"
#include <string.h>
#include <stdio.h>

static QUERY_INVENTORY_T query_results[MAX_ORDERS_PER_LOCATION * 6 + 1];
static int inventory_count = 0;   // 查询结果条数
static int all_pages = 0;
static int cur_page = 0;
static const int per_page = 4;

// 按照订单号查询订单
static ORDER_T* find_order_by_id(const char* order_id)
{
	if (order_list == NULL || order_id == NULL)
	{
		return NULL;
	}

	LNode* temp = order_list->next;

	while (temp != NULL)
	{
		ORDER_T* order = (ORDER_T*)temp->data;

		if (order != NULL && strcmp(order->oder_ID, order_id) == 0)
		{
			return order;
		}

		temp = temp->next;
	}

	return NULL;
}

// 货物类型文字转数字
static int parse_goods_type(const char* text)
{
	if (text == NULL || text[0] == '\0')
	{
		return -1;
	}

	if (strcmp(text, "普通货物") == 0 || strcmp(text, "普通") == 0) return 0;
	if (strcmp(text, "易碎品") == 0 || strcmp(text, "易碎") == 0) return 1;
	if (strcmp(text, "冷链货物") == 0 || strcmp(text, "冷链") == 0) return 2;
	if (strcmp(text, "危险品") == 0 || strcmp(text, "危险") == 0) return 3;
	if (strcmp(text, "贵重物品") == 0 || strcmp(text, "贵重") == 0) return 4;
	if (strcmp(text, "大件货物") == 0 || strcmp(text, "大件") == 0) return 5;

	return -1;
}

// 货物类型文字
static const char* goods_type_text(int type)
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

// 查询库存：货位编号、货物名称、货物类型
static bool inventory_query(const char* location = "",const char* g_name = "",const int g_type = -1)
{
	inventory_count = 0;
	cur_page = 0;
	all_pages = 0;

	if (inventory_list == NULL)
	{
		return false;
	}
	if (location == NULL)
	{
		location = "";
	}
	if (g_name == NULL)
	{
		g_name = "";
	}
	LNode* temp = inventory_list->next;
	while (temp != NULL)
	{
		INVENTORY_T* inven = (INVENTORY_T*)temp->data;
		if (inven != NULL)
		{
			bool location_ok =(location[0] == '\0' ||strstr(inven->location, location) != NULL);
			bool type_ok =(g_type == -1 || inven->goods_type == g_type);
			if (location_ok && type_ok)
			{
				for (int i = 0; i < inven->order_count; i++)
				{
					ORDER_T* order = find_order_by_id(inven->order_ids[i]);
					if (order == NULL)
					{
						continue;
					}
					bool name_ok =(g_name[0] == '\0' ||strstr(order->goods_name, g_name) != NULL);

					if (!name_ok)
					{
						continue;
					}

					if (inventory_count >=(int)(sizeof(query_results) / sizeof(query_results[0])))
					{
						break;
					}

					QUERY_INVENTORY_T* res = &query_results[inventory_count];
					memset(res, 0, sizeof(QUERY_INVENTORY_T));

					strcpy_s(res->order_id, sizeof(res->order_id), order->oder_ID);
					strcpy_s(res->goods_name, sizeof(res->goods_name), order->goods_name);
					strcpy_s(res->goods_location, sizeof(res->goods_location), inven->location);
					strcpy_s(res->inbound_time, sizeof(res->inbound_time), inven->order_times[i]);

					res->goods_type = inven->goods_type;
					res->goods_count = order->goods_count;

					inventory_count++;
				}
			}
		}

		temp = temp->next;
	}

	all_pages = (inventory_count + per_page - 1) / per_page;
	return inventory_count > 0;
}

// 绘制库存查询界面
static void draw_inventory_query(const WINDOW_T* win)
{
	// 标题
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("库存订单查询界面");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	// 查询条件标签
	settextcolor(RGB(210, 224, 242));
	settextstyle(18, 0, _T("Microsoft YaHei"));

	outtextxy(win->x + 50, win->y + 80, _T("货位编号"));
	outtextxy(win->x + 430, win->y + 80, _T("货物类型"));
	outtextxy(win->x + 50, win->y + 140, _T("货物名称"));

	// 结果面板
	const int x = win->x + 40;
	const int y = win->y + 220;
	const int w = 820;
	const int h = 340;

	setfillcolor(RGB(245, 248, 252));
	solidrectangle(x, y, x + w, y + h);

	setlinecolor(RGB(120, 140, 170));
	setlinestyle(PS_SOLID, 1);
	rectangle(x, y, x + w, y + h);

	settextcolor(RGB(24, 34, 52));
	settextstyle(20, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	outtextxy(x + 16, y + 10, _T("查询结果"));

	if (inventory_count == 0)
	{
		settextstyle(20, 0, _T("Microsoft YaHei"));
		settextcolor(RGB(120, 135, 155));
		const char* tip = "没有找到库存";
		outtextxy(x + (w - textwidth(tip)) / 2,
			y + (h - textheight(tip)) / 2, tip);
		return;
	}

	// 页码
	int page = cur_page;
	if (page < 0)
	{
		page = 0;
	}
	if (page >= all_pages)
	{
		page = all_pages - 1;
	}

	char page_text[64] = { 0 };
	sprintf_s(page_text, sizeof(page_text),
		"第 %d / %d 页", page + 1, all_pages);

	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 105, 125));
	outtextxy(x + w - textwidth(page_text) - 16, y + 14, page_text);

	// 表格
	const int header_h = 38;
	const int row_h = 55;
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

	const int col_w[6] = { 160, 200, 110, 80, 90, 180 };
	int line_x = x;

	for (int i = 0; i <= 6; i++)
	{
		line(line_x, table_top, line_x, table_bottom);
		if (i < 6)
		{
			line_x += col_w[i];
		}
	}

	const char* headers[6] = { "订单号", "货物名称", "货物类型", "数量", "货位", "入库时间" };

	settextstyle(17, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	settextcolor(RGB(24, 34, 52));

	int header_x = x;
	for (int i = 0; i < 6; i++)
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
		if (index < 0 || index >= inventory_count)
		{
			continue;
		}

		QUERY_INVENTORY_T* row = &query_results[index];
		int row_y = table_top + header_h + i * row_h;
		int text_y = row_y + (row_h - textheight("A")) / 2;

		outtextxy(x + 8, text_y, row->order_id);
		outtextxy(x + col_w[0] + 8, text_y, row->goods_name);
		outtextxy(x + col_w[0] + col_w[1] + 8, text_y,goods_type_text(row->goods_type));
		sprintf_s(page_text, sizeof(page_text), "%d", row->goods_count);
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + 8, text_y, page_text);
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + col_w[3] + 8,text_y, row->goods_location);
		outtextxy(x + col_w[0] + col_w[1] + col_w[2] + col_w[3] + col_w[4] + 8,text_y, row->inbound_time);
	}
}

// 库存查看与查询界面
int inventory_query_win()
{
	inventory_query();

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
		.draw_table = draw_inventory_query
	};

	CONTROL_T location_edit = {
		.x = win_x + 150, .y = win_y + 70,
		.width = 240, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T type_edit = {
		.x = win_x + 520, .y = win_y + 70,
		.width = 150, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T name_edit = {
		.x = win_x + 150, .y = win_y + 130,
		.width = 300, .height = 44,
		.type = EDIT, .state = 0,
		.defaultColor = editColor, .focusColor = editFocusColor,
		.textColor = editTextColor, .fontSize = 20
	};

	CONTROL_T query_button = {
		.x = win_x + 500, .y = win_y + 130,
		.width = 140, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(query_button.text, sizeof(query_button.text), "确认查询");

	CONTROL_T back_button = {
		.x = win_x + 670, .y = win_y + 130,
		.width = 150, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	CONTROL_T prev_button = {
		.x = win_x + 100, .y = win_y + 585,
		.width = 150, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(prev_button.text, sizeof(prev_button.text), "上一页");

	CONTROL_T next_button = {
		.x = win_x + 650, .y = win_y + 585,
		.width = 150, .height = 44,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, .focusColor = btnColor_focus,
		.textColor = btnTextColor, .fontSize = 20
	};
	strcpy_s(next_button.text, sizeof(next_button.text), "下一页");

	win_add_ctrl(&query_win, &location_edit); // 0
	win_add_ctrl(&query_win, &type_edit);     // 1
	win_add_ctrl(&query_win, &name_edit);     // 2
	win_add_ctrl(&query_win, &query_button);  // 3 查询按钮
	win_add_ctrl(&query_win, &back_button);   // 4
	win_add_ctrl(&query_win, &prev_button);   // 5
	win_add_ctrl(&query_win, &next_button);   // 6

	while (true)
	{
		query_win = window_run(&query_win);

		// 确认查询
		if (query_win.current == 3)
		{
			int type = -1;
			// 判断输入的货物类型是否正确
			if (query_win.controls[1].text[0] != '\0')
			{
				type = parse_goods_type(query_win.controls[1].text);
				if (type == -1)
				{
					queryorder_popup_win(false);
					continue;
				}
			}
			inventory_query(query_win.controls[0].text,query_win.controls[2].text,type);
		}
		// 返回仓储员工作台
		else if (query_win.current == 4)
		{
			return 9;
		}
		// 上一页
		else if (query_win.current == 5)
		{
			if (cur_page > 0)
			{
				cur_page--;
			}
		}
		// 下一页
		else if (query_win.current == 6)
		{
			if (cur_page < all_pages - 1)
			{
				cur_page++;
			}
		}
	}
	return 0;
}
