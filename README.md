# AR3 Path Planner (ROS 2 Humble)

Egyszerű útvonaltervező és akadályelkerülő ROS 2 Humble csomag animált jármű megjelenítéssel.

## Szimuláció (RViz2)

![RViz Simulation](img/rviz_screenshot.png)

## Csomag tartalma

1. **`obstacle_generator_node`**: Véletlenszerű hengeres akadályokat generál és publikál a `/obstacles` topicra (`visualization_msgs/msg/MarkerArray`).
2. **`path_planner_node`**: Tervezett útvonalat generál az akadályok kikerülésével a `/planned_path` topicra (`nav_msgs/msg/Path`), valamint egy mozgó narancssárga gömb markert animál a pálya mentén a `/moving_vehicle` topicra (`visualization_msgs/msg/Marker`).

## Fordítás és futtatás

```bash
cd ~/ros2_ws
colcon build --packages-select maj_ar3_path_planner
source install/setup.bash
ros2 launch maj_ar3_path_planner planner.launch.py

### 2. Mérföldkő (v2.0) – Simított íves pálya és kanyarodó 3D járműmodell

A második verzióban a töréspontos elkerülést lágy, Gauss-görbe alapú taszító mező váltotta fel. A jármű az útvonal érintője alapján számított orientációval (`yaw`) fordul a kanyarokban, és egy kételemű 3D modellként (karosszéria + tető) jelenik meg a `/moving_vehicle` topicra.

![RViz Simulation v2.0](img/rviz_screenshot_v2.png)

**A 2. verzió főbb fejlesztései:**
* **Íves pályatervezés:** Sűrűbb mintavételezés (`dx = 0.08`) és Gauss-alapú akadályelkerülés a lágy S-kanyarokért.
* **Orientált 3D jármű:** A pálya irányába forduló, kételemű kisautó marker a `/moving_vehicle` topicra.
