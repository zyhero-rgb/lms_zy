#include "order_dispatch_scheduling_win.h"
#include "control.h"
#include "order.h"
#include "inventory.h"
#include "dispatch_order.h"
#include "popupwin.h"
#include <string.h>
#include <stdio.h>

static ORDER_T* dispatch_orders[200];
static INVENTORY_T* dispatch_invens[200];
static int dispatch_count = 0;
static int dispatch_cur = 0;
static ORDER_T* cur_dispatch_order = NULL;
static INVENTORY_T* cur_dispatch_inven = NULL;

// 按订单号查找库存记录
static INVENTORY_T* find_inventory_by_order_id(const char* order_id)
{
	if (inventory_list == NULL || order_id == NULL)
	{
		return NULL;
	}

	LNode* temp = inventory_list->next;

	while (temp != NULL)
	{
		INVENTORY_T* inven = (INVENTORY_T*)temp->data;

		if (inven != NULL && strcmp(inven->order_id, order_id) == 0)
		{
			return inven;
		}

		temp = temp->next;
	}

	return NULL;
}

// 加载“待出库”订单和对应库存
static void load_dispatch_orders()
{
	dispatch_count = 0;
	dispatch_cur = 0;
	cur_dispatch_order = NULL;
	cur_dispatch_inven = NULL;

	if (order_list == NULL)
	{
		return;
	}

	LNode* temp = order_list->next;

	while (temp != NULL && dispatch_count < 200)
	{
		ORDER_T* order = (ORDER_T*)temp->data;

		if (order != NULL && order->order_status == ORDER_PENDING_OUTBOUND)
		{
			INVENTORY_T* inven = find_inventory_by_order_id(order->oder_ID);

			if (inven != NULL)
			{
				dispatch_orders[dispatch_count] = order;
				dispatch_invens[dispatch_count] = inven;
				dispatch_count++;
			}
		}

		temp = temp->next;
	}

	if (dispatch_count > 0)
	{
		cur_dispatch_order = dispatch_orders[0];
		cur_dispatch_inven = dispatch_invens[0];
	}
}

// 绘制调度界面的订单信息和调度信息
static void draw_dispatch_frame(const WINDOW_T* win)
{
	// 标题
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("运输调度");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	// 订单信息面板
	const int panelX = win->x + 40;
	const int panelW = 820;
	const int orderY = win->y + 65;
	const int orderH = 210;

	setfillcolor(RGB(30, 45, 75));
	solidrectangle(panelX, orderY, panelX + panelW, orderY + orderH);
	setlinecolor(RGB(90, 110, 140));
	setlinestyle(PS_SOLID, 1);
	rectangle(panelX, orderY, panelX + panelW, orderY + orderH);

	settextstyle(18, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(210, 224, 242));

	if (cur_dispatch_order == NULL)
	{
		const char* empty = "暂无待出库订单";
		outtextxy(panelX + (panelW - textwidth(empty)) / 2,
			orderY + (orderH - textheight(empty)) / 2, empty);
		return;
	}

	char line[256] = { 0 };

	sprintf_s(line, sizeof(line), "订单号：%s", cur_dispatch_order->oder_ID);
	outtextxy(panelX + 20, orderY + 16, line);
	outtextxy(panelX + 440, orderY + 16, _T("状态：待出库"));

	sprintf_s(line, sizeof(line), "客户姓名：%s", cur_dispatch_order->customer_name);
	outtextxy(panelX + 20, orderY + 48, line);

	sprintf_s(line, sizeof(line), "客户电话：%s", cur_dispatch_order->customer_phone);
	outtextxy(panelX + 440, orderY + 48, line);

	sprintf_s(line, sizeof(line), "货物名称：%s", cur_dispatch_order->goods_name);
	outtextxy(panelX + 20, orderY + 80, line);

	sprintf_s(line, sizeof(line), "数量：%d    重量：%.2f kg",
		cur_dispatch_order->goods_count,
		cur_dispatch_order->goods_weight);
	outtextxy(panelX + 440, orderY + 80, line);

	sprintf_s(line, sizeof(line), "发货地址：%s", cur_dispatch_order->origin_address);
	outtextxy(panelX + 20, orderY + 112, line);

	sprintf_s(line, sizeof(line), "收货地址：%s", cur_dispatch_order->shipping_address);
	outtextxy(panelX + 20, orderY + 144, line);

	settextcolor(RGB(120, 200, 255));
	sprintf_s(line, sizeof(line), "期望送达：%s",
		cur_dispatch_order->desired_delivery_time);
	outtextxy(panelX + 440, orderY + 112, line);

	// 调度信息面板
	const int dispatchY = win->y + 295;
	const int dispatchH = 210;

	setfillcolor(RGB(238, 243, 250));
	solidrectangle(panelX, dispatchY, panelX + panelW, dispatchY + dispatchH);
	setlinecolor(RGB(120, 140, 170));
	rectangle(panelX, dispatchY, panelX + panelW, dispatchY + dispatchH);

	settextcolor(RGB(24, 34, 52));
	settextstyle(20, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);
	outtextxy(panelX + 20, dispatchY + 14, _T("调度信息"));

	settextstyle(18, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(24, 34, 52));

	outtextxy(panelX + 20, dispatchY + 52, _T("调度单号：生成后自动分配"));
	outtextxy(panelX + 440, dispatchY + 52, _T("车辆：生成后自动分配"));

	outtextxy(panelX + 20, dispatchY + 88, _T("司机：生成后自动分配"));
	outtextxy(panelX + 440, dispatchY + 88, _T("线路：按发货/收货地址自动生成"));

	outtextxy(panelX + 20, dispatchY + 124, _T("预计出发：生成时记录"));
	outtextxy(panelX + 440, dispatchY + 124, _T("预计到达：订单期望送达时间"));

	settextcolor(RGB(90, 105, 125));
	outtextxy(panelX + 20, dispatchY + 164,
		_T("生成后订单状态变为“待运输”，车辆和司机按每 50 单自动分配"));
}

