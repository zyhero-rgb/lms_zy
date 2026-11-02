#include "control.h"
#include "dispatch_order_query_win.h"
#include "dispatch_order.h"
#include <string.h>

static DISPATCH_T* dispatchs[200];
static int dpt_count;
static const int page_count = 4;
static int all_pages;

static int dispatch_order_query(const char* dispatch_id, int max_count)
{
	dpt_count = 0;
	LNode* temp = dispatch_list->next;
	// 不输入调度单号进行查找，显示所有调度单
	if (strlen(dispatch_id) == 0)
	{
		while (temp != NULL)
		{
			DISPATCH_T* dpt = (DISPATCH_T*)temp->data;
			if (dpt != NULL && dpt_count < max_count)
			{
				dispatchs[dpt_count] = dpt;
				dpt_count++;
			}
		}
	}
	// 输入调度单号，精确查找调度单(唯一的调度单)
	else
	{
		while (temp != NULL)
		{
			DISPATCH_T* dpt = (DISPATCH_T*)temp->data;
			if (dpt != NULL && dpt_count < max_count && strcmp(dpt->dispatch_id,dispatch_id))
			{
				dispatchs[dpt_count] = dpt;
				dpt_count++;
			}
		}
	}
	return dpt_count;
}






// 调度单查询界面
int dispatch_order_query_win()
{
	
}