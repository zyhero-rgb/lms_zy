#include "dispatch_order.h"
#include <stdlib.h>
#include <string.h>
#include "date.h"
#include "fleet.h"

#define FLEET_COUNT 5
#define ORDERS_PER_VEHICLE 50

// 加载调度单数据
void dispatch_data_init()
{
	dispatch_list = init_List();
	dispatch_file = file_open(dispatch_file_name);
	if (dispatch_file == NULL)
	{
		printf("fail ot open dispatch_file\n");
		return;
	}
	file_read_list(dispatch_file, dispatch_list, sizeof(DISPATCH_T));
	printf("dispatch date init successfully\n");
}


// 调度单号查重
static bool dispatch_id_exists(const char* dpt_id)
{
	LNode* temp = dispatch_list->next;
	while (temp != NULL)
	{
		DISPATCH_T* dpt = (DISPATCH_T*)temp->data;
		if (dpt != NULL && strcmp(dpt->dispatch_id, dpt_id) == 0)
		{
			return true;
		}
		temp = temp->next;
	}
	return false;
}

// 寻找可用司机车辆
static FLEET_T* find_fleet_by_type(const ORDER_T* order)
{
	if (fleet_list == NULL || order == NULL)
	{
		return NULL;
	}

	LNode* temp = fleet_list->next;
	while (temp != NULL)
	{
		FLEET_T* fleet = (FLEET_T*)temp->data;
		if (fleet != NULL && fleet->goods_type == order->goods_type && fleet->vehicle_status == 0)
		{
			return fleet;
		}
		temp = temp->next;
	}
	return NULL;
}

// 生成调度单
bool generate_dispatch_order(ORDER_T* order)
{
	if (order == NULL)
	{
		printf("order is null\n");
		return false;
	}

	DISPATCH_T* dpt = (DISPATCH_T*)malloc(sizeof(DISPATCH_T));

	if (dpt == NULL)
	{
		printf("malloc failed \n");
		return false;
	}

	if (order->order_status != ORDER_PENDING_OUTBOUND)
	{
		free(dpt);
		return false;
	}
	// 生成调度单号
	char buffer_dpt[20];
	char buffer_prefix[20];
	DATE_T date = get_time();
	sprintf_s(buffer_prefix, sizeof(buffer_prefix), "DP%04d%02d%02d%02d%02d%02d",date.year, date.month, date.day,date.hour, date.mins, date.scds);
	bool generated = false;
	for (int seq = 1; seq <= 99; seq++)
	{
		sprintf_s(buffer_dpt, sizeof(buffer_dpt), "%s%02d", buffer_prefix, seq);

		if (!dispatch_id_exists(buffer_dpt))
		{
			generated = true;
			break;
		}
	}
	if (!generated)
	{
		printf("调度单号生成失败\n");
		free(dpt);
		return false;
	}
	strcpy_s(dpt->dispatch_id,sizeof(dpt->dispatch_id),buffer_dpt);  // 调度单号
	strcpy_s(dpt->order_id, sizeof(dpt->order_id), order->oder_ID); // 复制订单号

	FLEET_T* fleet = find_fleet_by_type(order);
	if (fleet == NULL)
	{
		printf("fleet is null \n");
		free(dpt);
		return false;
	}
	strcpy_s(dpt->driver, sizeof(dpt->driver), fleet->driver_name); // 司机
	strcpy_s(dpt->vehicle, sizeof(dpt->vehicle), fleet->plate);		// 车辆

	fleet->vehicle_status = 1; // 标记为不可用

	// 重写订单文件
	if (fleet_file != NULL)
	{
		fclose(fleet_file);
		fleet_file = NULL;
	}
	fopen_s(&fleet_file, fleet_file_name, "wb+");
	if (fleet_file != NULL)
	{
		file_write_list(fleet_file, fleet_list, sizeof(FLEET_T));
		fflush(fleet_file);
		fclose(fleet_file);
	}
	fopen_s(&fleet_file, fleet_file_name, "rb+");

	char buffer_depart_time[20];
	sprintf_s(buffer_depart_time, sizeof(buffer_depart_time),"%04d-%02d-%02d %02d:%02d",date.year, date.month, date.day,date.hour, date.mins);
	strcpy_s(dpt->depart_time,sizeof(dpt->depart_time),buffer_depart_time);				// 预计出发时间
	strcpy_s(dpt->arrive_time, sizeof(dpt->arrive_time), order->desired_delivery_time);	// 预计送达时间

	// 路线
	char buffer_route[210];
	sprintf_s(buffer_route, sizeof(buffer_route), "%s - %s", order->origin_address, order->shipping_address);
	strcpy_s(dpt->route, sizeof(dpt->route), buffer_route); 

	// 插入到链表
	insertNode_Tail(dispatch_list,dpt);
	// 添加到文件
	file_add(dispatch_file, sizeof(DISPATCH_T), dpt);
	fflush(dispatch_file);
	order->order_status = ORDER_PENDING_TRANSPORT;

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
	}
	fopen_s(&order_file, order_file_name, "rb+");
	return true;
}