#include <cmath>
#include <functional>
#include <memory>
#include <string>

#include "nav_msgs/msg/occupancy_grid.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"

#include "Grid2D.hpp"

class mapping_node : public rclcpp::Node {
public:
    mapping_node()
        : Node("mapping_node_subscriber"),
          grid(10.0f, 10.0f, 0.05f, -5.0f, -5.0f) {
        map_frame_ = this->declare_parameter<std::string>("map_frame", "map");
        map_publish_period_sec_ = this->declare_parameter<double>("map_publish_period_sec", 0.5);

        scan_sub_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
            "/scan",
            rclcpp::SensorDataQoS(),
            std::bind(&mapping_node::scanCallback, this, std::placeholders::_1));

        // Reliable + transient_local matches ROS 2 /map convention (Foxglove, RViz, Nav2)
        auto map_qos = rclcpp::QoS(rclcpp::KeepLast(1)).transient_local().reliable();
        map_pub_ = this->create_publisher<nav_msgs::msg::OccupancyGrid>("/map", map_qos);

        // subscriber to the node handling odometry / scan matching
        // odom_sub_ = this->create_subscription<nav_msgs::msg::Odometry>(...);
    }

private:
    void scanCallback(const sensor_msgs::msg::LaserScan::SharedPtr msg) {
        grid.updatePOS(robot_x_, robot_y_);

        const float cos_yaw = std::cos(robot_yaw_);
        const float sin_yaw = std::sin(robot_yaw_);

        for (size_t i = 0; i < msg->ranges.size(); ++i) {
            float range = msg->ranges[i];

            // Skip out-of-range (infinity) or invalid readings
            if (std::isinf(range) || std::isnan(range) ||
                range < msg->range_min || range > msg->range_max) {
                continue;
            }

            float angle_rad = msg->angle_min + static_cast<float>(i) * msg->angle_increment;
            // Convert polar (range, angle_rad) to local Cartesian (x, y) in laser_frame
            float local_x = range * std::cos(angle_rad);
            float local_y = range * std::sin(angle_rad);

            // Transform from robot/laser frame into global map frame using robot pose
            float world_x = robot_x_ + (local_x * cos_yaw - local_y * sin_yaw);
            float world_y = robot_y_ + (local_x * sin_yaw + local_y * cos_yaw);

            grid.addPoint(world_x, world_y);
        }

        rclcpp::Time now = this->now();
        if (!has_published_map_ || (now - last_map_pub_time_).seconds() >= map_publish_period_sec_) {
            publishMap(now);
            last_map_pub_time_ = now;
            has_published_map_ = true;
        }
    }

    void publishMap(const rclcpp::Time& stamp) {
        nav_msgs::msg::OccupancyGrid map_msg;
        map_msg.header.stamp = stamp;
        map_msg.header.frame_id = map_frame_;

        map_msg.info.map_load_time = stamp;
        map_msg.info.resolution = grid.getResolution();
        map_msg.info.width = static_cast<uint32_t>(grid.getColumns());
        map_msg.info.height = static_cast<uint32_t>(grid.getRows());
        map_msg.info.origin.position.x = static_cast<double>(grid.getOriginX());
        map_msg.info.origin.position.y = static_cast<double>(grid.getOriginY());
        map_msg.info.origin.position.z = 0.0;
        map_msg.info.origin.orientation.w = 1.0;

        map_msg.data = grid.toOccupancyData();
        map_pub_->publish(map_msg);
    }

    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr scan_sub_;
    rclcpp::Publisher<nav_msgs::msg::OccupancyGrid>::SharedPtr map_pub_;

    std::string map_frame_;
    double map_publish_period_sec_ = 0.5;
    bool has_published_map_ = false;
    rclcpp::Time last_map_pub_time_{0, 0, RCL_ROS_TIME};

    // Current robot pose in map frame (meters, radians) — updated by odometry/scan matching
    float robot_x_ = 0.0f;
    float robot_y_ = 0.0f;
    float robot_yaw_ = 0.0f;

    Grid2D grid;
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<mapping_node>());
    rclcpp::shutdown();
    return 0;
}
