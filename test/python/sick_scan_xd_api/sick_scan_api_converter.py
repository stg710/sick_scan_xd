#
# Data conversion utilities for sick_scan_api
#
import ctypes
import math
import numpy as np
import os
import sys
import sick_scan_api
from sick_scan_api import *

__ROS_VERSION = os.getenv("ROS_VERSION")
if __ROS_VERSION is None:
    __ROS_VERSION = 0
else:
    __ROS_VERSION = int(__ROS_VERSION)
if __ROS_VERSION == 2:
    from rclpy.duration import Duration
from std_msgs.msg import ColorRGBA
from geometry_msgs.msg import Point
from sensor_msgs.msg import PointCloud2, PointField
from visualization_msgs.msg import Marker, MarkerArray

# Convert a cartesian SickScanPointCloudMsg to ros sensor_msgs.msg.PointCloud2
def SickScanApiConvertPointCloudToROS(api_pointcloud):
    
    if __ROS_VERSION == 0:
        print("## ERROR: SickScanApiConvertPointCloudToROS not implemented (ROS_VERSION = {})".format(__ROS_VERSION))
        return None
    # Copy pointcloud header and dimensions
    ros_pointcloud = PointCloud2()
    if __ROS_VERSION == 2:
        ros_pointcloud.header.stamp.sec = api_pointcloud.header.timestamp_sec
        ros_pointcloud.header.stamp.nanosec = api_pointcloud.header.timestamp_nsec
    ros_pointcloud.header.frame_id = ctypesCharArrayToString(api_pointcloud.header.frame_id)
    ros_pointcloud.width = api_pointcloud.width
    ros_pointcloud.height = api_pointcloud.height
    ros_pointcloud.is_bigendian = (api_pointcloud.is_bigendian > 0)
    ros_pointcloud.is_dense = (api_pointcloud.is_dense > 0)
    ros_pointcloud.point_step = api_pointcloud.point_step
    ros_pointcloud.row_step = api_pointcloud.row_step
    
    # Copy pointcloud fields
    num_fields = api_pointcloud.fields.size
    msg_fields_buffer = api_pointcloud.fields.buffer
    ros_pointcloud.fields =  [PointField()] * num_fields
    for n in range(num_fields):
        ros_pointcloud.fields[n] = PointField(name = ctypesCharArrayToString(msg_fields_buffer[n].name), offset = msg_fields_buffer[n].offset, datatype = msg_fields_buffer[n].datatype, count = msg_fields_buffer[n].count)
    
    # Copy pointcloud data
    cloud_data_buffer_len = (ros_pointcloud.row_step * ros_pointcloud.height) # length of cloud data in byte
    assert(api_pointcloud.data.size == cloud_data_buffer_len)
    cloud_data_buffer = bytearray(cloud_data_buffer_len)
    for n in range(cloud_data_buffer_len):
        cloud_data_buffer[n] = api_pointcloud.data.buffer[n]
    cloud_data = np.frombuffer(cloud_data_buffer, dtype = np.uint8, count = cloud_data_buffer_len)
    
    ros_pointcloud.data = cloud_data.tostring()
    return ros_pointcloud

# Convert SickScanVisualizationMarkerBuffer to ros visualization_msgs.msg.MarkerArray
def SickScanApiConvertMarkerArrayToROS(sick_markers):

    if __ROS_VERSION == 0:
        print("## ERROR: SickScanApiConvertPointCloudToROS not implemented (ROS_VERSION = {})".format(__ROS_VERSION))
        return None
    ros_marker = MarkerArray()
    for n in range(sick_markers.size):
        sick_marker = sick_markers.buffer[n]
        marker = Marker()
        # Copy marker
        if __ROS_VERSION == 2:
            marker.header.stamp.sec = sick_marker.header.timestamp_sec
            marker.header.stamp.nanosec = sick_marker.header.timestamp_nsec
            # marker.lifetime = Duration(seconds = sick_marker.lifetime_sec, nanoseconds = sick_marker.lifetime_nsec)
        marker.header.frame_id = ctypesCharArrayToString(sick_marker.header.frame_id)
        marker.ns= ctypesCharArrayToString(sick_marker.ns)
        marker.id = sick_marker.id
        marker.type = sick_marker.type
        marker.action = sick_marker.action
        marker.pose.position.x = sick_marker.pose_position.x
        marker.pose.position.y = sick_marker.pose_position.y
        marker.pose.position.z = sick_marker.pose_position.z
        marker.pose.orientation.x = sick_marker.pose_orientation.x
        marker.pose.orientation.y = sick_marker.pose_orientation.y
        marker.pose.orientation.z = sick_marker.pose_orientation.z
        marker.pose.orientation.w = sick_marker.pose_orientation.w
        marker.scale.x = sick_marker.scale.x
        marker.scale.y = sick_marker.scale.y
        marker.scale.z = sick_marker.scale.z
        marker.color.r = sick_marker.color.r
        marker.color.g = sick_marker.color.g
        marker.color.b = sick_marker.color.b
        marker.color.a = sick_marker.color.a
        marker.frame_locked = (sick_marker.frame_locked > 0)
        marker.text = ctypesCharArrayToString(sick_marker.text)
        marker.mesh_resource = ctypesCharArrayToString(sick_marker.mesh_resource)
        marker.mesh_use_embedded_materials = (sick_marker.mesh_use_embedded_materials > 0)
        for m in range(sick_marker.points.size):
            sick_point = sick_marker.points.buffer[m]
            ros_point = Point(x = sick_point.x, y = sick_point.y, z = sick_point.z)
            marker.points.append(ros_point)
        for m in range(sick_marker.colors.size):
            sick_color = sick_marker.colors.buffer[m]
            ros_color = ColorRGBA(r = sick_color.r, g = sick_color.g, b = sick_color.b, a = sick_color.a)
            marker.colors.append(ros_color)
        ros_marker.markers.append(marker)
    return ros_marker
