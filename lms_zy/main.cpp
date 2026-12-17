#include <graphics.h>
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "control.h"
#include "date.h"
#include <thread>
#include <direct.h>
#include "loginwin.h"
#include "start_win.h"
#include "user.h"
#include "list.h"
#include "file.h"
#include "admin_win.h"
#include "system_manage_win.h"
#include "create_user_win.h"
#include "password_reset_win.h"
#include "search_user_win.h"
#include "customer_service.h"
#include "dispatcher.h"
#include "warehouse_worker.h"
#include "order.h"
#include "audit_order_win.h"
#include "create_order_win.h"
#include "order_query_win.h"
#include "order_manage_win.h"
#include "order_modify_win.h"
#include "inventory.h"
#include "inventory_in_win.h"
#include "dispatch_order.h"
#include "order_dispatch_scheduling_win.h"
#include "dispatch_order_query_win.h"
#include "inventory_query_win.h"
#include "add_fleet_win.h"
#include "fleet_query_win.h"
#include "order_outbound.h"
#include "fleet.h"
#include "order_shipment_tracking_win.h"
#include "statistical_analysis_win.h"
#include "order_summary_win.h"
#include "inventory_summary_win.h"
#include "dispatch_summary.h"


LNode* user_list = NULL;
FILE* user_file = NULL;

USER_T* current = NULL;

LNode* order_list = NULL;
FILE* order_file = NULL;

LNode* inventory_list = NULL;
FILE* inventory_file = NULL;

LNode* dispatch_list = NULL;
FILE* dispatch_file = NULL;

LNode* fleet_list = NULL;
FILE* fleet_file = NULL;

typedef int (*window_handler)(void);


int main()
{
	std::thread time_thread(get_time_thread);
	time_thread.detach(); // 脱离主线程

	// 程序使用相对路径，先确保数据目录和导出目录存在
	_mkdir("data");
	_mkdir("exports");

	// 启动程序，初始化一个管理员的数据
	user_data_init();
	order_data_init();
	inventory_data_init();
	dispatch_data_init();
	fleet_data_init();

	printList(user_list,print_user);

	initgraph(WIN_WIDTH, WIN_HEIGHT);
	init_bk_image(_T("images/bk.png"));

	// 函数指针数组		   //   0          1        2            3                 4            5                 6
	window_handler wins[] = { startWin,loginWin,adminwin,system_manage_win ,createUer_win ,password_reset_win ,search_user_win ,
								customer_service_win ,dispatcher_win ,warehouse_worker_win ,audit_order_win ,create_order_win
									//       7                    8                 9               10					11
								,	order_query_win	, order_manage_win,order_modify_win,inventory_in_win,order_dispatch_scheduling_win,dispatch_order_query_win,inventory_query_win ,add_fleet_win,fleet_query_win,order_outbound_win,order_shipment_tracking_win,statistical_analysis_win,order_summary_win,inventory_summary_win,dispatch_summary_win};
									//        12           13                14                      15                 16                         17                   18             19            20             21                 22                     23                 24                 25                 26
							

	int cur_win = 0;
	while (true)
	{
		cur_win = wins[cur_win]();
	}

	// 释放空间 关闭文件
	destroyList(user_list);
	destroyList(order_list);
	destroyList(inventory_list);
	destroyList(dispatch_list);

	fclose(user_file);
	fclose(order_file);
	fclose(inventory_file);
	fclose(dispatch_file);
	closegraph();
	return 0;
}
