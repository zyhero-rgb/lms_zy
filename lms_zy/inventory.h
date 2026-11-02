#ifndef _INVENTORY_H
#define _INVENTORY_H

#include "list.h"
#include "file.h"
#include "order.h"

// 库存结构体
typedef struct inventory_t
{
    char order_id[20];        // 订单号

    char goods_name[100];     // 货物名称
    int  goods_type;          // 货物类型
    float goods_weight;       // 重量
    int  goods_count;         // 数量
    float goods_volume;       // 体积

    char inbound_time[20];    // 入库时间
    char location[20];        // 存储货位
}INVENTORY_T;

extern LNode* inventory_list;
extern FILE* inventory_file;

void inventory_data_init();

// 添加一个库存
bool add_inventory(ORDER_T*order);

#endif