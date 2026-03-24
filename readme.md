# Odin1 Tianbot 导航实战手册（ROS1）



Odin1 维基：https://manifoldtechltd.github.io/wiki/Odin1/Cover.html

## 1. 文档范围

- 设备：Odin 传感器模块（Manifold Tech Ltd.）
- 中间件：ROS1（Noetic）
- 任务：建图、重定位、全局路径规划、NeuPAN 局部规划与联调

## 2. 快速开始

```bash
cd Odin-Nav-Stack
source ros_ws/devel/setup.bash
roslaunch tianbot_bringup tianbot_bringup_odin.launch
```

另开终端启动 NeuPAN：

```bash
mamba activate neupan
python NeuPAN/neupan/ros/neupan_ros.py
```

在 RViz 中发布 2D Nav Goal，观察 `/initial_path`、`/cmd_vel`、`/odom`。

## 3. 环境与依赖

### 3.1 系统依赖

```bash
sudo apt update
sudo apt-get install -y \
  build-essential cmake git \
  libgtk2.0-dev pkg-config \
  libavcodec-dev libavformat-dev libswscale-dev \
  libyaml-cpp-dev libusb-1.0-0-dev libopencv-dev
```

要求：

- OpenCV >= 4.5.0（建议仅保留一个版本，避免运行时冲突）
- yaml-cpp
- Eigen3
- OpenSSL

### 3.2 ROS 相关依赖

```bash
export ROS_DISTRO=noetic
sudo apt update
sudo apt install -y \
  ros-${ROS_DISTRO}-tf2-ros \
  ros-${ROS_DISTRO}-tf2-geometry-msgs \
  ros-${ROS_DISTRO}-cv-bridge \
  ros-${ROS_DISTRO}-tf2-eigen \
  ros-${ROS_DISTRO}-pcl-ros \
  ros-${ROS_DISTRO}-move-base \
  ros-${ROS_DISTRO}-dwa-local-planner
```

### 3.3 Udev 规则（必须）

```bash
sudo vim /etc/udev/rules.d/99-odin-usb.rules
```

写入：

```bash
SUBSYSTEM=="usb", ATTR{idVendor}=="2207", ATTR{idProduct}=="0019", MODE="0666", GROUP="plugdev"
```

重载规则：

```bash
sudo udevadm control --reload
sudo udevadm trigger
```

## 4. 代码获取与环境准备

### 4.1 克隆仓库

```bash
git clone --depth 1 --recursive https://github.com/ManifoldTechLtd/Odin-Nav-Stack.git
cd Odin-Nav-Stack
```

更新 Odin 驱动：

```bash
cd ros_ws/src/odin_ros_driver
git fetch origin
git checkout main
git pull origin main
```

### 4.2 Conda/Mamba（用于 NeuPAN）

```bash
conda install -n base -c conda-forge mamba
```

创建环境并安装：

```bash
export ROS_DISTRO=noetic
mamba create -n neupan -y
mamba activate neupan
conda config --env --add channels conda-forge
conda config --env --remove channels defaults
conda config --env --add channels robostack-${ROS_DISTRO}
mamba install -n neupan ros-${ROS_DISTRO}-desktop colcon-common-extensions catkin_tools rosdep ros-dev-tools -y
mamba run -n neupan pip install torch==2.8.0 --index-url https://download.pytorch.org/whl/cpu
pip install -e NeuPAN
```

Jetson 用户请安装对应架构的 PyTorch 发行包。

## 5. 编译工作空间

### 5.1 系统 ROS 编译

```bash
cd ros_ws
source /opt/ros/noetic/setup.bash
catkin_make -DCMAKE_BUILD_TYPE=Release
```

### 5.2 Conda ROS 编译（可选）

```bash
mamba activate neupan
mamba install -c conda-forge -c robostack-noetic \
  ros-noetic-pcl-ros \
  ros-noetic-compressed-image-transport \
  ros-noetic-compressed-depth-image-transport \
  ros-noetic-image-transport

cd ros_ws
catkin_make -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DPCL_VISUALIZATION=OFF -DQT_HOST_PATH=$CONDA_PREFIX
```

