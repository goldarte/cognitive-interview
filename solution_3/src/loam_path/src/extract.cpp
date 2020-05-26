#include <ros/ros.h>
#include <nav_msgs/Odometry.h>
#include <nav_msgs/Path.h>
#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.h>
#include <geometry_msgs/TransformStamped.h>
#include <geometry_msgs/PoseStamped.h>
#include <geometry_msgs/PointStamped.h>
#include <geometry_msgs/Point.h>
#include <fstream>
#include <vector>
#include <iostream>

std::string output;
bool got_first_message = false;
double ms_time, x, y, z, yaw, pitch, roll;
std::vector<std::vector<double>> data;
geometry_msgs::PoseStamped pose;
geometry_msgs::TransformStamped odom_transform;
geometry_msgs::PointStamped point;
nav_msgs::Path path;
tf2::Quaternion q;
tf2_ros::Buffer tf_buffer;
ros::Publisher trajectory;
ros::Time timestamp, initial_timestamp;
double timeout = 1.;

void odometryCallback(const nav_msgs::Odometry::ConstPtr& msg)
{
    if (!got_first_message)
    {
        got_first_message = true;
        initial_timestamp = msg->header.stamp;
    }

    timestamp = msg->header.stamp;

    try
    {
		odom_transform = tf_buffer.lookupTransform("map", "odom_rotated", timestamp, ros::Duration(0.02));
        pose.pose.position.x = odom_transform.transform.translation.x;
        pose.pose.position.y = odom_transform.transform.translation.y;
        pose.pose.position.z = odom_transform.transform.translation.z;
        pose.pose.orientation = odom_transform.transform.rotation;

    }
    catch (tf2::TransformException &ex)
    {
        ROS_WARN("Could NOT transform: %s", ex.what());
    }

    pose.header.stamp = timestamp;
    pose.header.frame_id = "map";

    tf2::fromMsg(pose.pose.orientation, q);
    tf2::Matrix3x3(q).getEulerYPR(yaw, pitch, roll);
    x = pose.pose.position.x;
    y = pose.pose.position.y;
    z = pose.pose.position.z;
    ms_time = (timestamp.toSec() - initial_timestamp.toSec())*1000.;

    ROS_INFO("Got pose x: %f | y: %f | z: %f | yaw: %f | pitch: %f | roll: %f",
        x, y, z, yaw, pitch, roll);

    std::vector<double> data_frame = {ms_time, x, y, z, yaw, pitch, roll};
    data.push_back(data_frame);

    path.header.stamp = timestamp;
    path.header.frame_id = "map";
    path.poses.push_back(pose);
    trajectory.publish(path);
}

std::ostream& savePath(std::ostream& output, std::vector<std::vector<double>>& path)
{
    output << "ms_time\tx_gm\ty_gm\tz_gm\tyaw\tpitch\troll\n";
    for (int i = 0; i < path.size(); i++)
    {
        if (path[i].size())
        {
            output << path[i][0];
        }
        for (int j = 1; j < path[i].size(); j++)
        {
            output << "\t" << path[i][j];
        }
        output << "\n";
    }
    return output;
}

/** Main node entry point. */
int main(int argc, char **argv)
{
    ros::init(argc, argv, "loam_path_extractor");

    ros::NodeHandle nh("~");
    nh.param<std::string>("output", output, "out.tsv");

    ROS_INFO("Got output file name: %s", output.c_str());

    tf2_ros::TransformListener tf_listener(tf_buffer);

    ros::Subscriber sub = nh.subscribe("/laser_odom_to_init", 1000, odometryCallback);

    trajectory = nh.advertise<nav_msgs::Path>("path", 1);

    ros::Rate loop_rate(10);

    ROS_INFO("Wait for the first odom message...");

    while ( ros::ok() && !got_first_message )
    {
        ros::spinOnce();
        loop_rate.sleep();
    }

    ROS_INFO("Got first odom message...");

    while ( ros::ok() && (ros::Time::now().toSec() - timestamp.toSec()) < timeout)
    {
        ros::spinOnce();
        loop_rate.sleep();
    }

    std::ofstream out_file(output);
    savePath(out_file, data);
    if (!out_file)
        std::cerr << "Encountered an error while writing result" << std::endl;
    else
        std::cout << "Path saved to " << output << std::endl;

    return 0;
}