#ifndef _FLEET_H
#define _FLEET_H

#include "list.h"
#include <stdio.h>
typedef struct fleet_t
{
	char driver_name[10];		// 司机名称
	char plate[20];				// 车牌号
	char driver_phone[12];		// 司机电话
	int vehicle_status;			// 0：可用 1：有货，不可用
	int goods_type;				// 车辆类型，对应货物类型
}FLEET_T;

extern LNode* fleet_list;
extern FILE* fleet_file;

// 加载数据
void fleet_data_init();

// 添加司机和车辆
bool add_driver_vehicle(const char* d_name,const char*d_plate,const char* d_phone,const int d_type);

#endif
