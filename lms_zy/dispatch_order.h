#ifndef _DISPATCH_ORDER_H
#define _DISPATCH_ORDER_H


#include "inventory.h"


/*
	生成调度单，包含调度单号、订单号、车辆信息、司机信息、线路信息、预计出发时间、预计到达时间； 
	支持调度单查询与修改（未执行的调度单可修改）。
*/

typedef struct dispatch_t
{
    char dispatch_id[20];   // 调度单号
    char order_id[20];      // 订单号
    char vehicle[20];       // 车辆
    char driver[20];        // 司机
    char route[256];        // 线路
    char depart_time[20];   // 预计出发
    char arrive_time[20];   // 预计到达
} DISPATCH_T;

extern LNode* dispatch_list;
extern FILE* dispatch_file;

// 加载调度单数据
void dispatch_data_init();

// 生成调度单
bool generate_dispatch_order(const INVENTORY_T* inven);
                                                
#endif // ！_DISPATCH_ORDER_H
