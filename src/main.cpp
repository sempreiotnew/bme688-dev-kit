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

  Serial.println("id,millis,gas_index,mes_index,temperature,pressure,humidity,gas_resistance,status");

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

  for (uint8_t i = 0; i < N_KIT_SENS; i++) {
    setForcedModeParameters(bme[i], BME68X_OS_1X, BME68X_OS_1X, BME68X_OS_1X);
  }

}

void loop(void) {
    uint8_t nFieldsLeft = 0;

    if ((millis() - lastLogged) >= MEAS_DUR) {
        digitalWrite(PANIC_LED, HIGH);
        lastLogged = millis();

        for (uint8_t i = 0; i < N_KIT_SENS; i++) {
            // Trigger one forced-mode measurement
            bme[i].setOpMode(BME68X_FORCED_MODE);

            if (bme[i].fetchData()) {
                do {
                    nFieldsLeft = bme[i].getData(sensorData[i]);
                    if (sensorData[i].status == NEW_GAS_MEAS) {
                        logSerial(sensorData[i], sensorData[i].gas_index,
                                  bme[i].getUniqueId(), i, 0.0f);
                    }
                } while (nFieldsLeft);
            }
        }
    }
    digitalWrite(PANIC_LED, LOW);
}


