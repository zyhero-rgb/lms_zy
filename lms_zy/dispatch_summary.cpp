#include "dispatch_summary.h"
#include "control.h"
#include "dispatch_order.h"
#include "order.h"
#include "date.h"
#include "user.h"
#include "popup_win.h"
#include <stdio.h>
#include <string.h>

// 统计周期：0 今日，1 本周，2 本月
static int summary_period = 0;

// 运输统计结果
static int dispatch_total = 0;      // 调度单总数
static int delivered_count = 0;     // 已送达数量
static int completed_count = 0;     // 已完成数量
static int transit_count = 0;       // 运输中数量

static char range_start[20] = { 0 };
static char range_end[20] = { 0 };
static char export_tip[256] = { 0 };

#define MAX_DRIVER_STATS 50

typedef struct driver_stat_t
{
    char name[20];
    int count;
} DRIVER_STAT_T;

static DRIVER_STAT_T driver_stats[MAX_DRIVER_STATS];
static int driver_count = 0;

// 从 YYYY-MM-DD HH:MM:SS 中取出日期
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

// 增加司机接单量
static void add_driver_stat(const char* name)
{
    if (name == NULL || name[0] == '\0')
    {
        return;
    }

    for (int i = 0; i < driver_count; i++)
    {
        if (strcmp(driver_stats[i].name, name) == 0)
        {
            driver_stats[i].count++;
            return;
        }
    }

    if (driver_count < MAX_DRIVER_STATS)
    {
        strcpy_s(driver_stats[driver_count].name,
            sizeof(driver_stats[driver_count].name), name);
        driver_stats[driver_count].count = 1;
        driver_count++;
    }
}

// 统计运输数据
static bool dispatch_summary()
{
    if (dispatch_list == NULL || order_list == NULL)
    {
        return false;
    }

    dispatch_total = 0;
    delivered_count = 0;
    completed_count = 0;
    transit_count = 0;
    driver_count = 0;
    memset(driver_stats, 0, sizeof(driver_stats));

    int start = 0;
    int end = 0;
    get_period_range(summary_period, &start, &end, range_start, range_end);

    LNode* node = dispatch_list->next;

    while (node != NULL)
    {
        DISPATCH_T* dispatch = (DISPATCH_T*)node->data;

        if (dispatch != NULL && dispatch->outbound_time[0] != '\0')
        {
            int date = get_time_date(dispatch->outbound_time);

            if (date >= start && date <= end)
            {
                dispatch_total++;

                ORDER_T* order = find_order_by_id(dispatch->order_id);

                if (order != NULL)
                {
                    if (order->order_status == ORDER_DELIVERED)
                    {
                        delivered_count++;
                    }

                    if (order->order_status == ORDER_COMPLETED)
                    {
                        completed_count++;
                    }

                    if (order->order_status == ORDER_IN_TRANSIT)
                    {
                        transit_count++;
                    }
                }

                add_driver_stat(dispatch->driver);
            }
        }

        node = node->next;
    }

    return true;
}

