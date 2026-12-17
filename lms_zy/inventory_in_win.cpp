#include "inventory_in_win.h"
#include "control.h"
#include "order.h"
#include "inventory.h"
#include <string.h>
#include <stdio.h>
#include <windows.h>
#include "popup_win.h"

static ORDER_T* inbound_orders[200];
static int inbound_count = 0;
static int inbound_cur = 0;
static ORDER_T* cur_inbound = NULL;

// 订单状态文字
static const char* inbound_status_text(int status)
{
	switch (status)
	{
	case ORDER_PENDING_REVIEW:    return "待审核";
	case ORDER_REJECTED:          return "已驳回";
	case ORDER_PENDING_INBOUND:   return "待入库";
	case ORDER_PENDING_OUTBOUND:  return "待出库";
	case ORDER_PENDING_TRANSPORT: return "待运输";
	case ORDER_IN_TRANSIT:        return "运输中";
	case ORDER_DELIVERED:         return "已送达";
	case ORDER_COMPLETED:         return "已完成";
	default:                      return "未知";
	}
}

// 加载待入库订单
static bool load_inbound_orders()
{
	inbound_count = 0;
	inbound_cur = 0;
	cur_inbound = NULL;

	if (order_list == NULL)
	{
		return false;
	}

	LNode* temp = order_list->next;
	while (temp != NULL && inbound_count < 200)
	{
		ORDER_T* order = (ORDER_T*)temp->data;
		if (order != NULL && order->order_status == ORDER_PENDING_INBOUND)
		{
			inbound_orders[inbound_count++] = order;
		}
		temp = temp->next;
	}

	if (inbound_count > 0)
	{
		cur_inbound = inbound_orders[0];
	}

	return inbound_count > 0;
}

// 绘制入库界面的订单信息
static void draw_inbound_frame(const WINDOW_T* win)
{
	// 标题
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("货物入库");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	// 信息面板
	const int panelX = win->x + 50;
	const int panelY = win->y + 80;
	const int panelW = 800;
	const int panelH = 400;

	setfillcolor(RGB(238, 243, 250));
	solidrectangle(panelX, panelY, panelX + panelW, panelY + panelH);
	setlinecolor(RGB(120, 140, 170));
	setlinestyle(PS_SOLID, 1);
	rectangle(panelX, panelY, panelX + panelW, panelY + panelH);

	setbkmode(TRANSPARENT);
	settextstyle(18, 0, _T("Microsoft YaHei"));

	if (cur_inbound == NULL)
	{
		settextcolor(RGB(100, 115, 135));
		const char* empty = "暂无待入库订单";
		outtextxy(panelX + (panelW - textwidth(empty)) / 2,panelY + (panelH - textheight(empty)) / 2, empty);
		return;
	}

	const int left = panelX + 30;
	const int right = panelX + 420;
	const int row = panelY + 30;
	const int gap = 42;
	char line[160] = { 0 };

	settextcolor(RGB(24, 34, 52));

	sprintf_s(line, sizeof(line), "订单号：%s", cur_inbound->oder_ID);
	outtextxy(left, row, line);

	sprintf_s(line, sizeof(line), "状态：%s",
		inbound_status_text(cur_inbound->order_status));
	outtextxy(right, row, line);

	sprintf_s(line, sizeof(line), "客户姓名：%s", cur_inbound->customer_name);
	outtextxy(left, row + gap, line);

	sprintf_s(line, sizeof(line), "客户电话：%s", cur_inbound->customer_phone);
	outtextxy(right, row + gap, line);

	sprintf_s(line, sizeof(line), "货物名称：%s", cur_inbound->goods_name);
	outtextxy(left, row + gap * 2, line);

	sprintf_s(line, sizeof(line), "货物类型：%s",
		cur_inbound->goods_type >= 0 && cur_inbound->goods_type <= 5
		? (cur_inbound->goods_type == 0 ? "普通货物" :
		   cur_inbound->goods_type == 1 ? "易碎品" :
		   cur_inbound->goods_type == 2 ? "冷链货物" :
		   cur_inbound->goods_type == 3 ? "危险品" :
		   cur_inbound->goods_type == 4 ? "贵重物品" : "大件货物")
		: "未知");
	outtextxy(right, row + gap * 2, line);

	sprintf_s(line, sizeof(line), "重量：%.2f kg", cur_inbound->goods_weight);
	outtextxy(left, row + gap * 3, line);

	sprintf_s(line, sizeof(line), "数量：%d", cur_inbound->goods_count);
	outtextxy(right, row + gap * 3, line);

	sprintf_s(line, sizeof(line), "体积：%.3f 立方米", cur_inbound->goods_volume);
	outtextxy(left, row + gap * 4, line);

	sprintf_s(line, sizeof(line), "期望送达：%s", cur_inbound->desired_delivery_time);
	outtextxy(right, row + gap * 4, line);

	sprintf_s(line, sizeof(line), "发货地址：%s", cur_inbound->origin_address);
	outtextxy(left, row + gap * 5, line);

	sprintf_s(line, sizeof(line), "收货地址：%s", cur_inbound->shipping_address);
	outtextxy(left, row + gap * 6, line);

	// 页码提示
	settextstyle(16, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 105, 125));
	sprintf_s(line, sizeof(line), "第 %d / %d 条",
		inbound_cur + 1, inbound_count);
	outtextxy(panelX + panelW - 180, panelY + panelH - 30, line);
}

int inventory_in_win()
{
	load_inbound_orders();

	const int winWid = 900;
	const int winHgh = 600;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);

	WINDOW_T inbound_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_inbound_frame
	};

	// 确认入库
	CONTROL_T confirm_button = {
		.x = win_x + 60,
		.y = win_y + 510,
		.width = 160,
		.height = 46,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(confirm_button.text, sizeof(confirm_button.text), "确认入库");

	// 上一条
	CONTROL_T prev_button = {
		.x = win_x + 260,
		.y = win_y + 510,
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
		.x = win_x + 420,
		.y = win_y + 510,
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
		.x = win_x + 600,
		.y = win_y + 510,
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

	win_add_ctrl(&inbound_win, &confirm_button); // 0 确认入库
	win_add_ctrl(&inbound_win, &prev_button);    // 1
	win_add_ctrl(&inbound_win, &next_button);    // 2
	win_add_ctrl(&inbound_win, &back_button);    // 3

	while (true)
	{
		inbound_win = window_run(&inbound_win);

		// 上一条
		if (inbound_win.current == 1)
		{
			if (inbound_count > 0)
			{
				if (inbound_cur > 0)
				{
					inbound_cur--;
				}
				else 
				{
					inbound_cur = inbound_count - 1; 
				}

				cur_inbound = inbound_orders[inbound_cur];
			}
		}
		// 下一条
		else if (inbound_win.current == 2)
		{
			if (inbound_count > 0)
			{
				if (inbound_cur < inbound_count - 1)
				{
					inbound_cur++;
				}
				else
				{
					inbound_cur = 0;
				}
				cur_inbound = inbound_orders[inbound_cur];
			}
		}
		// 返回仓储员工作台
		else if (inbound_win.current == 3)
		{
			return 9;
		}
		// 确认入库
		else if (inbound_win.current == 0)
		{
			if (cur_inbound != NULL)
			{
				bool ok = add_inventory(cur_inbound);
				inventory_in_popup_win(ok);

				// 入库成功后重新加载待入库订单，避免界面继续显示已入库订单
				if (ok)
				{
					load_inbound_orders();
				}
			}
		}
	}

	return 0;
}
