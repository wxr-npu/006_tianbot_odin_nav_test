# Odin1-tianbot-test-Nav 实战复盘与操作手册



## 1. 环境配置（命令 + 目的）

以下命令按推荐顺序整理，包含每一步用途。

### 2.1 克隆与驱动更新

```bash
git clone --depth 1 --recursive https://github.com/ManifoldTechLtd/Odin-Nav-Stack.git
cd Odin-Nav-Stack/ros_ws/src/odin_ros_driver
git fetch origin
git checkout main
git pull origin main
```

目的：获取完整仓库及子模块，并同步 Odin 驱动到较新版本。



### 2.3 安装 Mamba（Conda 加速器）

```bash
conda install -n base -c conda-forge mamba
```

目的：后续创建 NeuPAN 环境时提升依赖求解和安装速度。

### 2.4 创建 NeuPAN 环境并安装核心包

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

目的：建立独立 Python/ROS 混合运行环境，并安装 NeuPAN。

注意：实操中遇到过 mamba 段错误，最终采用“最小可运行路径”（Python 3.10 + pip 关键依赖 + pip editable）成功跑通。

### 2.5 编译 ROS 工作空间

系统 ROS 编译：

```bash
cd ros_ws
source /opt/ros/${ROS_DISTRO}/setup.bash
catkin_make -DCMAKE_BUILD_TYPE=Release
```

Conda ROS 编译：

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

目的：编译 C++ 节点与消息接口，生成 devel 环境。

### 2.6 设置 Odin USB 规则

```bash
sudo vim /etc/udev/rules.d/99-odin-usb.rules
```

写入：

```bash
SUBSYSTEM=="usb", ATTR{idVendor}=="2207", ATTR{idProduct}=="0019", MODE="0666", GROUP="plugdev"
```

重载：

```bash
sudo udevadm control --reload
sudo udevadm trigger
```

目的：确保 Odin 设备权限正确，避免驱动访问失败。

---

## 3. 关键代码与配置改动（本次联调实际做法）

### 3.1 Odin 驱动适配（ROS1）

文件：ros_ws/src/odin_ros_driver/include/host_sdk_sample.h

核心思路：

1. ROS1 时间戳用当前时间，避免设备时间与 ROS 时间不一致导致消息异常。
2. 关闭低频重复 TF，保留高频 odom -> odin1_base_link 主动态 TF。
3. 后续重点关注重定位 TF 分支，避免 map/odom 方向语义混乱。

### 3.2 启动链统一

文件：

1. ros_ws/src/tianbot/tianbot_bringup/launch/tianbot_bringup_odin.launch
2. ros_ws/src/map_planner/launch/whole.launch

核心思路：

1. 使用专用 bringup 将底盘、Odin、map_planner 串联。
2. base frame 统一到 odin1_base_link。
3. 关闭多余动态 TF 源，减少冲突。

### 3.3 NeuPAN 配置对齐

文件：NeuPAN/neupan/ros/configs/config.yaml

关键参数：

1. frame.map = map
2. frame.base = odin1_base_link
3. frame.lidar = odin1_lidar_link
4. topic.cmd_vel = /cmd_vel
5. topic.path = /initial_path

目的：确保 NeuPAN 查 TF 与订阅话题和系统主链一致。

---

## 4. 模型训练方法（NeuPAN / dune）

适用场景：非 Unitree Go2 或底盘几何与默认配置不一致时。

### 4.1 训练入口

```bash
cd NeuPAN/example/dune_train
python dune_train_*.py
```

将 * 替换为底盘类型对应脚本（如 diff / acker 等）。

### 4.2 训练关键点

1. 根据机器人几何尺寸和运动学类型修改对应 yaml 与训练脚本。
2. 训练完成后得到 checkpoint（.pth）。
3. 将 checkpoint 路径写入 NeuPAN/neupan/ros/configs/config.yaml 的 dune_checkpoint。

### 4.3 推理加载

NeuPAN 启动时读取 planner_config_file 与 dune_checkpoint，自动加载模型。

---

## 5. 运行步骤（推荐稳定流程）

### 5.1 准备

```bash
cd Odin-Nav-Stack
source ros_ws/devel/setup.bash
```

### 5.2 启动导航主链