// 导出运输统计报表
static bool export_dispatch_summary()
{
    DATE_T now = get_time();
    char file_name[128] = { 0 };

    sprintf_s(file_name, sizeof(file_name),
        "exports/dispatch_summary_%04d%02d%02d_%02d%02d%02d.txt",
        now.year, now.month, now.day, now.hour, now.mins, now.scds);

    FILE* fp = NULL;
    fopen_s(&fp, file_name, "w");

    if (fp == NULL)
    {
        return false;
    }

    const char* period_name = "今日";

    if (summary_period == 1)
    {
        period_name = "本周";
    }
    else if (summary_period == 2)
    {
        period_name = "本月";
    }

    double completion_rate = 0.0;

    if (dispatch_total > 0)
    {
        completion_rate =
            (delivered_count + completed_count) * 100.0 / dispatch_total;
    }

    fprintf(fp, "========== 物流管理系统运输统计报表 ==========\n");
    fprintf(fp, "生成时间：%04d-%02d-%02d %02d:%02d:%02d\n",
        now.year, now.month, now.day, now.hour, now.mins, now.scds);
    fprintf(fp, "操作人员：%s\n", current != NULL ? current->name : "未知");
    fprintf(fp, "统计周期：%s\n", period_name);
    fprintf(fp, "统计范围：%s 至 %s\n", range_start, range_end);
    fprintf(fp, "统计口径：按调度单出库时间统计，运输状态按订单当前状态统计\n");

    fprintf(fp, "\n---------- 运输汇总 ----------\n");
    fprintf(fp, "调度单总数：%d\n", dispatch_total);
    fprintf(fp, "已送达：%d\n", delivered_count);
    fprintf(fp, "已完成：%d\n", completed_count);
    fprintf(fp, "运输中：%d\n", transit_count);
    fprintf(fp, "运输完成率：%.2f%%\n", completion_rate);

    fprintf(fp, "\n---------- 司机接单量 ----------\n");

    if (driver_count == 0)
    {
        fprintf(fp, "无\n");
    }
    else
    {
        for (int i = 0; i < driver_count; i++)
        {
            fprintf(fp, "%s：%d 单\n",driver_stats[i].name, driver_stats[i].count);
        }
    }
    fclose(fp);

    sprintf_s(export_tip, sizeof(export_tip), "已导出：%s", file_name);
    return true;
}

// 绘制运输统计界面
static void draw_dispatch_summary(const WINDOW_T* win)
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

            editable_win->controls[i].defaultColor =
                selected ? RGB(64, 158, 255) : RGB(240, 246, 253);
            editable_win->controls[i].textColor =
                selected ? RGB(255, 255, 255) : RGB(24, 34, 52);

            control_show(&editable_win->controls[i]);
        }
    }

    dispatch_summary();

    setbkmode(TRANSPARENT);
    settextcolor(RGB(255, 255, 255));
    settextstyle(32, 0, _T("Microsoft YaHei"), 0, 0, FW_BOLD, false, false, false);

    LPCTSTR title = _T("运输统计");
    outtextxy(win->x + (win->width - textwidth(title)) / 2, win->y + 12, title);

    DATE_T now = get_time();
    char line[512] = { 0 };

    settextstyle(17, 0, _T("Microsoft YaHei"));
    settextcolor(RGB(170, 190, 215));
    sprintf_s(line, sizeof(line),
        "当前用户：%s    当前时间：%04d-%02d-%02d %02d:%02d",
        current != NULL ? current->name : "未知",
        now.year, now.month, now.day, now.hour, now.mins);
    outtextxy(win->x + 40, win->y + 56, line);

    const char* period_name = "今日";

    if (summary_period == 1)
    {
        period_name = "本周";
    }
    else if (summary_period == 2)
    {
        period_name = "本月";
    }

    settextstyle(20, 0, _T("Microsoft YaHei"));
    settextcolor(RGB(210, 224, 242));
    sprintf_s(line, sizeof(line),
        "统计周期：%s    统计范围：%s 至 %s",
        period_name, range_start, range_end);
    outtextxy(win->x + 40, win->y + 138, line);

    const int x = win->x + 40;
    int y = win->y + 185;

    setfillcolor(RGB(245, 248, 252));
    solidrectangle(x - 10, y - 12, win->x + win->width - 30, y + 235);
    setlinecolor(RGB(150, 165, 185));
    rectangle(x - 10, y - 12, win->x + win->width - 30, y + 235);

    settextstyle(20, 0, _T("Microsoft YaHei"));
    settextcolor(RGB(30, 45, 65));

    sprintf_s(line, sizeof(line), "调度单总数：%d", dispatch_total);
    outtextxy(x, y, line);

    double completion_rate = 0.0;

    if (dispatch_total > 0)
    {
        completion_rate =
            (delivered_count + completed_count) * 100.0 / dispatch_total;
    }

    sprintf_s(line, sizeof(line), "运输完成率：%.2f%%", completion_rate);
    outtextxy(x + 330, y, line);

    y += 42;
    sprintf_s(line, sizeof(line), "已送达：%d", delivered_count);
    outtextxy(x, y, line);

    sprintf_s(line, sizeof(line), "已完成：%d", completed_count);
    outtextxy(x + 220, y, line);

    sprintf_s(line, sizeof(line), "运输中：%d", transit_count);
    outtextxy(x + 420, y, line);

    y += 46;
    outtextxy(x, y, _T("司机接单量："));

    y += 34;
    settextstyle(18, 0, _T("Microsoft YaHei"));

    if (driver_count == 0)
    {
        outtextxy(x, y, _T("暂无数据"));
    }
    else
    {
        for (int i = 0; i < driver_count && i < 8; i++)
        {
            sprintf_s(line, sizeof(line), "%s：%d 单",
                driver_stats[i].name, driver_stats[i].count);

            outtextxy(x + (i % 2) * 320, y + (i / 2) * 28, line);
        }
    }

    settextstyle(15, 0, _T("Microsoft YaHei"));
    settextcolor(RGB(90, 120, 150));

    if (export_tip[0] != '\0')
    {
        outtextxy(win->x + 40, win->y + 455, export_tip);
    }
}

