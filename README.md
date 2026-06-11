# ESP32-S3 Infrared Thermal Detection System

This project is an integrated high-precision thermal imaging measurement and monitoring system based on the **ESP32-S3** microcontroller and the **MLX90640** Far-Infrared (FIR) thermal sensor array. The system communicates via I2C at 400kHz to retrieve 32x24 pixel temperature frames at a rate of 8Hz. It executes multi-stage mathematical compensations and double-channel quantization encoding locally before broadcasting the processed binary payload via MQTT to a backend for real-time visualization and analytics. Additionally, the system provides a secure HTTPS Web Server (for credential configuration and OTA updates), a UART CLI interface, and automated settings synchronization using a remote configuration server.

The primary objective of this system is to identify, track, and count human thermal targets within the field of view.

---

## 1. Hardware Architecture & Technical Specifications

The core architecture consists of an Espressif ESP32-S3 system-on-chip interfaced with a Melexis MLX90640 sensor.

### 1.1 Core Processor: Espressif ESP32-S3
* **Processing Capabilities**:
  * Dual-core Xtensa 32-bit LX7 microprocessor running at up to 240 MHz.
  * 512 KB internal SRAM and 384 KB ROM, with external SPI Flash and PSRAM support.
  * Vector Instruction Extensions that accelerate convolutional and matrix calculations, reducing the overhead of processing thermal sensor calibrations and pixel mapping.
* **Wireless Connections**:
  * 2.4 GHz Wi-Fi (802.11 b/g/n) supporting up to 150 Mbps bandwidth.
  * Bluetooth 5.0 (LE) with Long Range and Mesh network capabilities.
* **Hardware Security**: Integrated hardware cryptographic engines for AES, SHA, and RSA, alongside a true hardware Random Number Generator (RNG), providing a secure environment for TLS/HTTPS connections.

### 1.2 Thermal Sensor: Melexis MLX90640
* **Spatial Resolution**: 32x24 pixel thermopile array (768 measurement points total) to detect spatial thermal gradients.
* **Physics & Operation**: The sensor array absorbs far-infrared radiation in the 8 to 14 $\mu m$ spectral range, converting heat energy into microscopic voltage drops. These voltages are digitized by an internal 16-bit ADC.
* **EEPROM Calibration**: Every sensor is individually calibrated at the factory. Calibration constants (including sensitivity, offset coefficients, gain parameters, and ambient temperature drift coefficients) are written into a built-in **EEPROM**. Upon boot, the ESP32-S3 reads this 832-byte EEPROM to construct the calibration equations.
* **Interface & Setup**:
  * **I2C Pin Definitions**: SDA connected to GPIO 42, SCL connected to GPIO 2.
  * **Bus Frequency**: 400kHz (I2C Fast Mode) for low-latency transmission of 768-pixel frames.
  * **Refresh Rate**: Pre-configured at **8Hz** (Refresh Rate: 5) to balance thermal measurement response time with noise performance.
* **Green Indicator LED**:
  * **GPIO 47 (LED_GREEN)**: Remains active during startup and reconnection processes, turning off once network and MQTT brokers are ready.

---

## 2. Software Task Scheduling & Multi-tasking (FreeRTOS)

To ensure high-frequency sensor readings are not interrupted by network transmission overheads, the application utilizes **FreeRTOS** to partition tasks across both CPU cores.

```mermaid
graph TD
    A[ESP32-S3 Boot] --> B[Read NVS Configurations & Mount LittleFS]
    B --> C[Initialize MLX90640 & Read EEPROM Parameters]
    C --> D[Configure GPIO 47 & Enable 120s Hardware Watchdog]
    D --> E[Create Core 0 Management Task - Task_0]
    D --> F[Start Core 1 Primary Execution Loop - loop]
    
    subgraph Core 0 - HTTP Management & Diagnostics (Task_0)
        E --> E1[ESPWebServerSecure Handles Connection Port 443]
        E --> E2[Monitor 230400 bps UART Serial Commands]
        E --> E3[Periodically Query Server Sync Configs via HTTP]
    end

    subgraph Core 1 - Sensor Loop & Data Streaming (Primary loop)
        F --> F1[Reset Watchdog Timer]
        F --> F2[Verify WiFi & Call PubSubClient to Check MQTT Status]
        F2 -->|WiFi & MQTT Connected| F3[Retrieve Raw Frames via I2C]
        F3 --> F4[Calculate Sensor Ta & Pixel Object Temp To]
        F4 --> F5[Execute Dual-Channel Quantization to 1542 Bytes]
        F5 --> F6[Publish Payload to MQTT Broker]
    end
```

