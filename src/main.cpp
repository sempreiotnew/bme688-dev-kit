#include "Arduino.h"
#include "bme68xLibrary.h"
#include "commMux.h"
#include <Esp.h>
#include <log_serial.h>
#include <sensor_manager.h>

/* Macros used in BME68x_datalogger module */
#define N_KIT_SENS 8
#define PANIC_LED LED_BUILTIN
#define PANIC_DUR 1000
/* measurement duration */
#define MEAS_DUR 140
#define NEW_GAS_MEAS (BME68X_GASM_VALID_MSK | BME68X_HEAT_STAB_MSK | BME68X_NEW_DATA_MSK)

/* Declaration of variables */
Bme68x bme[N_KIT_SENS];
commMux commSetup[N_KIT_SENS];
bme68xData sensorData[N_KIT_SENS] = {0};
uint32_t lastLogged = 0;

TaskHandle_t taskSequentialHandle = NULL;
TaskHandle_t taskSleepHandle = NULL;

void forcedSequential();
void forcedSleep();

void taskSequential(void *pvParameters) {
  for (;;) {  // infinite loop
    forcedSequential();
    vTaskDelay(pdMS_TO_TICKS(10)); // small pause to yield CPU
  }
}

void taskSleep(void *pvParameters) {
  for (;;) {
    forcedSleep();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

/*!
 * @brief Configuring the sensor with digital pin 13 as
 * an output and toggles it at one second pace
 */
static void panicLeds(void) {
  while (1) {
    digitalWrite(PANIC_LED, HIGH);
    delay(PANIC_DUR);
    digitalWrite(PANIC_LED, LOW);
    delay(PANIC_DUR);
  }
}

void setup(void) {
  Serial.begin(115200);
  /* Initiate SPI communication  */
  Wire.begin(23, 22);
  commMuxBegin(Wire, SPI);
  pinMode(PANIC_LED, OUTPUT);
  delay(100);


  /* Communication interface set for all the 8 sensors in the development kit */
  for (uint8_t i = 0; i < N_KIT_SENS; i++) {
    commSetup[i] = commMuxSetConfig(Wire, SPI, i, commSetup[i]);
    bme[i].begin(BME68X_SPI_INTF, commMuxRead, commMuxWrite, commMuxDelay,
                 &commSetup[i]);
    if(bme[i].checkStatus()) {
      Serial.println("Initializing sensor " + String(i) + " failed with error " + bme[i].statusString());
      panicLeds();
    }
    
  }

  // for (uint8_t i = 0; i < 7; i++) {
  //   setForcedModeParameters(bme[i], BME68X_OS_1X, BME68X_OS_1X, BME68X_OS_1X);
  // }

  // for(uint8_t i = 6; i <= 7; i++){
  //       setForcedMode(bme[i]);
  // }

  setForcedModeParameters(bme[1], BME68X_OS_1X, BME68X_OS_1X, BME68X_OS_1X);
  setForcedModeParameters(bme[3], BME68X_OS_1X, BME68X_OS_1X, BME68X_OS_1X);
  setForcedModeParameters(bme[5], BME68X_OS_1X, BME68X_OS_1X, BME68X_OS_1X);
  setForcedModeParameters(bme[6], BME68X_OS_1X, BME68X_OS_1X, BME68X_OS_1X);
  setForcedMode(bme[0]);
  setForcedMode(bme[2]);
  setForcedMode(bme[4]);
  setForcedMode(bme[7]);
  
  xTaskCreatePinnedToCore(
    taskSequential,     // Function to implement the task
    "TaskSequential",   // Name of the task
    8192,               // Stack size in words
    NULL,               // Task input parameter
    1,                  // Priority
    &taskSequentialHandle, // Task handle
    0                   // Core 0
  );

  xTaskCreatePinnedToCore(
    taskSleep,
    "TaskSleep",
    8192,
    NULL,
    1,
    &taskSleepHandle,
    1                   // Core 1
  );  

  Serial.println("id,millis,gas_index,mes_index,temperature,pressure,humidity,gas_resistance,status");
}

void forcedSequential() {
  uint8_t nFieldsLeft = 0;

  if ((millis() - lastLogged) >= MEAS_DUR) {
    digitalWrite(PANIC_LED, HIGH);
    lastLogged = millis();

    // Run sequentially with enough delay for each sensor
    uint8_t sensors[] = {3, 1, 5, 6};
    for (uint8_t k = 0; k < 4; k++) {
      uint8_t idx = sensors[k];
      bme[idx].setOpMode(BME68X_FORCED_MODE);
      delayMicroseconds(bme[idx].getMeasDur()); // wait for this measurement

      if (bme[idx].fetchData()) {
        do {
          nFieldsLeft = bme[idx].getData(sensorData[idx]);
          if (sensorData[idx].status == NEW_GAS_MEAS) {
            logSerial(sensorData[idx], sensorData[idx].gas_index,
                      bme[idx].getUniqueId(), idx, 0.0f);
          }
        } while (nFieldsLeft);
      }
    }
  }

  digitalWrite(PANIC_LED, LOW);
}


void forcedSleep() {
  bme68xData data;
  uint8_t sensors[] = {0, 7, 2, 4};

  // Set all in sleep mode first
  for (uint8_t k = 0; k < 4; k++) {
    setSleepMode(bme[sensors[k]]);
  }

  delay(30000); // 30 seconds between cycles

  for (uint8_t k = 0; k < 4; k++) {
    uint8_t idx = sensors[k];
    setForcedMode(bme[idx]);
    delayMicroseconds(bme[idx].getMeasDur());

    for (int j = 0; j < 1; j++) {
      if (bme[idx].fetchData()) bme[idx].getData(data);
      setForcedMode(bme[idx]);
      logSerial(data, data.gas_index, bme[idx].getUniqueId(), idx, 0.0f);
    }
  }
}


void loop(void) {
    // forcedSequential();
    // forcedSleep();
}


