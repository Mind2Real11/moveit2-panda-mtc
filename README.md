# MoveIt 2 Panda 运动规划与抓取放置

这是基于 ROS 2 Humble 和 MoveIt 2 教程实现的 Panda 仿真练习。两个 C++ 节点分别演示带障碍物的运动规划，以及把抓取、搬运和放置拆成可在 RViz 中查看的阶段。

| 入口 | 实现 |
| --- | --- |
| [`hello_moveit`](src/hello_moveit/src/hello_moveit.cpp) | 用 `MoveGroupInterface` 设置末端目标，把障碍盒加入规划场景，并在 RViz 显示轨迹。通过 `Next` 分步触发规划和执行。 |
| [`mtc_tutorial`](src/mtc_tutorial/src/mtc_node.cpp) | 用 MoveIt Task Constructor 生成抓取和放置位姿、求解 IK 并连接轨迹。任务包括闭合夹爪、附着并抬起圆柱、搬运、放置、撤离和回到 `ready`。 |
| [`panda_quickstart.rviz`](panda_quickstart.rviz) | 保存 Panda 的 RViz 快速入门视图。 |

规划和任务编排使用 C++17、MoveIt 2 和 MTC。仿真通过 `ros2_control` 的模拟硬件执行轨迹，并向 RViz 提供关节状态反馈。

## 低内存构建

环境为 Ubuntu 22.04 和 ROS 2 Humble。安装 [ROS 2 Humble Desktop](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debs.html) 后，在仓库根目录运行：

```bash
sudo apt update
sudo apt install python3-colcon-common-extensions python3-vcstool python3-rosdep
source /opt/ros/humble/setup.bash
vcs import --recursive src < dependencies.repos
```

[`dependencies.repos`](dependencies.repos) 锁定了本工程使用的上游提交。首次使用 rosdep 时，先运行一次 `sudo rosdep init`，然后安装系统依赖：

```bash
rosdep update
rosdep install --from-paths src --ignore-src --rosdistro humble -y
```

首次构建整个工作空间时，用 Release 模式并把包和编译任务都限制为串行。首次构建耗时取决于机器配置。

```bash
MAKEFLAGS=-j1 CMAKE_BUILD_PARALLEL_LEVEL=1 colcon build \
  --executor sequential \
  --cmake-args -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
```

`--executor sequential` 一次只构建一个 ROS 包，前面的环境变量把包内构建任务限制为一个。上游依赖已构建后，只改示例源码时可增量构建这两个包：

```bash
MAKEFLAGS=-j1 CMAKE_BUILD_PARALLEL_LEVEL=1 colcon build \
  --executor sequential --packages-select hello_moveit mtc_tutorial
```

## 在 RViz 中运行

以下命令从仓库根目录运行。每个新终端先执行 `source install/setup.bash`。

### 抓取与放置

在第一个终端启动 Panda 仿真：

```bash
ros2 launch moveit2_tutorials mtc_demo.launch.py
```

等待 RViz 和控制器就绪后，在第二个终端启动项目的[抓放节点](src/mtc_tutorial/launch/pick_place_demo.launch.py)：

```bash
ros2 launch mtc_tutorial pick_place_demo.launch.py
```

节点会向场景加入圆柱，规划成功后自动执行选中的解。可以在 RViz 的 **Motion Planning Tasks** 面板中查看分阶段的规划结果。

### 障碍物绕行

启动下面的 demo 前，先关闭上一节的仿真和任务节点。在第一个终端启动带可视化面板的 Panda 配置：

```bash
ros2 launch moveit2_tutorials demo.launch.py rviz_config:=panda_hello_moveit.rviz
```

在第二个终端运行节点：

```bash
ros2 run hello_moveit hello_moveit
```

在 **RvizVisualToolsGui** 中按 **Next** 触发规划，规划成功后再按 **Next** 执行。

## 来源

示例源码基于 MoveIt 2 教程，保留了上游 BSD 3-Clause 许可文本。 [MoveIt 2 Tutorials](https://github.com/moveit/moveit2_tutorials) · [上游许可](LICENSE-MOVEIT-TUTORIALS.txt)
