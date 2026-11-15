#include "order_outbound.h"
#include "control.h"
#include "order.h"
#include "inventory.h"
#include "dispatch_order.h"
#include "file.h"
#include "date.h"
#include "popupwin.h"
#include "user.h"
#include <string.h>
#include <stdio.h>

static DISPATCH_T* dispatch[601];
static int dispatch_count = 0;
static int dispatch_cur = 0;

// 根据订单号查找订单
static ORDER_T* find_order_by_id(const char* id)
{
	if (id == NULL || order_list == NULL)
	{
		return NULL;
	}

	LNode* temp = order_list->next;
	while (temp != NULL)
	{
		ORDER_T* order = (ORDER_T*)temp->data;
		if (order != NULL && strcmp(order->oder_ID, id) == 0)
		{
			return order;
		}
		temp = temp->next;
	}
	return NULL;
}

// 从库存货位中删除订单号和入库时间
static bool remove_order_from_inventory(INVENTORY_T* inven, const char* order_id)
{
	if (inven == NULL || order_id == NULL)
	{
		return false;
	}

	int pos = -1;
	for (int i = 0; i < inven->order_count; i++)
	{
		if (strcmp(inven->order_ids[i], order_id) == 0)
		{
			pos = i;
			break;
		}
	}

	if (pos == -1)
	{
		return false;
	}

	for (int i = pos; i < inven->order_count - 1; i++)
	{
		strcpy_s(inven->order_ids[i], sizeof(inven->order_ids[i]),
			inven->order_ids[i + 1]);
		strcpy_s(inven->order_times[i], sizeof(inven->order_times[i]),
			inven->order_times[i + 1]);
	}

	inven->order_count--;
	inven->order_ids[inven->order_count][0] = '\0';
	inven->order_times[inven->order_count][0] = '\0';
	return true;
}

// 删除空的库存货位
static bool delete_inventory_record(INVENTORY_T* target)
{
	if (inventory_list == NULL || target == NULL)
	{
		return false;
	}

	LNode* prev = inventory_list;
	LNode* cur = inventory_list->next;

	while (cur != NULL)
	{
		if (cur->data == target)
		{
			prev->next = cur->next;
			free(cur->data);
			free(cur);
			return true;
		}
		prev = cur;
		cur = cur->next;
	}
	return false;
}

// 加载待出库的调度单
static void load_dispatch_order()
{
	dispatch_count = 0;
	dispatch_cur = 0;

	if (dispatch_list == NULL)
	{
		return;
	}

	LNode* temp = dispatch_list->next;
	while (temp != NULL)
	{
		DISPATCH_T* d = (DISPATCH_T*)temp->data;
		if (d != NULL && dispatch_count < 601)
		{
			ORDER_T* order = find_order_by_id(d->order_id);
			if (order != NULL && order->order_status == ORDER_PENDING_TRANSPORT)
			{
				dispatch[dispatch_count++] = d;
			}
		}
		temp = temp->next;
	}
}

// 重写订单文件
static bool rewrite_order_file()
{
	if (order_file != NULL)
	{
		fclose(order_file);
		order_file = NULL;
	}
	fopen_s(&order_file, order_file_name, "wb+");
	if (order_file == NULL)
	{
		return false;
	}
	file_write_list(order_file, order_list, sizeof(ORDER_T));
	fflush(order_file);
	fclose(order_file);
	order_file = NULL;
	fopen_s(&order_file, order_file_name, "rb+");
	return order_file != NULL;
}

// 重写库存文件
static bool rewrite_inventory_file()
{
	if (inventory_file != NULL)
	{
		fclose(inventory_file);
		inventory_file = NULL;
	}
	fopen_s(&inventory_file, inventory_file_name, "wb+");
	if (inventory_file == NULL)
	{
		return false;
	}
	file_write_list(inventory_file, inventory_list, sizeof(INVENTORY_T));
	fflush(inventory_file);
	fclose(inventory_file);
	inventory_file = NULL;
	fopen_s(&inventory_file, inventory_file_name, "rb+");
	return inventory_file != NULL;
}