// 运输统计界面
int dispatch_summary_win()
{
    g_redraw_on_focus = true;
    dispatch_summary();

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
        .draw_table = draw_dispatch_summary
    };

    CONTROL_T today_button = {
        .x = win_x + 50, .y = win_y + 90,
        .width = 120, .height = 42,
        .type = BUTTON, .state = 0,
        .defaultColor = btnColor_default, .focusColor = btnColor_focus,
        .textColor = btnTextColor, .fontSize = 20
    };
    strcpy_s(today_button.text, sizeof(today_button.text), "今日");

    CONTROL_T week_button = {
        .x = win_x + 200, .y = win_y + 90,
        .width = 120, .height = 42,
        .type = BUTTON, .state = 0,
        .defaultColor = btnColor_default, .focusColor = btnColor_focus,
        .textColor = btnTextColor, .fontSize = 20
    };
    strcpy_s(week_button.text, sizeof(week_button.text), "本周");

    CONTROL_T month_button = {
        .x = win_x + 350, .y = win_y + 90,
        .width = 120, .height = 42,
        .type = BUTTON, .state = 0,
        .defaultColor = btnColor_default, .focusColor = btnColor_focus,
        .textColor = btnTextColor, .fontSize = 20
    };
    strcpy_s(month_button.text, sizeof(month_button.text), "本月");

    CONTROL_T export_button = {
        .x = win_x + 170, .y = win_y + 485,
        .width = 140, .height = 42,
        .type = BUTTON, .state = 0,
        .defaultColor = btnColor_default, .focusColor = btnColor_focus,
        .textColor = btnTextColor, .fontSize = 20
    };
    strcpy_s(export_button.text, sizeof(export_button.text), "导出");

    CONTROL_T back_button = {
        .x = win_x + 390, .y = win_y + 485,
        .width = 140, .height = 42,
        .type = BUTTON, .state = 0,
        .defaultColor = btnColor_default, .focusColor = btnColor_focus,
        .textColor = btnTextColor, .fontSize = 20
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

            summary_win.controls[i].defaultColor =
                selected ? btnColor_focus : btnColor_default;
            summary_win.controls[i].textColor =
                selected ? RGB(255, 255, 255) : btnTextColor;
        }

        summary_win = window_run(&summary_win);

        if (summary_win.current == 0)
        {
            summary_period = 0;
            export_tip[0] = '\0';
            dispatch_summary();
        }
        else if (summary_win.current == 1)
        {
            summary_period = 1;
            export_tip[0] = '\0';
            dispatch_summary();
        }
        else if (summary_win.current == 2)
        {
            summary_period = 2;
            export_tip[0] = '\0';
            dispatch_summary();
        }
        else if (summary_win.current == 3)
        {
            bool ok = export_dispatch_summary();
            export_dispatch_popup_win(ok);
        }
        else if (summary_win.current == 4)
        {
            g_redraw_on_focus = false;
            return 23;
        }
    }

    return 0;
}
