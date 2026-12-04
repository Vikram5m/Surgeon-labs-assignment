
#include <Arduino.h>
#include <esp_task_wdt.h>

#define PUMP_PIN      25
#define FAULT_LED     26
#define PRESSURE_PIN  34
#define BUTTON_PIN    18

int BPM = 60;
float PMAX = 250.0;

bool plotterMode = false;


enum SystemState {
  IDLE,
  RUNNING,
  FAULT
};

SystemState state = IDLE;

hw_timer_t *sampleTimer = NULL;
volatile bool sampleDue = false;

void IRAM_ATTR onSampleTimer() {
  sampleDue = true;
}

unsigned long lastTransmit = 0;
unsigned long lastButton = 0;
unsigned long beatStart = 0;


float samples[5] = {0};
int sampleIndex = 0;

float pressure = 0;
float systolic = 0;
float diastolic = 300;

bool beatHasSample = false;

String command = "";

const char* stateName() {
  switch (state) {
    case IDLE: return "IDLE";
    case RUNNING: return "RUNNING";
    case FAULT: return "FAULT";
    default: return "UNKNOWN";
  }
}

void stopPump() {
  ledcWrite(PUMP_PIN, 0);
}

void enterFault() {
  state = FAULT;
  stopPump();
  Serial.println("FAULT: OVERPRESSURE DETECTED");
}

void processCommand(String cmd) {

  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "START") {

    if (state == FAULT) {
      Serial.println("ERROR: CLEAR FAULT FIRST");
    } else {
      state = RUNNING;
      beatStart = millis();
      beatHasSample = false;
      Serial.println("PUMP STARTED");
    }
  }

  else if (cmd == "STOP") {
    state = IDLE;
    stopPump();
    Serial.println("PUMP STOPPED");
  }

  else if (cmd == "STATUS") {
    Serial.print("State: ");
    Serial.print(stateName());
    Serial.print(" Pressure: ");
    Serial.print(pressure);
    Serial.print(" BPM: ");
    Serial.println(BPM);
  }

  else if (cmd.startsWith("SET BPM ")) {

    int value = cmd.substring(8).toInt();

    if (value >= 40 && value <= 180) {
      BPM = value;
      Serial.println("BPM UPDATED");
    } else {
      Serial.println("ERROR: BPM RANGE 40-180");
    }
  }

  else if (cmd.startsWith("SET PMAX ")) {

    float value = cmd.substring(9).toFloat();

    if (value >= 50 && value <= 300) {
      PMAX = value;
      Serial.println("PMAX UPDATED");
    } else {
      Serial.println("ERROR: INVALID PMAX");
    }
  }

  else if (cmd == "PLOT ON") {
    plotterMode = true;
    Serial.println("PRESSURE PLOT MODE ENABLED");
  }

  else if (cmd == "PLOT OFF") {
    plotterMode = false;
    Serial.println("CSV MODE ENABLED");
    Serial.println("time_ms,pressure_mmHg,BPM,state");
  }

  else if (cmd == "CLEAR FAULT") {

    if (state == FAULT && pressure < PMAX) {
      state = IDLE;
      Serial.println("FAULT CLEARED");
    }
    else if (state == FAULT) {
      Serial.println("ERROR: PRESSURE STILL HIGH");
    }
    else {
      Serial.println("NO ACTIVE FAULT");
    }
  }

  else {
    Serial.println("ERROR: INVALID COMMAND");
  }
}

