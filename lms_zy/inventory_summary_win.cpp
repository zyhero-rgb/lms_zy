#include "inventory_summary_win.h"
#include "control.h"
#include "inventory.h"
#include "date.h"
#include "order.h"
#include "dispatch_order.h"
#include "user.h"
#include "popup_win.h"
#include <stdio.h>
#include <string.h>

// 统计周期：0 今日，1 本周，2 本月
static int summary_period = 0;

static int all_inventory = 0;			// 当前库存总量
static int period_all_inventory = 0;	// 指定时间段内的库存总量
static int inbound = 0;					// 指定时间内入库的总量
static int outbound = 0;				// 指定时间内出库的总量
static int location_count = 0;			// 当前货位数量
static int type_counts[6] = { 0 };		// 每种货物的数量统计

static char range_start[20] = { 0 };
static char range_end[20] = { 0 };

// 导出时的提示
static char export_tip[256] = { 0 };

// 处理订单出库时间
static int get_time_date(const char* time_text)
{
	if (time_text == NULL || strlen(time_text) < 10)
	{
		return 0;
	}
	int year = 0;
	int month = 0;
	int day = 0;
	if (sscanf_s(time_text, "%4d-%2d-%2d", &year, &month, &day) != 3)
	{
		return 0;
	}
	return year * 10000 + month * 100 + day;
}

// 统计
static bool inventory_summary()
{
	if (order_list == NULL || inventory_list == NULL || dispatch_list == NULL)
	{
		return false;
	}

	// 每次统计前清零，避免切换周期后累加
	all_inventory = 0;
	period_all_inventory = 0;
	inbound = 0;
	outbound = 0;
	location_count = 0;
	memset(type_counts, 0, sizeof(type_counts));

	int start = 0;
	int end = 0;
	get_period_range(summary_period, &start, &end, range_start, range_end);

	// 当前库存
	LNode* I_node = inventory_list->next;
	while (I_node != NULL)
	{
		INVENTORY_T* inven = (INVENTORY_T*)I_node->data;
		if (inven != NULL)
		{
			if (inven->goods_type >= 0 && inven->goods_type < 6)
			{
				type_counts[inven->goods_type] += inven->goods_count;
			}

			all_inventory += inven->goods_count;
			location_count++;
		}
		I_node = I_node->next;
	}

	// 指定时间入库量：按订单的入库时间统计
	LNode* O_node = order_list->next;
	while (O_node != NULL)
	{
		ORDER_T* order = (ORDER_T*)O_node->data;
		if (order != NULL && order->inbound_time[0] != '\0')
		{
			int time = get_time_date(order->inbound_time);
			if (time >= start && time <= end)
			{
				inbound += order->goods_count;
			}
		}
		O_node = O_node->next;
	}

	// 指定时间出库量：按调度单的出库时间统计
	LNode* D_node = dispatch_list->next;
	while (D_node != NULL)
	{
		DISPATCH_T* d = (DISPATCH_T*)D_node->data;

		if (d != NULL && d->outbound_time[0] != '\0')
		{
			int time = get_time_date(d->outbound_time);
			if (time >= start && time <= end)
			{
				ORDER_T* order = find_order_by_id(d->order_id);
				if (order != NULL)
				{
					outbound += order->goods_count;
				}
			}
		}

		D_node = D_node->next;
	}

	return true;
}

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

// 导出库存统计报表
static bool export_inventory_summary()
{
	DATE_T now = get_time();
	char file_name[128] = { 0 };
	sprintf_s(file_name, sizeof(file_name),"exports/inventory_summary_%04d%02d%02d_%02d%02d%02d.txt",
		now.year, now.month, now.day, now.hour, now.mins, now.scds);

	FILE* fp = NULL;
	fopen_s(&fp, file_name, "w");
	if (fp == NULL)
	{
		return false;
	}

	const char* period_name = summary_period == 0 ? "今日" :(summary_period == 1 ? "本周" : "本月");

	fprintf(fp, "========== 物流管理系统仓储统计报表 ==========\n");
	fprintf(fp, "生成时间：%04d-%02d-%02d %02d:%02d:%02d\n",
		now.year, now.month, now.day, now.hour, now.mins, now.scds);
	fprintf(fp, "操作人员：%s\n", current != NULL ? current->name : "未知");
	fprintf(fp, "统计周期：%s\n", period_name);
	fprintf(fp, "统计范围：%s 至 %s\n", range_start, range_end);

	fprintf(fp, "\n---------- 库存汇总 ----------\n");
	fprintf(fp, "当前库存总量：%d\n", all_inventory);
	fprintf(fp, "当前货位数量：%d\n", location_count);
	fprintf(fp, "指定时间入库量：%d\n", inbound);
	fprintf(fp, "指定时间出库量：%d\n", outbound);

	fprintf(fp, "\n---------- 当前库存按类型分布 ----------\n");
	for (int i = 0; i < 6; i++)
	{
		double percent = all_inventory > 0
			? type_counts[i] * 100.0 / all_inventory : 0.0;
		fprintf(fp, "%s：%d 件（%.2f%%）\n",
			goods_type_text(i), type_counts[i], percent);
	}
	fclose(fp);
	sprintf_s(export_tip, sizeof(export_tip), "已导出：%s", file_name);
	return true;
}

