#define _CRT_SECURE_NO_WARNINGS
#include <graphics.h>
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "control.h"
#include "date.h"
#include <windows.h>

IMAGE  g_background;
bool g_redraw_on_focus = false;
bool g_focus_redraw = false;


// 控件显示函数
void control_show(const CONTROL_T* control)
{
	bool isButton = control->type == BUTTON;
	bool isInput = control->type == EDIT || control->type == EDIT_PWD;
	int fontH = control->fontSize > 0 ? control->fontSize : 26;

	// 控件框：圆角、描边，按钮和输入框使用不同圆角
	if (isButton || isInput)
	{
		COLORREF fill = control->state == 1 ? control->focusColor : control->defaultColor;
		COLORREF border = control->state == 1? (isButton ? RGB(255, 255, 255) : RGB(64, 158, 255)): RGB(160, 175, 195);
		// 设置填充的颜色和边框的颜色
		setfillcolor(fill);
		setlinecolor(border);
		setlinestyle(PS_SOLID, 1);

		int radius = isButton ? 12 : 8;
		fillroundrect(control->x, control->y,control->x + control->width, control->y + control->height,radius, radius);
	}

	settextstyle(fontH, 0, _T("Microsoft YaHei"), 0, 0,(isButton || fontH >= 30) ? FW_BOLD : FW_NORMAL,false, false, false);
	setbkmode(TRANSPARENT);

	int textY = control->y + (control->height - fontH) / 2;

	// 标签
	if (control->type == LABEL)
	{
		settextcolor(control->textColor);
		int textX = control->x + 10;
		if (fontH >= 30)
		{
			textX = control->x + (control->width - textwidth(control->text)) / 2;
		}
		outtextxy(textX, textY, control->text);
	}
	// 普通输入框
	else if (control->type == EDIT)
	{
		settextcolor(control->textColor);
		outtextxy(control->x + 12, textY, control->text);
	}
	// 按钮
	else if (control->type == BUTTON)
	{
		settextcolor(control->state == 1 ? RGB(255, 255, 255) : control->textColor);
		int textX = control->x + (control->width - textwidth(control->text)) / 2;
		outtextxy(textX, textY, control->text);
	}
	// 密码框
	else if (control->type == EDIT_PWD)
	{
		settextcolor(control->textColor);
		char pwd[100] = { 0 };
		int len = (int)strlen(control->text);
		if (len > 99)
		{
			len = 99;
		}
		for (int i = 0; i < len; i++)
		{
			pwd[i] = '*';
		}
		pwd[len] = '\0';
		outtextxy(control->x + 12, textY, pwd);
	}
}

// 显示一个窗口
void window_show(const WINDOW_T* win)
{
	const int radius = 15;
	setlinecolor(BLACK);
	setlinestyle(PS_SOLID, 1);
	// 填充窗口的背景色
	setfillcolor(win->bgColor);
	fillroundrect(win->x, win->y, win->x + win->width, win->y + win->height,radius,radius);
	// 显示窗口里的所有控件
	for (int i = 0; i < win->count; i++)
	{
		control_show(&(win->controls[i]));
	}

	// 如果窗口设置了额外的绘制函数，在这里画表格等内容
	if (win->draw_table != NULL)
	{
		win->draw_table(win);
	}
}

// 向窗口里添加一个控件
int win_add_ctrl(WINDOW_T* win, const CONTROL_T* ctrl)
{
	if (win->count >= 16)
	{
		printf("count is out range\n");
		return -1;
	}
	win->controls[win->count] = *ctrl;
	win->count++;
	return 0;
}

// 找下一个可选择的控件，仅当前的文件可使用
static int next_control(const WINDOW_T* win, int cur, int step)
{
	int count = win->count;
	do
	{
		cur = (cur + step + count) % count;
	} 
	while (win->controls[cur].type == LABEL);
	return cur;
}

