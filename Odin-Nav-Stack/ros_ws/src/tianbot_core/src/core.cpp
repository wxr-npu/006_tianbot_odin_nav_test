#include "core.h"
#include "protocol.h"
#include <stdint.h>
#include <vector>

void TianbotCore::serialDataProc(uint8_t *data, unsigned int data_len)
{
    // 协议解析状态机：跨回调保留状态，支持粘包/半包场景。
    static uint8_t state = 0;
    uint8_t *p = data;
    static vector<uint8_t> recv_msg;
    // 剩余载荷长度（含 pack_type 两字节与数据区，不含包头/长度字段）。
    static uint32_t len;
    uint32_t j;

    while (data_len != 0)
    {
        switch (state)
        {
        case 0: // 等待包头低字节
            if (*p == (PROTOCOL_HEAD & 0xFF))
            {
                recv_msg.clear();
                recv_msg.push_back(PROTOCOL_HEAD & 0xFF);
                state = 1;
            }
            p++;
            data_len--;
            break;

        case 1: // 等待包头高字节
            if (*p == ((PROTOCOL_HEAD >> 8) & 0xFF))
            {
                recv_msg.push_back(((PROTOCOL_HEAD >> 8) & 0xFF));
                p++;
                data_len--;
                state = 2;
            }
            else
            {
                state = 0;
            }
            break;

        case 2: // 读取长度低字节
            recv_msg.push_back(*p);
            len = *p;
            p++;
            data_len--;
            state = 3;
            break;

        case 3: // 读取长度高字节
            recv_msg.push_back(*p);
            len += (*p) * 256;
            // 异常长度保护，防止错误帧导致缓存无限增长。
            if (len > 1024 * 10)
            {
                state = 0;
                break;
            }
            p++;
            data_len--;
            state = 4;
            break;

        case 4: // 读取 pack_type 低字节
            recv_msg.push_back(*p);
            p++;
            data_len--;
            len--;
            state = 5;
            break;

        case 5: // 读取 pack_type 高字节
            recv_msg.push_back(*p);
            p++;
            data_len--;
            len--;
            state = 6;
            break;

        case 6: // 读取剩余载荷数据
            if (len--)
            {
                recv_msg.push_back(*p);
                p++;
                data_len--;
            }
            else
            {
                state = 7;
            }
            break;

        case 7: { // 读取并校验 BCC
            int i;
            uint8_t bcc = 0;
            recv_msg.push_back(*p);
            p++;
            data_len--;
            state = 0;

            for (i = 4; i < recv_msg.size(); i++)
            {
                bcc ^= recv_msg[i];
            }

            if (bcc == 0)
            {
                if (initDone_)
                {
                    // 初始化完成后才交给具体机型处理。
                    tianbotDataProc(&recv_msg[0], recv_msg.size());
                }
                // 收到有效帧后重置通信超时计时器。
                communication_timer_.stop();
                communication_timer_.start();
            }
            else
            {
                ROS_INFO("BCC error");
            }
            state = 0;
        }
        break;

        default:
            state = 0;
            break;
        }
    }
}

void TianbotCore::communicationErrorCallback(const ros::TimerEvent &)
{
    // 周期触发，节流打印以避免日志刷屏。
    ROS_ERROR_THROTTLE(5, "Communication with base error");
}

void TianbotCore::heartCallback(const ros::TimerEvent &)
{
    vector<uint8_t> buf;
    uint16_t dummy = 0;

    // 周期发送心跳，发送失败通常意味着串口异常。
    buildCmd(buf, PACK_TYPE_HEART_BEAT, (uint8_t *)&dummy, sizeof(dummy));
    if (serial_.send(&buf[0], buf.size()) != 0)
    {
        std::string param_serial_port;
        int32_t param_serial_baudrate;
        nh_.param<std::string>("serial_port", param_serial_port, DEFAULT_SERIAL_DEVICE);
        nh_.param<int>("serial_baudrate", param_serial_baudrate, DEFAULT_SERIAL_BAUDRATE);
        heartbeat_timer_.stop();
        communication_timer_.stop();
        // 阻塞重连直到成功，期间按节流频率提示设备断连。
        while (serial_.open(param_serial_port.c_str(), param_serial_baudrate, 0, 8, 1, 'N',
                            boost::bind(&TianbotCore::serialDataProc, this, _1, _2)) != true)
        {
            ROS_ERROR_THROTTLE(5.0, "Device %s disconnected", param_serial_port.c_str());
            ros::Duration(0.5).sleep();
        }
        ROS_INFO("Device %s connected", param_serial_port.c_str());
        heartbeat_timer_.start();
        communication_timer_.start();
    }
}

void TianbotCore::debugCmdCallback(const std_msgs::String::ConstPtr &msg)
{
    vector<uint8_t> buf;
    // 话题命令直接透传给底盘调试通道。
    buildCmd(buf, PACK_TYPE_DEBUG, (uint8_t *)msg->data.c_str(), msg->data.length());
    serial_.send(&buf[0], buf.size());
}

