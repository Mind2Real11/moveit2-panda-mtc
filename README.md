# MoveIt 2 Panda 运动规划与抓取放置

在 ROS 2 Humble 上复现 Panda 机械臂的障碍物绕行和圆柱抓放。两个 C++ 节点分别展示单段运动规划和多阶段抓放任务，轨迹与任务结果可在 RViz 中查看。

## 技术栈与实现

| 职责 | 技术 | 在项目中的用途 |
| --- | --- | --- |
| 避障规划 | MoveIt 2、C++17、`MoveGroupInterface` | 将障碍盒写入规划场景，为 `panda_arm` 规划到目标位姿的轨迹。[避障节点](src/hello_moveit/src/hello_moveit.cpp) |
| 抓放任务 | MoveIt Task Constructor、`ComputeIK`、`Connect` | 为候选抓放位姿求关节构型，规划去抓取位置和去放置位置的轨迹，将接近、抬升和撤离串进任务。[任务定义](src/mtc_tutorial/src/mtc_node.cpp) |
| 仿真执行 | ROS 2 Humble、`ros2_control`、`GenericSystem` | 模拟硬件接收轨迹控制器的命令，`joint_state_broadcaster` 把模拟关节状态发布到 `/joint_states`。 |
| 可视化与调试 | RViz 2、MoveIt Visual Tools | 用 `Next` 分步触发避障规划和执行，在任务面板中查看 MTC 各阶段的规划结果。[RViz 快速入门配置](panda_quickstart.rviz) |

## 个人实践

- **复现避障流程。** 在 RViz 中观察障碍盒和末端轨迹。保留两次 `Next`，第一次请求规划，第二次执行成功生成的轨迹，方便在运动前查看规划结果。
- **集成抓放并适配 Humble。** 把抓取、搬运和放置接入同一任务节点。根据工作空间使用的 MoveIt 版本调整头文件及构建依赖，并用 `setIKFrame()` 指定接近运动的夹爪参考系。放置阶段复用物体附着后的状态，求出放置目标对应的关节构型。[抓放启动文件](src/mtc_tutorial/launch/pick_place_demo.launch.py)
- **排查构建卡顿。** 全量并行构建出现卡顿后，将包和包内编译都限制为串行，并记录按包增量构建的命令。本地日志记录了 `hello_moveit` 和 `mtc_tutorial` 的构建成功结果。

## 低内存构建

环境为 Ubuntu 22.04 和 ROS 2 Humble。安装 ROS 2 Humble Desktop 后，在仓库根目录运行：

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

## 参考资料

- MoveIt 工作空间配置及源码构建。 [Getting Started](https://moveit.picknik.ai/humble/doc/tutorials/getting_started/getting_started.html) · [ROS 2 Humble Desktop 安装文档](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debs.html)
- RViz 轨迹可视化和加入碰撞物体。 [Visualizing in RViz](https://moveit.picknik.ai/humble/doc/tutorials/visualizing_in_rviz/visualizing_in_rviz.html) · [Planning Around Objects](https://moveit.picknik.ai/humble/doc/tutorials/planning_around_objects/planning_around_objects.html)
- MTC 抓放阶段与任务组织。 [Pick and Place with MoveIt Task Constructor](https://moveit.picknik.ai/humble/doc/tutorials/pick_and_place_with_moveit_task_constructor/pick_and_place_with_moveit_task_constructor.html)

示例源码基于 MoveIt 2 教程，保留上游 BSD 3-Clause 许可和版权声明。 [MoveIt 2 Tutorials](https://github.com/moveit/moveit2_tutorials) · [上游许可](LICENSE-MOVEIT-TUTORIALS.txt)
