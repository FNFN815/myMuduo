#include"Logger.hpp"
#include"Timestamp.hpp"
#include<iostream>
// 获取唯一实例
Logger &Logger::instance()
{
    static Logger logger;
    return logger;
}
// 设置日志等级接口
void Logger::setLogLevel(int level){
    logLevel_ = level;
}
// 日志的输入接口
void Logger::log(std::string message){
    //日志等级
    switch (logLevel_)
    {
    case INFO:
    {
        std::cout << "[INFO] ";
    }
    break;
    case ERROR:
    {
        std::cout << "[ERRO] ";
    }
    break;
    case FATAL:
    {
        std::cout << "[FATAL] ";
    }
    break;
    case DEBUG:
    {
        std::cout << "[DEBUG] ";
    }
    break;

    default:
        break;
    }
    //时间信息,消息信息
    std::cout << TimeStamp::now().toString() << ":" << message;
    std::cout << std::endl;
}
//构造函数
Logger::Logger() {}