#include "fleet_query_win.h"
#include "control.h"
#include "fleet.h"

static FLEET_T* fleets[601];
static int fleets_count = 0;
static int all_pages = 0;
static const int per_page = 5;

static void load_all_fleet()
{
	fleets_count = 0;
	all_pages = 0;
	if (fleet_list == NULL)
	{
		return;
	}
	LNode* temp = fleet_list->next;
	while (temp != NULL)
	{
		FLEET_T* fleet = (FLEET_T*)temp->data;
		if (fleet != NULL)
		{
			fleets[fleets_count++] = fleet;
		}
		temp = temp->next;
	}
}

//static bool fleets_query(const int g_type)
//{
//	
//}
//
//// 车辆信息查看与查询窗口
//int fleet_query_win()
//{
//	
//}