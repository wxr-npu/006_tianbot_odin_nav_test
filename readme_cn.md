# Odin_ROS_Driver 说明

Odin 传感器模块（Manifold Tech Ltd.）的 ROS 驱动套件

Odin1 维基：https://manifoldtechltd.github.io/wiki/Odin1/Cover.html

## Odin_ROS_Driver

兼容性：

● ROS 1（建议 LTS 版本：Noetic）

● ROS 2（建议 LTS 版本：Humble）

## 重要提示：

本驱动包提供点云 SLAM 应用的核心功能并面向特定场景，**仅供技术专业人员进行二次开发**。在实际部署环境中，终端用户需要进行场景优化与定制开发以满足运行需求。

## 1. 版本

当前版本：v0.9.0

所需设备固件版本：v0.10.0

## 2. 准备

### 2.1 系统要求

● Ubuntu 20.04（对应 ROS Noetic 与 ROS2 Foxy）；

● Ubuntu 22.04（对应 ROS2 Humble）；

● Ubuntu 18.04 暂不支持；

● Ubuntu 24.04 未官方支持，但可能通过一些修改运行。

### 2.2 依赖

● Opencv >= 4.5.0（推荐 4.5.5/4.8.0。请确保只安装一个版本）

● yaml-cpp

● thread

● OpenSSL

● Eigen3

### 2.3 依赖安装

#### 2.3.1 系统
```shell
sudo apt update
sudo apt-get install build-essential cmake git libgtk2.0-dev pkg-config libavcodec-dev libavformat-dev libswscale-dev
```

#### 2.3.2 yaml-cpp
```shell
sudo apt update
sudo apt install -y libyaml-cpp-dev
```

#### 2.3.3 libusb
```shell
sudo apt update
sudo apt install -y libusb-1.0-0-dev
```

#### 2.3.4 opencv
```shell
sudo apt update
sudo apt-get install libopencv-dev
```

#### 2.3.4 ROS 安装