// 重写调度单文件
static bool rewrite_dispatch_file()
{
	if (dispatch_file != NULL)
	{
		fclose(dispatch_file);
		dispatch_file = NULL;
	}
	fopen_s(&dispatch_file, dispatch_file_name, "wb+");
	if (dispatch_file == NULL)
	{
		return false;
	}
	file_write_list(dispatch_file, dispatch_list, sizeof(DISPATCH_T));
	fflush(dispatch_file);
	fclose(dispatch_file);
	dispatch_file = NULL;
	fopen_s(&dispatch_file, dispatch_file_name, "rb+");
	return dispatch_file != NULL;
}

// 根据当前调度单执行出库
static bool order_outbound(const char* handler)
{
	if (dispatch_cur < 0 || dispatch_cur >= dispatch_count)
	{
		return false;
	}

	if (handler == NULL || handler[0] == '\0')
	{
		return false;
	}

	DISPATCH_T* d = dispatch[dispatch_cur];
	if (d == NULL)
	{
		return false;
	}

	ORDER_T* order = find_order_by_id(d->order_id);
	INVENTORY_T* inven = find_inventory_by_order_id(d->order_id);

	if (order == NULL || inven == NULL)
	{
		return false;
	}

	if (order->order_status != ORDER_PENDING_TRANSPORT)
	{
		return false;
	}

	if (inven->goods_count < order->goods_count)
	{
		return false;
	}

	if (!remove_order_from_inventory(inven, d->order_id))
	{
		return false;
	}

	inven->goods_count -= order->goods_count;

	if (inven->order_count == 0)
	{
		delete_inventory_record(inven);
		inven = NULL;
	}

	order->order_status = ORDER_IN_TRANSIT;

	DATE_T date = get_time();
	sprintf_s(d->outbound_time, sizeof(d->outbound_time),
		"%04d-%02d-%02d %02d:%02d:%02d",
		date.year, date.month, date.day,
		date.hour, date.mins, date.scds);
	strcpy_s(d->outbound_handler, sizeof(d->outbound_handler), handler);

	rewrite_order_file();
	rewrite_inventory_file();
	rewrite_dispatch_file();
	return true;
}

// 绘制出库界面
static void draw_outbound_frame(const WINDOW_T* win)
{
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("货物出库");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 12, title);

	if (dispatch_count == 0 || dispatch_cur < 0 || dispatch_cur >= dispatch_count)
	{
		settextcolor(RGB(210, 224, 242));
		settextstyle(22, 0, _T("Microsoft YaHei"));
		const char* empty = "暂无待出库订单";
		outtextxy(win->x + (win->width - textwidth(empty)) / 2,
			win->y + 280, empty);
		return;
	}

	DISPATCH_T* d = dispatch[dispatch_cur];
	ORDER_T* order = find_order_by_id(d->order_id);
	INVENTORY_T* inven = find_inventory_by_order_id(d->order_id);

	const int x = win->x + 30;
	const int w = 700;
	const int orderY = win->y + 55;
	const int orderH = 250;

	setfillcolor(RGB(30, 45, 75));
	solidrectangle(x, orderY, x + w, orderY + orderH);
	setlinecolor(RGB(90, 110, 140));
	rectangle(x, orderY, x + w, orderY + orderH);

	settextstyle(18, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(210, 224, 242));

	char line[256] = { 0 };

	sprintf_s(line, sizeof(line), "订单号：%s", order != NULL ? order->oder_ID : "--");
	outtextxy(x + 20, orderY + 16, line);
	outtextxy(x + 440, orderY + 16, _T("状态：待运输"));

	sprintf_s(line, sizeof(line), "客户：%s", order != NULL ? order->customer_name : "--");
	outtextxy(x + 20, orderY + 48, line);

	sprintf_s(line, sizeof(line), "货物：%s", order != NULL ? order->goods_name : "--");
	outtextxy(x + 440, orderY + 48, line);

	sprintf_s(line, sizeof(line), "数量：%d", order != NULL ? order->goods_count : 0);
	outtextxy(x + 20, orderY + 80, line);

	sprintf_s(line, sizeof(line), "调度单：%s", d->dispatch_id);
	outtextxy(x + 440, orderY + 80, line);

	sprintf_s(line, sizeof(line), "车辆：%s", d->vehicle);
	outtextxy(x + 20, orderY + 112, line);

	sprintf_s(line, sizeof(line), "司机：%s", d->driver);
	outtextxy(x + 440, orderY + 112, line);

	sprintf_s(line, sizeof(line), "货位：%s",
		inven != NULL ? inven->location : "无库存记录");
	outtextxy(x + 20, orderY + 144, line);

	sprintf_s(line, sizeof(line), "货位库存：%d",
		inven != NULL ? inven->goods_count : 0);
	outtextxy(x + 440, orderY + 144, line);

	settextcolor(RGB(120, 200, 255));
	sprintf_s(line, sizeof(line), "线路：%s", d->route);
	outtextxy(x + 20, orderY + 176, line);

	settextcolor(RGB(210, 224, 242));
	outtextxy(x + 40, win->y + 322, _T("经办人"));

	char page_text[64] = { 0 };
	sprintf_s(page_text, sizeof(page_text), "%s",
		(current != NULL) ? current->name : "--");
	outtextxy(x + 120, win->y + 322, page_text);

	char page_info[64] = { 0 };
	sprintf_s(page_info, sizeof(page_info), "第 %d / %d 条",
		dispatch_cur + 1, dispatch_count);
	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 105, 125));
	outtextxy(win->x + 530, win->y + 326, page_info);
}

