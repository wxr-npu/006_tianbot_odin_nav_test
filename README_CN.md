<p align="center">
  <h2 align="center">Odin导航栈</h2>
</p>

<div align="center">
  <a href="https://ManifoldTechLtd.github.io/Odin-Nav-Stack-Webpage">
  <img src='https://img.shields.io/badge/Webpage-OdinNavStack-blue' alt='webpage'></a>  
  <a href="https://www.apache.org/licenses/LICENSE-2.0">
  <img src='https://img.shields.io/badge/License-Apache2.0-green' alt='Apache2.0'></a>  
  <a href="https://www.youtube.com/watch?v=du038MPxc0s">
  <img src='https://img.shields.io/badge/Video-YouTube-red' alt='youtube'></a>  
  <a href="https://www.bilibili.com/video/BV1sFBXBmEum/">
  <img src='https://img.shields.io/badge/Video-bilibili-pink' alt='bilibili'></a>  
  <a href="https://wiki.ros.org/noetic">
  <img src='https://img.shields.io/badge/ROS-Noetic-orange' alt='noetic'></a>
</div>

**Odin1** 是一款高性能空间感知模块，具备**高精度3D建图**、**鲁棒重定位**，并可输出丰富的传感器流，包括**RGB图像**、**深度**、**IMU**、**里程计**和**稠密点云**。基于此，我们开发了面向地面平台（如**Unitree Go2**）的多种机器人智能栈，实现：

- **高效动态避障自主导航**  
- **语义目标检测+自然语言导航**  
- **视觉-语言模型（VLM）场景理解与描述**  

## 主要特性

- **高精度SLAM与持久重定位**（Odin1内部实现，未开源）  
  实时建图与长期重定位，采用紧凑二进制地图。
- **动态障碍感知导航**（完全开源）  
  反应式局部规划器结合全局路径规划，实现复杂环境下的安全、平滑运动。
- **语义导航**（完全开源）  
  通过语音或文本命令检测、定位并导航至目标（如：“到椅子的左边”）。
- **视觉-语言集成**（完全开源）  
  利用多模态AI生成场景自然语言描述。
- **模块化、基于ROS1架构**  
  易于扩展、定制和集成到您的机器人应用中。

# 快速上手

已在以下环境测试：
- 操作系统：Ubuntu 20.04  
- ROS：ROS1 Noetic  
- 机器人平台：Unitree Go2  
- 硬件：NVIDIA Jetson（Orin Nano）或x86带GPU


## 1. 克隆仓库

``` shell
git clone --depth 1 --recursive https://github.com/ManifoldTechLtd/Odin-Nav-Stack.git
```

Odin1驱动可能需要更新：
``` shell
cd Odin-Nav-Stack/ros_ws/src/odin_ros_driver
git fetch origin
git checkout main
git pull origin main
```

### Odin1 ROS驱动修改

为适配导航需修改odin1 ROS驱动的部分功能，可能会与您的其他程序冲突。

请编辑 `ros_ws/src/odin_ros_driver/include/host_sdk_sample.h`，注意修改位置，仅需修改ROS1部分。

1. 修改 `ns_to_ros_time` 函数：
    ``` cpp
    inline ros::Time ns_to_ros_time(uint64_t timestamp_ns) {
        ros::Time t;
        #ifdef ROS2
            t.sec = static_cast<int32_t>(timestamp_ns / 1000000000);
            t.nanosec = static_cast<uint32_t>(timestamp_ns % 1000000000);
        #else
            // t.sec = static_cast<uint32_t>(timestamp_ns / 1000000000);
            // t.nsec = static_cast<uint32_t>(timestamp_ns % 1000000000);
            return ros::Time::now();
        #endif
        return t;
    }
    ```

2. 注释掉 `publishOdometry` 函数中的低频TF变换：
    ``` cpp
    switch(odom_type) {
        case OdometryType::STANDARD:
            {
            // geometry_msgs::TransformStamped transformStamped;
            // transformStamped.header.stamp = msg.header.stamp;
            // transformStamped.header.frame_id = "odom";
            // transformStamped.child_frame_id = "odin1_base_link";
            // transformStamped.transform.translation.x = msg.pose.pose.position.x;
            // transformStamped.transform.translation.y = msg.pose.pose.position.y;
            // transformStamped.transform.translation.z = msg.pose.pose.position.z;
            // transformStamped.transform.rotation.x = msg.pose.pose.orientation.x;
            // transformStamped.transform.rotation.y = msg.pose.pose.orientation.y;
            // transformStamped.transform.rotation.z = msg.pose.pose.orientation.z;
            // transformStamped.transform.rotation.w = msg.pose.pose.orientation.w;
            // tf_broadcaster->sendTransform(transformStamped);
            odom_publisher_.publish(msg);
    ...
    ```