### 2.1 Primary Loop Task (Core 1 - loop)
* **Watchdog Timer (WDT)**: Set to a 120-second hardware timer. `timerWrite(timer, 0)` is called at the beginning of the loop. If the I2C bus hangs or network reconnection blocks the thread for more than 120 seconds, the hardware watchdog triggers a system reset.
* **Network & MQTT Resilience**:
  * Reconnection routines are managed through non-blocking checks. If WiFi drops, the system calls `setup_wifi()` and recalibrates the local Real-Time Clock (RTC) using SNTP.
  * On MQTT connection, a custom `WillMessage` (last will and testament) is registered. If the device disconnects abruptly due to power failure or packet loss, the server is immediately notified.
* **Sensor Processing Pipeline**:
  * The sampling interval is regulated to run every 62 milliseconds (matching the 8Hz hardware output rate).
  * After acquiring the raw frame, mathematical equations compute the final pixel temperatures before encoding the data into the compressed binary packet.

### 2.2 Secure HTTPS Server (Core 0 - Task_0)
* Operates on encrypted port **443** using `ESPWebServerSecure`.
* The server reads `/server.crt.der` and `/server.key.der` from LittleFS. If certificates are missing, it falls back to the default built-in DER key matrices.
* Protected by **Basic HTTP Authentication** (Default credentials: username `admin` / password `admin`).
* API Routes:
  * `/` : Landing page displaying the firmware version.
  * `/marap` : Wi-Fi, static IP, subnets, gateway, and MQTT broker parameter settings.
  * `/maintenance` : Configures the remote configuration server parameters.
  * `/handleFS` / `/updateFS` : File system manager to upload certificates or retrieve diagnostic runtime logs (`/esplog1` to `/esplog5`).
  * `/fwupload` / `/update` : Over-The-Air (OTA) interface to upload new `.bin` binaries.

---

## 3. Mathematical Calculations & Compensation Algorithms

The MLX90640 requires extensive local calibrations using parameters extracted from its EEPROM. The mathematical derivations implemented in the driver are detailed below.

### 3.1 Supply Voltage ($V_{dd}$) Correction
Variations in the power supply voltage affect the thermopile output. The system monitors and corrects the supply voltage inside `MLX90640_GetVdd()`:

$$V_{dd} = \frac{Resolution_{correction} \cdot V_{dd\_raw} - V_{dd25}}{K_{V_{dd}}} + 3.3$$

* **Resolution Correction Factor**:
  $$Resolution_{correction} = \frac{2^{Resolution_{EE}}}{2^{Resolution_{RAM}}}$$
  * $Resolution_{EE}$ represents the default resolution calibration constant from EEPROM (address 56).
  * $Resolution_{RAM}$ is the active resolution register setting in RAM.
* **Variables**:
  * $V_{dd\_raw}$ is the unsigned 16-bit register value read from RAM address `0x032A`. It is converted to a signed integer if it exceeds 32767 ($V_{dd\_raw} = V_{dd\_raw} - 65536$).
  * $V_{dd25}$ and $K_{V_{dd}}$ are offset and sensitivity calibration constants stored in the EEPROM.

### 3.2 Sensor Body Temperature ($T_a$) Calculation
The sensor's ambient packaging temperature ($T_a$) is computed using internal PTAT (Proportional To Absolute Temperature) sensors. Inside `MLX90640_GetTa()`:

1. **Calculate Artificial PTAT**:
   $$PTAT_{art} = \frac{PTAT_{raw}}{PTAT_{raw} \cdot \alpha_{PTAT} + PTAT_{art\_raw}} \cdot 2^{18}$$
   * $PTAT_{raw}$ is the value of register `0x0320`.
   * $PTAT_{art\_raw}$ is the value of register `0x0300`.
   * $\alpha_{PTAT}$ is a calibration constant.
2. **Compute Ambient Celsius Temperature $T_a$**:
   $$T_a = \frac{\frac{PTAT_{art}}{1 + K_{V\_PTAT} \cdot (V_{dd} - 3.3)} - V_{PTAT25}}{K_{t\_PTAT}} + 25$$
   * $K_{V\_PTAT}$, $V_{PTAT25}$, and $K_{t\_PTAT}$ are calibration constants.

