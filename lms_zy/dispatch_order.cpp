#include "dispatch_order.h"
#include <stdlib.h>
#include <string.h>
#include "date.h"


#define FLEET_COUNT 5
#define ORDERS_PER_VEHICLE 50

static const char* fleet[][2] = {
	{ "沪A12345", "张三" },
	{ "沪B67890", "李四" },
	{ "沪C24680", "王五" },
	{ "沪D13579", "赵六" },
	{ "沪E24680", "孙七" }
};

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
	printf("dispatch date init\n");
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


// 生成调度单
bool generate_dispatch_order(const INVENTORY_T* inven)
{
	DISPATCH_T* dpt = (DISPATCH_T*)malloc(sizeof(DISPATCH_T));
	if (dpt == NULL)
	{
		printf("malloc failed \n");
		return false;
	}
	if (inven == NULL)
	{
		printf("inventory is null\n");
		free(dpt);
		return false;
	}

	LNode* temp = order_list->next;
	ORDER_T* order = NULL;
	while (temp != NULL)
	{
		order = (ORDER_T*)temp->data;
		if (order != NULL && strcmp(order->oder_ID, inven->order_id) == 0)
		{
			break;
		}
		temp = temp->next;
	}
	if (order == NULL)
	{
		free(dpt);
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
	strcpy_s(dpt->order_id, sizeof(dpt->order_id), inven->order_id); // 复制订单号

	if (getList_len(dispatch_list) / ORDERS_PER_VEHICLE > FLEET_COUNT - 1)
	{
		printf("all vehicles are full\n");
		free(dpt);
		return false;
	}
	const char** choice = fleet[getList_len(dispatch_list) / ORDERS_PER_VEHICLE];
	strcpy_s(dpt->vehicle, sizeof(dpt->vehicle), choice[0]); // 车辆
	strcpy_s(dpt->driver, sizeof(dpt->driver), choice[1]);   // 司机

	char buffer_depart_time[20];
	sprintf_s(buffer_depart_time, sizeof(buffer_depart_time),"%04d-%02d-%02d %02d:%02d",date.year, date.month, date.day,date.hour, date.mins);
	strcpy_s(dpt->depart_time,sizeof(dpt->depart_time),buffer_depart_time); // 预计出发时间

	
	strcpy_s(dpt->arrive_time, sizeof(dpt->arrive_time), order->desired_delivery_time);// 预计送达时间
	// 路线
	char buffer_route[210];
	sprintf_s(buffer_route, sizeof(buffer_route), "%s - %s", order->origin_address, order->shipping_address);
	strcpy_s(dpt->route, sizeof(dpt->route), buffer_route); 

	insertNode_Tail(dispatch_list,dpt);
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