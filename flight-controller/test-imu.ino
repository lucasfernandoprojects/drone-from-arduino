#include <SPI.h>

// ICM-40609D connections
#define IMU_CS 7

// ICM-40609D registers
#define REG_DEVICE_CONFIG  0x11
#define REG_ACCEL_DATA_X1  0x1F
#define REG_PWR_MGMT0      0x4E
#define REG_GYRO_CONFIG0   0x4F
#define REG_ACCEL_CONFIG0  0x50
#define REG_WHO_AM_I       0x75

#define EXPECTED_WHO_AM_I  0x3B

// SPI configuration
SPISettings imuSPI(1000000, MSBFIRST, SPI_MODE0);

int16_t accelX, accelY, accelZ;
int16_t gyroX, gyroY, gyroZ;

// Write one register
void writeRegister(uint8_t reg, uint8_t value) {
  SPI.beginTransaction(imuSPI);

  digitalWrite(IMU_CS, LOW);

  SPI.transfer(reg & 0x7F);
  SPI.transfer(value);

  digitalWrite(IMU_CS, HIGH);

  SPI.endTransaction();
}

// Read one register
uint8_t readRegister(uint8_t reg) {
  SPI.beginTransaction(imuSPI);

  digitalWrite(IMU_CS, LOW);

  SPI.transfer(reg | 0x80);
  uint8_t value = SPI.transfer(0x00);

  digitalWrite(IMU_CS, HIGH);

  SPI.endTransaction();

  return value;
}

// Read multiple consecutive registers
void readRegisters(uint8_t reg, uint8_t *buffer,
                   uint8_t length) {

  SPI.beginTransaction(imuSPI);

  digitalWrite(IMU_CS, LOW);

  SPI.transfer(reg | 0x80);

  for (uint8_t i = 0; i < length; i++) {
    buffer[i] = SPI.transfer(0x00);
  }

  digitalWrite(IMU_CS, HIGH);

  SPI.endTransaction();
}

// Convert two bytes into signed 16-bit value
int16_t combineBytes(uint8_t high, uint8_t low) {
  return (int16_t)(((uint16_t)high << 8) | low);
}

// Initialize IMU
bool initializeIMU() {

  // Check device identity
  uint8_t whoAmI = readRegister(REG_WHO_AM_I);

  Serial.print("WHO_AM_I: 0x");
  Serial.println(whoAmI, HEX);

  if (whoAmI != EXPECTED_WHO_AM_I) {
    Serial.println("ERROR: IMU not detected!");
    return false;
  }

  Serial.println("IMU detected!");

  // Configure gyro:
  // +/-2000 degrees/second
  // 100 Hz output data rate
  writeRegister(REG_GYRO_CONFIG0, 0x08);

  // Configure accelerometer:
  // +/-32g
  // 100 Hz output data rate
  writeRegister(REG_ACCEL_CONFIG0, 0x08);

  // Enable gyroscope and accelerometer
  // Gyro: Low Noise mode
  // Accel: Low Noise mode
  writeRegister(REG_PWR_MGMT0, 0x0F);

  // Allow sensors to start
  delay(100);

  Serial.println("IMU initialized!");

  return true;
}

void setup() {

  Serial.begin(115200);

  // Configure CS
  pinMode(IMU_CS, OUTPUT);
  digitalWrite(IMU_CS, HIGH);

  // Initialize SPI
  SPI.begin();

  delay(100);

  Serial.println();
  Serial.println("ICM-40609D TEST");
  Serial.println("--------------------");

  if (!initializeIMU()) {

    Serial.println("Check your wiring and power.");

    while (1) {
      delay(1000);
    }
  }

  Serial.println();
  Serial.println("Reading IMU data...");
  Serial.println("--------------------");
}

void loop() {

  uint8_t data[12];

  // Read 6 accelerometer and 6 gyro bytes
  readRegisters(REG_ACCEL_DATA_X1, data, 12);

  // Accelerometer
  accelX = combineBytes(data[0], data[1]);
  accelY = combineBytes(data[2], data[3]);
  accelZ = combineBytes(data[4], data[5]);

  // Gyroscope
  gyroX = combineBytes(data[6], data[7]);
  gyroY = combineBytes(data[8], data[9]);
  gyroZ = combineBytes(data[10], data[11]);

  // Convert accelerometer to g
  float ax = accelX / 1024.0;
  float ay = accelY / 1024.0;
  float az = accelZ / 1024.0;

  // Convert gyroscope to degrees/second
  float gx = gyroX / 16.4;
  float gy = gyroY / 16.4;
  float gz = gyroZ / 16.4;

  // Print results
  Serial.print("ACC: ");
  Serial.print(ax, 3);
  Serial.print(", ");
  Serial.print(ay, 3);
  Serial.print(", ");
  Serial.print(az, 3);

  Serial.print(" | GYRO: ");

  Serial.print(gx, 2);
  Serial.print(", ");
  Serial.print(gy, 2);
  Serial.print(", ");
  Serial.println(gz, 2);

  delay(10);
}