### 3.3 Pixel Object Temperature ($T_o$) Multistage Compensation
The target temperature calculations account for sensor gain drift, background offsets, thermal gradients, and target emissivity. Inside `MLX90640_CalculateTo()`:

#### Step A: Gain Drift Correction
To correct gain variations caused by ambient swings, the raw voltage is scaled by the sensor's gain calibration coefficient:
$$Gain = \frac{Gain_{EE}}{Gain_{raw}}$$
$$V_{ir\_pixel\_i} = V_{ir\_raw\_pixel\_i} \cdot Gain$$

#### Step B: Offset and Control Pixel (CP) Diff-Compensation
Individual pixel offsets and variations are compensated using:
$$V_{ir\_compensated\_i} = V_{ir\_pixel\_i} - Offset_{pixel\_i} \cdot \left[1 + K_{ta\_pixel\_i} \cdot (T_a - 25)\right] \cdot \left[1 + K_{v\_pixel\_i} \cdot (V_{dd} - 3.3)\right]$$
To handle spatial gradients, two Control Pixels (CP) are measured:
$$V_{ir\_CP[subPage]} = V_{ir\_CP\_raw} \cdot Gain - Offset_{CP} \cdot \left[1 + K_{ta\_CP} \cdot (T_a - 25)\right] \cdot \left[1 + K_{v\_CP} \cdot (V_{dd} - 3.3)\right]$$
The final thermal gradient compensated signal is computed as:
$$V_{ir\_tgc\_i} = \frac{V_{ir\_compensated\_i}}{\epsilon} - TGC \cdot V_{ir\_CP[subPage]}$$
where $\epsilon$ represents the target object emissivity (preconfigured in the code to `0.95`).

#### Step C: Reflected Temperature Compensation ($T_{aTr}$)
To prevent reflection disturbances from external heat sources, the reflected temperature is computed:
$$T_r = T_a - T_{A\_SHIFT} = T_a - 8.0$$
Converting to absolute Kelvin units:
$$T_r\_absolute = T_r + 273.15$$
$$T_a\_absolute = T_a + 273.15$$
The final reflected radiation coefficient $T_{aTr}$ is:
$$T_{aTr} = T_r\_absolute^4 - \frac{T_r\_absolute^4 - T_a\_absolute^4}{\epsilon}$$

#### Step D: Sensitivity ($\alpha$) Calibration
The pixel infrared sensitivity changes with sensor body temperature ($T_a$):
$$\alpha_{compensated\_i} = (\alpha_{pixel\_i} - TGC \cdot \alpha_{CP[subPage]}) \cdot \left[1 + K_{sTa} \cdot (T_a - 25)\right]$$

#### Step E: Object Temperature ($T_o$) Reconstruction
Using the Stefan-Boltzmann equation, target temperature estimation is performed:
$$S_x = \alpha_{compensated\_i}^3 \cdot (V_{ir\_tgc\_i} + \alpha_{compensated\_i} \cdot T_{aTr})$$
$$S_x = S_x^{0.25} \cdot KsTo[1]$$
$$T_{o\_estimate} = \left( \frac{V_{ir\_tgc\_i}}{\alpha_{compensated\_i} \cdot (1 - KsTo[1] \cdot 273.15) + S_x} + T_{aTr} \right)^{0.25} - 273.15$$
To maintain accuracy over a wide range of temperatures, the sensor driver determines which range calibration limits the $T_{o\_estimate}$ belongs to ($range = 0 \sim 3$, corresponding to thresholds $ct[1] \sim ct[3]$) and recalibrates using $KsTo[range]$:
$$T_{o\_final\_i} = \left( \frac{V_{ir\_tgc\_i}}{\alpha_{compensated\_i} \cdot \alpha_{CorrR[range]} \cdot \left[1 + KsTo[range] \cdot (T_{o\_estimate} - ct[range])\right]} + T_{aTr} \right)^{0.25} - 273.15$$

---

### 3.4 Double-Channel Quantization & Compression
Transmitting 768 floating point numbers (3072 bytes per frame) introduces significant bandwidth consumption. This project implements a **Double-Channel (Double Encoding) Compression Algorithm** to encode two distinct measurement resolutions into a single **1542-byte** binary payload.

