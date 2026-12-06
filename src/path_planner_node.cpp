#include <chrono>
#include <cmath>
#include <memory>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "nav_msgs/msg/path.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "visualization_msgs/msg/marker_array.hpp"
#include "visualization_msgs/msg/marker.hpp"

using namespace std::chrono_literals;

class PathPlannerNode : public rclcpp::Node {
public:
  PathPlannerNode() : Node("path_planner_node"), current_step_(0) {
    obstacle_sub_ = this->create_subscription<visualization_msgs::msg::MarkerArray>(
      "/obstacles", 10,
      std::bind(&PathPlannerNode::obstacle_callback, this, std::placeholders::_1));

    path_pub_ = this->create_publisher<nav_msgs::msg::Path>("/planned_path", 10);
    vehicle_pub_ = this->create_publisher<visualization_msgs::msg::Marker>("/moving_vehicle", 10);

    timer_ = this->create_wall_timer(
      40ms, std::bind(&PathPlannerNode::move_vehicle_callback, this));
  }

private:
  void obstacle_callback(const visualization_msgs::msg::MarkerArray::SharedPtr msg) {
    nav_msgs::msg::Path path;
    path.header.stamp = this->now();
    path.header.frame_id = "map";

    std::vector<double> xs, ys;
    for (double x = 0.0; x <= 20.0; x += 0.08) {
      double y = 0.0;
      for (const auto &marker : msg->markers) {
        double dx = x - marker.pose.position.x;
        double obs_y = marker.pose.position.y;
        if (std::abs(obs_y - y) < 1.8) {
          double influence = std::exp(-(dx * dx) / (2.0 * 1.1 * 1.1));
          y += ((obs_y >= y) ? -1.35 : 1.35) * influence;
        }
      }
      xs.push_back(x);
      ys.push_back(y);
    }

    for (size_t i = 0; i < xs.size(); ++i) {
      geometry_msgs::msg::PoseStamped pose;
      pose.header = path.header;
      pose.pose.position.x = xs[i];
      pose.pose.position.y = ys[i];
      pose.pose.position.z = 0.05;

      double yaw = (i + 1 < xs.size())
        ? std::atan2(ys[i + 1] - ys[i], xs[i + 1] - xs[i])
        : 0.0;

      pose.pose.orientation.z = std::sin(yaw * 0.5);
      pose.pose.orientation.w = std::cos(yaw * 0.5);
      path.poses.push_back(pose);
    }

    current_path_ = path;
    path_pub_->publish(path);
  }

  void move_vehicle_callback() {
    if (current_path_.poses.empty()) return;

    auto pose = current_path_.poses[current_step_].pose;
    double siny = 2.0 * (pose.orientation.w * pose.orientation.z);
    double cosy = 1.0 - 2.0 * (pose.orientation.z * pose.orientation.z);
    double yaw = std::atan2(siny, cosy);

    // 1. Piros karosszeria
    visualization_msgs::msg::Marker body;
    body.header.stamp = this->now();
    body.header.frame_id = "map";
    body.ns = "car";
    body.id = 0;
    body.type = visualization_msgs::msg::Marker::CUBE;
    body.action = visualization_msgs::msg::Marker::ADD;
    body.pose = pose;
    body.pose.position.z = 0.2;
    body.scale.x = 1.1;
    body.scale.y = 0.55;
    body.scale.z = 0.25;
    body.color.r = 0.9f; body.color.g = 0.1f; body.color.b = 0.1f; body.color.a = 1.0f;
    vehicle_pub_->publish(body);

    // 2. Sotet teto (kabin)
    visualization_msgs::msg::Marker cabin = body;
    cabin.id = 1;
    cabin.pose.position.x -= 0.1 * std::cos(yaw);
    cabin.pose.position.y -= 0.1 * std::sin(yaw);
    cabin.pose.position.z = 0.4;
    cabin.scale.x = 0.55;
    cabin.scale.y = 0.45;
    cabin.scale.z = 0.2;
    cabin.color.r = 0.2f; cabin.color.g = 0.2f; cabin.color.b = 0.25f;
    vehicle_pub_->publish(cabin);

    current_step_ = (current_step_ + 1) % current_path_.poses.size();
  }

  rclcpp::Subscription<visualization_msgs::msg::MarkerArray>::SharedPtr obstacle_sub_;
  rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr path_pub_;
  rclcpp::Publisher<visualization_msgs::msg::Marker>::SharedPtr vehicle_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  nav_msgs::msg::Path current_path_;
  size_t current_step_;
};

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<PathPlannerNode>());
  rclcpp::shutdown();
  return 0;
}