// 订单出库界面
int order_outbound_win()
{
	load_dispatch_order();

	const int winWid = 760;
	const int winHgh = 500;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);
	const COLORREF editColor = RGB(245, 248, 252);
	const COLORREF editFocusColor = RGB(214, 232, 250);
	const COLORREF editTextColor = RGB(24, 34, 52);

	WINDOW_T outbound_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_outbound_frame
	};

	CONTROL_T confirm_button = {
		.x = win_x + 40, .y = win_y + 380,
		.width = 150, .height = 40,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 18
	};
	strcpy_s(confirm_button.text, sizeof(confirm_button.text), "确认出库");

	CONTROL_T prev_button = {
		.x = win_x + 220, .y = win_y + 380,
		.width = 110, .height = 40,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 18
	};
	strcpy_s(prev_button.text, sizeof(prev_button.text), "上一条");

	CONTROL_T next_button = {
		.x = win_x + 350, .y = win_y + 380,
		.width = 110, .height = 40,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 18
	};
	strcpy_s(next_button.text, sizeof(next_button.text), "下一条");

	CONTROL_T back_button = {
		.x = win_x + 480, .y = win_y + 380,
		.width = 140, .height = 40,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 18
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	win_add_ctrl(&outbound_win, &confirm_button); // 0 确认运输
	win_add_ctrl(&outbound_win, &prev_button);    // 1 上一个
	win_add_ctrl(&outbound_win, &next_button);    // 2 下一个
	win_add_ctrl(&outbound_win, &back_button);    // 3 返回

	while (true)
	{
		outbound_win = window_run(&outbound_win);

		if (outbound_win.current == 0)
		{
			if (dispatch_count == 0 || current == NULL)
			{
				outbound_popup_win(false);
				continue;
			}

			bool ok = order_outbound(current->name);
			outbound_popup_win(ok);

			if (ok)
			{
				load_dispatch_order();
			}
		}
		else if (outbound_win.current == 1)
		{
			if (dispatch_count > 0)
			{
				if (dispatch_cur > 0)
				{
					dispatch_cur--;
				}
				else
				{
					dispatch_cur = dispatch_count - 1;
				}
			}
		}
		else if (outbound_win.current == 2)
		{
			if (dispatch_count > 0)
			{
				if (dispatch_cur < dispatch_count - 1)
				{
					dispatch_cur++;
				}
				else
				{
					dispatch_cur = 0;
				}
			}
		}
		// 返回上级
		else if (outbound_win.current == 3)
		{
			return 8;
		}
	}

	return 0;
}
