# Studica Roboter

Dokumentation der Robotik-AG des DBG zum Roboter aus der [Studica RoboCup Smart Farming Collection](https://www.studica.com/robocup-smart-farming-collection). Wir haben das Set bei den RoboCup German Open in Nürnberg bekommen.

Unser Set enthält **keine Tiefenkamera und keinen LiDAR**. Die Aluminium-Bauteile und alle hier beschriebenen Komponenten sind vorhanden.

> **Autor:** Merlin Ortner · **Version:** 2.1  
> **Zielgruppe:** Schüler ab der 9. Jahrgangsstufe, Studierende, Maker

> [!NOTE]
> Der Software-Teil wurde im Dezember 2026 auf den aktuellen [Studica-ROS2-Treiber](https://github.com/Studica-Robotics/ROS2) umgeschrieben und am Roboter getestet:
> - **Funktioniert:** Treiber startet, IMU, Batteriespannung, Titan über CAN, alle vier Motoren drehen, Encoder zählen, Servos reagieren.
> - **Fahren mit `cmd_vel`:** Das Paket [`studica_cmdvel`](studica_cmdvel) in diesem Repo fährt den Roboter über `/cmd_vel`. Geradeausfahrt vorwärts ist am Roboter getestet, Kurven und Rückwärtsfahrt bitte beim ersten Einsatz mit aufgebocktem Roboter prüfen.
> - **Nicht geprüft:** Fahren mit Controller oder Webseite (die Zusatztools müssen erst für `cmd_vel` angepasst werden).

---

## Inhaltsverzeichnis

- [1. Hardware](#1-hardware)
  - [1.1 VMX (Raspberry Pi + VMX HAT)](#11-vmx-raspberry-pi--vmx-hat)
  - [1.2 Titan Quad (Motor Controller)](#12-titan-quad-motor-controller)
  - [1.3 Servo Block](#13-servo-block)
  - [1.4 Maverick Motor](#14-maverick-motor)
  - [1.5 Servo Motor](#15-servo-motor)
  - [1.6 Batterie](#16-batterie)
- [2. Software](#2-software)
  - [2.1 Betriebssystem](#21-betriebssystem)
  - [2.2 ROS2 (Robot Operating System)](#22-ros2-robot-operating-system)
  - [2.3 Treiber installieren](#23-treiber-installieren)
  - [2.4 Konfigurieren und starten](#24-konfigurieren-und-starten)
  - [2.5 Motoren und Servos ansteuern](#25-motoren-und-servos-ansteuern)
  - [2.6 Troubleshooting](#26-troubleshooting)

---

## 1. Hardware

Der Studica-Roboter basiert auf einer modularen Hardwarearchitektur, die für den Einsatz in schulischen und universitären Robotikprojekten entwickelt wurde. Im Zentrum steht ein **Raspberry Pi 4B**, erweitert durch das **VMX-Pi-Modul** als zentrale Rechen- und Schnittstelleneinheit. Die Motorsteuerung übernimmt der **Titan Quad Motor Controller**.

---

### 1.1 VMX (Raspberry Pi + VMX HAT)

Der VMX ist der Computer des Roboters. Er besteht aus:

- **Raspberry Pi 4B** – der eigentliche Einplatinencomputer
- **VMX-Pi HAT** – ein Aufsteckmodul (Hardware Attached on Top), das in die 40-Pin-Leiste des Pi gesteckt wird

Die Verbindung zum Titan Quad erfolgt über **CAN-Bus**. Dabei müssen die Kabel korrekt angeschlossen werden:

| Kabel | Farbe | Beschriftung am Anschluss |
|-------|-------|---------------------------|
| CAN Low | Grün | L = GRN = green |
| CAN High | Gelb | H = YEL = yellow |

**Stromversorgung:** Der VMX wird über den 12V-Connector des Titan Quad mit Strom versorgt.

**Anschlüsse am Raspberry Pi 4B:**

| Anschluss | Beschreibung |
|-----------|--------------|
| USB-C (1) | Direkte Stromversorgung (z. B. beim Arbeiten ohne Titan Quad) |
| Micro-HDMI (2 & 3) | Bis zu 2 Bildschirme (Adapter benötigt) |
| 3,5mm AV (4) | Audio- oder analoges Videosignal |
| USB-A 3.0 (3 & 4) | Schnelle Geräte (Webcams etc.) |
| USB-A 2.0 (1 & 2) | Einfache Geräte (Tastatur etc.) |
| Ethernet (5) | Netzwerkanbindung / SSH |

<img width="638" height="243" alt="image" src="https://github.com/user-attachments/assets/dc1cc331-94a7-49dd-b56f-d4ecc5b1679d" />

> [!NOTE]
> Das direkte Einbinden des Roboters in das Schulnetzwerk ist **nicht empfohlen**, da der Pi dann als Ubuntu-Server im Netzwerk auftritt und dieses belasten würde. Besser: eigener Router oder Laptop als Gateway (siehe [2.2](#22-ros2-robot-operating-system)).

Der Lüfter lässt sich durch Aus- bzw. Einstecken eines bestimmten Kabels am VMX ein- und ausschalten. Beim Auseinandernehmen des VMX auf die **Reihenfolge der Teile von oben nach unten** achten.

<img width="274" height="366" alt="image" src="https://github.com/user-attachments/assets/000285fa-0494-4933-85bc-3403716aaebe" />
<img width="280" height="374" alt="image" src="https://github.com/user-attachments/assets/a2c77f6c-2d3c-4f4f-a289-c4afa567aa35" />

---

### 1.2 Titan Quad (Motor Controller)
<img width="576" height="432" alt="image" src="https://github.com/user-attachments/assets/eb2cc13f-f4cb-4097-9870-35dfb63592f2" />

Der **Titan Quad** ist der Motor Controller des Roboters. Er:

- steuert die Kommunikation zwischen Software, Motoren und Sensoren
- versorgt den Servo Block und den Raspberry Pi mit Strom (Ausgänge 1 & 2)
- nimmt bis zu **zwei Batterien** gleichzeitig auf (Eingänge 3 & 4)

**Sicherungen (Fuses):** Für jeden Motor befindet sich eine eigene Sicherung auf dem Titan Quad (Positionen 5–10). Bei einem Kurzschluss löst die Sicherung aus (vergleichbar mit einer Haushaltssicherung). Der Fuse-Switch muss danach wieder mittig eingerastet werden, damit die Motoren wieder funktionieren.

---

### 1.3 Servo Block
<img width="4032" height="3024" alt="image" src="https://github.com/user-attachments/assets/09d6261b-6463-4540-bc24-95981d1ed160" />

Der **Servo Power Block** versorgt die Servo-Motoren mit Strom (12V vom Titan Quad) und steuert diese.

**Verkabelung der Servos:**

| Signal | Farbe |
|--------|-------|
| GND (–) | Schwarz |
| VCC (+) | Rot |
| Signal (S) | Weiß |

Die Servos werden mit dem **schwarzen Kabel nach oben** in den Servo Block gesteckt.

- **Output-Seite:** Servos einstecken (3-Pin-Connector)
- **Input-Seite:** 3-Pin-Kabel zum VMX-Pi in einen der Channels **12–21** (diese Nummer wird später in der [`params.yaml`](params.yaml) als `port` eingetragen)
<img width="576" height="432" alt="image" src="https://github.com/user-attachments/assets/929796ef-133b-4bd7-812e-3f67cfa44864" />

> [!CAUTION]
> Servos **nicht direkt in den VMX** stecken! Die höhere Spannung kann die Servos beschädigen. Immer den Servo Block als Zwischenstufe nutzen.

---

### 1.4 Maverick Motor
<img width="3024" height="3189" alt="image" src="https://github.com/user-attachments/assets/9b03c449-3dfd-429d-a61d-4332c7207774" />

Der Roboter nutzt bis zu **vier Maverick-Motoren** zum Antrieb der Räder.

**Verkabelung:**

Es gibt zwei Kabeltypen pro Motor:

- **Stromkabel** (dick, rot & schwarz) → in die Seite des Titan Quad, nach Farben zuordnen
- **Encoder-Kabel** → in die obere Reihe des Titan Quad (beschriftet mit `ENC`)

Farbzuordnung der Encoder-Kabel:

| Signal | Farbe |
|--------|-------|
| + (VCC) | Rot |
| A | Blau |
| – (GND) | Schwarz |
| B | Gelb |
<img width="400" height="300" alt="image" src="https://github.com/user-attachments/assets/299d9087-05f3-47e0-b859-c348ef4b35e1" />

> [!TIP]
> Der Encoder-Stecker passt auch **um 180° verdreht**. Dann dreht sich der Motor trotzdem normal, der Encoder zählt aber nichts (bei uns lag der Fehler genau daran, siehe [Troubleshooting](#encoder-zählt-nicht-immer-0)). Die Beschriftung `+ A – B` auf dem Titan Quad zeigt die richtige Richtung. Einen Schaden hatte die falsche Polung bei uns nicht.

<img width="234" height="313" alt="image" src="https://github.com/user-attachments/assets/228c9bac-c51d-4ee5-9ac5-9908735ef657" />

---

### 1.5 Servo Motor
<img width="3024" height="4032" alt="image" src="https://github.com/user-attachments/assets/ef22dacb-ad39-4168-80b6-9e7fbdc27ba5" />

Im Set sind **sechs Servos** enthalten: **3× Torque** und **3× Fast**.

| Eigenschaft | Torque Servo | Fast Servo |
|-------------|-------------|------------|
| Gear Ratio | 1:67 | 1:300 |
| No Load Speed | 0,25 s/60° (40 RPM) @ 4,8V · 0,2 s/60° (50 RPM) @ 6V | 0,057 s/60° (175 RPM) @ 4,8V · 0,046 s/60° (217 RPM) @ 6V |
| Stall Torque | 180,85 oz-in @ 4,8V · 300 oz-in @ 6V | 47,2 oz-in @ 4,8V · 69,5 oz-in @ 6V |

**Wann welchen Typ verwenden?**

- **Torque** → hohe Last, langsame Bewegung (z. B. Greifer)
- **Fast** → geringe Last, schnelle Bewegung (z. B. Kameraschwenk)

> Beide Servo-Typen haben einen **Drehbereich von 300°** (–150° bis +150°) und fahren in unserer Konfiguration eine feste Position an (`type: "standard"`). Der Fast-Servo hat durch die Getriebeübersetzung einen real größeren Drehbereich.

---

### 1.6 Batterie

Das Set enthält **zwei 12V 3.000mAh NiMH-Akkus**.

- Es lässt sich jeweils **nur einer gleichzeitig aufladen**
- Volladung erkennbar an der **grünen LED am Netzteil**
- Am Titan Quad lassen sich **bis zu zwei Akkus gleichzeitig anschließen**

**Akkuwechsel ohne Neustart:** Wenn der Akku zur Neige geht (erkennbar an nachlassender Motor-Reaktion), zunächst den **vollen Akku anschließen**, dann erst den leeren abziehen. So bleibt das System am Laufen.

> [!WARNING]
> **Sicherheitshinweis Akku:** Nur mit dem mitgelieferten Netzteil laden! Den Akku nicht durchstechen oder beschädigen. Bei ungewöhnlicher Erhitzung sofort eine Lehrkraft benachrichtigen und den Akku sicher ablegen.

---

## 2. Software

### 2.1 Betriebssystem

Das Betriebssystem liegt auf der **Micro-SD-Karte im VMX-Pi**. Der Treiber braucht **Ubuntu 22.04** mit **ROS2 Humble** und die Hardware-Bibliothek des VMX (**VMX HAL**). Es gibt zwei Wege:

**A) Unser fertiges Minimal-Image (empfohlen, ohne Monitor)**

Ubuntu Server 22.04 (64-Bit, ohne Desktop) mit ROS2 Humble (`ros-base`), VMX HAL und fertig gebautem Studica-Treiber unter `~/studica_ws`. Es steht bei den [Releases](https://github.com/DBG-Robots/Studica_Robot/releases) dieses Repositories.

- Benutzer `vmx`, Passwort `password` (nach dem ersten Login mit `passwd` ändern!)
- SSH ist aktiv, der Rechnername ist `studica`
- Das Image ist `.img.xz` komprimiert und wird mit dem [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (Gerät: Raspberry Pi 4, „Eigenes Image“) auf die SD-Karte geschrieben. Die Karte wird beim ersten Start automatisch auf ihre volle Größe erweitert.
- Der erste Start dauert etwas länger, weil Systemdienste eingerichtet werden (SSH-Schlüssel, Netzwerk). Danach sollte er nur noch etwa 20 Sekunden brauchen (der 2-Minuten-Wartedienst ist abgeschaltet).

> [!WARNING]
> Dieses Image wurde aus dem getesteten Roboter-System erzeugt, aber **noch nicht selbst auf einer frischen SD-Karte gestartet**. Wer es als Erster flasht: bitte eine Rückmeldung per Issue oder Pull Request.

**B) Offizielles Studica-Image**

Auf dem Image von Studica ist die VMX HAL schon installiert:

➤ [Studica: VMX OS Images](https://learn.studica.com/docs/ws/vmx/os-images) (Image „RT Kernel Enabled ROS2 Ubuntu OS Image for VMX“, Benutzer `vmx`, Passwort `password`)

Das Image mit dem Raspberry Pi Imager oder [Balena Etcher](https://etcher.balena.io/) auf die SD-Karte flashen (SD-Karten-Reader nötig). Für die erste Einrichtung Monitor, Tastatur und Maus anschließen, da das Netzwerk noch nicht eingerichtet ist.

> [!WARNING]
> Ein normales Ubuntu 22.04 (z. B. Ubuntu Server) reicht **nicht**: Die VMX HAL fehlt dort, und der Treiber lässt sich nicht bauen (`VMXPi.h: No such file or directory`). Die öffentliche [Paketquelle von Kauai Labs](https://www.kauailabs.com/apt/) enthält sie nur für 32-Bit (`armhf`), ROS2 Humble braucht hier 64-Bit. Wer ein eigenes Image baut, muss die Dateien aus `/usr/local/lib/vmxpi` und `/usr/local/include/vmxpi` vom Studica-Image kopieren, danach `sudo ldconfig` ausführen (Eintrag `/usr/local/lib/vmxpi` in `/etc/ld.so.conf.d/`). In `/boot/firmware/config.txt` müssen `dtparam=i2c_arm=on` und `dtparam=spi=on` stehen.

Das Skript [`scripts/build-image.sh`](scripts/build-image.sh) erzeugt aus einem laufenden Roboter-Pi wieder ein solches Image.

---

### 2.2 ROS2 (Robot Operating System)

**ROS2** (Robot Operating System 2) ist kein klassisches Betriebssystem, sondern eine Sammlung von Libraries und Tools zur Robotersteuerung. Programme (**Nodes**) tauschen Nachrichten über benannte Kanäle (**Topics**) aus. Um einen Motor zu drehen, schickt man also eine Zahl an das passende Topic.

#### Verbindung zum Roboter per SSH

**Empfohlenes Netzwerk-Setup (ohne Schul-Router):**

Unter den LAN-Einstellungen des Laptops → IPv4 → `Shared to other computers` aktivieren. Dadurch bekommt der Pi automatisch eine eigene IP, und der Laptop teilt seine Internetverbindung.

Alternativ: Eigenen Router verwenden (nicht im Schulnetzwerk!).

**IP des Raspberry Pi über das LAN-Kabel finden (mit nmap)**

Dafür braucht es keinen Monitor. Roboter einschalten, per LAN-Kabel mit dem Laptop verbinden (mit `Shared to other computers`, siehe oben) und etwa eine Minute warten.

1. nmap auf dem Laptop installieren (Ubuntu; für Windows gibt es den [Installer](https://nmap.org/download.html)):

   ```bash
   sudo apt install nmap
   ```

2. Die eigene IP am LAN-Anschluss nachschauen:

   ```bash
   ip -4 addr
   ```

   Der LAN-Anschluss heißt meist `eth0` oder beginnt mit `en`. Bei geteilter Verbindung steht dort normalerweise `10.42.0.1/24`.

3. Das Netzwerk durchsuchen:

   ```bash
   sudo nmap -sn 10.42.0.0/24
   ```

   Falls in Schritt 2 eine andere Adresse stand, die letzte Zahl durch `0` ersetzen, z. B. `192.168.137.0/24` bei geteilter Verbindung unter Windows.

4. In der Liste tauchen der Laptop selbst (`10.42.0.1`) und der Roboter auf. Der Roboter ist der andere Eintrag, meist mit dem Zusatz `Raspberry Pi` hinter der MAC-Adresse:

   ```
   Nmap scan report for 10.42.0.100
   Host is up (0.00050s latency).
   MAC Address: DC:A6:32:XX:XX:XX (Raspberry Pi Trading)
   ```

**Alternativ mit Monitor** am Roboter:

```bash
hostname -I
```

Je nach Verbindungsart:
- LAN → IP beginnt mit `10.xx.xx.xx`
- WLAN → IP beginnt mit `192.168.xxx.xxx`

**Verbindung herstellen:**

```bash
ssh vmx@<IP-Adresse>
# Beispiel: ssh vmx@10.42.0.100
```

---

### 2.3 Treiber installieren

Alle Befehle auf dem Pi ausführen. Die Installation ist nur einmal nötig.

**1. Abhängigkeiten installieren**

```bash
sudo apt update
sudo apt install -y ros-humble-rclcpp ros-humble-rclcpp-components ros-humble-sensor-msgs ros-humble-geometry-msgs ros-humble-std-msgs ros-humble-rmw-cyclonedds-cpp ros-humble-joy
```

**2. Treiber herunterladen und die Hardware-Bibliothek bauen**

```bash
git clone https://github.com/Studica-Robotics/ROS2.git ~/studica_ws
cd ~/studica_ws/drivers
make
sudo make install
```

**3. Terminal einrichten**

```bash
echo 'source /opt/ros/humble/setup.bash' >> ~/.bashrc
echo '[ -f ~/studica_ws/install/setup.bash ] && source ~/studica_ws/install/setup.bash' >> ~/.bashrc
echo 'export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp' >> ~/.bashrc
source ~/.bashrc
```

**4. Paket bauen**

```bash
cd ~/studica_ws
colcon build --packages-select studica_control
source ~/.bashrc
```

**5. Hardware-Rechte vergeben**

```bash
./scripts/setup_permissions.sh
```

Danach muss nichts mehr mit `sudo su` gestartet werden.

> [!NOTE]
> Beim fertigen Minimal-Image (siehe [2.1](#21-betriebssystem)) sind alle fünf Schritte schon erledigt. Der Treiber lässt sich direkt starten. Bei Schritt 2 (`sudo make install`) und 5 braucht es ein echtes Terminal, weil `sudo` nach dem Passwort fragt.

---

### 2.4 Konfigurieren und starten

Welche Bauteile der Treiber benutzt, steht in einer `params.yaml`. In diesem Repository liegt eine [Vorlage für unseren Roboter](params.yaml) mit vier Motoren, zwei Servos und dem eingebauten Lagesensor (IMU).

Auf den Pi laden:

```bash
curl -fsSL -o ~/params.yaml https://raw.githubusercontent.com/DBG-Robots/Studica_Robot/main/params.yaml
```

Die Servo-Ports (`port`) an die eigene Verkabelung anpassen, dann den Treiber starten:

```bash
ros2 launch studica_control studica_launch.py params_file:=$HOME/params.yaml
```

Alle weiteren Sensoren und Optionen stehen in der [Dokumentation von Studica](https://github.com/Studica-Robotics/ROS2#component-reference).

---

### 2.5 Motoren und Servos ansteuern

Während der Treiber läuft, ein zweites Terminal öffnen (per SSH).

#### Motoren

Jeder der vier Motoren hat ein eigenes Topic, `/titan0/m_0/cmd` bis `/titan0/m_3/cmd`. Der Wert liegt zwischen `-1.0` (voll rückwärts) und `1.0` (voll vorwärts).

Bei unserem Roboter gehören die Motoren zu diesen Rädern (Kabel wie in [1.4](#14-maverick-motor) angeschlossen, `params.yaml` unverändert):

| Topic | Rad |
|---|---|
| `m_0` | vorne rechts |
| `m_1` | hinten rechts |
| `m_2` | vorne links |
| `m_3` | hinten links |

Die Zuordnung hängt von der Verkabelung am Titan Quad ab und sollte nach einem Umbau neu geprüft werden.

> [!CAUTION]
> Ein Motor läuft so lange weiter, bis ein neuer Wert kommt. Den Roboter beim Testen **aufbocken**, sodass die Räder in der Luft sind.

```bash
# Motor 0 mit 20 % drehen
ros2 topic pub --once /titan0/m_0/cmd std_msgs/msg/Float64 "{data: 0.2}"

# Motor 0 stoppen
ros2 topic pub --once /titan0/m_0/cmd std_msgs/msg/Float64 "{data: 0.0}"

# Drehzahl anzeigen
ros2 topic echo /titan0/m_0/rpm
```

#### Servos

Der Winkel wird in Grad angegeben (`-150` bis `150`):

```bash
ros2 topic pub --once /servo1/cmd std_msgs/msg/Float64 "{data: 45.0}"
```

> [!CAUTION]
> Der Treiber hat **keine einstellbaren Grenzen** für Servos, nur das feste Limit von ±150°. `0°` ist die Mitte des Servos, aber nicht unbedingt die Mitte des Mechanismus daran. Wenn ein Servo gegen einen mechanischen Anschlag fährt, steht er unter Dauerlast und kann Servo oder Aufbau beschädigen. Beim ersten Test deshalb mit **kleinen Winkeln** (z. B. ±10°) starten und beobachten, in welche Richtung er sich bewegt. Den Servo nicht von Hand gegen sein Getriebe bewegen. Zum Entlasten den Treiber beenden, dann bekommt der Servo kein Signal mehr.

#### Fahren mit Controller oder Webseite

Der Studica-Treiber nimmt keine Fahrbefehle auf `/cmd_vel` entgegen. Er kann zwar Gamepad-Eingaben in `/cmd_vel` umwandeln, fährt damit aber nicht. Dafür gibt es in diesem Repo das Paket [`studica_cmdvel`](studica_cmdvel).

Unsere früheren Zusatztools ([FlaskRobotControl](https://github.com/Merlin2LmmL/FlaskRobotControl), [joy-to-twist](https://github.com/Merlin2LmmL/joy-to-twist)) wurden für die alte Treiberversion geschrieben und müssen auf `cmd_vel` angepasst werden. [servo-helpers](https://github.com/Merlin2LmmL/servo-helpers) wird nicht mehr benötigt, weil Servos jetzt direkt ein Topic haben.

#### Encoder auslesen

Mit laufendem Treiber:

```bash
ros2 topic echo /titan0/m_0/encoder
```

Der Wert ist die gefahrene Strecke in Metern (Ticks × `dist_per_tick`). Ein Rad von Hand drehen muss den Wert ändern. Die Drehzahl auf `/titan0/m_0/rpm` ist bei uns nur begrenzt brauchbar, sie blieb bei verschiedenen Stärken auf demselben Wert hängen. Zum Rechnen deshalb die Encoder-Werte nehmen.

#### Fahren mit `cmd_vel` (`studica_cmdvel`)

Der Node nimmt `geometry_msgs/Twist` auf `/cmd_vel` entgegen (`linear.x` in m/s, `angular.z` in rad/s, positiv = Linkskurve) und steuert die vier Motoren eines Skid-Steer-Roboters. Er spricht den Titan **direkt** über die VMX-Bibliothek an, ohne den `studica_control`-Treiber.
> [!IMPORTANT]
> Es darf nur **ein** Programm auf die VMX zugreifen. Während `studica_cmdvel` läuft, darf der `studica_control`-Treiber **nicht** laufen. IMU, Batteriewert und Servos sind in dieser Zeit nicht verfügbar. Für Servos den Treiber stattdessen allein starten.

Einrichten (einmalig, auf dem Roboter; das Paket liegt in diesem Repo und ist im Minimal-Image noch nicht enthalten):

```bash
git clone https://github.com/DBG-Robots/Studica_Robot.git ~/Studica_Robot
```

```bash
cp -r ~/Studica_Robot/studica_cmdvel ~/studica_ws/src/ && cd ~/studica_ws && colcon build --packages-select studica_cmdvel
```

Die VMX-Bibliothek braucht Root. Wie beim Treiber bekommt das Programm dafür über eine `sudoers`-Regel Root-Rechte ohne Passwort (in einem echten Terminal ausführen, dort wird nach dem Passwort gefragt):

```bash
echo "$USER ALL=(ALL) SETENV: NOPASSWD: $HOME/studica_ws/install/studica_cmdvel/lib/studica_cmdvel/cmd_vel_node" | sudo tee /etc/sudoers.d/studica_cmdvel
```

Starten und von einem zweiten Terminal aus fahren (Roboter zuerst **aufbocken**):

```bash
ros2 launch studica_cmdvel cmdvel_launch.py
```

```bash
ros2 topic pub -r 10 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2}}"
```

Der Node stoppt die Motoren selbst, wenn 0,5 s lang kein `cmd_vel` mehr kommt, und beim Beenden. Die Encoder-Zähler stehen auf `/encoder_ticks` (`Int32MultiArray`, Reihenfolge `m_0` bis `m_3`, Vorwärtsfahrt zählt positiv, die Zähler laufen seit dem Einschalten des Titan weiter).

Einstellungen in [`studica_cmdvel/config/cmdvel.yaml`](studica_cmdvel/config/cmdvel.yaml):

| Parameter | Bedeutung |
|---|---|
| `left_motors`, `right_motors` | Welche Motoren auf welcher Seite sitzen (bei uns links `2, 3`, rechts `0, 1`) |
| `invert_left`, `invert_right` | Dreht eine Seite bei positivem Wert rückwärts, auf `true` setzen. Bei uns: links `false`, rechts `true` |
| `max_linear` | Geschwindigkeit in m/s bei voller Stärke. **Schätzwert**, am Roboter nachmessen |
| `track_width` | Abstand zwischen linken und rechten Rädern in m. **Schätzwert**, nachmessen |
| `timeout` | Sekunden ohne `cmd_vel`, danach Stopp |

Die Richtungen am besten mit aufgebocktem Roboter prüfen: bei `linear.x: 0.2` müssen alle vier Räder nach vorne drehen, sonst die Seite in der Datei invertieren (nach Änderung mit `colcon build` neu bauen). Das Paket gilt nur für Skid-Steer-Roboter. Es regelt nicht über die Encoder, die Geschwindigkeit ist eine Motorstärke, die aus `max_linear` umgerechnet wird.

---

### 2.6 Troubleshooting

#### Treiber startet nicht / fragt nach einem Passwort

Das Rechte-Skript noch einmal ausführen:

```bash
cd ~/studica_ws
./scripts/setup_permissions.sh
```

#### `ros2 topic list` zeigt die Topics nicht

In jedem Terminal muss CycloneDDS aktiv sein. Mit `echo $RMW_IMPLEMENTATION` prüfen, es sollte `rmw_cyclonedds_cpp` ausgegeben werden (siehe [2.3](#23-treiber-installieren), Schritt 3).

#### Keine Verbindung per SSH

- Prüfen, ob Roboter und Laptop im gleichen Netzwerk sind
- IP mit `hostname -I` am Roboter kontrollieren (Monitor anschließen)
- Falls kein Router vorhanden: Laptop-LAN-Einstellung auf `Shared to other computers` setzen

#### Der Pi braucht zwei Minuten zum Booten

Bei Ubuntu Server wartet der Dienst `systemd-networkd-wait-online` auf alle Netzwerkschnittstellen, auch auf ungenutzte (WLAN), und hält den Start etwa 2 Minuten auf. Abschalten:

```bash
sudo systemctl mask systemd-networkd-wait-online.service
```

Im fertigen Minimal-Image ist das schon erledigt. Mit `systemd-analyze blame` lassen sich weitere Bremsen finden.

#### Der Laptop sieht den Roboter am LAN-Kabel nicht

Zeigt `ip link` bei dem LAN-Anschluss des Laptops `NO-CARRIER`, obwohl das Kabel steckt und der Pi läuft, hilft es manchmal, den Netzwerktreiber neu zu laden (bei Realtek-Chips, hier `r8169`):

```bash
sudo modprobe -r r8169; sudo modprobe r8169
```

#### Encoder zählt nicht (immer `0`)

Der Titan sendet die Encoder-Werte auch ohne angeschlossene Encoder, nur bleiben sie `0`. Das ist ein Kabelproblem, kein Treiberfehler. Bei uns waren die Encoder-Stecker um 180° verdreht eingesteckt (Farben genau umgekehrt zu der Tabelle in [1.4](#14-maverick-motor)), die Motoren drehten trotzdem. Stecker richtig herum (`+` = Rot, `A` = Blau, `–` = Schwarz, `B` = Gelb) und fest einstecken. Danach zählten alle vier Encoder.

#### Motoren laufen ruckelig oder bleiben stehen

Prüfen, ob noch ein alter Node läuft, der auf die Motor-Topics schreibt (zum Beispiel ein vergessenes `ros2 topic pub` oder ein früherer Test-Node). Er schickt dauernd eigene Werte (oft `0`) dazwischen:

```bash
ps aux | grep -E "topic pub|cmd_vel"
```

Nach dem Beenden eines Tests sicherstellen, dass nichts weiterläuft.
#### Motor dreht sich nicht

- Stromkabel am Titan Quad prüfen (nach Farben zuordnen)
- Sicherung (Fuse) am Titan Quad prüfen → ggf. Fuse-Switch wieder einrasten
- Prüfen, ob die CAN-Kabel zwischen VMX und Titan Quad richtig stecken

---

## Contributing

Verbesserungen und Korrekturen sind willkommen, einfach einen Pull Request öffnen. Lizenz: [MIT](LICENSE).
