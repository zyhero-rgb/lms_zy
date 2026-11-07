#include "fleet.h"
#include "list.h"
#include "file.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// 加载数据
void fleet_data_init()
{
	fleet_list = init_List();
	fleet_file = file_open(fleet_file_name);
	if (fleet_file != NULL)
	{
		file_read_list(fleet_file, fleet_list, sizeof(FLEET_T));
	}
	printf("fleet data init\n");
}


// 添加司机和车辆
bool add_driver_vehicle(const char* d_name, const char* d_plate, const char* d_phone, const int d_type)
{
	FLEET_T* fleet = (FLEET_T*)malloc(sizeof(FLEET_T));
	if (fleet == NULL || fleet_list == NULL)
	{
		return false;
	}
	if (d_name == NULL || d_plate == NULL || d_phone == NULL || d_type < 0 || d_type > 5)
	{
		free(fleet);
		return false;
	}

	// 检查司机和车牌是否重复
	LNode* temp = fleet_list->next;
	while (temp != NULL)
	{
		FLEET_T* f = (FLEET_T*)temp->data;
		if (f == NULL)
		{
			temp = temp->next;
			continue;
		}
		if (strcmp(f->driver_name, d_name) == 0 || strcmp(f->plate, d_plate) == 0)
		{
			free(fleet);
			return false;
		}
		temp = temp->next;
	}
	memset(fleet, 0, sizeof(FLEET_T));
	strcpy_s(fleet->driver_name, sizeof(fleet->driver_name), d_name);
	strcpy_s(fleet->driver_phone, sizeof(fleet->driver_phone), d_phone);
	strcpy_s(fleet->plate, sizeof(fleet->plate), d_plate);
	fleet->goods_type = d_type;
	fleet->vehicle_status = 0;

	insertNode_Tail(fleet_list, fleet);
	file_add(fleet_file, sizeof(FLEET_T), fleet);
	fflush(fleet_file);
	return true;
}