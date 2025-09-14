/**
 *
 * Copyright (C) 2021 Bosch Sensortec GmbH
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/**
 * bme688_dev_kit.ino :
 * This is an example to log data using the BME688 development 
 * kit which has been designed to work with Adafruit ESP32 Feather Board
 * For more information visit :
 * https://www.bosch-sensortec.com/software-tools/software/bme688-software/
 */

#include "Arduino.h"
#include "bme68xLibrary.h"
#include "commMux.h"

#include <SdFat.h>
#include <Esp.h>
#include <RTClib.h>

/* Macros used in BME68x_datalogger module */
#define N_KIT_SENS 8
#define SD_PIN_CS 33
#define PANIC_LED LED_BUILTIN
#define PANIC_DUR 1000
/* measurement duration */
#define MEAS_DUR 140
#define LOG_FILE_NAME "/BME688_Datalogger_Log.csv"

/* Declaration of variables */
Bme68x bme[N_KIT_SENS];
commMux commSetup[N_KIT_SENS];
uint8_t lastMeasindex[N_KIT_SENS] = {0};
bme68xData sensorData[N_KIT_SENS] = {0};
String logHeader;
uint32_t lastLogged = 0;

static SdFat sd;

#define MEAS_DUR 1500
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

/**
 * @brief Initializes the sensor and hardware settings
 * Initializes the SD card module
 */
void setup(void) {
  Serial.begin(115200);
  /* Initiate SPI communication  */
  Wire.begin(23, 22);
  commMuxBegin(Wire, SPI);
  pinMode(PANIC_LED, OUTPUT);
  delay(100);

  Serial.println("id,index,millis,gas_index,mes_index,temperature,pressure,humidity,gas_resistance,status");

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

  /* Setting the default heater profile configuration */
  for (uint8_t i = 0; i < N_KIT_SENS; i++) {
    bme[i].setTPH();

    /* Heater temperature in degree Celsius as per the suggested heater profile
     */
    // uint16_t tempProf[10] = {320, 100, 100, 100, 200, 200, 200, 320, 320, 320};
    // /* Multiplier to the shared heater duration */
    // uint16_t mulProf[10] = {5, 2, 10, 30, 5, 5, 5, 5, 5, 5};
    // /* Shared heating duration in milliseconds */
    // uint16_t sharedHeatrDur =
    //     MEAS_DUR - (bme[i].getMeasDur(BME68X_PARALLEL_MODE) / INT64_C(1000));

    // bme[i].setHeaterProf(tempProf, mulProf, sharedHeatrDur, 10);

    // /* Parallel mode of sensor operation */
    // bme[i].setOpMode(BME68X_PARALLEL_MODE);

	// bme[i].setHeaterProf(200, 400);
	bme[i].setHeaterProf(320, 1200);
	bme[i].setOpMode(BME68X_FORCED_MODE);
	
  }
}

void loop(void) {
  uint8_t nFieldsLeft = 0;
  int16_t indexDiff;
  bool newLogdata = false;
  
  bme68xData data;

	
  
  /* Control loop for data acquisition - checks if the data is available */
  //if ((millis() - lastLogged) >= MEAS_DUR) {
	
    //lastLogged = millis();
    for (uint8_t i = 0; i < N_KIT_SENS; i++) {
		bme[i].setOpMode(BME68X_FORCED_MODE);
		// delayMicroseconds(bme[i].getMeasDur());
		delay(MEAS_DUR);
		
		// delay(1000);
      if (bme[i].fetchData()) {
		  
          	bme[i].getData(sensorData[i]);
			Serial.print(bme[i].getUniqueId());
			Serial.print(",");
			Serial.print(i + 1);
			Serial.print(",");
		  	Serial.print(millis());
			Serial.print(",");
			Serial.print(sensorData[i].gas_index);
			Serial.print(",");
			Serial.print(sensorData[i].meas_index);
			Serial.print(",");
			Serial.print(sensorData[i].temperature);
			Serial.print(",");
			Serial.print(sensorData[i].pressure);
			Serial.print(",");
			Serial.print(sensorData[i].humidity);
			Serial.print(",");
			Serial.print(sensorData[i].gas_resistance);
			Serial.print(",");
			Serial.print(String(sensorData[i].status, HEX));
			Serial.println("");
         
        
      }
	  
    }
//  }

  if (newLogdata) {
    newLogdata = false;

    digitalWrite(PANIC_LED, HIGH);
    
    // appendFile(logHeader);
    logHeader = "";

    digitalWrite(PANIC_LED, LOW);
  }
}
