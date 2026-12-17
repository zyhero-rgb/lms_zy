#ifndef _POPUPWIN_H
#define _POPUPWIN_H

// 登录提示弹窗
void login_popup_win(bool status);

// 创建角色和订单提示弹窗
void create_popup_win(bool status);

// 重置密码弹窗提示
void reset_popup_win(bool status);

// 查询结果弹窗提示
void queryorder_popup_win(bool status);

// 修改订单弹窗提示
void modify_popup_win(bool status);

// 修改订单保存弹窗提示
void save_popup_win(bool status);

// 调度单生成弹窗提示
void dispatch_popup_win(bool status);

// 审核订单弹窗提示
void audit_popup_win(bool status);

// 创建角色和订单提示弹窗
void create_order_popup_win(bool status, const char* order_id = "");

// 订单入库是否成功订单
void inventory_in_popup_win(bool status);

// 车辆司机查询弹窗提示
void fleet_query_popup_win(bool status, const char* message = "");

// 添加司机车辆信息弹窗提示
void add_fleet_popup_win(bool status, const char* error = "");

// 订单出库弹窗提示
void outbound_popup_win(bool status);

// 运输状态更新弹窗提示
void transport_popup_win(bool status);

// 统计文件导出弹窗提示
void export_order_popup_win(bool status);

// 导出库存统计报表提示
void export_inventory_popup_win(bool status);

// 导出运输统计报表提示
void export_dispatch_popup_win(bool status);

// 库存查询结果弹窗提示
void inventory_query_popup_win(bool status);

// 调度单查询结果弹窗提示
void dispatch_query_popup_win(bool status);
#endif
																									