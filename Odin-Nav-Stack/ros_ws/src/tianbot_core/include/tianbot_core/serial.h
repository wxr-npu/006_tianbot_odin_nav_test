// BSD 3-Clause License
//
// Copyright (c) 2019, TIANBOT
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#ifndef __SERIAL_H__
#define __SERIAL_H__

#include "stdint.h"
#include <pthread.h>
#include "boost/bind.hpp"
#include "boost/function.hpp"

using namespace boost;
// 串口接收回调：参数为接收缓冲区及有效长度。
typedef function<void(uint8_t *data, unsigned int data_len)> serial_recv_cb;

class Serial
{
public:
    // 打开并配置串口，同时注册接收回调并启动接收线程。
    bool open(const char *device, int rate, int flow_ctrl, int databits,
              int stopbits, int parity, serial_recv_cb cb);
    // 发送指定长度数据，返回 0 表示成功。
    int send(uint8_t *data, int len);
    // 关闭串口并停止接收线程。
    void close(void);

private:
    // 配置串口参数（波特率/流控/数据位/停止位/校验位）。
    bool config(int speed, int flow_ctrl, int databits, int stopbits,
                int parity);
    // 后台接收线程句柄。
    pthread_t recv_thread_;
    // 接收线程入口函数。
    static void *serial_recv(void *p);
    // 运行标志：1 运行，0 停止。
    int running_;
    // 上层注册的接收回调。
    serial_recv_cb recv_cb_;
    // 串口文件描述符。
    int fd_;
};

#endif
