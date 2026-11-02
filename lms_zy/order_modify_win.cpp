#include "order_modify_win.h"
#include "control.h"
#include <string.h>
#include "order.h"
#include <stdio.h>
#include "user.h"
#include "popupwin.h"
#include "list.h"
#include "file.h"
#include <math.h>


static ORDER_T* orders_[200];
static int count;
static int cur;
static ORDER_T* cur_order = NULL;
static bool save_flag = false;

// 货物类型
static const char* goods_type_names[] = {
	"未知",
	"普通货物",
	"易碎品",
	"冷链货物",
	"危险品",
	"贵重物品",
	"大件货物"
};

// 状态
static const char* order_status_names[] = {
	"待审核",
	"已驳回",
	"待出库,仅能修改部分客户信息",
	"待运输",
	"运输中",
	"已送达",
	"已完成",
	"待入库"
};

// 加载可以修改的订单的数据
static bool load_modify_orders()
{
	count = 0;
	if (order_list == NULL)
	{
		printf("load data unsuccessfully\n");
		return false;
	}

	LNode* temp = order_list->next;
	while (temp != NULL)
	{
		ORDER_T* order = (ORDER_T*)temp->data;
		if (order != NULL && (order->order_status == ORDER_PENDING_REVIEW ||
			order->order_status == ORDER_REJECTED || order->order_status == ORDER_PENDING_INBOUND))
		{
			orders_[count] = order;
			count++;
		}
		temp = temp->next;
	}
	printf("modify %d\n", count);
	return true;
}