int order_dispatch_scheduling_win()
{
	load_dispatch_orders();

	const int winWid = 900;
	const int winHgh = 650;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);

	WINDOW_T dispatch_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_dispatch_frame
	};

	// 生成调度单
	CONTROL_T generate_button = {
		.x = win_x + 60,
		.y = win_y + 545,
		.width = 160,
		.height = 46,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(generate_button.text, sizeof(generate_button.text), "生成调度单");

	// 上一条
	CONTROL_T prev_button = {
		.x = win_x + 250,
		.y = win_y + 545,
		.width = 140,
		.height = 46,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(prev_button.text, sizeof(prev_button.text), "上一条");

	// 下一条
	CONTROL_T next_button = {
		.x = win_x + 410,
		.y = win_y + 545,
		.width = 140,
		.height = 46,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(next_button.text, sizeof(next_button.text), "下一条");

	// 返回上级
	CONTROL_T back_button = {
		.x = win_x + 570,
		.y = win_y + 545,
		.width = 160,
		.height = 46,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	win_add_ctrl(&dispatch_win, &generate_button); // 0
	win_add_ctrl(&dispatch_win, &prev_button);    // 1
	win_add_ctrl(&dispatch_win, &next_button);    // 2
	win_add_ctrl(&dispatch_win, &back_button);    // 3

	while (true)
	{
		dispatch_win = window_run(&dispatch_win);

		// 生成调度单
		if (dispatch_win.current == 0)
		{
			if (cur_dispatch_inven != NULL)
			{
				bool ok = generate_dispatch_order(cur_dispatch_inven);

				if (ok)
				{
					dispatch_popup_win(true);
					load_dispatch_orders();
				}
				else
				{
					dispatch_popup_win(false);
				}
			}
		}
		// 上一条 / 下一条
		else if (dispatch_win.current == 1 || dispatch_win.current == 2)
		{
			if (dispatch_count > 0)
			{
				if (dispatch_win.current == 1)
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
				else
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

				cur_dispatch_order = dispatch_orders[dispatch_cur];
				cur_dispatch_inven = dispatch_invens[dispatch_cur];
			}
		}
		// 返回调度员工作台
		else if (dispatch_win.current == 3)
		{
			return 8;
		}
	}

	return 0;
}
