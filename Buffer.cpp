#include"Buffer.hpp"

#include<errno.h>
#include<sys/uio.h>
#include<unistd.h>

//从fd中读取数据，poller工作在LT模式
ssize_t Buffer::readFd(int fd, int *saveErrno)
{
    char extrabuf[65536]{};//栈上内存空间
    struct iovec vec[2];
    const size_t writeable = writableBytes();//剩余的可写空间
    vec[0].iov_base = begin() + writerIndex_;
    vec[0].iov_len = writeable;
    vec[1].iov_base = extrabuf;
    vec[1].iov_len = sizeof extrabuf;
    const int iovcnt = (writeable < sizeof extrabuf) ? 2 : 1;
    const ssize_t n = ::readv(fd, vec, iovcnt);
    if(n<0)
    {
        *saveErrno = errno;
    }
    else if(n<=writeable)//buffer可写空间足够
    {
        writerIndex_ += n;

    }
    else //extrabuf中写入数据的情况
    {
        writerIndex_ = buffer_.size();
        //减去buffer中写入的
        append(extrabuf, n - writeable);
    }
    return n;
}
ssize_t Buffer::writeFd(int fd, int *saveErrno)
{
    ssize_t n = ::write(fd, peek(), readableBytes());
    if(n<0)
    {
        *saveErrno = errno;
    }
    return n;
}