void setup() {

  Serial.begin(115200);

  // WATCHDOG CONFIGURATION

  esp_task_wdt_config_t wdt_config = {
    .timeout_ms = 5000,
    .idle_core_mask = 0,
    .trigger_panic = true
  };

  esp_err_t wdt_status = esp_task_wdt_init(&wdt_config);

  if (wdt_status == ESP_ERR_INVALID_STATE) {
    Serial.println("Watchdog already initialized");
  }
  else if (wdt_status != ESP_OK) {
    Serial.printf("Watchdog init error: %d\n", wdt_status);
  }

  esp_err_t add_status = esp_task_wdt_add(NULL);

  if (add_status == ESP_OK) {
    Serial.println("WATCHDOG ENABLED");
  }
  else {
    Serial.printf("Watchdog registration error: %d\n", add_status);
  }

  pinMode(FAULT_LED, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  analogReadResolution(12);
  analogSetPinAttenuation(PRESSURE_PIN, ADC_11db);

  ledcAttach(PUMP_PIN, 5000, 8);
  stopPump();

  // HARDWARE TIMER: 1 MHz
  sampleTimer = timerBegin(1000000);

  timerAttachInterrupt(sampleTimer, &onSampleTimer);

  // 100 Hz PRESSURE SAMPLING
  timerAlarm(sampleTimer, 10000, true, 0);

  Serial.println("==============================");
  Serial.println("PULSATILE FLOW PUMP CONTROLLER");
  Serial.println("==============================");

  Serial.println("time_ms,pressure_mmHg,BPM,state");

  Serial.println("Commands:");
  Serial.println("START");
  Serial.println("STOP");
  Serial.println("STATUS");
  Serial.println("SET BPM <40-180>");
  Serial.println("SET PMAX <50-300>");
  Serial.println("CLEAR FAULT");
  Serial.println("PLOT ON / PLOT OFF");
}


void loop() {

  // FEED WATCHDOG
  esp_task_wdt_reset();

  unsigned long now = millis();

  if (sampleDue) {

    noInterrupts();
    sampleDue = false;
    interrupts();

    int raw = analogRead(PRESSURE_PIN);

    float voltage = raw * 3.3 / 4095.0;
    float reading = voltage * 300.0 / 3.3;

    // IMMEDIATE OVERPRESSURE CHECK
    if (state == RUNNING && reading > PMAX) {
      enterFault();
    }

    // MOVING AVERAGE FILTER
    samples[sampleIndex] = reading;
    sampleIndex = (sampleIndex + 1) % 5;

    float total = 0;

    for (int i = 0; i < 5; i++) {
      total += samples[i];
    }

    pressure = total / 5.0;

    // SYSTOLIC AND DIASTOLIC TRACKING
    if (state == RUNNING) {

      if (!beatHasSample) {
        systolic = pressure;
        diastolic = pressure;
        beatHasSample = true;
      }

      if (pressure > systolic) {
        systolic = pressure;
      }

      if (pressure < diastolic) {
        diastolic = pressure;
      }
    }
  }

  if (state == RUNNING) {

    unsigned long beatPeriod = 60000UL / BPM;
    unsigned long elapsed = now - beatStart;

    if (elapsed >= beatPeriod) {

      beatStart = now;
      elapsed = 0;

      if (beatHasSample && !plotterMode) {

        Serial.print("Systolic: ");
        Serial.print(systolic);

        Serial.print(" Diastolic: ");
        Serial.println(diastolic);
      }

      systolic = 0;
      diastolic = 300;
      beatHasSample = false;
    }

    float phase = (float)elapsed / beatPeriod;

    int duty = 0;

    if (phase < 0.25) {
      duty = 40 + (int)(160.0 * phase / 0.25);
    }
    else if (phase < 0.35) {
      duty = 80;
    }

    ledcWrite(PUMP_PIN, duty);

  }
  else {
    stopPump();
  }
  digitalWrite(FAULT_LED, state == FAULT);

  if (
    digitalRead(BUTTON_PIN) == LOW &&
    now - lastButton > 250
  ) {

    lastButton = now;

    if (state == IDLE) {
      state = RUNNING;
      beatStart = now;
      beatHasSample = false;
    }
    else if (state == RUNNING) {
      state = IDLE;
    }
  }

  while (Serial.available()) {

    char c = Serial.read();

    if (c == '\n') {
      processCommand(command);
      command = "";
    }
    else if (c != '\r' && command.length() < 100) {
      command += c;
    }
  }

  if (now - lastTransmit >= 100) {

    lastTransmit = now;

    if (plotterMode) {
      Serial.println(pressure, 1);

    }
    else {

      Serial.print(now);
      Serial.print(",");

      Serial.print(pressure, 1);
      Serial.print(",");

      Serial.print(BPM);
      Serial.print(",");

      Serial.println(stateName());
    }
  }
}