3. 在 `publishOdometry` 函数中添加高频TF变换：
    ``` cpp
    case OdometryType::HIGHFREQ:{
        geometry_msgs::TransformStamped transformStamped;
        transformStamped.header.stamp = msg.header.stamp;
        transformStamped.header.frame_id = "odom";
        transformStamped.child_frame_id = "odin1_base_link";
        transformStamped.transform.translation.x = msg.pose.pose.position.x;
        transformStamped.transform.translation.y = msg.pose.pose.position.y;
        transformStamped.transform.translation.z = msg.pose.pose.position.z;
        transformStamped.transform.rotation.x = msg.pose.pose.orientation.x;
        transformStamped.transform.rotation.y = msg.pose.pose.orientation.y;
        transformStamped.transform.rotation.z = msg.pose.pose.orientation.z;
        transformStamped.transform.rotation.w = msg.pose.pose.orientation.w;
        tf_broadcaster->sendTransform(transformStamped);
        odom_highfreq_publisher_.publish(msg);
        break;
    }
    ```

## 2. 安装系统依赖
``` shell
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

## 3. 安装Unitree Go2 SDK
请参考官方指南：
[Unitree Go2 SDK](https://support.unitree.com/home/zh/developer/Obtain%20SDK?spm=a2ty_o01.29997173.0.0.737bc921PvkEw8)

## 4. 配置Conda与Mamba
请参考[miniconda安装指南](https://www.anaconda.com/docs/getting-started/miniconda/install#basic-install-instructions)。
``` shell
conda install -n base -c conda-forge mamba
# 安装后请重新登录shell
```

## 5. 创建NeuPAN环境
``` shell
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

