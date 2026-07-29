#pragma once

#include"copyable.hpp"

#include<vector>
#include<string>
#include<algorithm>

//网路库缓冲器定义
//
//  +-------------------+-----------------+---------------+
//  | prependable bytes | readable bytes  |writable bytes |
//  |                   |                 |               |
//  +-------------------+-----------------+---------------+
//  0                readerIndex       writerIndex       size
class Buffer:public copyable
{
    public:
        static const size_t kCheapPrepend = 8;
        static const size_t kInitSize = 1024;
        explicit Buffer(size_t initalSize = kInitSize)
                        :buffer_(kCheapPrepend+initalSize)
                        ,readerIndex_(kCheapPrepend)
                        ,writerIndex_(kCheapPrepend)
                        {}
        size_t readableBytes() const
        {
            return writerIndex_ - readerIndex_;
        }
        size_t writableBytes() const
        {
            return buffer_.size() - writerIndex_;
        }
        size_t prependableBytes() const
        {
            return readerIndex_;
        }
        //返回缓冲区的可读数据的起始地址
        const char* peek() const
        {
            return begin() + readerIndex_;
        }
        void retrieve(size_t len)
        {   
            //只读取了缓冲区的可读缓冲区的一部分
            if(len<readableBytes())
            {
                readerIndex_ += len;
            }
            else
            {
                retrieveAll();
            }
        }
        void retrieveAll()
        {
            readerIndex_ = writerIndex_ = kCheapPrepend;
        }
        //把onmessage 上报数据buffer转化string
        std::string retrieveAllAsString()
        {
            return retrieveAsString(readableBytes());//可读取长度
        }
        std::string retrieveAsString(size_t len)
        {   
            //读取缓冲区中的可读数据
            std::string result(peek(), len);
            //对缓冲区进行复位
            retrieve(len);
            return result;
        }
        void ensureWriteanleBytes(size_t len)
        {
            if(writableBytes()<len)
            {
                makeSpace(len);
            }
        }
        char* beginWrite()
        {
            return begin() + writerIndex_;
        }
        const char* beginWrite() const
        {
            return begin() + writerIndex_;
        }
        //把[data,data+len]数据读取到缓冲区中
        void append(const char* data,size_t len)
        {
            ensureWriteanleBytes(len);
            std::copy(data, data + len, beginWrite());
            writerIndex_ += len;
        }
        //从fd中读数据
        ssize_t readFd(int fd, int *saveErrno);
        //通过fd发送数据
        ssize_t writeFd(int fd, int *saveErrno);

    private:
        char* begin()
        {
            return buffer_.data();  //buffer_.data()
        }
        const char* begin() const
        {
            return buffer_.data();
        }
        void makeSpace(size_t len)
        {
            if(writableBytes()+prependableBytes()<len+kCheapPrepend)
            {
                buffer_.resize(writerIndex_ + len);
            }
            else
            {
                size_t readable = readableBytes();
                std::copy(begin() + readerIndex_,
                          begin() + writerIndex_,
                          begin() + kCheapPrepend);
                readerIndex_ = kCheapPrepend;
                writerIndex_ = readerIndex_ + readable;

            }
        }   
        std::vector<char> buffer_;
        size_t readerIndex_;
        size_t writerIndex_;
};