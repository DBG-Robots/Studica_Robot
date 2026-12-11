cmake_minimum_required(VERSION 3.8)
project(studica_cmdvel)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_msgs REQUIRED)

# VMX-HAL (aus dem Studica-Image bzw. unserem Minimal-Image)
set(VMX_INCLUDE /usr/local/include/vmxpi)
set(VMX_LIB /usr/local/lib/vmxpi)

add_executable(cmd_vel_node src/cmd_vel_node.cpp)
target_include_directories(cmd_vel_node PRIVATE ${VMX_INCLUDE})
target_link_directories(cmd_vel_node PRIVATE ${VMX_LIB})
target_link_libraries(cmd_vel_node vmxpi_hal_cpp rt pthread atomic)
ament_target_dependencies(cmd_vel_node rclcpp geometry_msgs std_msgs)

install(TARGETS cmd_vel_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

ament_package()
