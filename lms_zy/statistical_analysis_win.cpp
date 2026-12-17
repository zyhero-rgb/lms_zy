#include "statistical_analysis_win.h"
#include "control.h"
#include <string.h>

// 统计分析菜单
int statistical_analysis_win()
{
	const int winWid = 560;
	const int winHgh = 520;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);

	WINDOW_T stat_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor
	};

	const int btnW = 360;
	const int btnH = 58;
	const int btnX = win_x + (winWid - btnW) / 2;

	CONTROL_T order_button = {
		.x = btnX, 
		.y = win_y + 130,
		.width = btnW, 
		.height = btnH,
		.type = BUTTON, 
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 22
	};
	strcpy_s(order_button.text, sizeof(order_button.text), "订单统计");

	CONTROL_T storage_button = {
		.x = btnX, .y = win_y + 210,
		.width = btnW, .height = btnH,
		.type = BUTTON, .state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 22
	};
	strcpy_s(storage_button.text, sizeof(storage_button.text), "仓储统计");

	CONTROL_T transport_button = {
		.x = btnX, 
		.y = win_y + 290,
		.width = btnW, 
		.height = btnH,
		.type = BUTTON, 
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 22
	};
	strcpy_s(transport_button.text, sizeof(transport_button.text), "运输统计");

	CONTROL_T back_button = {
		.x = btnX, 
		.y = win_y + 380,
		.width = btnW, 
		.height = btnH,
		.type = BUTTON, 
		.state = 0,
		.defaultColor = btnColor_default, 
		.focusColor = btnColor_focus,
		.textColor = btnTextColor, 
		.fontSize = 22
	};
	strcpy_s(back_button.text, sizeof(back_button.text), "返回上级");

	CONTROL_T title = {
		.x = win_x,
		.y = win_y + 32,
		.width = winWid,
		.height = 48,
		.type = LABEL,
		.state = 0,
		.defaultColor = bkColor,
		.focusColor = bkColor,
		.textColor = RGB(255, 255, 255),
		.fontSize = 32
	};
	strcpy_s(title.text, sizeof(title.text), "统计分析");

	CONTROL_T hint = {
		.x = win_x,
		.y = win_y + 88,
		.width = winWid,
		.height = 28,
		.type = LABEL,
		.state = 0,
		.defaultColor = bkColor,
		.focusColor = bkColor,
		.textColor = RGB(150, 170, 195),
		.fontSize = 16
	};
	strcpy_s(hint.text, sizeof(hint.text), "请选择统计类别");

	win_add_ctrl(&stat_win, &order_button);     // 0
	win_add_ctrl(&stat_win, &storage_button);   // 1
	win_add_ctrl(&stat_win, &transport_button); // 2
	win_add_ctrl(&stat_win, &back_button);      // 3
	win_add_ctrl(&stat_win, &title);            // 4
	win_add_ctrl(&stat_win, &hint);             // 5

	stat_win = window_run(&stat_win);

	// 返回管理员工作台
	if (stat_win.current == 3)
	{
		return 2;
	}

	// 订单统计
	if (stat_win.current == 0)
	{
		return 24;
	}
	// 仓储统计
	if (stat_win.current == 1)
	{
		return 25;
	}
	// 运输统计
	if (stat_win.current == 2)
	{
		return 26;
	}

	// 仓储统计、运输统计子界面后续接入
	return 0;
}