// 修改订单
static bool modify_order(const char* order_id, const char* address_from, 
	const char* address_to, const char* cus_name,
	const char* cus_phone, const char* g_name, const int g_type,
	const float g_weight, const int g_count, const float g_volume)
{
	if (order_list == NULL)
	{
		printf("load data unsuccessfully\n");
		return false;
	}
	// 根据订单号查找对应订单
	LNode* temp = order_list->next;
	ORDER_T* order__ = NULL; 
	while (temp != NULL)
	{
		ORDER_T* order = (ORDER_T*)temp->data;
		if (order != NULL && strcmp(order->oder_ID,order_id) == 0)
		{
			order__ = order;
			break;
		}
		temp = temp->next;
	}
	if (temp == NULL)
	{
		printf("Do not exists %s\n",order_id);
		return false;
	}
	
	strcpy_s(order__->origin_address, sizeof(order__->origin_address), address_from);
	strcpy_s(order__->shipping_address, sizeof(order__->shipping_address), address_to);
	strcpy_s(order__->customer_name, sizeof(order__->customer_name), cus_name);
	strcpy_s(order__->customer_phone, sizeof(order__->customer_phone), cus_phone);
	strcpy_s(order__->goods_name, sizeof(order__->goods_name), g_name);
	order__->goods_type = g_type;
	order__->goods_volume = g_volume;
	order__->goods_weight = g_weight;
	order__->goods_count = g_count;

	// 重置订单状态为待审核，清空驳回理由
	order__->order_status = ORDER_PENDING_REVIEW;
	strcpy_s(order__->rejected_reason, sizeof(order__->rejected_reason), "");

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

// 给输入框控件加载数据
static void fill_modify_controls(WINDOW_T* win, ORDER_T* order)
{
	if (win == NULL || order == NULL)
	{
		return;
	}

	strncpy_s(win->controls[5].text, sizeof(win->controls[5].text),order->customer_name, _TRUNCATE);

	strncpy_s(win->controls[6].text, sizeof(win->controls[6].text),order->customer_phone, _TRUNCATE);

	strncpy_s(win->controls[7].text, sizeof(win->controls[7].text),order->origin_address, _TRUNCATE);

	strncpy_s(win->controls[8].text, sizeof(win->controls[8].text),order->shipping_address, _TRUNCATE);

	strncpy_s(win->controls[9].text, sizeof(win->controls[9].text),order->goods_name, _TRUNCATE);

	const char* buffer_type = goods_type_names[order->goods_type];
	sprintf_s(win->controls[10].text, sizeof(win->controls[10].text),"%s", buffer_type);

	sprintf_s(win->controls[11].text, sizeof(win->controls[11].text),"%.2fKG", order->goods_weight);

	sprintf_s(win->controls[12].text, sizeof(win->controls[12].text),"%d件", order->goods_count);

	sprintf_s(win->controls[13].text, sizeof(win->controls[13].text),"%.3fL", order->goods_volume);

	// 订单状态为 待审核 已驳回 
	if (order->order_status == ORDER_PENDING_REVIEW || order->order_status == ORDER_REJECTED)
	{
		for (int i = 5; i <= 13; i++)
		{
			win->controls[i].type = EDIT;
		}
	}
	// 待入库
	else if (order->order_status == ORDER_PENDING_INBOUND)
	{
		for (int i = 5; i <= 13; i++)
		{
			// 待入库订单仅可修改客户姓名，电话，和收货地址
			if (i == 5 || i == 6 || i == 8)
			{
				win->controls[i].type = EDIT;
			}
			else
			{
				win->controls[i].type = LABEL;
				win->controls[i].textColor = RGB(21,148,158);
			}
		}
	}
}

// 判断修改的内容是否保存
static bool has_unsaved_changes(WINDOW_T* win, ORDER_T* order)
{
	if (win == NULL || order == NULL)
	{
		return false;
	}

	if (strcmp(win->controls[5].text, order->customer_name) != 0) return true;
	if (strcmp(win->controls[6].text, order->customer_phone) != 0) return true;
	if (strcmp(win->controls[7].text, order->origin_address) != 0) return true;
	if (strcmp(win->controls[8].text, order->shipping_address) != 0) return true;
	if (strcmp(win->controls[9].text, order->goods_name) != 0) return true;

	const char* buffer_type = goods_type_names[order->goods_type];
	if (strcmp(win->controls[10].text , buffer_type) != 0) return true;
	if (fabs(atof(win->controls[11].text) - order->goods_weight) > 0.001) return true;
	if (atoi(win->controls[12].text) != order->goods_count) return true;
	if (fabs(atof(win->controls[13].text) - order->goods_volume) > 0.001) return true;

	return false;
}
// 绘制修改订单的表单标题、只读信息和字段标签
static void draw_modify_frame(const WINDOW_T* win)
{
	const int formX = win->x + 40;
	const int formY = win->y + 190;
	const int formW = 820;
	const int formH = 450;

	// 表单外框
	setlinecolor(RGB(90, 110, 140));
	setlinestyle(PS_SOLID, 1);
	rectangle(formX, formY, formX + formW, formY + formH);

	// 标题
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 255, 255));
	settextstyle(30, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

	LPCTSTR title = _T("修改订单");
	outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 18, title);

	// 只读信息
	settextstyle(18, 0, _T("Microsoft YaHei"));

	settextcolor(RGB(210, 224, 242));
	const char* id = cur_order->oder_ID;
	const char* status = order_status_names[cur_order->order_status];
	outtextxy(win->x + 60, win->y + 62, id);
	outtextxy(win->x + 500, win->y + 62, status);

	settextcolor(RGB(255, 190, 120));
	char buffer[100] = { 0 };
	if (strlen(cur_order->rejected_reason) != 0)
	{
		sprintf_s(buffer, sizeof(buffer), "驳回原因：%s", cur_order->rejected_reason);
	}
	else
	{
		sprintf_s(buffer, sizeof(buffer), "无");
	}
	outtextxy(win->x + 60, win->y + 94, buffer);

	// 字段标签
	settextcolor(RGB(210, 224, 242));
	settextstyle(18, 0, _T("Microsoft YaHei"));

	const int leftX = win->x + 60;
	const int rightX = win->x + 470;
	const int row1 = win->y + 225;
	const int row2 = win->y + 315;
	const int row3 = win->y + 405;
	const int row4 = win->y + 495;
	const int row5 = win->y + 585;

	outtextxy(leftX, row1 - 26, _T("客户姓名"));
	outtextxy(rightX, row1 - 26, _T("客户电话"));

	outtextxy(leftX, row2 - 26, _T("发货地址"));
	outtextxy(leftX, row3 - 26, _T("收货地址"));

	outtextxy(leftX, row4 - 26, _T("货物名称"));
	outtextxy(win->x + 600, row4 - 26, _T("货物类型"));

	outtextxy(leftX, row5 - 26, _T("重量（kg）"));
	outtextxy(win->x + 310, row5 - 26, _T("数量"));
	outtextxy(win->x + 560, row5 - 26, _T("体积（立方米）"));

	// 底部提示
	settextcolor(RGB(120, 200, 255));
	outtextxy(win->x + 60, win->y + 660,_T("保存后订单状态将变为待审核，由管理员重新审核"));
}