## 6. Odin 驱动关键配置

### 6.1 运行与基础命令

```bash
source ros_ws/devel/setup.bash
roslaunch odin_ros_driver odin1_ros1.launch
```

### 6.2 工作模式（control_command.yaml）

- `custom_map_mode = 0`：里程计模式
- `custom_map_mode = 1`：SLAM 建图模式（支持回环与保存）
- `custom_map_mode = 2`：重定位模式（需配置 `relocalization_map_abs_path`）

建图保存命令（在驱动目录）：

```bash
./set_param.sh save_map 1
```

说明：两次保存建议间隔至少 5 秒。

### 6.3 导航联调用驱动改动（ROS1）

文件：`ros_ws/src/odin_ros_driver/include/host_sdk_sample.h`

建议改动：

1. ROS1 时间戳使用当前时间，降低设备时钟与主机时钟漂移影响。
2. 关闭低频重复 TF，仅保留高频 `odom -> odin1_base_link` 动态 TF。
3. 确认重定位分支发布的 `map <-> odom` 语义与系统主链一致。

## 7. 导航与测试流程

### 7.1 建图

1. 修改 `ros_ws/src/odin_ros_driver/config/control_command.yaml`：`custom_map_mode: 1`。
2. 启动驱动：

```bash
source ros_ws/devel/setup.bash
roslaunch odin_ros_driver odin1_ros1.launch
```

3. 运行建图脚本：

```bash
bash scripts/map_recording.sh awesome_map
```

地图输出：

- 点云地图：`ros_ws/src/pcd2pgm/maps/`
- 栅格地图：`ros_ws/src/map_planner/maps/`

> 注意：这种情况需要架高传感器，要不然显示栅格地图一直出现障碍物


### 7.2 重定位

修改配置：

```yaml
custom_map_mode: 2
relocalization_map_abs_path: "/abs/path/to/your/map"
```

启动驱动：

```bash
roslaunch odin_ros_driver odin1_ros1.launch
```

确认 TF 主链：`map -> odom -> odin1_base_link`。

### 7.3 一体化导航启动

```bash
roslaunch tianbot_bringup tianbot_bringup_odin.launch
```

另开终端启动 NeuPAN：

```bash
mamba activate neupan
python NeuPAN/neupan/ros/neupan_ros.py
```

RViz 设置：

1. Fixed Frame 设为 `map`。
2. 发布 2D Nav Goal。
3. 检查 `/initial_path`、`/cmd_vel`、`/odom` 是否连续。

## 8. 节点、话题与 TF 速览

### 8.1 核心节点

1. `host_sdk_sample`：Odin 主驱动
2. `pointcloud_to_laserscan`：点云转 `/scan`
3. `map_server`：地图发布
4. `map_planner`：A* 全局路径 `/initial_path`
5. `goal_state_machine`：到达触发重规划
6. `neupan_node`：局部规划输出 `/cmd_vel`
7. `tianbot_core`：底盘执行 `/cmd_vel`

### 8.2 关键话题

1. `/move_base_simple/goal`：RViz 目标输入
2. `/initial_path`：全局路径
3. `/scan`：激光输入
4. `/cmd_vel`：速度控制输出
5. `/odom`：底盘反馈
6. `/neupan/arrive`：到达事件

### 8.3 TF 目标结构

1. `map -> odom -> odin1_base_link`
2. `odin1_base_link -> odin1_lidar_link -> odin1_camera_link`

## 9. Odin 驱动内部解读（精简版）

### 9.1 主控程序

`host_sdk_sample.cpp` 是总控程序，核心职责：

1. 设备生命周期管理：发现、打开、启动流、断连重连
2. 配置管理：读取 `control_command.yaml` 决定发布开关
3. 数据分发：SDK 数据转 ROS 话题

### 9.2 关键数据通路

- `RAW_RGB` -> `odin1/image`
- `RAW_IMU` -> `odin1/imu`
- `RAW_DTOF` -> `odin1/cloud_raw`
- `SLAM_CLOUD` -> `odin1/cloud_slam`
- `SLAM_ODOMETRY` -> `odin1/odometry`
- `SLAM_ODOMETRY_HIGHFREQ` -> 高频里程计/TF

