#include <stdio.h>
#include <stdlib.h>
#include "inventory.h"
#include "list.h"
#include "file.h"
#include <string.h>
#include "date.h"


// 寻找未使用的存储货位
static bool is_location_used(const char* location)
{
	LNode* temp = inventory_list->next;

	while (temp != NULL)
	{
		INVENTORY_T* item = (INVENTORY_T*)temp->data;

		if (item != NULL && strcmp(item->location, location) == 0)
		{
			return true;
		}

		temp = temp->next;
	}

	return false;
}
// 
static bool get_free_location(char* out, int size)
{
	char candidate[8] = { 0 };

	for (char zone = 'A'; zone <= 'D'; zone++)
	{
		for (int i = 1; i <= 50; i++)
		{
			sprintf_s(candidate, sizeof(candidate), "%c%02d", zone, i);

			if (!is_location_used(candidate))
			{
				strcpy_s(out, size, candidate);
				return true;
			}
		}
	}

	return false;
}
// 启动程序，从文件加载数据
void inventory_data_init()
{
	inventory_list = init_List();
	inventory_file = file_open(inventory_file_name);
	if (inventory_file == NULL)
	{
		printf("fail ot open inventory file\n");
		return;
	}
	file_read_list(inventory_file, inventory_list, sizeof(INVENTORY_T));
	printf("inventory date init/n");
}

// 添加一个库存
bool add_inventory(ORDER_T* order)
{
	INVENTORY_T* inven = (INVENTORY_T*)malloc(sizeof(INVENTORY_T));
	if (inven == NULL)
	{
		printf("malloc failed\n");
		return false;
	}

	memset(inven, 0, sizeof(INVENTORY_T));
	if (order == NULL || order->order_status != ORDER_PENDING_INBOUND)
	{
		printf("order is null or order status is not pending inbound\n");
		free(inven);
		return false;
	}
	strcpy_s(inven->order_id, sizeof(inven->order_id), order->oder_ID);
	strcpy_s(inven->goods_name, sizeof(inven->goods_name), order->goods_name);

	inven->goods_count = order->goods_count;
	inven->goods_type = order->goods_type;
	inven->goods_volume = order->goods_volume;
	inven->goods_weight = order->goods_weight;
	// 入库时间
	char buffer_inbound[20] = { 0 };
	DATE_T date = get_time();
	sprintf_s(buffer_inbound, sizeof(buffer_inbound), "%04d-%02d-%02d %02d:%02d:%02d", date.year, date.month, date.day,
		date.hour, date.mins, date.scds);
	strcpy_s(inven->inbound_time,sizeof(inven->inbound_time),buffer_inbound);

	char location[8] = { 0 };
	if (!get_free_location(location, sizeof(location)))
	{
		free(inven);
		return false;
	}
	strcpy_s(inven->location, sizeof(inven->location), location);

	insertNode_Tail(inventory_list, inven);
	file_add(inventory_file, sizeof(INVENTORY_T), inven);
	fflush(inventory_file);
	order->order_status = ORDER_PENDING_OUTBOUND; // 待出库
	// 重写订单文件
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
	if (order_file == NULL)
	{
		return false;
	}
	return true;
}