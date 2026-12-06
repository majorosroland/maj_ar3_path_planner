# AR3 Path Planner (ROS 2 Humble)

Ez a projekt egy valós idejű, dinamikus akadálykerülő útvonaltervező és járműszimulációs csomag, amely **ROS 2 Humble** környezetben, C++ nyelven valósul meg, **RViz2** 3D vizualizációval.

## Rendszerarchitektúra és ROS 2 Node-ok

A csomag moduláris felépítésű, és az alábbi fő komponensekből épül fel:

* **`obstacle_generator_node` (Akadálygenerátor):** Szimulált környezeti akadályokat (hengereket) hoz létre véletlenszerű koordinátákon, és publikálja őket a `/obstacles` topicra (`visualization_msgs/msg/MarkerArray`).
* **`path_planner_node` (Útvonaltervező és járműmodell):** Feliratkozik az akadályok helyzetére, kiszámítja az ütközésmentes pályát a `/planned_path` topicra (`nav_msgs/msg/Path`), majd egy belső időzítő segítségével valós időben mozgatja a járművet a `/moving_vehicle` topicra (`visualization_msgs/msg/Marker`).
* **`planner.launch.py` (Indítófájl):** Egyetlen paranccsal elindítja mindkét C++ node-ot, valamint betölti az előre konfigurált RViz2 munkakörnyezetet (`config/planner.rviz`).

---

## Fejlesztési mérföldkövek

### 1. Mérföldkő (v1.0) – Alap útvonaltervezés és mozgó gömb marker

Az első fejlesztési fázis célja a teljes ROS 2 kommunikációs lánc (publisher-subscriber architektúra) felépítése és egy alapvető akadályelkerülő algoritmus működésének igazolása volt.

**Műszaki megvalósítás és jellemzők:**
* **Durva mintavételezés és lineáris elkerülés:** A tervező `dx = 0.2` méteres lépésközzel halad végig a pálya hossztengelyén. Amennyiben egy henger az útvonal közelébe esik, egy egyszerű, szakaszonként lineáris kitéréssel módosítja az oldalsó (`y`) koordinátát, ami jól látható töréspontokat eredményez.
* **Alapvető jármű-vizualizáció:** A tervezett pályapontokon egy 20 Hz-es időzítő léptet végig egy egyszínű, narancssárga gömböt (`SPHERE` marker). Ebben a verzióban a jármű még nem rendelkezik irányítottsággal (orientációval).

![RViz Simulation v1.0](img/rviz_screenshot.png)

---

### 2. Mérföldkő (v2.0) – Simított íves pálya és kanyarodó 3D kisautó

A második mérföldkőben a szögletes, hirtelen irányváltásokkal járó pályát kinematikailag sokkal kedvezőbb, folytonos ívű útvonal váltotta fel, a jármű pedig valósághűbb megjelenést és mozgást kapott.

**Műszaki fejlesztések:**
* **Gauss-görbe alapú íves pályatervezés:** A mintavételezési sűrűséget `dx = 0.08` méterre finomítottuk. Az akadályok körül egy folytonos, haranggörbe-szerű (Gauss-függvény alapú) taszító mező gondoskodik a lágy S-kanyarokról, kiküszöbölve az éles töréspontokat.
* **Orientáció (`yaw`) számítása:** Minden útvonalpontban kiszámítjuk a pálya érintőjének irányszögét (`atan2(dy, dx)`), és kvaternió formájában átadjuk a járműnek, így az valósághűen elfordul a kanyarokban.
* **Összetett 3D járműmodell:** A gömb markert egy kételemű, `CUBE` típusú markerekből összeállított kisautó modell (piros karosszéria és sötét utastér/tető) váltotta fel a `/moving_vehicle` topicra.

![RViz Simulation v2.0](img/rviz_screenshot_v2.png)

---

### 3. Mérföldkő (v3.0) – Bővített 32 méteres szlalom pálya és nagyobb kitérésű kanyarok

A harmadik verzióban a tervező horizontját és az akadálymező sűrűségét megnöveltük a látványosabb, összetettebb manőverek érdekében:
* **Hosszabb tervezési horizont:** A pálya hossza 20 méterről **32 méterre** (`x <= 32.0`) nőtt.
* **Sűrűbb akadálymező:** Az akadályok számát 15-ről **22-re** emeltük a pálya középvonalában (`y ∈ [-5.5, 5.5]`).
* **Intenzívebb kitérés:** Szélesebb érzékelési zónával (`2.6 m`) és nagyobb oldalsó kitéréssel (`2.1 m`) mély S-kanyarok jönnek létre.

![RViz Simulation v3.0](img/rviz_screenshot_v3.png)

---

### Szimuláció működés közben (Videó)

https://github.com/majorosroland/maj_ar3_path_planner/raw/main/img/demo.mp4

---

## Fordítás és futtatás

A csomag fordításához és elindításához WSL2 (Ubuntu 22.04) és ROS 2 Humble környezetben futtasd az alábbi parancsokat:

```bash
cd ~/ros2_ws
source /opt/ros/humble/setup.bash
colcon build --packages-select maj_ar3_path_planner
source install/setup.bash
ros2 launch maj_ar3_path_planner planner.launch.py
```

---

## Algoritmus részlet (C++)

A Gauss-görbe alapú íves pályatervezés magja a `path_planner_node.cpp` fájlból:

```cpp
double influence = std::exp(-(dx * dx) / (2.0 * 1.1 * 1.1));
y += ((obs_y >= y) ? -1.35 : 1.35) * influence;
```

## AI-eszközök használata

A dokumentáció (`README.md`) és a C++ forrásfájlok (`path_planner_node.cpp`, `obstacle_generator_node.cpp`) a Google Gemini segítségével készültek.
