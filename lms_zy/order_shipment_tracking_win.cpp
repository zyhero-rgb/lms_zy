#include "control.h"
#include "order_shipment_tracking_win.h"
#include "file.h"
#include "order.h"
#include "dispatch_order.h"
#include "fleet.h"
#include "popup_win.h"
#include <string.h>
#include <stdio.h>
#include "date.h"
static ORDER_T* t_orders[601];
static ORDER_T* cur_order = NULL;
static int orders_count = 0;
static int cur = 0;

// 加载所有运输中和已送达的订单
static bool laod_all_transport_orders()
{
	orders_count = 0;
	cur = 0;
	if (order_list == NULL)
	{
		return false;
	}
	LNode* temp = order_list->next;
	while (temp != NULL)
	{
		ORDER_T* order = (ORDER_T*)temp->data;
		if (order != NULL && (order->order_status == ORDER_IN_TRANSIT 
			|| order->order_status == ORDER_DELIVERED) && orders_count < 601)
		{
			t_orders[orders_count++] = order;
		}
		temp = temp->next;
	}
	return orders_count > 0;
}

// 释放司机和车辆
static bool fleet_return(const char* id)
{
	if (id == NULL || dispatch_list == NULL || fleet_list == NULL)
	{
		return false;
	}

	// 找到对应的调度单
	LNode* temp = dispatch_list->next;
	DISPATCH_T* d = NULL;
	while (temp != NULL)
	{
		d = (DISPATCH_T*)temp->data;
		if (d != NULL && strcmp(d->order_id, id) == 0)
		{
			break;
		}
		temp = temp->next;
	}

	if (temp == NULL)
	{
		return false;
	}

	// 根据对应的调度单找到运输改订单的司机车辆
	LNode* node = fleet_list->next;
	while (node != NULL && d != NULL)
	{
		FLEET_T* fleet = (FLEET_T*)node->data;
		if (fleet != NULL && strcmp(d->vehicle, fleet->plate) == 0)
		{
			fleet->vehicle_status = 0;
			break;
		}
		node = node->next;
	}

	if (node == NULL)
	{
		return false;
	}
	// 修改文件保存的内容
	if (fleet_file != NULL)
	{
		fclose(fleet_file);
		fleet_file = NULL;
	}
	fopen_s(&fleet_file, fleet_file_name, "wb+");

	if (fleet_file != NULL)
	{
		file_write_list(fleet_file, fleet_list, sizeof(FLEET_T));
		fflush(fleet_file);
		fclose(fleet_file);
		fleet_file = NULL;
	}
	fopen_s(&fleet_file, fleet_file_name, "rb+");
	return true;
}

// 修改订单状态
static bool order_status_change()
{
	if (cur_order == NULL)
	{
		return false;
	}
	// 运输中变为已送达
	if (cur_order->order_status == ORDER_IN_TRANSIT)
	{
		cur_order->order_status = ORDER_DELIVERED;
		// 添加
		DATE_T date = get_time();
		char date_buffer[10] = { 0 };
		sprintf_s(date_buffer, sizeof(date_buffer), "%04d%02d%02d", date.year, date.month, date.day);
		strcpy_s(cur_order->completed_time,sizeof(cur_order->completed_time),date_buffer);
		// 改变状态后，返还司机车辆
		fleet_return(cur_order->oder_ID);
	}
	// 已送达变为已完成
	else if(cur_order->order_status == ORDER_DELIVERED)
	{
		cur_order->order_status = ORDER_COMPLETED;
	}
	else
	{
		return false;
	}

	// 修改文件保存的内容
	if (order_file != NULL)
	{
		fclose(order_file);
		order_file = NULL;
	}
	fopen_s(&order_file, order_file_name, "wb+");

	if (order_file != NULL)
	{
		file_write_list(order_file, order_list, sizeof(ORDER_T));
		fflush(order_file);
		fclose(order_file);
		order_file = NULL;
	}
	fopen_s(&order_file, order_file_name, "rb+");
	return true;
}

// 根据订单号查找调度单
static DISPATCH_T* find_dispatch_by_order_id(const char* order_id)
{
	if (dispatch_list == NULL || order_id == NULL)
	{
		return NULL;
	}

	LNode* temp = dispatch_list->next;
	while (temp != NULL)
	{
		DISPATCH_T* d = (DISPATCH_T*)temp->data;
		if (d != NULL && strcmp(d->order_id, order_id) == 0)
		{
			return d;
		}
		temp = temp->next;
	}
	return NULL;
}

// 订单状态文字
static const char* transport_status_text(int status)
{
	if (status == ORDER_IN_TRANSIT) return "运输中";
	if (status == ORDER_DELIVERED) return "已送达";
	if (status == ORDER_COMPLETED) return "已完成";
	return "未知";
}

