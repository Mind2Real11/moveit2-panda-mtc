#include <memory>
#include <thread>  // <---- add this to the set of includes at the top

#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <moveit/planning_scene_interface/planning_scene_interface.h>
#include <moveit_visual_tools/moveit_visual_tools.h>

int main(int argc, char * argv[])
{
  // Initialize ROS and create the Node
  rclcpp::init(argc, argv);
  auto const node = std::make_shared<rclcpp::Node>(
    "hello_moveit",
    rclcpp::NodeOptions().automatically_declare_parameters_from_overrides(true)
  );

  // Create a ROS logger
  auto const logger = rclcpp::get_logger("hello_moveit");

  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);
  auto spinner = std::thread([&executor]() { executor.spin(); });

  /// Create the MoveIt MoveGroup Interface
  using moveit::planning_interface::MoveGroupInterface;
  auto move_group_interface = MoveGroupInterface(node, "panda_arm");

  auto moveit_visual_tools = moveit_visual_tools::MoveItVisualTools{
      node,
      "panda_link0",
      rviz_visual_tools::RVIZ_MARKER_TOPIC,
      move_group_interface.getRobotModel()
  };

  moveit_visual_tools.deleteAllMarkers();
  moveit_visual_tools.loadRemoteControl();

  auto const draw_title = [&moveit_visual_tools](const auto& text) {
    auto text_pose = Eigen::Isometry3d::Identity();
    text_pose.translation().z() = 1.0;
    moveit_visual_tools.publishText(
        text_pose, text, rviz_visual_tools::WHITE, rviz_visual_tools::XLARGE);
  };

  auto const prompt = [&moveit_visual_tools](const auto& text) {
    moveit_visual_tools.prompt(text);
  };

  auto const* arm_group =
      move_group_interface.getRobotModel()->getJointModelGroup("panda_arm");
  auto const draw_trajectory_tool_path =
      [&moveit_visual_tools, arm_group](const auto& trajectory) {
        moveit_visual_tools.publishTrajectoryLine(trajectory, arm_group);
      };

  // Set a target Pose
  auto const target_pose = []{
    geometry_msgs::msg::Pose msg;
    msg.orientation.w = 1.0;
    msg.position.x = 0.28;
    msg.position.y = 0.4;
    msg.position.z = 0.5;
    return msg;
  }();
  move_group_interface.setPoseTarget(target_pose);

  // Place a box in the planning scene before requesting a trajectory.
  auto const collision_object = [frame_id = move_group_interface.getPlanningFrame()] {
    shape_msgs::msg::SolidPrimitive box;
    box.type = box.BOX;
    box.dimensions.resize(3);
    box.dimensions[box.BOX_X] = 0.5;
    box.dimensions[box.BOX_Y] = 0.1;
    box.dimensions[box.BOX_Z] = 0.5;

    geometry_msgs::msg::Pose box_pose;
    box_pose.orientation.w = 1.0;
    box_pose.position.x = 0.2;
    box_pose.position.y = 0.2;
    box_pose.position.z = 0.25;

    moveit_msgs::msg::CollisionObject object;
    object.id = "box1";
    object.header.frame_id = frame_id;
    object.primitives.push_back(box);
    object.primitive_poses.push_back(box_pose);
    object.operation = object.ADD;
    return object;
  }();

  moveit::planning_interface::PlanningSceneInterface planning_scene_interface;
  if (!planning_scene_interface.applyCollisionObject(collision_object)) {
    RCLCPP_ERROR(logger, "Failed to add %s to the planning scene.", collision_object.id.c_str());
    rclcpp::shutdown();
    spinner.join();
    return 1;
  }

  // Create a plan to that target pose
  prompt("Press Next to plan");
  draw_title("Planning");
  moveit_visual_tools.trigger();

  auto const [success, plan] = [&move_group_interface]{
    moveit::planning_interface::MoveGroupInterface::Plan msg;
    auto const ok = static_cast<bool>(move_group_interface.plan(msg));
    return std::make_pair(ok, msg);
  }();

  // Execute the plan
  if (success) {
    draw_trajectory_tool_path(plan.trajectory_);
    moveit_visual_tools.trigger();

    prompt("Press Next to execute");
    draw_title("Executing");
    moveit_visual_tools.trigger();

    move_group_interface.execute(plan);
  } else {
    draw_title("Planning Failed!");
    moveit_visual_tools.trigger();
    RCLCPP_ERROR(logger, "Planning failed!");
  }

  // Shutdown ROS
  rclcpp::shutdown();
  spinner.join();
  return 0;
}
