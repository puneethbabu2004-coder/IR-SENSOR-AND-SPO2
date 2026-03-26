#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"

// ===== MLX90614 =====
Adafruit_MLX90614 mlx = Adafruit_MLX90614();
float bodyOffset = 1.0;

// ===== MAX30102 =====
MAX30105 particleSensor;

//  Reduced buffer to avoid memory overflow
#define BUFFER_SIZE 50  

uint16_t irBuffer[BUFFER_SIZE];
uint16_t redBuffer[BUFFER_SIZE];

int bufferIndex = 0;
unsigned long lastCalc = 0;

int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

void setup()
{
  Serial.begin(115200);
  Wire.begin();   // A4 = SDA, A5 = SCL

  // ===== MLX90614 INIT =====
  if (!mlx.begin())
  {
    Serial.println("MLX90614 not found");
    while (1);
  }

  // ===== MAX30102 INIT =====
  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD))
  {
    Serial.println("MAX30102 not found");
    while (1);
  }

  // Optimized config (less memory load)
  particleSensor.setup(
    30,   // LED brightness
    2,    // sample average
    2,    // LED mode
    50,   // sample rate
    215,  // pulse width
    2048  // ADC range
  );

  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeIR(0x0A);

  Serial.println("System Ready: MLX90614 + MAX30102");
}

void loop()
{
  // ===== MLX90614 =====
  float ambientTemp = mlx.readAmbientTempC();
  float objectTemp = mlx.readObjectTempC();
  float bodyTemp = objectTemp + bodyOffset;

  Serial.print("T,");
  Serial.print(ambientTemp);
  Serial.print(",");
  Serial.println(bodyTemp);

  // ===== MAX30102 =====
  particleSensor.check();

  while (particleSensor.available())
  {
    long ir = particleSensor.getIR();
    long red = particleSensor.getRed();

    // Convert to 16-bit (IMPORTANT FIX)
    irBuffer[bufferIndex] = (uint16_t)(ir >> 2);
    redBuffer[bufferIndex] = (uint16_t)(red >> 2);

    // waveform output
    Serial.print("W,");
    Serial.println(ir);

    bufferIndex++;
    if (bufferIndex >= BUFFER_SIZE)
      bufferIndex = 0;

    particleSensor.nextSample();
  }

  // ===== CALCULATION =====
  if (millis() - lastCalc > 1000)
  {
    lastCalc = millis();

    maxim_heart_rate_and_oxygen_saturation(
      irBuffer,
      BUFFER_SIZE,
      redBuffer,
      &spo2,
      &validSPO2,
      &heartRate,
      &validHeartRate);

    Serial.print("V,");
    Serial.print(heartRate);
    Serial.print(",");
    Serial.println(spo2);
  }

  delay(400);
}