推荐一体启动：

```bash
roslaunch tianbot_bringup tianbot_bringup_odin.launch
```

如果底盘是差速，建议显式指定：

```bash
roslaunch tianbot_bringup tianbot_bringup_odin.launch base:=tianbot_diff
```

### 5.3 启动 NeuPAN

```bash
mamba activate neupan
python NeuPAN/neupan/ros/neupan_ros.py
```

### 5.4 在 RViz 下发目标

1. Fixed Frame 设为 map。
2. 发布 2D Nav Goal。
3. 观察 initial_path、cmd_vel、odom 与机器人实际运动。

---

## 6. 话题、节点、TF 关系速览

### 6.1 核心节点

1. host_sdk_sample：Odin 主驱动
2. pointcloud_to_laserscan：点云转 /scan
3. map_server：发布地图
4. map_planner：A* 全局路径 /initial_path
5. goal_state_machine：目标到达后触发重规划
6. neupan_node：局部规划输出 /cmd_vel
7. tianbot_core(base)：执行 /cmd_vel 到底盘

### 6.2 关键话题

1. /move_base_simple/goal：RViz 目标输入
2. /initial_path：全局路径
3. /scan：激光输入（由点云转换）
4. /cmd_vel：速度控制输出
5. /odom：底盘反馈
6. /neupan/arrive：到达事件

### 6.3 TF 主链（目标结构）

1. map -> odom -> odin1_base_link
2. odin1_base_link -> odin1_lidar_link -> odin1_camera_link

原则：动态 TF 尽量单源发布，避免重复发布同一父子关系。

---

## 7. 问题与解决方法（按本次真实过程）

### 问题 1：启动后等待 neupan initial path

现象：

1. 日志持续 waiting for neupan initial path。

原因：

1. /initial_path 尚未生成或未正确 remap。

解决：

1. 检查 map_planner 与 goal_state_machine 是否运行。
2. 检查 RViz 是否发送目标。
3. 检查 path 话题 remap。

### 问题 2：Start or goal is occupied

现象：

1. 起终点被判定在障碍/膨胀区。

解决：

1. 在 RViz 观察 /inflated_map。
2. 调整 map_planner/whole.launch 中 inflation_radius。
3. 重新选择目标点。

### 问题 3：TF 不一致导致行为异常

现象：

1. 导航参考帧不一致，路径或姿态异常。

解决：

1. 统一 frame 到 odin1_base_link。
2. 保持 map -> odom -> base 主链语义清晰。
3. 减少重复动态 TF 发布源。

### 问题 4：Python/Conda 环境报错

现象：

1. loguru 缺失。
2. neupan 导入失败。
3. mamba 环境异常。

解决：

1. 重建 neupan 环境。
2. 安装最小必需依赖并验证 import。
3. 统一 Python 版本（建议 3.10）。

### 问题 5：系统插件 XML 报错（prosilica/hector）

现象：

1. nodelet 插件索引报错。

解决：

1. 修复/补齐对应 XML。
2. 刷新 ROS 索引后复测。

### 问题 6：有规划耗时日志但机器人不动（本次关键）

现象：

1. neupan planning time 正常。
2. /cmd_vel 持续非零。
3. /base 正在订阅 /cmd_vel。

结论：

1. 软件链路正常，问题在执行层。
2. 最终根因为底盘开关/使能状态未打开。

经验：

1. 当 cmd_vel 非零且订阅正常仍不动，优先检查硬件使能和急停。

---

## 8. 建议固定排障命令清单

```bash
rostopic info /cmd_vel
rostopic echo -n 10 /cmd_vel
rostopic echo -n 10 /odom
rostopic hz /scan
rosrun tf view_frames
```

用途：

1. 确认控制链是否闭环。
2. 确认底盘是否有反馈运动。
3. 确认传感器频率是否稳定。
4. 确认 TF 拓扑是否符合设计。

---

## 9. 最终建议（长期维护）

1. 将启动入口固定为 tianbot_bringup_odin.launch，减少多 launch 混用。
2. 统一使用 odin1_base_link 作为导航基座帧。
3. 在每次上电后先跑“5 条排障命令”，再下发目标。
4. 对硬件开关、急停、串口连接做开机前检查清单。

