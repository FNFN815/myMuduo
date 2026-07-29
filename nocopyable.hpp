#pragma once

   //继承的派生类无法使用其拷贝构造，赋值重载
    //可以正常构造，析构
    class nocopyable
    {
    public:
        nocopyable(const nocopyable &) = delete;
        void operator=(const nocopyable &) = delete;

    protected:
        nocopyable() = default;
        ~nocopyable() = default;
    };
