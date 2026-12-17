#include <time.h>
#include "date.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <mutex>

char dateStr[64] = { 0 };
std::mutex time_mtx;

// 获取时间
DATE_T get_time() {

	DATE_T date = { 0 };
	time_t nowTime = time(NULL);
	struct tm localTime; 
	localtime_s(&localTime, &nowTime);   // 取地址传入

	date.year = localTime.tm_year + 1900;
	date.month = localTime.tm_mon + 1;
	date.day = localTime.tm_mday;
	date.hour = localTime.tm_hour;
	date.mins = localTime.tm_min;
	date.scds = localTime.tm_sec;
	return date;
}

// 获取时间字符串
void get_time_thread()
{
	while (true)
	{
		DATE_T time_now = get_time();
		char buffer[64] = { 0 };
		sprintf_s(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
			time_now.year, time_now.month, time_now.day,
			time_now.hour, time_now.mins, time_now.scds);
		{
			// 锁只保护这次字符串拷贝，不要把 Sleep 也锁在里面
			std::lock_guard<std::mutex> lock(time_mtx);
			strcpy_s(dateStr, sizeof(dateStr), buffer);
		}
		Sleep(200);
	}
}

// 将日期转为 YYYYMMDD 整数
int make_date_int(int year, int month, int day)
{
	return year * 10000 + month * 100 + day;
}

// 从订单号中取创建日期
int get_order_date(const char* order_id)
{
	if (order_id == NULL || strlen(order_id) < 10)
	{
		return 0;
	}

	char buf[9] = { 0 };
	for (int i = 0; i < 8; i++)
	{
		char c = order_id[2 + i];
		if (c < '0' || c > '9')
		{
			return 0;
		}
		buf[i] = c;
	}

	return atoi(buf);
}

// 计算统计周期的起止日期
void get_period_range(int period, int* start, int* end, char* start_text, char* end_text)
{
	DATE_T now = get_time();
	struct tm t = { 0 };
	t.tm_year = now.year - 1900;
	t.tm_mon = now.month - 1;
	t.tm_mday = now.day;
	mktime(&t);

	// 当日
	if (period == 0)
	{
		*start = make_date_int(now.year, now.month, now.day);
		*end = *start;
		sprintf_s(start_text, 20, "%04d-%02d-%02d", now.year, now.month, now.day);
		sprintf_s(end_text, 20, "%04d-%02d-%02d", now.year, now.month, now.day);
		return;
	}

	// 本周
	if (period == 1)
	{
		int offset = (t.tm_wday == 0) ? 6 : t.tm_wday - 1; // 判断是否是周天
		t.tm_mday -= offset;
		mktime(&t);

		*start = make_date_int(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
		sprintf_s(start_text, 20, "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);

		t.tm_mday += 6;
		mktime(&t);

		*end = make_date_int(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
		sprintf_s(end_text, 20, "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
		return;
	}

	// 本月
	if (period == 2)
	{
		// 本月第一天
		t.tm_mday = 1;
		mktime(&t);

		*start = make_date_int(t.tm_year + 1900, t.tm_mon + 1, 1);
		sprintf_s(start_text, 20, "%04d-%02d-%02d",
			t.tm_year + 1900, t.tm_mon + 1, 1);

		// 下个月第 0 天就是本月最后一天
		t.tm_mon += 1;
		t.tm_mday = 0;
		mktime(&t);

		*end = make_date_int(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
		sprintf_s(end_text, 20, "%04d-%02d-%02d",
			t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
		return;
	}
}