// 订单修改窗口
int order_modify_win()
{
	load_modify_orders();
	cur = 0;
	cur_order = orders_[cur];


	const int winWid = 900;
	const int winHgh = 700;
	const int win_x = (WIN_WIDTH - winWid) / 2;
	const int win_y = (WIN_HEIGHT - winHgh) / 2;

	const COLORREF bkColor = RGB(22, 35, 62);
	const COLORREF btnColor_default = RGB(240, 246, 253);
	const COLORREF btnColor_focus = RGB(64, 158, 255);
	const COLORREF btnTextColor = RGB(24, 34, 52);
	const COLORREF editColor = RGB(245, 248, 252);
	const COLORREF editFocusColor = RGB(214, 232, 250);
	const COLORREF editTextColor = RGB(24, 34, 52);

	// 窗口
	WINDOW_T modify_win = {
		.x = win_x,
		.y = win_y,
		.width = winWid,
		.height = winHgh,
		.count = 0,
		.current = 0,
		.bgColor = bkColor,
		.draw_table = draw_modify_frame
	};

	// 保存修改
	CONTROL_T save_button = {
		.x = win_x + 60,
		.y = win_y + 125,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(save_button.text, sizeof(save_button.text), "保存修改");

	// 取消修改
	CONTROL_T cancel_button = {
		.x = win_x + 220,
		.y = win_y + 125,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(cancel_button.text, sizeof(cancel_button.text), "取消修改");

	// 上一张
	CONTROL_T prev_button = {
		.x = win_x + 400,
		.y = win_y + 125,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(prev_button.text, sizeof(prev_button.text), "上一张");

	// 下一张
	CONTROL_T next_button = {
		.x = win_x + 540,
		.y = win_y + 125,
		.width = 140,
		.height = 44,
		.type = BUTTON,
		.state = 0,
		.defaultColor = btnColor_default,
		.focusColor = btnColor_focus,
		.textColor = btnTextColor,
		.fontSize = 20
	};
	strcpy_s(next_button.text, sizeof(next_button.text), "下一张");

	// 返回上级
	CONTROL_T back_button = {
		.x = win_x + 700,
		.y = win_y + 125,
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

	const int editH = 44;
	const int leftX = win_x + 60;
	const int rightX = win_x + 470;

	// 客户姓名
	CONTROL_T name_edit = {
		.x = leftX,
		.y = win_y + 225,
		.width = 350,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	// 客户电话
	CONTROL_T phone_edit = {
		.x = rightX,
		.y = win_y + 225,
		.width = 350,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};
	
	// 发货地址
	CONTROL_T from_edit = {
		.x = leftX,
		.y = win_y + 315,
		.width = 760,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	// 收货地址
	CONTROL_T to_edit = {
		.x = leftX,
		.y = win_y + 405,
		.width = 760,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	// 货物名称
	CONTROL_T goods_edit = {
		.x = leftX,
		.y = win_y + 495,
		.width = 500,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};

	// 货物类型
	CONTROL_T type_edit = {
		.x = win_x + 600,
		.y = win_y + 495,
		.width = 220,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};
	

	// 重量
	CONTROL_T weight_edit = {
		.x = leftX,
		.y = win_y + 585,
		.width = 220,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};
	
	// 数量
	CONTROL_T count_edit = {
		.x = win_x + 310,
		.y = win_y + 585,
		.width = 220,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};
	

	// 体积
	CONTROL_T volume_edit = {
		.x = win_x + 560,
		.y = win_y + 585,
		.width = 260,
		.height = editH,
		.type = EDIT,
		.state = 0,
		.defaultColor = editColor,
		.focusColor = editFocusColor,
		.textColor = editTextColor,
		.fontSize = 20
	};
	
	// 按钮索引 0–4，输入框索引 5–13
	win_add_ctrl(&modify_win, &save_button);   // 0 保存修改
	win_add_ctrl(&modify_win, &cancel_button); // 1	取消修改
	win_add_ctrl(&modify_win, &prev_button);   // 2 上一个
	win_add_ctrl(&modify_win, &next_button);   // 3 下一个
	win_add_ctrl(&modify_win, &back_button);   // 4 返回上级
	win_add_ctrl(&modify_win, &name_edit);     // 5 客户名
	win_add_ctrl(&modify_win, &phone_edit);    // 6 客户电话
	win_add_ctrl(&modify_win, &from_edit);     // 7 发货地址
	win_add_ctrl(&modify_win, &to_edit);       // 8 收货地址
	win_add_ctrl(&modify_win, &goods_edit);    // 9 货物名称
	win_add_ctrl(&modify_win, &type_edit);     // 10 货物类型
	win_add_ctrl(&modify_win, &weight_edit);   // 11 货物重量
	win_add_ctrl(&modify_win, &count_edit);    // 12 货物数量
	win_add_ctrl(&modify_win, &volume_edit);   // 13 货物体积

	fill_modify_controls(&modify_win, cur_order);
	while (true)
	{	
		modify_win = window_run(&modify_win);
		// 翻页
		if (modify_win.current == 2 || modify_win.current == 3)
		{
			if (has_unsaved_changes(&modify_win,cur_order))
			{
				save_popup_win(false);
				continue;
			}
			// 上一个
			if (modify_win.current == 2)
			{
				if (cur >= 1)
				{
					cur--;
				}
				else
				{
					cur = count - 1;
				}
			}
			// 下一个
			else if (modify_win.current == 3)
			{
				if (cur < count - 1)
				{
					cur++;
				}
				else
				{
					cur = 0;
				}
			}
			cur_order = orders_[cur];
			fill_modify_controls(&modify_win, cur_order);
		}
		
		// 取消修改
		else if (modify_win.current == 1)
		{
			fill_modify_controls(&modify_win, cur_order);
		}
		// 返回上级
		else if (modify_win.current == 4)
		{
			if (has_unsaved_changes(&modify_win, cur_order))
			{
				save_popup_win(false);
				continue;
			}
			if (current->role == 1)
			{
				return 13;
			}
			if (current->role == 4)
			{
				return 7;
			}
		}
		// 确认保存
		else if (modify_win.current == 0)
		{
			int type = atoi(modify_win.controls[10].text);		// 类型
			int count = atoi(modify_win.controls[12].text);		// 数量
			float weight = atof(modify_win.controls[11].text);	// 重量
			float volume = atof(modify_win.controls[13].text);	// 体积
			bool flag = false;
			flag = modify_order(cur_order->oder_ID, modify_win.controls[7].text, modify_win.controls[8].text,
				modify_win.controls[5].text, modify_win.controls[6].text, modify_win.controls[9].text,
				type, weight, count, volume);
			modify_popup_win(flag);
		}
	}
	return 0;
}