### 9.3 主要依赖模块

1. `yaml_parser.cpp`：配置解析与参数下发
2. `rawCloudRender.cpp`：点云投影与上色
3. `camera_pose_visualization.cpp`：相机位姿可视化

## 10. 驱动文件结构与数据格式

### 10.1 文件结构

```text
Odin_ROS_Driver/
  src/
    host_sdk_sample.cpp
    yaml_parser.cpp
    rawCloudRender.cpp
    depth_image_ros_node.cpp
    pcd2depth_ros.cpp
    pointcloud_depth_converter.cpp
    cloud_reprojection_ros.cpp
    cloud_reprojector.cpp
  include/
    host_sdk_sample.h
    lidar_api_type.h
    lidar_api.h
    yaml_parser.h
    rawCloudRender.h
    data_logger.h
    depth_image_ros_node.hpp
    pointcloud_depth_converter.hpp
    cloud_reprojection_ros_node.hpp
    cloud_reprojector.hpp
  config/
    control_command.yaml
    calib.yaml
  launch_ROS1/
    odin1_ros1.launch
  script/
    build_ros1.sh
```

### 10.2 常用话题

| 话题 | 开关 | 说明 |
|---|---|---|
| odin1/imu | sendimu | IMU |
| odin1/image | sendrgb | RGB 图像 |
| odin1/image_undistort | sendrgbundistort | 去畸变图像 |
| odin1/image/compressed | sendrgbcompressed | 压缩图像 |
| odin1/cloud_raw | senddtof | 原始点云 |
| odin1/cloud_render | sendcloudrender | 渲染点云 |
| odin1/cloud_slam | sendcloudslam | SLAM 点云 |
| odin1/odometry | sendodom | 里程计 |
| odin1/odometry_high | sendodom | 高频里程计 |
| odin1/path | showpath | 轨迹 |
| tf | sendodom | TF |

### 10.3 点云字段

`cloud_raw` 字段：

```text
float32 x
float32 y
float32 z
uint8 intensity
uint16 confidence
float32 offset_time
```

`cloud_slam` / `cloud_render` 字段：

```text
float32 x
float32 y
float32 z
float32 rgb
```

## 11. 常见问题

### 11.1 No device connected after 60 seconds

处理：重新上电 Odin，随后重新初始化 SDK。

### 11.2 编译报 `ld: cannot find -llydHostApi`

处理：清理工作区后重编译。

```bash
rm -rf devel/ build/
```

### 11.3 Docker GUI 透传失败

```bash
xhost +
```

### 11.4 `get version failed`

处理：升级设备固件到最新版本。

### 11.5 RViz 长时间无响应或设备断连

处理：重新上电 Odin 模块。

### 11.6 `Missing camera node 'cam_0'`

处理：重新插拔 USB。

### 11.7 驱动启动后崩溃（常见于图像流）

处理：临时关闭 `sendrgb` 测试；若恢复，通常为多 OpenCV 版本冲突，保留单一版本后重编译。

### 11.8 `TF_OLD_DATA ignoring data`

处理：在 RViz 中点击 Reset，清除旧时间戳缓存。

### 11.9 `unknown command code xx`

处理：同步升级驱动与固件，保持版本匹配。

### 11.10 导航卡在 `waiting for neupan initial path`

处理：检查 `map_planner`、`goal_state_machine` 是否正常；确认 RViz 已下发目标；检查 `/initial_path` remap。

### 11.11 `Start or goal is occupied`

处理：在 RViz 检查 `/inflated_map`，调小 `map_planner/whole.launch` 的 `inflation_radius` 或更换目标点。

### 11.12 到点误差较大

处理：调大 `map_planner/whole.launch` 的 `goal_tolerance`。

## 12. 固定排障命令

```bash
rostopic info /cmd_vel
rostopic echo -n 10 /cmd_vel
rostopic echo -n 10 /odom
rostopic hz /scan
rosrun tf view_frames
```

用途：

1. 验证控制链闭环
2. 验证底盘反馈
3. 验证传感器频率
4. 验证 TF 拓扑