```
Floating-Point Temp T_o (768 pixels)
  ├── Channel 1 Compression (Clinical Resolution)
  │    ├── Value Limit: Clip to [10.0°C ~ 35.5°C]
  │    └── Quantization: Value = (T_o - 10.0) * 10
  │         └── 1-byte uint8_t with 0.1°C resolution (Stored in outoutB[2] ~ outoutB[769])
  │
  └── Channel 2 Compression (Wide Dynamic Range)
       ├── Value Limit: Clip to [0.0°C ~ 255.0°C]
       └── Quantization: Value = round(T_o)
            └── 1-byte uint8_t with 1.0°C resolution (Stored in outoutB[773] ~ outoutB[1540])
```

#### 3.4.1 Channel 1: High Resolution Quantization
* **Purpose**: Designed to detect small fluctuations in human body temperature.
* **Clipping**: Temperatures above $35.5^\circ\text{C}$ are capped at $35.5^\circ\text{C}$ for human detection; values below $10.0^\circ\text{C}$ are floored at $10.0^\circ\text{C}$.
* **Quantization Equation**:
  $$Value_1 = (T_{temp\_1} - 10.0f) \cdot 10.0f$$
* **Resolution**: **$0.1^\circ\text{C}$** per step. Stored as a single byte from `0` ($10.0^\circ\text{C}$) to `255` ($35.5^\circ\text{C}$).

#### 3.4.2 Channel 2: Wide Dynamic Range Quantization
* **Purpose**: Designed to detect ambient swings and extreme temperature events (e.g. fire hazards or machinery overheating).
* **Clipping**: Temperatures are limited to the range of $0.0^\circ\text{C} \sim 255.0^\circ\text{C}$.
* **Quantization Equation**:
  $$Value_2 = (T_{temp\_2} + 0.5f)$$
* **Resolution**: **$1.0^\circ\text{C}$** per step. Stored as a single byte from `0` ($0^\circ\text{C}$) to `255` ($255^\circ\text{C}$).

---

## 4. MQTT Binary Payload Specification

The constructed MQTT frame is a fixed **1542-byte** binary buffer (`outoutB`) structured as follows:

### 4.1 Payload Offset Table

| Byte Offset | Length (Bytes) | Data Type | Description & Decodation Equations |
| :--- | :--- | :--- | :--- |
| `0 ~ 1` | 2 | `uint8_t[]` | **First Frame Header**: Fixed to `[0xFF, 0xF0]` for alignment check. |
| `2 ~ 769` | 768 | `uint8_t[]` | **Channel 1 Matrix** ($32 \times 24$ pixels)<br>• Decodation: $T_o = \frac{Value_1}{10.0} + 10.0$<br>• Range & Step: $10.0^\circ\text{C} \sim 35.5^\circ\text{C}$ with $0.1^\circ\text{C}$ resolution. |
| `770` | 1 | `uint8_t` | **Sensor Temperature (Ta)**<br>• Quantization: $Value = (T_a - 10.0) \cdot 5$<br>• Decodation: $T_a = \frac{Value}{5.0} + 10.0$<br>• Range & Step: $10.0^\circ\text{C} \sim 61.0^\circ\text{C}$ with $0.2^\circ\text{C}$ resolution. |
| `771 ~ 772` | 2 | `uint8_t[]` | **Second Frame Header**: Fixed to `[0xFF, 0xF0]` for secondary validation. |
| `773 ~ 1540` | 768 | `uint8_t[]` | **Channel 2 Matrix** ($32 \times 24$ pixels)<br>• Decodation: $T_o = Value_2$<br>• Range & Step: $0^\circ\text{C} \sim 255^\circ\text{C}$ with $1.0^\circ\text{C}$ resolution. |
| `1541` | 1 | `uint8_t` | **Footer End Marker**: Fixed to `10` (newline character `\n` or `0x0A`). |

---

## 5. Operations & Setup Configurations

### 5.1 Initial Setup

You can configure the device settings using one of the three options:

#### Option A: Secure Web Portal
1. Connect the device to a power source and access the local network.
2. Navigate to `https://<device_ip>/marap` in a web browser. Note that you may need to bypass the self-signed SSL warning.
3. Authenticate with username `admin` and password `admin`.
4. Submit the Wi-Fi credentials (supporting static subnets and gateway config) and MQTT details (Broker IP:Port, Publish Topic, Station, Area, and Unit settings).
5. Click Save. The settings will write to NVS and reboot the device within 3 seconds.

