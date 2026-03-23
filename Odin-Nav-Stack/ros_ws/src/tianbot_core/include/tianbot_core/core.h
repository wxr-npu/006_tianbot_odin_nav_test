#ifndef __CORE_H__
#define __CORE_H__

#include "ros/ros.h"
#include "serial.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "string.h"
#include "std_msgs/String.h"
#include "tianbot_core/DebugCmd.h"
#include <string>
#define DEFAULT_SERIAL_DEVICE "/dev/ttyUSB0"
#define DEFAULT_SERIAL_BAUDRATE 460800
#define DEFAULT_TYPE "omni"
#define DEFAULT_TYPE_VERIFY true

using namespace std;
using namespace boost;

class TianbotCore
{
public:
    // 串口对象：负责与底盘控制板进行数据收发。
    Serial serial_;
    // 调试结果发布器：将底盘返回的调试字符串发布到 ROS 话题。
    ros::Publisher debug_result_pub_;
    // 调试命令订阅器：接收上位机发来的调试命令。
    ros::Subscriber debug_cmd_sub_;
    ros::NodeHandle nh_;
    // 心跳定时器：周期发送心跳并检测发送异常。
    ros::Timer heartbeat_timer_;

    // 调试命令执行完成标志及结果缓存。
    bool debugResultFlag_;
    string debugResultStr_;
    // 初始化完成标志：避免初始化前处理业务数据。
    bool initDone_;

    TianbotCore(ros::NodeHandle *nh);
    // 校验参数中的设备类型与实际底盘类型是否一致。
    void checkDevType(void);
    // 纯虚接口：由具体机型实现业务数据解析与处理。
    virtual void tianbotDataProc(unsigned char *buf, int len) = 0;

private:

    // 通信超时定时器：超时则提示与底盘通信异常。
    ros::Timer communication_timer_;

    // 串口接收回调：按协议组帧并做 BCC 校验。
    void serialDataProc(uint8_t *data, unsigned int data_len);
    // 心跳回调：发送心跳，失败时执行串口重连。
    void heartCallback(const ros::TimerEvent &);
    // 通信超时回调：输出错误日志。
    void communicationErrorCallback(const ros::TimerEvent &);
    // 话题调试命令回调：透传字符串到串口协议。
    void debugCmdCallback(const std_msgs::String::ConstPtr &msg);
    // 服务调试命令回调：同步等待底盘返回。
    bool debugCmdSrv(tianbot_core::DebugCmd::Request &req,  tianbot_core::DebugCmd::Response &res);
    // 调试服务句柄。
    ros::ServiceServer param_set_;
};

#endif
