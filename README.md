# ESP32-I2C-Mux-Scanner
I2C bus scanner for ESP32 with configurable SDA/SCL pins and TCA9548A/PCA9548A multiplexer channel scanning.
  
  I2C scanner for Arduino-ESP32 / ESP32-S3.
  Based on Rui Santos' scanner: https://randomnerdtutorials.com

  Supports TCA9548A/PCA9548A-compatible 8-channel multiplexers connected
  directly to the main bus, with distinct addresses. No cascaded mux scan.
  An ACK does not identify a chip: enabled addresses 0x70..0x77 are ASSUMED
  to be muxes and receive control bytes.

  Elecrow CrowPanel Advance 7"
  ESP32-S3 version (800×480): SDA = IO15, SCL = IO16
  ESP32-P4 version (1024×600): SDA = IO45, SCL = IO46

  CrowPanel 7.0" Basic (ESP32-S3 HMI Basic) SDA: IO19 (GPIO 19); SCL: IO20 (GPIO 20)

  CrowPanel Advance 7.0" / Home Assistant Panel (ESP32-P4, 1024×600 IPS): SDA = IO45, SCL = IO46

  ESP32-S3-DevKitC-1: SDA = IO8, SCL = IO9

  ESP32-WROOM-32: SDA = IO21, SCL = IO22
