/*
  I2C scanner for Arduino-ESP32 / ESP32-S3.
  Based on Rui Santos' scanner: https://randomnerdtutorials.com

  Supports TCA9548A/PCA9548A-compatible 8-channel multiplexers connected
  directly to the main bus, with distinct addresses. No cascaded mux scan.
  An ACK does not identify a chip: enabled addresses 0x70..0x77 are ASSUMED
  to be muxes and receive control bytes. Exclude unrelated devices below.

  Elecrow CrowPanel Advance 7"
  ESP32-S3 version (800×480): SDA = IO15, SCL = IO16
  ESP32-P4 version (1024×600): SDA = IO45, SCL = IO46

  CrowPanel 7.0" Basic (ESP32-S3 HMI Basic) SDA: IO19 (GPIO 19); SCL: IO20 (GPIO 20)

  CrowPanel Advance 7.0" / Home Assistant Panel (ESP32-P4, 1024×600 IPS): SDA = IO45, SCL = IO46

  ESP32-S3-DevKitC-1: SDA = IO8, SCL = IO9

  ESP32-WROOM-32: SDA = IO21, SCL = IO22
*/

#include <Arduino.h>
#include <Wire.h>

// Replace SDA and SCL with the GPIO numbers used by your board/wiring.
// As written, these use the defaults of the board selected in Arduino IDE.
#define I2C_SDA_PIN 15
#define I2C_SCL_PIN 16
#define I2C_CLOCK_HZ 100000UL
#define I2C_TIMEOUT_MS 50
#define SCAN_INTERVAL_MS 5000UL

// Bit 0 enables mux address 0x70, bit 1 enables 0x71, ... bit 7 enables 0x77.
// 0xFF = all eight addresses; 0x01 = only 0x70; 0x00 = no mux control.
#define MUX_ADDRESS_MASK 0xFF

bool mainDevices[127];
bool muxPresent[8];

uint8_t probe(uint8_t address)
{
  Wire.beginTransmission(address);
  return Wire.endTransmission();
}

bool setMux(uint8_t address, uint8_t channels)
{
  Wire.beginTransmission(address);
  Wire.write(channels);
  uint8_t error = Wire.endTransmission();
  if (error != 0)
  {
    Serial.printf("ERROR: mux 0x%02X, mask 0x%02X, Wire error %u\n",
                  address, channels, error);
    return false;
  }
  delay(1);
  return true;
}

bool findAndDisableMuxes()
{
  for (uint8_t i = 0; i < 8; ++i)
  {
    muxPresent[i] = false;
    if (!(MUX_ADDRESS_MASK & (1U << i)))
      continue;

    uint8_t address = 0x70 + i;
    uint8_t error = probe(address);
    if (error == 0)
    {
      Serial.printf("Assumed TCA9548A/PCA9548A mux at 0x%02X\n", address);
      if (!setMux(address, 0))
        return false;
      muxPresent[i] = true;
    }
    else if (error != 2)
    {
      Serial.printf("ERROR: probing mux address 0x%02X, Wire error %u\n",
                    address, error);
      return false;
    }
  }
  return true;
}

void scanMainBus()
{
  Serial.println("\nMAIN BUS (all detected mux channels disabled):");
  uint16_t count = 0;
  for (uint8_t address = 1; address < 127; ++address)
  {
    uint8_t error = probe(address);
    mainDevices[address] = (error == 0);
    if (error == 0)
    {
      bool isMux = address >= 0x70 && address <= 0x77 && muxPresent[address - 0x70];
      Serial.printf("  0x%02X%s\n", address, isMux ? " [assumed mux]" : "");
      ++count;
    }
    else if (error != 2)
    {
      Serial.printf("  ERROR at 0x%02X: Wire error %u\n", address, error);
    }
    delay(1);
  }
  Serial.printf("Main bus: %u responding address(es)\n", count);
}

bool scanMux(uint8_t muxAddress)
{
  for (uint8_t channel = 0; channel < 8; ++channel)
  {
    Serial.printf("\nMUX 0x%02X / CHANNEL %u:\n", muxAddress, channel);
    if (!setMux(muxAddress, uint8_t(1U << channel)))
    {
      setMux(muxAddress, 0); // Best-effort cleanup; report failure above.
      return false;
    }

    uint16_t count = 0;
    for (uint8_t address = 1; address < 127; ++address)
    {
      // Upstream devices remain visible through every channel.
      // A downstream device sharing an upstream address cannot be separated.
      if (mainDevices[address])
        continue;

      uint8_t error = probe(address);
      if (error == 0)
      {
        Serial.printf("  Device 0x%02X [mux 0x%02X, channel %u]\n",
                      address, muxAddress, channel);
        ++count;
      }
      else if (error != 2)
      {
        Serial.printf("  ERROR at 0x%02X: Wire error %u\n", address, error);
      }
      delay(1);
    }
    Serial.printf("  Downstream: %u new responding address(es)\n", count);
    // Keep every other mux disconnected while scanning the next channel.
    if (!setMux(muxAddress, 0))
      return false;
  }
  return true;
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.printf("\nI2C scanner: SDA=%d, SCL=%d, clock=%lu Hz\n",
                int(I2C_SDA_PIN), int(I2C_SCL_PIN),
                (unsigned long)I2C_CLOCK_HZ);
  if (!Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_CLOCK_HZ))
  {
    Serial.println("ERROR: I2C initialization failed");
    while (true)
      delay(1000);
  }
  Wire.setTimeOut(I2C_TIMEOUT_MS);
}

void loop()
{
  Serial.println("\n========== Scanning ==========\n");
  if (!findAndDisableMuxes())
  {
    Serial.println("Scan aborted: could not isolate the main bus.");
    delay(SCAN_INTERVAL_MS);
    return;
  }

  scanMainBus();
  uint8_t muxCount = 0;
  for (uint8_t i = 0; i < 8; ++i)
  {
    if (!muxPresent[i])
      continue;
    ++muxCount;
    if (!scanMux(0x70 + i))
    {
      Serial.println("Scan aborted: mux control failed.");
      delay(SCAN_INTERVAL_MS);
      return;
    }
  }
  if (muxCount == 0)
    Serial.println("\nNo muxes found at enabled addresses.");
  Serial.println("\nDone. Upstream addresses omitted from channel results.");
  delay(SCAN_INTERVAL_MS);
}