**Jetson用户注意**：请从[NVIDIA Jetson PyTorch页面](https://forums.developer.nvidia.com/t/pytorch-for-jetson/72048)下载兼容的.whl文件安装PyTorch。

## 6. 编译ROS工作空间

有两种编译方式：一种在conda环境下使用ROS，另一种使用系统安装的ROS。若需用系统ROS编译，请确保已退出所有conda环境（`mamba deactivate`）。

### 系统ROS编译
``` shell
cd ros_ws
source /opt/ros/${ROS_DISTRO}/setup.bash
catkin_make -DCMAKE_BUILD_TYPE=Release
```

### Conda ROS编译

部分包需提前安装：
``` shell
mamba activate neupan
mamba install -c conda-forge -c robostack-noetic ros-noetic-pcl-ros ros-noetic-compressed-image-transport ros-noetic-compressed-depth-image-transport ros-noetic-image-transport
```

编译：
``` shell
mamba activate neupan
cd ros_ws
catkin_make -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DPCL_VISUALIZATION=OFF -DQT_HOST_PATH=$CONDA_PREFIX
```

## 7. 设置Odin1的USB规则

``` shell
sudo vim /etc/udev/rules.d/99-odin-usb.rules
```

在 `/etc/udev/rules.d/99-odin-usb.rules` 中添加如下内容：

``` shell
SUBSYSTEM=="usb", ATTR{idVendor}=="2207", ATTR{idProduct}=="0019", MODE="0666", GROUP="plugdev"
```

重载规则并重新插拔设备
``` shell
sudo udevadm control --reload
sudo udevadm trigger
```

# 使用说明

- 建图与重定位
- 导航
- YOLO目标检测
- VLM场景解释

## Odin1建图与重定位

使用Odin1进行建图与重定位

### 1. 配置建图模式
编辑 `ros_ws/src/odin_ros_driver/config/control_command.yaml`，设置 `custom_map_mode: 1` 启用建图。

### 2. 启动建图

终端1 – 启动Odin驱动：
``` shell
source ros_ws/devel/setup.bash
roslaunch odin_ros_driver odin1_ros1.launch
```

终端2 – 运行建图脚本：
``` shell
bash scripts/map_recording.sh awesome_map
```

pcd地图将保存在 `ros_ws/src/pcd2pgm/maps/`，栅格地图保存在 `ros_ws/src/map_planner/maps/`

建图完成后，可用GIMP查看和修改栅格地图：
``` shell
sudo apt update && sudo apt install gimp
```

### 3. 重定位与导航
编辑 `control_command.yaml` 启用重定位：
``` shell
custom_map_mode: 2
relocalization_map_abs_path: "/abs/path/to/your/map"
```

启动：
``` shell
roslaunch odin_ros_driver odin1_ros1.launch
```

验证TF树：在rqt中可视化TF树 map → odom → odin1_base_link

重定位可能需要手动触发运动。

## 导航模式
### 标准ROS导航（不推荐，TODO）
使用Nav1和move-base。请先[安装](https://wiki.ros.org/navigation)。
``` shell
roslaunch navigation_planner navigation_planner.launch
```

### 自定义规划器（不推荐，TODO）
调整 `ros_ws/src/model_planner` 下的 `global_planner.yaml` 和 `local_planner.yaml`，然后：
``` shell
roslaunch model_planner model_planner.launch
```
可修改代码替换为自定义算法。

### 端到端神经规划器（推荐）
推荐的高性能局部规划器，详见论文：[NeuPAN](https://ieeexplore.ieee.org/document/10938329/)。

#### 模型训练

非Unitree Go2用户请训练dune模型。根据底盘类型修改 `NeuPAN/example/dune_train/dune_train_*.py` 配置文件，然后运行：
``` shell
cd NeuPAN/example/dune_train
python dune_train_*.py
```

将 `*` 替换为您的底盘类型。更多训练细节见[此处](https://github.com/hanruihua/NeuPAN?tab=readme-ov-file#dune-model-training-for-your-own-robot-with-a-specific-convex-geometry)。

#### 启动
``` shell
# 终端1
roslaunch map_planner whole.launch

# 终端2
mamba activate neupan
python NeuPAN/neupan/ros/neupan_ros.py
```

用RViz发布2D Nav Goal。发布目标前请用rqt可视化TF树确认重定位。

## 目标检测

支持导航到指定目标。需Odin1输出深度图和去畸变图像。

### 1. 虚拟环境下安装YOLOv5：

首先安装YOLOv5：
``` shell
python3 -m venv ros_ws/venvs/ros_yolo_py38
source ros_ws/venvs/ros_yolo_py38/bin/activate
pip install --upgrade pip "numpy<2.0.0"
cd ros_ws/src && git clone https://github.com/ultralytics/yolov5.git
pip install -r yolov5/requirements.txt
```
如遇torch与torchvision自动安装冲突，见故障排查部分。

再安装其他依赖：
``` shell
pip install opencv-python pillow pyyaml requests tqdm scipy matplotlib seaborn pandas empy==3.3.4 catkin_pkg ros_pkg vosk sounddevice
```

验证PyTorch与CUDA：
``` shell
python -c "import torch, torchvision; print('PyTorch:', torch.__version__); print('torchvision:', torchvision.__version__); print('CUDA available:', torch.cuda.is_available())"
```

下载资源：
``` shell
mkdir -p ros_ws/src/yolo_ros/scripts/voicemodel
cd ros_ws/src/yolo_ros/scripts/voicemodel
wget https://alphacephei.com/vosk/models/vosk-model-small-cn-0.22.zip
unzip vosk-model-small-cn-0.22.zip
wget https://github.com/ultralytics/yolov5/releases/download/v7.0/yolov5s.pt -O ../models/yolov5s.pt
chmod +x ../yolo_detector.py
```


### 2. 相机标定
将 `odin_ros_driver/config/calib.yaml` 中的 `Tcl_0` 和 `cam_0` 拷贝到 `yolo_detector.py`。

### 3. 启动
终端1：
``` shell
roslaunch odin_ros_driver odin1_ros1.launch
```

终端2：
``` shell
./run_yolo_detector.sh
```

在终端2可输入如下命令：
- list：查询已识别目标
- 目标名：在RViz中显示3D位置
- 前往第[N]个[目标][方向]：发布导航目标（支持中文输入）
- mode：切换文本/语音输入


## 视觉-语言模型（VLM）
安装LLaMA.cpp：
``` shell
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
brew install llama.cpp
```

下载模型（如SmolVLM）：
``` shell
wget https://huggingface.co/ggml-org/SmolVLM-500M-Instruct-GGUF/resolve/main/SmolVLM-500M-Instruct-Q8_0.gguf
wget https://huggingface.co/ggml-org/SmolVLM-500M-Instruct-GGUF/resolve/main/mmproj-SmolVLM-500M-Instruct-Q8_0.gguf
```

### 启动

终端1：
``` shell
llama-server -m SmolVLM-500M-Instruct-Q8_0.gguf --mmproj mmproj-SmolVLM-500M-Instruct-Q8_0.gguf
```

终端2：
``` shell
roslaunch odin_ros_driver odin1_ros1.launch
```

终端3：
``` shell
roslaunch odin_vlm_terminal odin_vlm_terminal.launch
```

## VLN

### 启动

终端1：
``` shell
roslaunch map_planner whole.launch
```

终端2：
``` shell
roslaunch odin_ros_driver odin1_ros1.launch
```

终端3：
``` shell
mamba activate neupan
python NeuPAN/neupan/ros/neupan_ros.py
```

终端4：
``` shell
mamba activate neupan
python scripts/str_cmd_control.py
```

终端5：
``` shell
mamba activate neupan
python scripts/VLN.py
```

# 常见问题

## 如何检查重定位状态

打开RViz，将 `Global Options`-> `Fixed Frame` 设为map。左下角点击 `Add` -> `By display type` -> `rviz` -> 双击 `TF`。出现odom-map坐标轴及连线即为重定位成功。

## 发布目标后起点或终点被占用

可在RViz中查看 `/inflated_map` 膨胀地图，起点和终点需在膨胀区外。可在 `ros_ws/src/map_planner/launch/whole.launch:inflation_radius` 修改膨胀半径。

## 无法在目标点附近停车

这是NeuPAN问题，可能存在到点误差。可尝试增大 `ros_ws/src/map_planner/launch/whole.launch` 中的 `goal_tolerance` 参数。

如有其他问题，欢迎在GitHub Issues留言。

# 故障排查

## torch与torchvision冲突
错误：`torch.cuda.is_available() returns False`

原因：torchvision覆盖了CUDA版PyTorch。

解决：
``` shell
pip uninstall torch torchvision torchaudio
# 用.whl重新安装torch
pip install torch-*.whl
pip install --no-cache-dir "git+https://github.com/pytorch/vision.git@v0.16.0"
```
如仍有问题，可尝试：
进入 `cd ros_ws/src/yolov5/utils`，打开 `general.py`，找到如下代码：
``` python
# Batched NMS
c = x[:, 5:6] * (0 if agnostic else max_wh)  # classes
boxes, scores = x[:, :4] + c, x[:, 4]  # boxes (offset by class), scores
i = torchvision.ops.nms(boxes, scores, iou_thres)  # NMS
```
修改为：
``` python
# Batched NMS（纯PyTorch实现，避免torchvision.ops兼容性问题）
c = x[:, 5:6] * (0 if agnostic else max_wh)  # classes
boxes, scores = x[:, :4] + c, x[:, 4]  # boxes (offset by class), scores
# 纯PyTorch NMS实现
sorted_idx = torch.argsort(scores, descending=True)
keep = []
while len(sorted_idx) > 0:
    current_idx = sorted_idx[0]
    keep.append(current_idx)
    if len(sorted_idx) == 1:
        break
    current_box = boxes[current_idx:current_idx+1]
    rest_boxes = boxes[sorted_idx[1:]]
    # 计算IoU
    inter_x1 = torch.max(current_box[:, 0], rest_boxes[:, 0])
    inter_y1 = torch.max(current_box[:, 1], rest_boxes[:, 1])
    inter_x2 = torch.min(current_box[:, 2], rest_boxes[:, 2])
    inter_y2 = torch.min(current_box[:, 3], rest_boxes[:, 3])
    inter_w = torch.clamp(inter_x2 - inter_x1, min=0)
    inter_h = torch.clamp(inter_y2 - inter_y1, min=0)
    inter_area = inter_w * inter_h
    current_area = (current_box[:, 2] - current_box[:, 0]) * (current_box[:, 3] - current_box[:, 1])
    rest_area = (rest_boxes[:, 2] - rest_boxes[:, 0]) * (rest_boxes[:, 3] - rest_boxes[:, 1])
    union_area = current_area + rest_area - inter_area
    iou = inter_area / union_area
    sorted_idx = sorted_idx[1:][iou < iou_thres]
i = torch.tensor(keep, dtype=torch.long, device=boxes.device)
```
 
## libgomp问题
错误：`libgomp`未找到或类似问题

原因：缺少安装或库文件损坏。

解决：
``` shell
for f in ~/venvs/ros_yolo_py38/lib/python3.8/site-packages/torch.libs/libgomp*.so*; do
    [ -f "$f" ] && mv "$f" "$f.bak"
done
```

# 鸣谢

感谢[ROS Navigation](https://github.com/ros-planning/navigation)、[NeuPAN](https://github.com/hanruihua/NeuPAN)、[Ultralytics YOLO](https://github.com/ultralytics/ultralytics)和[Qwen](https://github.com/QwenLM/Qwen3-VL)的优秀开源项目。

特别感谢[hanruihua](https://github.com/hanruihua)、[KevinLADLee](https://github.com/KevinLADLee)和[bearswang](https://github.com/bearswang)的技术支持。