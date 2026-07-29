#!/bin/bash

set -e

if [ ! -d `pwd`/build ]; then
    mkdir `pwd`/build
fi
rm -rf `pwd`/build/*
cd `pwd`/build &&
    cmake .. &&
    make
#回到项目根目录
cd ..
#把头文件拷贝到/usr/include/myMuduo  so库拷贝到/usr/lib

if [ ! -d /usr/include/myMuduo ]; then
    mkdir /usr/include/myMuduo
fi

for header in `ls *.hpp`
do 
    cp $header /usr/include/myMuduo
done
cp `pwd`/lib/libmyMuduo.so /usr/lib
sudo ldconfig

echo "完成！"