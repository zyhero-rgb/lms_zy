#include<stdio.h>
#include "user.h"
#include "file.h"
#include <string.h>
#include <stdlib.h>
#include "popup_win.h"


static const char* roles[4] = { "管理员","仓储员","调度员","客服" };

// 登录验证
bool login_check(const char* name, const char* pwd)
{
	if (user_list == NULL || name == NULL || pwd == NULL)
	{
		printf("name or pwd is empty\n");
		return false;
	}
	// user_list的头节点为空，直接取第二个节点
	LNode* temp = user_list->next;
	char* _name = NULL;
	char* _pwd = NULL;

	while (temp != NULL)
	{
		// 取链表节点的数据域
		USER_T* user = (USER_T*)temp->data;
		if (user == NULL)
		{
			return false;
		}
		_name = user->name;
		_pwd = user->pwd;
		if (strcmp(_name,name) == 0 && strcmp(_pwd,pwd) == 0)
		{
			current = user; // 登录成功获取当前登录的角色
			return true;
		}
		temp = temp->next;
	}
	return false;
}

void user_data_init()
{
	// 初始化链表，打开文件
	user_list = init_List();
	user_file = file_open(file_name_name);
	if (user_file == NULL)
	{
		perror("file or user_list is NULL\n");
		return;
	}
	// 判断当前文件大小：0，没有初始数据，写入；不为0，直接加载数据到链表
	if (file_getSize(user_file) == 0)
	{
		// 1: 管理员
		USER_T* user_admin = (USER_T*)malloc(sizeof(USER_T));
		if (user_admin == NULL)
		{
			printf("malloc failed\n");
			return;
		}
		memset(user_admin,0,sizeof(USER_T));
		sprintf_s(user_admin->ID,"%d",1001 + getList_len(user_list));
		strcpy_s(user_admin->name,sizeof(user_admin->name),"admin");
		strcpy_s(user_admin->pwd, sizeof(user_admin->pwd), "88888888");
		user_admin->state = 1; 
		user_admin->role = 1;
		file_add(user_file, sizeof(USER_T), user_admin);
	}
	// 读入到链表
	file_read_list(user_file, user_list, sizeof(USER_T));
	printf("user data init successfully\n");
}

void print_user(void* user)
{
	USER_T* user_ = (USER_T*)user;
	if (user_ == NULL)
	{
		return;
	}
	printf("ID:%s,name:%s,pwd:%s,role:%s\n",user_->ID,user_->name,user_->pwd,roles[user_->role - 1]);
}

// 创建角色
bool create_user(const char* name, const char* pwd,const int role)
{
	if (name == NULL || pwd == NULL)
	{
		perror("name or pwd is unavliable\n");
		return false;
	}
	USER_T* newUser = (USER_T*)malloc(sizeof(USER_T));
	if (newUser == NULL)
	{
		perror("malloc failed\n");
		exit(1);
	}
	sprintf_s(newUser->ID, sizeof(newUser->ID), "%d", 1001 + getList_len(user_list));
	strcpy_s(newUser->name, sizeof(newUser->name), name);
	strcpy_s(newUser->pwd, sizeof(newUser->pwd), pwd);
	newUser->state = 1;
	newUser->role = role;
	// 将创建的新角色加入到链表，写入文件里
	insertNode_Tail(user_list,newUser);
	file_add(user_file,sizeof(USER_T),newUser);
	printf("create a new user\n");
	return true;
}

// 重置密码
bool resert_pwd(const char* name)
{
	if (name == NULL || strlen(name) == 0)
	{
		printf("name is null\n");
		return false;
	}
	// 查询输入的用户名是否存在
	LNode* temp = user_list->next;
	char* _name = NULL;
	while (temp != NULL)
	{
		// 取链表节点的数据域
		USER_T* user = (USER_T*)temp->data;
		if (user == NULL)
		{
			temp = temp->next;
			continue;
		}
		_name = user->name;
		
		if (strcmp(_name, name) == 0)
		{
			// 重置密码：88888888
			printf("%s exists\n", name);
			strcpy_s(user->pwd, sizeof(user->pwd), "88888888");
			// 清空文件，重新讲数据写入
			if (user_file != NULL)
			{
				// 先关闭文件
				fclose(user_file);
				user_file = NULL;
			}
			// 重新打开文件，会清空文件
			fopen_s(&user_file, file_name_name, "wb+");
			if (user_file != NULL)
			{
				// 重新写入内容
				file_write_list(user_file, user_list, sizeof(USER_T));
				fflush(user_file);
				fclose(user_file);
			}			
			fopen_s(&user_file, file_name_name, "rb+");
			return true;
		}
		temp = temp->next;
	}
	// 未找到用户名
	printf("%s do not exists\n",name);
	return false;
}

// 重置管理员密码
bool reset_admin_pwd()
{
	if (user_list == NULL)
	{
		return false;
	}

	LNode* temp = user_list->next;
	char* _name = NULL;
	while (temp != NULL)
	{
		// 取链表节点的数据域
		USER_T* user = (USER_T*)temp->data;
		if (user == NULL)
		{
			temp = temp->next;
			continue;
		}
		_name = user->name;
		if (strcmp(_name, "admin") == 0)
		{
			strcpy_s(user->pwd, sizeof(user->pwd), "88888888");
			// 清空文件，重新讲数据写入
			if (user_file != NULL)
			{
				// 先关闭文件
				fclose(user_file);
			}
			// 重新打开文件，会清空文件
			fopen_s(&user_file, file_name_name, "wb+");
			if (user_file != NULL)
			{
				// 重新写入内容
				file_write_list(user_file, user_list, sizeof(USER_T));
				fflush(user_file);
				fclose(user_file);
			}
			fopen_s(&user_file, file_name_name, "rb+");
			return true;
		}
		temp = temp->next;
	}

	return false;
}