// 窗口驱动
WINDOW_T window_run(WINDOW_T* win )
{
	// 先清掉所有选中状态
	for (int i = 0; i < win->count; i++)
	{
		win->controls[i].state = 0;
	}
	// 找到第一个不是标签的控件，保留上一次的焦点位置
	int cur = win->current;
	if (cur < 0 || cur >= win->count)
	{
		cur = 0;
	}
	while (win->count > 0 && win->controls[cur].type == LABEL)
	{
		cur = (cur + 1) % win->count;
	}
	if (cur >= win->count)
	{
		return *win;
	}
	win->controls[cur].state = 1;

	// 先使用背景图覆盖，防止窗口重叠
	clearScreen();
	window_show(win);
	show_time_now();

	// 记录上一次的时间
	char lastTime[64] = { 0 };
	{
		std::lock_guard<std::mutex> lock(time_mtx);
		strcpy_s(lastTime, sizeof(lastTime), dateStr);
	}

	ExMessage msg;
	while (1)
	{
		// 时间变了就只重画时间区域，不整屏清屏
		// 获取当前时间
		char nowTime[64] = { 0 };
		{
			std::lock_guard<std::mutex> lock(time_mtx);
			strcpy_s(nowTime, sizeof(nowTime), dateStr);
		}
		// 判断时间是否发生变化
		if (strcmp(nowTime, lastTime) != 0)
		{
			show_time_now();
			strcpy_s(lastTime, sizeof(lastTime), nowTime);
		}

		// 同时接收键盘、字符和鼠标消息
		while (peekmessage(&msg, EX_KEY | EX_CHAR | EX_MOUSE))
		{
			// 处理鼠标左键点击
			if (msg.message == WM_LBUTTONDOWN)
			{
				POINT mouse_point;							// 保存鼠标点击的坐标
				GetCursorPos(&mouse_point);					// 获取当前鼠标的坐标
				ScreenToClient(GetHWnd(), &mouse_point);	// 转换成绘图窗口的内部坐标
				int mouse_x = mouse_point.x;
				int mouse_y = mouse_point.y;

				for (int i = 0; i < win->count; i++)
				{
					CONTROL_T* c = &win->controls[i];
					// 判断鼠标点击的位置是否在控件内
					if (mouse_x >= c->x && mouse_x <= c->x + c->width && mouse_y >= c->y && mouse_y <= c->y + c->height)
					{
						// 改变上次点击的控件状态
						int last = cur;
						win->controls[last].state = 0;
						
						// 跳过标签控件
						if (c->type != LABEL)
						{
							cur = i;
							win->controls[cur].state = 1;
						}
						// 重新绘制两个控件
						control_show(&win->controls[last]);
						control_show(c);

						// 如果选择的控件是按钮，则退出当前窗口循环
						if (c->type == BUTTON)
						{
							win->current = i;
							return *win;
						}
						break;
					}
				}
				continue;
			}

			// 处理字符输入
			if (msg.message == WM_CHAR || msg.message == WM_IME_CHAR)
			{
				CONTROL_T* c = &win->controls[cur];
				if (c->type == EDIT || c->type == EDIT_PWD)
				{
					size_t len = strlen(c->text);
					// 处理退格
					if (msg.ch == '\b')
					{
						if (len > 0)
						{
							int remove = 1;
							// GBK 汉字占两个字节，退格时一起删除
							if (len >= 2)
							{
								unsigned char prev = (unsigned char)c->text[len - 2];
								unsigned char last = (unsigned char)c->text[len - 1];
								if (prev >= 0x81 && prev <= 0xFE && last >= 0x40 && last <= 0xFE && last != 0x7F)
								{
									remove = 2;
								}
							}
							len -= remove;
							c->text[len] = '\0';
						}
					}
					else
					{
						unsigned char ch = (unsigned char)msg.ch;
						if (ch >= 32 && ch != 127 && len < sizeof(c->text) - 1)
						{
							c->text[len] = (char)ch;
							c->text[len + 1] = '\0';
						}
					}
					// 每次追加一个字符，就重新绘制改编辑控件
					control_show(c);
				}
				// 处理回车
				if (c->type == BUTTON && msg.ch == '\r')
				{
					win->current = cur;
					return *win;
				}
				continue;
			}

			// 跳过按键弹起
			if (msg.message != WM_KEYDOWN)
			{
				continue;
			}

			if (msg.vkcode == VK_ESCAPE)
			{
				return *win;
			}
			// 按下向上和向下键，先更新当前控件状态，再更新下一个非LABEL类控件的状态
			else if ( msg.vkcode == VK_DOWN || msg.vkcode == VK_RIGHT)
			{
				// 记录上次选中的控件，重新绘制新选中的控件和上次选中的控件
				int last = cur;
				win->controls[cur].state = 0;
				cur = next_control(win, cur, 1);
				win->controls[cur].state = 1;
				control_show(&win->controls[last]);
				control_show(&win->controls[cur]);

				if (g_redraw_on_focus && win->draw_table != NULL)
				{
					g_focus_redraw = true;
					clearScreen();
					window_show(win);
					show_time_now();
					g_focus_redraw = false;
				}
			}
			else if (msg.vkcode == VK_UP || msg.vkcode == VK_LEFT)
			{
				int last = cur;
				win->controls[cur].state = 0;
				cur = next_control(win, cur, -1);
				win->controls[cur].state = 1;
				control_show(&win->controls[last]);
				control_show(&win->controls[cur]);

				if (g_redraw_on_focus && win->draw_table != NULL)
				{
					g_focus_redraw = true;
					clearScreen();
					window_show(win);
					show_time_now();
					g_focus_redraw = false;
				}
			}
		}

		Sleep(20);
	}
}

// 显示当前时间
void show_time_now()
{
	static IMAGE timeBg;
	static bool bgSaved = false;
	static int timeX = 0;
	static int timeY = 10;
	static int timeW = 0;
	static int timeH = 0;

	settextstyle(40, 0, _T("Microsoft YaHei"));
	settextcolor(BLACK);
	setbkmode(TRANSPARENT);

	char timeText[64] = { 0 };
	{
		std::lock_guard<std::mutex> lock(time_mtx);
		strcpy_s(timeText, sizeof(timeText), dateStr);
	}

	if (!bgSaved)
	{
		// 用固定格式的示例字符串计算区域，保证位置和大小固定
		const char* sample = "0000-00-00 00:00:00";
		int textWid = textwidth(sample);
		timeX = WIN_WIDTH - textWid - 15;
		timeW = textWid + 12;
		timeH = textheight(sample) + 8;
		// 第一次先把时间区域的原始背景保存下来
		getimage(&timeBg, timeX, timeY, timeW, timeH);
		bgSaved = true;
	}
	else
	{
		// 先把上一秒的时间擦掉（贴回原背景），再画新时间
		putimage(timeX, timeY, &timeBg);
	}

	outtextxy(timeX, timeY, timeText);
}

// 加载背景图片
void init_bk_image(LPCTSTR path)
{
	loadimage(&g_background,path,WIN_WIDTH,WIN_HEIGHT,true);
	putimage(0,0,&g_background);
}

// 清屏
void clearScreen()
{
	putimage(0, 0, &g_background);
}