#### Option B: UART CLI Setup (For Production Calibration)
Connect the ESP32-S3 via USB and configure serial settings to **230400 bps**. Send:
* **`%s<SSID>%<PASSWORD>%<BrokerIP>:<Port>%<Topic>^`**
  Example: `%sMyHomeWiFi%12345678%192.168.1.15:1883%aibe/sensor/99^`
* **`%G<SSID>%<PASSWORD>%<SyncServerIP>^`**
  Example: `%GMyHomeWiFi%12345678%192.168.1.200^`

#### Option C: Remote Configuration Server
1. On boot, if `syncEnabled` is active (`true`), the device queries:
   `http://<syncServer>/server/api/thermal/<MAC_ADDRESS>`
2. It parses the JSON configuration data, updates parameters in NVS if they differ, and automatically restarts.

### 5.2 UART Diagnostics Reference
At **230400 bps**, the following command headers (starting with `%%`) are supported:
* **`%%Q`**: Returns WiFi, credentials, and MQTT server parameters.
* **`%%I`**: Returns the assigned IPv4 address.
* **`%%M`**: Returns the MAC address.
* **`%%V`**: Returns the firmware version (e.g. `V2.0.2`).
* **`%%C`**: Returns the active channel identifier (`chnlNum`).
* **`%%S`**: Returns the system connection state machine status.
* **`%%L`**: Returns raw connection error status codes.
* **`%%DSIP`**: Disables static IP, reverts connection mode to DHCP, and reboots.
* **`%%Dcrt`**: Clear custom LittleFS certificates and fall back to compilation defaults.

### 5.3 Compilation Setup & Git Exclusions

For security purposes, private certificates, SSL keys, and local configuration folders are excluded from Git monitoring:
* `src/cert.h` and `src/private_key.h` contain active binary array SSL DER certificates and private keys.
* `src/data/server.crt.der` and `src/data/server.key.der` contain the active LittleFS SSL files.

To compile this project after a Git clone, you must:
1. Make a copy of `src/cert.h.example` and name it `src/cert.h`. Replace the sample bytes with your actual server DER certificate bytes.
2. Make a copy of `src/private_key.h.example` and name it `src/private_key.h`. Replace the sample bytes with your actual server private key bytes.
3. Place your active SSL certificates in `src/data/server.crt.der` and `src/data/server.key.der` respectively if utilizing custom LittleFS loading.

---

## 6. Server-Side Data Reconstruction (Python Script)

Subscribed backend applications receive a 1542-byte binary payload buffer. The following script provides a reference implementation to reconstruct the temperature arrays:

### 6.1 Python Reconstruction Script

```python
import numpy as np

def decode_thermal_payload(payload):
    # payload: bytes data, length must be 1542
    if len(payload) != 1542:
        raise ValueError("Invalid payload length. Expected 1542 bytes.")
        
    # Verify first channel header
    if payload[0] != 0xFF or payload[1] != 0xF0:
        print("Warning: Channel 1 header check failed")
        
    # Decode Channel 1 (Clinical skin temp)
    # Extracts bytes 2 to 769
    channel1_raw = np.frombuffer(payload[2:770], dtype=np.uint8)
    # Decodation formula: Temp = (Value / 10.0) + 10.0
    channel1_temp = (channel1_raw / 10.0) + 10.0
    # Reshape to 32x24 grid
    thermal_matrix_fine = channel1_temp.reshape((24, 32))
    
    # Decode sensor packaging temperature (Ta)
    ta_raw = payload[770]
    ta = (ta_raw / 5.0) + 10.0
    
    # Verify second channel header
    if payload[771] != 0xFF or payload[772] != 0xF0:
        print("Warning: Channel 2 header check failed")
        
    # Decode Channel 2 (Wide dynamic range)
    # Extracts bytes 773 to 1540
    channel2_raw = np.frombuffer(payload[773:1541], dtype=np.uint8)
    # Decodation formula: Temp = Value
    thermal_matrix_wide = channel2_raw.reshape((24, 32))
    
    return thermal_matrix_fine, ta, thermal_matrix_wide

# Usage:
# fine_grid, ambient_ta, wide_grid = decode_thermal_payload(mqtt_message_payload)
```