// 绘制库存统计界面
static void draw_inventory_summary(const WINDOW_T* win)
{
	// 方向键切换焦点时，焦点所在按钮就是当前统计周期
	if (g_focus_redraw)
	{
		for (int i = 0; i < 3; i++)
		{
			if (win->controls[i].state == 1)
			{
				summary_period = i;
				break;
			}
		}

		WINDOW_T* editable_win = const_cast<WINDOW_T*>(win);
		for (int i = 0; i < 3; i++)
		{
			bool selected = (summary_period == i);
			editable_win->controls[i].defaultColor =selected ? RGB(64, 158, 255) : RGB(240, 246, 253);
			editable_win->controls[i].textColor =selected ? RGB(255, 255, 255) : RGB(24, 34, 52);
			control_show(&editable_win->controls[i]);
		}
	}
	inventory_summary();
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(32, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("库存统计");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 12, title);

	DATE_T now = get_time();
	char line[512] = { 0 };

	settextstyle(17, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(170, 190, 215));
	sprintf_s(line, sizeof(line), "当前用户：%s    当前时间：%04d-%02d-%02d %02d:%02d",current != NULL ? current->name : "未知",
		now.year, now.month, now.day, now.hour, now.mins);
	outtextxy(win->x + 40, win->y + 56, line);

	const char* period_name = summary_period == 0 ? "今日" :(summary_period == 1 ? "本周" : "本月");

	settextstyle(20, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(210, 224, 242));
	sprintf_s(line, sizeof(line), "统计周期：%s    统计范围：%s 至 %s",period_name, range_start, range_end);
	outtextxy(win->x + 40, win->y + 138, line);

	const int x = win->x + 40;
	int y = win->y + 185;

	setfillcolor(RGB(245, 248, 252));
	solidrectangle(x - 10, y - 12, win->x + win->width - 30, y + 235);
	setlinecolor(RGB(150, 165, 185));
	rectangle(x - 10, y - 12, win->x + win->width - 30, y + 235);

	settextstyle(20, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(30, 45, 65));

	sprintf_s(line, sizeof(line), "当前库存总量：%d", all_inventory);
	outtextxy(x, y, line);

	sprintf_s(line, sizeof(line), "货位数量：%d", location_count);
	outtextxy(x + 330, y, line);

	y += 42;
	sprintf_s(line, sizeof(line), "指定时间入库量：%d", inbound);
	outtextxy(x, y, line);

	sprintf_s(line, sizeof(line), "指定时间出库量：%d", outbound);
	outtextxy(x + 330, y, line);

	y += 46;
	outtextxy(x, y, _T("当前库存按货物类型："));

	y += 34;
	settextstyle(18, 0, _T("Microsoft YaHei"));

	for (int i = 0; i < 6; i++)
	{
		double percent = all_inventory > 0 ? type_counts[i] * 100.0 / all_inventory : 0.0;
		sprintf_s(line, sizeof(line), "%s：%d 件（%.1f%%）",goods_type_text(i), type_counts[i], percent);
		int col = i % 2;
		int row = i / 2;
		outtextxy(x + col * 330, y + row * 28, line);
	}

	settextstyle(15, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(90, 120, 150));
	if (export_tip[0] != '\0')
	{
		outtextxy(win->x + 40, win->y + 455, export_tip);
	}
}

// 库存统计界面
int inventory_summary_win()
{
	g_redraw_on_focus = true;
	inventory_summary();

	const int winWid = 760;
	const int winHgh = 560;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);

	WINDOW_T summary_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_inventory_summary
	};

	CONTROL_T today_button = {
		.x = win_x + 50,
		.y = win_y + 90,
		.width = 120, 
		.height = 42,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 20
	};
	strcpy_s(today_button.text, sizeof(today_button.text), "今日");

	CONTROL_T week_button = {
		.x = win_x + 200, 
		.y = win_y + 90,
		.width = 120, 
		.height = 42,
		.type = BUTTON, 
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 20
	};
	strcpy_s(week_button.text, sizeof(week_button.text), "本周");

	CONTROL_T month_button = {
		.x = win_x + 350, 
		.y = win_y + 90,
		.width = 120, 
		.height = 42,
		.type = BUTTON, 
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 20
	};
	strcpy_s(month_button.text, sizeof(month_button.text), "本月");

	CONTROL_T export_button = {
		.x = win_x + 170, 
		.y = win_y + 485,
		.width = 140, 
		.height = 42,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(export_button.text, sizeof(export_button.text), "导出");

	CONTROL_T back_button = {
		.x = win_x + 390, 
		.y = win_y + 485,
		.width = 140, 
		.height = 42,
		.type = BUTTON, 
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 20
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回");

	win_add_ctrl(&summary_win, &today_button);  // 0
	win_add_ctrl(&summary_win, &week_button);   // 1
	win_add_ctrl(&summary_win, &month_button);  // 2
	win_add_ctrl(&summary_win, &export_button); // 3
	win_add_ctrl(&summary_win, &back_button);   // 4

	while (true)
	{
		for (int i = 0; i < 3; i++)
		{
			bool selected = (summary_period == i);
			summary_win.controls[i].defaultColor =selected ? btnColor_focus : btnColor_default;
			summary_win.controls[i].textColor =selected ? RGB(255, 255, 255) : btnTextColor;
		}

		summary_win = window_run(&summary_win);

		if (summary_win.current == 0)
		{
			summary_period = 0;
			export_tip[0] = '\0';
			inventory_summary();
		}
		else if (summary_win.current == 1)
		{
			summary_period = 1;
			export_tip[0] = '\0';
			inventory_summary();
		}
		else if (summary_win.current == 2)
		{
			summary_period = 2;
			export_tip[0] = '\0';
			inventory_summary();
		}
		else if (summary_win.current == 3)
		{
			bool ok = export_inventory_summary();
			export_inventory_popup_win(ok);
		}
		else if (summary_win.current == 4)
		{
			g_redraw_on_focus = false;
			return 23;
		}
	}
	return 0;
}
