#pragma once
//继承的派生类使用默认的构造，析构
class copyable
{
protected:
    copyable() = default;
    ~copyable() = default;
};