bool TianbotCore::debugCmdSrv(tianbot_core::DebugCmd::Request &req, tianbot_core::DebugCmd::Response &res)
{
    vector<uint8_t> buf;
    debugResultFlag_ = false;
    // 默认等待约 200ms（循环中每次 sleep 1ms）。
    uint32_t count = 200;
    buildCmd(buf, PACK_TYPE_DEBUG, (uint8_t *)req.cmd.c_str(), req.cmd.length());
    serial_.send(&buf[0], buf.size());
    if (req.cmd == "reset")
    {
        res.result = "reset";
        return true;
    }
    else if (req.cmd == "param save" || req.cmd == "param reset")
    {
        // 参数保存/重置耗时更长，延长等待窗口。
        count = 2000;
    }
    else if (req.cmd.find("set_") != req.cmd.npos) // adaptation for old racecar
    {
        // 兼容旧车 set_* 命令，进一步延长等待时间。
        count = 3000;
    }
    // 同步等待异步串口回包更新 debugResultFlag_。
    while (count-- && !debugResultFlag_)
    {
        ros::Duration(0.001).sleep();
    }
    if (debugResultFlag_)
    {
        res.result = debugResultStr_;
        return true;
    }
    else
    {
        return false;
    }
}

void TianbotCore::checkDevType(void)
{
    // 通过 "param get" 回包中的 base_type 字段确认设备型号。
    string type_keyword_list[] = {"base_type: ", "end"};
    string type;
    string dev_param;
    string dev_type;
    string::size_type start;
    string::size_type end;

    string cmd = "param get";
    vector<uint8_t> buf;
    uint32_t count;
    uint32_t retry;

    for (retry = 0; retry < 5; retry++)
    {
        debugResultFlag_ = false;
        count = 300;
        buf.clear();
        buildCmd(buf, PACK_TYPE_DEBUG, (uint8_t *)cmd.c_str(), cmd.length());
        serial_.send(&buf[0], buf.size());

        while (count-- && !debugResultFlag_)
        {
            ros::Duration(0.001).sleep();
        }
        if (debugResultFlag_)
        {
            dev_param = debugResultStr_;
            break;
        }
        else
        {
            ROS_INFO("Get Device type failed, retry after 1s ...");
            ros::Duration(1).sleep();
        }
    }
    if (retry == 5)
    {
        ROS_ERROR("No valid device type found");
        return;
    }
    for (int i = 0; type_keyword_list[i] != "end"; i++)
    {
        start = dev_param.find(type_keyword_list[i]);
        if (start != dev_param.npos)
        {
            start += type_keyword_list[i].length();
            end = dev_param.find("\r\n", start);
            if (end == dev_param.npos)
            {
                end = dev_param.length();
            }
            dev_type = dev_param.substr(start, end - start);
            ROS_INFO("Get device type [%s]", dev_type.c_str());
            nh_.param<std::string>("type", type, DEFAULT_TYPE);
            if (dev_type == "omni" || dev_type == "mecanum")
            {
                // 历史兼容：mecanum 归一到 omni 配置。
                dev_type = "omni";
            }
            if (type == dev_type)
            {
                ROS_INFO("Device type match");
            }
            else
            {
                ROS_ERROR("Device type mismatch, set [%s] get [%s]", type.c_str(), dev_type.c_str());
            }
            return;
        }
    }
    ROS_ERROR("No valid device type found");
}

TianbotCore::TianbotCore(ros::NodeHandle *nh) : nh_(*nh), initDone_(false)
{
    std::string param_serial_port;
    int32_t param_serial_baudrate;
    // 读取串口参数并初始化 ROS 通信接口。
    nh_.param<std::string>("serial_port", param_serial_port, DEFAULT_SERIAL_DEVICE);
    nh_.param<int>("serial_baudrate", param_serial_baudrate, DEFAULT_SERIAL_BAUDRATE);
    debug_result_pub_ = nh_.advertise<std_msgs::String>("debug_result", 1);
    debug_cmd_sub_ = nh_.subscribe("debug_cmd", 1, &TianbotCore::debugCmdCallback, this);
    param_set_ = nh_.advertiseService<tianbot_core::DebugCmd::Request, tianbot_core::DebugCmd::Response>("debug_cmd_srv", boost::bind(&TianbotCore::debugCmdSrv, this, _1, _2));
    heartbeat_timer_ = nh_.createTimer(ros::Duration(0.2), &TianbotCore::heartCallback, this);
    communication_timer_ = nh_.createTimer(ros::Duration(0.2), &TianbotCore::communicationErrorCallback, this);
    heartbeat_timer_.stop();
    communication_timer_.stop();
    // 启动阶段持续尝试连接串口。
    while (serial_.open(param_serial_port.c_str(), param_serial_baudrate, 0, 8, 1, 'N',
                        boost::bind(&TianbotCore::serialDataProc, this, _1, _2)) != true)
    {
        ROS_ERROR_THROTTLE(5.0, "Device %s connect failed", param_serial_port.c_str());
        ros::Duration(0.5).sleep();
    }
    ROS_INFO("Device %s connect successfully", param_serial_port.c_str());
    heartbeat_timer_.start();
    communication_timer_.start();
}
