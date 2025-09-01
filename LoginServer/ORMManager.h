#pragma once
#include<memory>
#include<mysql/mysql.h>
#include<mutex>
#include<chrono>
class ORMManager
{
public:
    ~ORMManager();
    static std::shared_ptr<ORMManager> Create();  //全局实例
    static ORMManager *GetInstance();

    void UserRegister(const char* name, const char* acount, const char* password, const char* usercode,const char* sig_server);
    MYSQL_ROW UserLogin(const char* usercode);
    void UserDestroy(const char* usercode);

	void insertClient(const char* name, const char* acount, const char* password, const char* usercode, int online, long recently_login, const char* sig_server);
protected:
 	void deleteClientByUsercode(const char* usercode);
	MYSQL_ROW selectClientByUsercode(const char* usercode);
private:
    ORMManager();
    MYSQL mysql;
    static std::unique_ptr<ORMManager> instance_;
};