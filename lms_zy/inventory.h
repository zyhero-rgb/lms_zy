#ifndef _INVENTORY_H
#define _INVENTORY_H

#include "list.h"
#include "file.h"
#include "order.h"

#define MAX_ORDERS_PER_LOCATION 100 // 每个货位的最大存储订单数

// 库存结构体，一个货位对应一类货物，数量累加
typedef struct inventory_t
{
    char location[20];                              // 货位号
    int  goods_type;                                // 货物类型
    int  goods_count;                               // 当前库存总商品数量

    char order_ids[MAX_ORDERS_PER_LOCATION][20];    // 关联订单号
    char order_times[MAX_ORDERS_PER_LOCATION][20];  // 每单入库时间
    int  order_count;                               // 关联订单数

    char first_inbound_time[20];                    // 首次入库时间
    char last_inbound_time[20];                     // 最近入库时间
}INVENTORY_T;

// 用于库存查询
typedef struct query_inventory_t
{
    char order_id[20];          // 订单号
    char goods_name[100];       // 货物名称
    char goods_location[20];    // 货位

    int goods_type;             // 货物类型
    int goods_count;            // 数量

    char inbound_time[20];      // 入库时间
} QUERY_INVENTORY_T;

extern LNode* inventory_list;
extern FILE* inventory_file;

void inventory_data_init();

// 按订单号/货物类型查找库存
INVENTORY_T* find_inventory_by_order_id(const char* order_id);
INVENTORY_T* find_inventory_by_type(int goods_type);

// 添加一个库存：按货物类型合并到对应货位
bool add_inventory(ORDER_T* order);

#endif
