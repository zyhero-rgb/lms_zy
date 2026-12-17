#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"
#include "list.h"
#include "file.h"
#include "date.h"

// 每种货物类型对应一个货位
static const char* type_locations[] = {
	"A01",	// 普通货物
	"B01",	// 易碎品
	"C01",	// 冷链货物
	"D01",	// 危险品
	"E01",	// 贵重物品
	"F01"	// 大件货物
};

// 按订单号查找库存记录
INVENTORY_T* find_inventory_by_order_id(const char* order_id)
{
	if (inventory_list == NULL || order_id == NULL)
	{
		return NULL;
	}

	LNode* temp = inventory_list->next;

	while (temp != NULL)
	{
		INVENTORY_T* item = (INVENTORY_T*)temp->data;

		if (item != NULL)
		{
			for (int i = 0; i < item->order_count; i++)
			{
				if (strcmp(item->order_ids[i], order_id) == 0)
				{
					return item;
				}
			}
		}

		temp = temp->next;
	}

	return NULL;
}

// 按货物类型查找货位记录
INVENTORY_T* find_inventory_by_type(int goods_type)
{
	if (inventory_list == NULL)
	{
		return NULL;
	}

	LNode* temp = inventory_list->next;

	while (temp != NULL)
	{
		INVENTORY_T* item = (INVENTORY_T*)temp->data;

		if (item != NULL && item->goods_type == goods_type)
		{
			return item;
		}

		temp = temp->next;
	}

	return NULL;
}

// 重写库存文件
static bool rewrite_inventory_file()
{
	if (inventory_file != NULL)
	{
		fclose(inventory_file);
		inventory_file = NULL;
	}

	fopen_s(&inventory_file, inventory_file_name, "wb+");

	if (inventory_file == NULL)
	{
		return false;
	}

	file_write_list(inventory_file, inventory_list, sizeof(INVENTORY_T));
	fflush(inventory_file);
	fclose(inventory_file);
	inventory_file = NULL;

	fopen_s(&inventory_file, inventory_file_name, "rb+");
	return inventory_file != NULL;
}

// 重写订单文件
static bool rewrite_order_file()
{
	if (order_file != NULL)
	{
		fclose(order_file);
		order_file = NULL;
	}

	fopen_s(&order_file, order_file_name, "wb+");

	if (order_file == NULL)
	{
		return false;
	}

	file_write_list(order_file, order_list, sizeof(ORDER_T));
	fflush(order_file);
	fclose(order_file);
	order_file = NULL;

	fopen_s(&order_file, order_file_name, "rb+");
	return order_file != NULL;
}

// 启动程序，从文件加载数据
void inventory_data_init()
{
	inventory_list = init_List();
	inventory_file = file_open(inventory_file_name);

	if (inventory_file == NULL)
	{
		printf("fail to open inventory file\n");
		return;
	}

	// 旧版本库存文件结构和现在不一致，直接清空
	long size = file_getSize(inventory_file);
	if (size % (long)sizeof(INVENTORY_T) != 0)
	{
		fclose(inventory_file);
		fopen_s(&inventory_file, inventory_file_name, "wb+");
	}

	file_read_list(inventory_file, inventory_list, sizeof(INVENTORY_T));
	printf("inventory data init\n");
}

// 添加入库：按货物类型合并到对应货位
bool add_inventory(ORDER_T* order)
{
	// 判断订单状态，货物类型数量是否正确，以及防止重复入库
	if (order == NULL || order->order_status != ORDER_PENDING_INBOUND)
	{
		printf("order is null or status is not pending inbound\n");
		return false;
	}

	if (order->goods_type < 0 || order->goods_type > 5)
	{
		printf("goods type is invalid\n");
		return false;
	}

	if (order->goods_count <= 0)
	{
		printf("goods count is invalid\n");
		return false;
	}

	if (find_inventory_by_order_id(order->oder_ID) != NULL)
	{
		printf("order already in inventory\n");
		return false;
	}

	// 记录入库时间
	DATE_T date = get_time();
	char inbound_time[20] = { 0 };
	char date_buffer[20] = { 0 };
	sprintf_s(date_buffer, sizeof(date_buffer), "%04d%02d%02d", date.year, date.month, date.day);

	sprintf_s(inbound_time, sizeof(inbound_time), "%04d-%02d-%02d %02d:%02d:%02d",
		date.year, date.month, date.day,
		date.hour, date.mins, date.scds);
	// 查找是否创建了改货位结构体
	INVENTORY_T* item = find_inventory_by_type(order->goods_type);
	if (item == NULL)
	{
		item = (INVENTORY_T*)malloc(sizeof(INVENTORY_T));
		if (item == NULL)
		{
			return false;
		}
		memset(item, 0, sizeof(INVENTORY_T));

		// 记录货位编号和存储的货物类型，根据存储的货物类型一一对应
		strcpy_s(item->location, sizeof(item->location),type_locations[order->goods_type]);
		item->goods_type = order->goods_type;

		// 记录第一次入库订单的时间
		strcpy_s(item->first_inbound_time, sizeof(item->first_inbound_time),inbound_time);
		insertNode_Tail(inventory_list, item);
	}
	
	// 判断货位是否存满
	if (item->order_count >= MAX_ORDERS_PER_LOCATION)
	{
		printf("location is full\n");
		return false;
	}

	// 记录入库订单的ID和订单入库时间
	strcpy_s(item->order_ids[item->order_count],sizeof(item->order_ids[item->order_count]), order->oder_ID);
	strcpy_s(item->order_times[item->order_count],sizeof(item->order_times[item->order_count]), inbound_time);

	// 货位订单数和货物数量对应增加
	item->order_count++;
	item->goods_count += order->goods_count;
	strcpy_s(item->last_inbound_time, sizeof(item->last_inbound_time),inbound_time);
	strcpy_s(order->inbound_time, sizeof(order->inbound_time), inbound_time);

	if (!rewrite_inventory_file())
	{
		return false;
	}

	// 订单状态变为待出库
	order->order_status = ORDER_PENDING_OUTBOUND; 
	if (!rewrite_order_file())
	{
		return false;
	}
	return true;
}
