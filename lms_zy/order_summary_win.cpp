#include "order_summary_win.h"
#include "control.h"
#include "order.h"
#include "date.h"
#include "user.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "popup_win.h"

// 统计周期：0 今日，1 本周，2 本月
static int summary_period = 0;

static int all = 0;				// 所有订单
static int total_orders = 0;	// 指定时间段产生的订单
static int completed_orders = 0;
static int rejected_orders = 0;
static int transit_orders = 0;
static int delivered_orders = 0;
static int type_counts[6] = { 0 };

static char range_start[20] = { 0 };
static char range_end[20] = { 0 };
// 导出时的提示
static char export_tip[256] = { 0 };

// 统计订单
static void calculate_order_stats()
{
	total_orders = 0;
	completed_orders = 0;
	rejected_orders = 0;
	transit_orders = 0;
	delivered_orders = 0;
	memset(type_counts, 0, sizeof(type_counts));

	if (order_list == NULL)
	{
		return;
	}

	// 获取统计的时间范围
	int start = 0;
	int end = 0;
	get_period_range(summary_period, &start, &end, range_start, range_end);

	LNode* temp = order_list->next;
	while (temp != NULL)
	{
		ORDER_T* order = (ORDER_T*)temp->data;
		if (order != NULL)
		{
			all++;
			// 获取订单的穿件日期
			int d = get_order_date(order->oder_ID);
			if (d >= start && d <= end)
			{
				total_orders++;
				// 完成数量
				if (order->order_status == ORDER_COMPLETED)
				{
					completed_orders++;
				}
				// 驳回数量
				if (order->order_status == ORDER_REJECTED)
				{
					rejected_orders++;
				}
				// 运输中的订单数量
				if (order->order_status == ORDER_IN_TRANSIT)
				{
					transit_orders++;
				}
				// 已送达的订单数量
				if (order->order_status == ORDER_DELIVERED)
				{
					delivered_orders++;
				}
				// 每种货物类型的数量
				if (order->goods_type >= 0 && order->goods_type < 6)
				{
					type_counts[order->goods_type]++;
				}
			}
		}

		temp = temp->next;
	}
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

// 导出订单统计报表
static bool export_order_summary()
{
	DATE_T now = get_time();
	char file_name[128] = { 0 };
	sprintf_s(file_name, sizeof(file_name),"exports/order_summary_%04d%02d%02d_%02d%02d%02d.txt",
		now.year, now.month, now.day, now.hour, now.mins, now.scds);

	FILE* fp = NULL;
	fopen_s(&fp, file_name, "w");
	if (fp == NULL)
	{
		return false;
	}

	const char* period_name = summary_period == 0 ? "今日" : (summary_period == 1 ? "本周" : "本月");

	fprintf(fp, "========== 物流管理系统订单统计报表 ==========\n");
	fprintf(fp, "生成时间：%04d-%02d-%02d %02d:%02d:%02d\n",now.year, now.month, now.day, now.hour, now.mins, now.scds);
	fprintf(fp, "操作人员：%s\n", current != NULL ? current->name : "未知");
	fprintf(fp, "统计周期：%s\n", period_name);
	fprintf(fp, "统计范围：%s 至 %s\n", range_start, range_end);
	fprintf(fp, "\n---------- 订单汇总 ----------\n");
	fprintf(fp, "当前所有订单总数：%d\n", all);
	fprintf(fp, "统计周期内产生的订单总数：%d\n", total_orders);
	fprintf(fp, "已完成订单：%d\n", completed_orders);
	fprintf(fp, "已驳回订单：%d\n", rejected_orders);
	fprintf(fp, "运输中订单：%d\n", transit_orders);
	fprintf(fp, "已送达订单：%d\n", delivered_orders);

	double completion_rate = total_orders > 0 ? completed_orders * 100.0 / total_orders : 0.0;
	double reject_rate = total_orders > 0 ? rejected_orders * 100.0 / total_orders : 0.0;

	fprintf(fp, "完成率：%.2f%%\n", completion_rate);
	fprintf(fp, "驳回率：%.2f%%\n", reject_rate);

	fprintf(fp, "\n---------- 按货物类型分布 ----------\n");
	for (int i = 0; i < 6; i++)
	{
		double percent = total_orders > 0? type_counts[i] * 100.0 / total_orders : 0.0;
		fprintf(fp, "%s：%d 单（%.2f%%）\n",goods_type_text(i), type_counts[i], percent);
	}

	fclose(fp);

	sprintf_s(export_tip, sizeof(export_tip), "已导出：%s", file_name);
	return true;
}

// 绘制订单统计界面
static void draw_order_summary(const WINDOW_T* win)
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

		// 同步三个周期按钮的颜色
		WINDOW_T* editable_win = const_cast<WINDOW_T*>(win);
		for (int i = 0; i < 3; i++)
		{
			bool selected = (summary_period == i);
			editable_win->controls[i].defaultColor =selected ? RGB(64, 158, 255) : RGB(240, 246, 253);
			editable_win->controls[i].textColor =selected ? RGB(255, 255, 255) : RGB(24, 34, 52);
			control_show(&editable_win->controls[i]);
		}
	}

	// 每次绘制都按当前周期重新计算，切换按钮后立即显示新数据
	calculate_order_stats();

	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(32, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("订单统计");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 12, title);

	DATE_T now = get_time();
	char line[512] = { 0 };

	settextstyle(17, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(170, 190, 215));
	sprintf_s(line, sizeof(line), "当前用户：%s    当前时间：%04d-%02d-%02d %02d:%02d",current != NULL ? current->name : "未知",now.year, now.month, now.day, now.hour, now.mins);
	outtextxy(win->x + 40, win->y + 56, line);

	const char* period_name = summary_period == 0 ? "今日" :(summary_period == 1 ? "本周" : "本月");

	settextstyle(20, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(210, 224, 242));
	sprintf_s(line, sizeof(line), "统计周期：%s    统计范围：%s 至 %s",period_name, range_start, range_end);
	outtextxy(win->x + 40, win->y + 138, line);

	const int x = win->x + 40;
	int y = win->y + 185;

	settextcolor(RGB(24, 34, 52));
	setfillcolor(RGB(245, 248, 252));
	solidrectangle(x - 10, y - 12, win->x + win->width - 30, y + 235);
	setlinecolor(RGB(150, 165, 185));
	rectangle(x - 10, y - 12, win->x + win->width - 30, y + 235);

	settextstyle(20, 0, _T("Microsoft YaHei"));
	settextcolor(RGB(30, 45, 65));

	sprintf_s(line, sizeof(line), "订单总数：%d", total_orders);
	outtextxy(x, y, line);

	sprintf_s(line, sizeof(line), "已完成：%d", completed_orders);
	outtextxy(x + 220, y, line);

	sprintf_s(line, sizeof(line), "完成率：%.2f%%",total_orders > 0 ? completed_orders * 100.0 / total_orders : 0.0);
	outtextxy(x + 420, y, line);

	y += 40;
	sprintf_s(line, sizeof(line), "已驳回：%d", rejected_orders);
	outtextxy(x, y, line);

	sprintf_s(line, sizeof(line), "驳回率：%.2f%%",total_orders > 0 ? rejected_orders * 100.0 / total_orders : 0.0);
	outtextxy(x + 220, y, line);

	sprintf_s(line, sizeof(line), "运输中：%d", transit_orders);
	outtextxy(x + 420, y, line);

	y += 42;
	settextcolor(RGB(30, 45, 65));
	outtextxy(x, y, _T("按货物类型统计："));

	y += 34;
	settextstyle(18, 0, _T("Microsoft YaHei"));

	for (int i = 0; i < 6; i++)
	{
		double percent = total_orders > 0? type_counts[i] * 100.0 / total_orders : 0.0;
		sprintf_s(line, sizeof(line), "%s：%d 单（%.1f%%）",goods_type_text(i), type_counts[i], percent);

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

// 订单统计界面
int order_summary_win()
{
	g_redraw_on_focus = true;
	calculate_order_stats();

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
		.draw_table = draw_order_summary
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
		.x = win_x + 350, .y = win_y + 90,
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
		// 当前统计周期按钮高亮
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
			calculate_order_stats();
		}
		else if (summary_win.current == 1)
		{
			summary_period = 1;
			export_tip[0] = '\0';
			calculate_order_stats();
		}
		else if (summary_win.current == 2)
		{
			summary_period = 2;
			export_tip[0] = '\0';
			calculate_order_stats();
		}
		else if (summary_win.current == 3)
		{
			bool ok = export_order_summary();
			export_order_popup_win(ok);
		}
		else if (summary_win.current == 4)
		{
			g_redraw_on_focus = false;
			return 23;
		}
	}

	return 0;
}