// 绘制运输跟踪界面
static void draw_transport_frame(const WINDOW_T* win)
{
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("运输跟踪");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 12, title);

	if (cur_order == NULL)
	{
		settextcolor(RGB(210, 224, 242));
		settextstyle(22, 0, _T("Microsoft YaHei"));
		const char* empty = "暂无可跟踪订单";
		outtextxy(win->x + (win->width - textwidth(empty)) / 2,
			win->y + 280, empty);
		return;
	}
	// 查找调度单
	DISPATCH_T* d = find_dispatch_by_order_id(cur_order->oder_ID);

	const int x = win->x + 30;
	const int w = 700;
	const int panelY = win->y + 55;
	const int panelH = 250;

	setfillcolor(RGB(30, 45, 75));
	solidrectangle(x, panelY, x + w, panelY + panelH);
	setlinecolor(RGB(90, 110, 140));
	rectangle(x, panelY, x + w, panelY + panelH);

	settextstyle(18, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(210, 224, 242));

	char line[256] = { 0 };

	sprintf_s(line, sizeof(line), "订单号：%s", cur_order->oder_ID);
	outtextxy(x + 20, panelY + 16, line);

	sprintf_s(line, sizeof(line), "状态：%s",
		transport_status_text(cur_order->order_status));
	outtextxy(x + 390, panelY + 16, line);

	sprintf_s(line, sizeof(line), "客户：%s", cur_order->customer_name);
	outtextxy(x + 20, panelY + 52, line);

	sprintf_s(line, sizeof(line), "货物：%s", cur_order->goods_name);
	outtextxy(x + 390, panelY + 52, line);

	sprintf_s(line, sizeof(line), "数量：%d", cur_order->goods_count);
	outtextxy(x + 20, panelY + 88, line);

	sprintf_s(line, sizeof(line), "调度单：%s",
		d != NULL ? d->dispatch_id : "--");
	outtextxy(x + 390, panelY + 88, line);

	sprintf_s(line, sizeof(line), "车辆：%s",
		d != NULL ? d->vehicle : "--");
	outtextxy(x + 20, panelY + 124, line);

	sprintf_s(line, sizeof(line), "司机：%s",
		d != NULL ? d->driver : "--");
	outtextxy(x + 390, panelY + 124, line);

	sprintf_s(line, sizeof(line), "出库时间：%s",
		d != NULL ? d->outbound_time : "--");
	outtextxy(x + 20, panelY + 160, line);

	sprintf_s(line, sizeof(line), "线路：%s",
		d != NULL ? d->route : "--");
	outtextxy(x + 20, panelY + 196, line);

	char page_text[64] = { 0 };
	sprintf_s(page_text, sizeof(page_text), "第 %d / %d 条",
		cur + 1, orders_count);
	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 105, 125));
	outtextxy(win->x + 560, win->y + 330, page_text);
}

// 订单运输跟踪
int order_shipment_tracking_win()
{
	laod_all_transport_orders();

	const int winWid = 760;
	const int winHgh = 520;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);

	WINDOW_T track_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_transport_frame
	};

	CONTROL_T action_button = {
		.x = win_x + 40, .y = win_y + 380,
		.width = 150, .height = 40,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 18
	};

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

	win_add_ctrl(&track_win, &action_button); // 0 改变订单状态
	win_add_ctrl(&track_win, &prev_button);   // 1
	win_add_ctrl(&track_win, &next_button);   // 2
	win_add_ctrl(&track_win, &back_button);   // 3

	while (true)
	{
		if (orders_count > 0)
		{
			if (cur < 0)
			{
				cur = 0;
			}
			if (cur >= orders_count)
			{
				cur = orders_count - 1;
			}
			cur_order = t_orders[cur];

			// 根据当前的订单状态切换按钮提示
			if (cur_order->order_status == ORDER_IN_TRANSIT)
			{
				strcpy_s(action_button.text, sizeof(action_button.text), "确认送达");
			}
			else if (cur_order->order_status == ORDER_DELIVERED)
			{
				strcpy_s(action_button.text, sizeof(action_button.text), "确认完成");
			}
			else
			{
				strcpy_s(action_button.text, sizeof(action_button.text), "确认");
			}
		}
		else
		{
			cur_order = NULL;
			strcpy_s(action_button.text, sizeof(action_button.text), "确认");
		}

		track_win.controls[0] = action_button;
		track_win = window_run(&track_win);
		// 点击改变状态按钮
		if (track_win.current == 0)
		{
			if (cur_order == NULL)
			{
				transport_popup_win(false);
				continue;
			}
			bool ok = order_status_change();
			transport_popup_win(ok);
			if (ok)
			{
				laod_all_transport_orders();
				if (orders_count > 0 && cur >= orders_count)
				{
					cur = orders_count - 1;
				}
			}
		}
		// 上一个
		else if (track_win.current == 1)
		{
			if (orders_count > 0)
			{
				if (cur > 0)
				{
					cur--;
				}
				else
				{
					cur = orders_count - 1;
				}
			}
		}
		// 下一个
		else if (track_win.current == 2)
		{
			if (orders_count > 0)
			{
				if (cur < orders_count - 1)
				{
					cur++;
				}
				else
				{
					cur = 0;
				}
			}
		}
		// 返回上级
		else if (track_win.current == 3)
		{
			return 8;
		}
	}

	return 0;
}