ROS Noetic 安装请参考：
[ROS Noetic 安装说明](https://wiki.ros.org/noetic/Installation)

ROS2 Foxy 安装请参考：
[ROS Foxy 安装说明](https://docs.ros.org/en/foxy/Installation/Ubuntu-Install-Debians.html)

ROS2 Humble 安装请参考：
[ROS Humble 安装说明](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debians.html)

## 3. 准备

### 3.1 创建 Udev 规则
```shell
sudo vim /etc/udev/rules.d/99-odin-usb.rules
```
在 99-odin-usb.rules 文件中添加如下内容：
```shell
SUBSYSTEM=="usb", ATTR{idVendor}=="2207", ATTR{idProduct}=="0019", MODE="0666", GROUP="plugdev"
```
重载规则并重新插拔设备：
```shell
sudo udevadm control --reload
sudo udevadm trigger
```

### 3.2 源码获取
```shell
git clone https://github.com/manifoldsdk/odin_ros_driver.git catkin_ws/src/odin_ros_driver
```
注意：
请将源码克隆到“[ros_workspace]/src/”目录，否则会导致编译错误。

### 3.3 编译

#### 3.3.1 ROS1（以 Noetic 为例）：
```shell
source /opt/ros/noetic/setup.bash
./script/build_ros.sh
```

#### 3.3.2 ROS2（以 Foxy 为例）：
```shell
source /opt/ros/foxy/setup.bash
./script/build_ros2.sh
```

### 3.4 运行

#### 3.4.1 ROS1（以 Noetic 为例）：
```shell
source [ros_workspace]/devel/setup.bash
roslaunch odin_ros_driver [launch file]
```
● odin_ros_driver：包名；

● launch file：启动文件；

● ros_workspace：用户 ROS 工作空间；

示例：
```shell
roslaunch odin_ros_driver odin1_ros1.launch
```

#### 3.4.2 ROS2（以 Foxy 为例）：
```shell
source [ros2_workspace]/install/setup.bash
ros2 launch odin_ros_driver [launch file]
```
● odin_ros_driver：包名；

● launch file：启动文件；

● ros2_workspace：用户 ROS2 工作空间；

ROS2 示例启动：
```shell
ros2 launch odin_ros_driver odin1_ros2.launch.py
```

### 3.5 工作模式

通过 config/control_command.yaml 中的 `custom_map_mode` 参数配置。

#### 里程计模式

设置 `custom_map_mode = 0` 启用里程计模式。在该模式下，map 坐标系与 odom 坐标系具有相同位姿。

#### SLAM 模式

设置 `custom_map_mode = 1` 启用 SLAM 模式。该模式在里程计模式基础上增加 **回环检测** 与 **地图保存** 功能。

驱动启动后，odin1 会自动建图并缓存地图数据。场景采集完成后，请在驱动源码目录执行 `./set_param.sh save_map 1` 保存自程序启动以来的地图数据。地图将保存到 config/control_command.yaml 中 `mapping_result_dest_dir` 与 `mapping_result_file_name` 参数指定的位置；如未指定则使用默认值。

首次保存后可以再次执行该命令生成新地图文件。（两次保存之间请至少间隔 5 秒）

地图原点对应程序启动时 odom 坐标系的原点。

##### 重定位模式

设置 `custom_map_mode = 2` 并在 config/control_command.yaml 中通过 `relocalization_map_abs_path` 指定预构建地图的绝对路径以启用重定位。

启动后，odin1 会根据当前视角与指定地图进行重定位。为提高成功率，建议从 SLAM 轨迹的原始位置与朝向 **1 米 ±10 度** 范围内启动。

重定位效果受环境影响较大：在特征明显的场景中，可能超过 1m/10° 仍可成功；在其他场景中可能需要更严格条件。建议在目标环境中测试确定可行范围。

若初次重定位失败，系统会暂时以回退 SLAM 模式运行（该状态不可保存地图），你可以自由移动 odin1；系统会在后台持续重定位尝试。成功后会发布 map 与 odom 的 TF 关系。（提示：初始化后轻微晃动设备有助于提高重定位成功率。）

以下话题发布在 odom 坐标系：`/odin1/cloud_slam, /odin1/odom, /odin1/highodom, /odin1/path`。若需 map 坐标系，请使用 odom->map 的 TF 进行变换。

## 4. 文件结构与数据格式

### 4.1 文件结构
```shell
Odin_ROS_Driver/                // ROS1/ROS2 驱动包
    3rdparty/                   // 第三方库
    src/
        host_sdk_sample.cpp     // 示例源码
        yaml_parser.cpp         // 读取 yaml 参数源码
        rawCloudRender.cpp      // RenderCloud 源码
        depth_image_ros_node.cpp // depth_image_ros_node
        depth_image_ros2_node.cpp // depth_image_ros2_node
        pcd2depth_ros.cpp       // pcd2depth_ros 源码
        pcd2depth_ros2.cpp      // pcd2depth_ros2 源码
        pointcloud_depth_converter.cpp // pointcloud_depth_converter 源码
        cloud_reprojection_ros.cpp // 点云重投影节点源码（ROS1/ROS2）
        cloud_reprojector.cpp   // 点云重投影核心逻辑
    lib/
        liblydHostApi_amd.a     // AMD 平台静态库
        liblydHostApi_arm.a     // ARM 平台静态库
    include/
        host_sdk_sample.h       // 示例头文件
        lidar_api_type.h        // API 数据结构头文件
        lidar_api.h             // API 函数声明
        yaml_parser.h           // 参数读取头文件
        rawCloudRender.h        // RenderCloud 相关 API
        data_logger.h           // save_data 日志
        depth_image_ros_node.hpp // depth_image_ros_node
        depth_image_ros2_node.hpp // depth_image_ros2_node
        pointcloud_depth_converter.hpp // pointcloud_depth_convert
        cloud_reprojection_ros_node.hpp // cloud_reprojection_ros_node（ROS1/ROS2）
        cloud_reprojector.hpp   // 点云重投影核心类
    config/
        control_command.yaml    // 驱动控制参数文件
        calib.yaml              // 设备标定 yaml，每台设备不同。每次连接 ROS 驱动时从设备读取
    launch_ROS1/
        odin1_ros1.launch       // ROS1 启动文件
    launch_ROS2/
        odin1_ros2.launch.py    // ROS2 启动文件
    script/
        build_ros1.sh           // ROS1 编译脚本
        build_ros2.sh           // ROS2 编译脚本
    recorddata/                 // 可导入 MindCloud 的记录数据
    log/                        // 日志文件
        Driver_{timestamp}/     // 每次驱动启动的日志目录
            Conn_{timestamp}/   // 每次设备连接的日志
                dev_status.csv  // 设备状态日志
    README.md                   // 使用说明
    CMakeLists.txt              // CMake 构建文件
    License                     // 许可证
```

### 4.2 启动文件
| 启动文件名            | 描述 |
|----------------------|------|
| odin1_ros1.launch     | ROS1 - Odin1 基础操作演示 |
| odin1_ros2.launch.py  | ROS2 - Odin1 基础操作演示 |

### 4.3 ROS 话题

Odin ROS 驱动的内部参数在 config/control_command.yaml 中定义。常用话题说明如下：

| 话题                       | control_command.yaml | 详细说明 |
|---------------------------|----------------------|---------|
| odin1/imu                  | sendimu              | IMU 话题 |
| odin1/image                | sendrgb              | RGB 相机话题，来自设备原始 jpeg 解码，bgr8 格式 |
| odin1/image_undistort      | sendrgbundistort      | 去畸变 RGB 相机话题，使用设备的 calib.yaml 处理 |
| odin1/image/compressed     | sendrgbcompressed     | RGB 相机压缩话题，设备原始 jpeg 数据 |
| odin1/cloud_raw            | senddtof              | 原始点云话题 |
| odin1/cloud_render         | sendcloudrender       | 渲染点云话题，使用原始点云、RGB 图像与 calib.yaml 处理 |
| odin1/cloud_slam           | sendcloudslam         | SLAM 点云话题 |
| odin1/odometry             | sendodom              | 里程计话题 |
| odin1/odometry_high        | sendodom              | 高频里程计话题 |
| odin1/path                 | showpath              | 里程计轨迹话题 |
| tf                         | sendodom              | TF 树话题 |
| odin1/depth_img_competetion | senddepth            | 稠密深度图话题。演示用途，计算开销高，与 odin1/image_undistort 一一对应。建议直接订阅，不要 echo。原值已为深度数据，无需再转换。 |
| odin1/depth_img_competetion_cloud | senddepth       | 稠密深度点云话题。演示用途，计算开销高 |
| odin1/reprojected_image    | sendreprojection      | 点云投影到图像的话题。将 cloud_slam 依据里程计投影到相机图像，在主机端处理。 |

### 4.4 数据格式

1. 原始点云（cloud_raw）字段：
```
float32 x             // X 轴，单位米
float32 y             // Y 轴，单位米
float32 z             // Z 轴，单位米
uint8  intensity      // 反射率，范围 0–255
uint16 confidence     // 点置信度，典型场景实际范围约 0–1300，值越大越可靠。建议过滤阈值 30-35（需根据场景调整）。
float32 offset_time   // 相对基准时间戳的偏移：秒
```

在 PCL 中使用该自定义格式，需要先定义点类型：
```cpp
/*** LS ***/
namespace ls_ros {
    struct EIGEN_ALIGN16 Point {
        float x;
        float y;
        float z;
        uint8_t intensity;
        uint16_t confidence;
        float offset_time;
        EIGEN_MAKE_ALIGNED_OPERATOR_NEW
    };
}  // namespace ls_ros

POINT_CLOUD_REGISTER_POINT_STRUCT(ls_ros::Point,
      (float, x, x)
      (float, y, y)
      (float, z, z)
      (uint8_t, intensity, intensity)
      (uint16_t, confidence, confidence)
      (float offset_time , offset_time)
)
```

然后可将 ROS 的 sensor_msgs::PointCloud2 转换为 PCL 点云：
```
pcl::PointCloud<ls_ros::Point> ls_cloud;
pcl::fromROSMsg(*msg, ls_cloud);
```

2. SLAM 点云（cloud_slam）与渲染点云（cloud_render）字段：
```
float32 x             // X 轴，单位米
float32 y             // Y 轴，单位米
float32 z             // Z 轴，单位米
float32 rgb           // RGB 值
```

### 4.5 其他功能

| control_command.yaml | 详细说明 |
|----------------------|----------|
| use_host_ros_time     | 时间同步模式：0-使用 odin 内部系统时间（推荐）；1-使用主机 ROS 时间（不推荐）；2-通过类似 NTP 的方式同步，时间戳为主机接收时间。 |
| strict_usb3.0_check   | USB3.0 严格检测，关闭时允许低于 USB3.0 的连接 |
| recorddata            | 记录可导入 MindCloud(TM) 的数据，空间占用大。测试 10 分钟约 9.5G。 |
| devstatuslog          | 设备状态日志，记录 SOC 温度、CPU/内存使用、dtof 传感器温度、收发速率等。每次启动驱动都会生成新文件。 |
| showcamerapose        | 显示相机位姿与视场。 |
| custom_map_mode       | 模式：0-里程计；1-建图（回环+保存）；2-重定位（需指定地图文件），成功后发布 map 与 odom 的 TF。 |
| custom_init_pos       | 初始化位置（目前未使用）。 |
| relocalization_map_abs_path | 地图文件绝对路径（重定位模式）。 |
| mapping_result_dest_dir 和 mapping_result_file_name | 建图模式保存地图的路径和名称，未指定则使用默认值。 |

## 5. 常见问题（FAQ）

### 5.1 重新启动 Host SDK 后发生段错误
**错误信息**  
No device connected after 60 seconds

**解决方法**  
1. 重新上电 Odin 模块（断电再上电）。

2. 重新初始化 Odin SDK（设备重启后再次执行 SDK）。

### 5.2 编译时库绑定失败

**错误信息**  
ld: cannot find -llydHostApi 或 symbol lookup errors

**解决方法** 

1. 清理旧的构建产物

ROS1：
```shell
rm -rf devel/ build/  
```
ROS2：
```shell
rm -rf devel/ install/ log/ 
```
2. 重新执行安装脚本

### 5.3 Docker GUI 透传失败

**错误信息**  
Unable to open X display 或 No protocol specified

**解决方法**  
```shell
xhost + #此命令允许 Docker 图形界面透传
```

### 5.4 ROS 驱动报 get version failed

**错误信息**  
```shell
<ERROR><api.cpp:lidar_get_version:672>: get device version fail.
get version failed.
```

**解决方法**  
设备固件版本过低，请升级到最新版本。

### 5.5 RVIZ 长时间无响应

**错误信息**  
Rviz does not respond, and after a while the terminal prints Device disconnected, waiting for reconnection...

**解决方法**  
请重新上电 Odin 模块。

### 5.6 设备无响应

**错误信息**  
Missed ok response from device,probably wrong interaction procedure.

**解决方法**  
请采用 5.1 中的方法处理。

### 5.7 设备无外部标定文件

**错误信息**  
ERROR：Missing camera node 'cam_0'

**解决方法**  
请重新插拔 USB。

### 5.8 ROS 驱动在数据流启动后立即断开

**错误信息**  

```shell
Device ready and streams activated
Device detaching...
Wating for device reconnection...
Device disconnected, waiting for reconnection...
```

**原因**

该问题多见于 ROS2 环境且与复杂网络有关（办公室 WiFi/以太网）。ROS2 默认使用广播，复杂网络会导致发布阻塞，进而触发设备断开。

**解决方法** 

若不需要跨设备通信，请将 ROS2 限制为仅本机：
```shell
export ROS_LOCALHOST_ONLY=1
```

若需要跨设备通信，建议尽量简化网络环境，推荐仅包含必要设备的小型局域网。

### 5.9 ROS 驱动在数据流启动后立即崩溃

**错误信息**  

```shell
Device ready and streams activated
[host_sdk_sample-2] process has died ......
```

**测试**

在 control_command.yaml 中设置 sendrgb = 0 禁用 odin1/image，再尝试运行。若驱动可运行，通常是系统存在多个 OpenCV 版本导致。

**解决方法** 

清除多余 OpenCV，仅保留一个完整版本，重新编译驱动后再试。

### 5.10 ROS 驱动出现 “TF_OLD_DATA ignoring data” 警告

**错误信息**  

```shell
[rviz2-3] Warning: TF_OLD_DATA ignoring data from the past for frame odin1_base_link at time 20.547632 according to authority Authority undetectable
[rviz2-3] Possible reasons are listed at http://wiki.ros.org/tf/Errors%20explained
[rviz2-3]          at line 294 in ./src/buffer_core.cpp
```

**原因**

这是 ROS 与 RViz 的正常提示。当用户持续运行驱动并对设备断电重启时，odin 的内部时间重置，导致新数据时间戳与 RViz 中旧数据冲突。

**解决方法** 

在 RViz 界面点击 reset 按钮，重置 RViz 内部状态即可。

### 5.11 ROS 驱动打印 “unknown cmd code: xx” 错误

**错误信息**  

```shell
<ERROR><api.cpp:cmd_data_deal:418>: unknow command code 21.
```

**原因**

驱动版本与设备固件版本不匹配，驱动无法解析新固件中的新增数据。

**解决方法** 

确保使用最新版本的 ROS 驱动与设备固件。

## 6. 联系方式

如需支持，请联系 support@manifoldtech.cn

为便于排查，请提供以下信息：

1. 当前固件版本
```shell
[device_version_capture]: ros_driver_version: [Version Number]
```
2. 使用中的电源适配器与转换线照片

3. 问题是偶发还是必现

4. 问题现场图片

5. 第五章中的排查方法是否解决问题

6. 期望解决时间


# AI agent

host_sdk_sample.cpp 是 Odin ROS 主驱动的“总控程序”。它做三件核心事：

设备生命周期管理：发现设备、版本检查、打开设备、启动流、断连重连。
配置与开关管理：读取 control_command.yaml 并决定哪些数据流要发布。
数据分发发布：把 SDK 数据按类型转成 ROS 话题（图像、点云、里程计、TF、状态统计）。
主驱动代码怎么跑起来（主流程）


初始化 ROS 节点和发布器对象 MultiSensorPublisher。
加载配置文件，解析 register_keys 和 custom 参数。
初始化底层 lidar 系统，并注册设备回调与数据回调。
进入主循环：
设备在线时处理数据与命令文件。
设备断开时等待重连。
退出时做清理：关闭线程、写日志、释放资源。
通俗理解：它像“总调度器”，既管设备连接，也管数据路由。

主驱动最关键的数据通路
数据回调在 host_sdk_sample.cpp:779，按 SDK 数据类型 switch：

RAW_RGB：发布 odin1/image 和压缩图像。
RAW_IMU：发布 odin1/imu。
RAW_DTOF：发布原始点云 odin1/cloud_raw，必要时发布灰度图。
SLAM_CLOUD：发布 odin1/cloud_slam。
SLAM_ODOMETRY：发布 odin1/odometry。
SLAM_ODOMETRY_HIGHFREQ：发布 odin1/odometry_highfreq。
SLAM_ODOMETRY_TF：重定位模式下发布 map 与 odom 关系。
DEV_STATUS：打印和记录设备状态、频率、温度、资源占用。
NTP：做 PTP 时间偏移平滑。
这部分决定了你在 rostopic list 里看到的主要数据来源。

MultiSensorPublisher（真正做消息封装发布）
很多核心逻辑在 host_sdk_sample.h 里实现（这个头文件非常“重”）。

统一发布器初始化：见 host_sdk_sample.h:1612。
图像处理与发布：publishRgb。
原始点云发布：publishIntensityCloud。
SLAM 点云发布：publishPC2XYZRGBA。
里程计与 TF：publishOdometry。
点云渲染融合：try_process_pair 和 process_pair（图像+点云配对）。
通俗理解：主 cpp 负责调度，h 里的这个类负责“把原始字节变成 ROS 消息”。

时间戳与 TF 策略（你项目里很关键）
时间戳处理在 host_sdk_sample.h:163。

支持设备时间、主机时间、PTP 对齐。
通过 use_host_ros_time 等参数切换策略。
里程计 frame 固定是 odom，child 是 odin1_base_link。
是否发布 odom 到 odin1_base_link 由 send_odom_baselink_tf 控制（你之前改动就围绕这个点）。
配置系统（主驱动依赖的第一关键 cpp）
文件：yaml_parser.cpp

作用：

读取 YAML 配置，提取普通键值和 custom 参数。
支持把 custom 参数调用 lidar_set_custom_parameter 下发到设备。
提供 getRegisterKeys 给主驱动读取开关。
通俗理解：这是主驱动的“配置翻译器”，把 YAML 变成程序和设备都能用的参数。

点云渲染模块（主驱动依赖的第二关键 cpp）
文件：rawCloudRender.cpp

作用：

读取 calib.yaml 内参和外参。
把点云投影到图像像素上，从图像取颜色。
产出 RGB 点云（用于 cloud_render）。
通俗理解：它是“给点云上色”的模块。

主驱动构建依赖的 cpp 清单（按 CMake）
来源：CMakeLists.txt

host_sdk_sample 可执行文件直接依赖：

host_sdk_sample.cpp
yaml_parser.cpp
rawCloudRender.cpp
camera_pose_visualization.cpp
其中第 4 个主要用于相机位姿可视化 marker 发布。

同一驱动包里的其他相关 cpp（虽非 host 主体，但常一起运行）

pcd2depth 链路
pcd2depth_ros.cpp
depth_image_ros_node.cpp
pointcloud_depth_converter.cpp
cloud reprojection 链路
cloud_reprojection_ros.cpp
cloud_reprojector.cpp
通俗理解：这些是主驱动发布出来的数据的“二次加工节点”。

你读这个主驱动时建议重点盯的 6 个点

配置开关读取：是否真的打开了你需要的数据流。
数据回调 switch：确认每种数据类型走到了哪个 publish 函数。
publishOdometry：TF 与里程计的关系是否符合你的底盘设计。
设备状态机：attach、open、set mode、start stream 的失败处理。
命令文件机制：通过 /tmp/odin_command.txt 动态下发参数。
断连重连与资源清理：避免长时间运行后资源泄漏。
如果你愿意，我可以下一步给你画一张“host_sdk_sample 到各话题/各子节点”的调用关系图（按你现在 tianbot 集成后的实际链路来画）。