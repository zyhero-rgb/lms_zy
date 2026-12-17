#ifndef _DATE_H
#define _DATE_H

#include <mutex>

typedef struct date_t
{
	// 年月日-时分秒
	int year;
	int month;
	int day;
	int hour;
	int mins;
	int scds;
}DATE_T;

extern char dateStr[64];

extern std::mutex time_mtx;

// 获取时间
DATE_T get_time();

// 获取时间字符串
void get_time_thread();

// 将日期转为 YYYYMMDD 整数
int make_date_int(int year, int month, int day);

// 从订单号中取创建日期
int get_order_date(const char* order_id);

// 计算统计周期的起止日期
void get_period_range(int period, int* start, int* end, char* start_text, char* end_text);

#endif