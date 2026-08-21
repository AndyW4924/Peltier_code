#include <Arduino.h>

/*
  TES1-4902 Peltier + DRV8833 test

  Arduino D9  -> Peltier #1 AIN1
  Arduino D10 -> Peltier #1 AIN2
  Arduino D5  -> Peltier #2 AIN1
  Arduino D6  -> Peltier #2 AIN2

  AO1 + BO1 -> Peltier red
  AO2 + BO2 -> Peltier black

  External regulated 5.0 V:
  +5 V -> DRV8833 VM
  GND  -> DRV8833 GND
  Arduino GND -> DRV8833 GND
  control temperature
*/

const uint8_t PELTIER_COUNT = 2;
const uint8_t IN1[PELTIER_COUNT] = {9, 5};
const uint8_t IN2[PELTIER_COUNT] = {10, 6};

// 统一设置两个方向的 PWM 功率。
const uint8_t TEST_POWER = 100;
const uint32_t DIRECTION_1_RUN_MS = 20000;
const uint32_t DIRECTION_2_RUN_MS = 20000;
const uint32_t STOP_BETWEEN_DIRECTIONS_MS = 5000;
const uint8_t CYCLE_COUNT = 3;

enum TestState
{
  STATE_DIRECTION_1,
  STATE_STOP_1,
  STATE_DIRECTION_2,
  STATE_STOP_2,
  STATE_FINISHED
};

TestState testState = STATE_DIRECTION_1;
bool running = true;
uint8_t currentCycle = 0;
uint32_t stateStartMs = 0;

void peltierOff()
{
  for (uint8_t i = 0; i < PELTIER_COUNT; i++)
  {
    analogWrite(IN1[i], 0);
    analogWrite(IN2[i], 0);
    digitalWrite(IN1[i], LOW);
    digitalWrite(IN2[i], LOW);
  }
}

void directionOne(uint8_t power)
{
  for (uint8_t i = 0; i < PELTIER_COUNT; i++)
  {
    digitalWrite(IN2[i], LOW);
    analogWrite(IN1[i], power);
  }
}

void directionTwo(uint8_t power)
{
  for (uint8_t i = 0; i < PELTIER_COUNT; i++)
  {
    digitalWrite(IN1[i], LOW);
    analogWrite(IN2[i], power);
  }
}

void handleSerialCommands()
{
  while (Serial.available() > 0)
  {
    char cmd = toupper(Serial.read());

    if (cmd == 'N')
    {
      running = false;
      peltierOff();
      Serial.println("Paused. Input y to continue.");
    }
    else if (cmd == 'Y')
    {
      running = true;
      Serial.println("Resumed.");
    }
  }
}

void setup()
{
  Serial.begin(115200);

  for (uint8_t i = 0; i < PELTIER_COUNT; i++)
  {
    pinMode(IN1[i], OUTPUT);
    pinMode(IN2[i], OUTPUT);
  }

  peltierOff();

  Serial.println("Input n to stop, y to continue.");
  Serial.println("Starting test...");
  testState = STATE_DIRECTION_1;
  currentCycle = 0;
  stateStartMs = millis();
}

void loop()
{
  handleSerialCommands();

  if (!running)
  {
    return;
  }

  if (testState == STATE_FINISHED)
  {
    Serial.println("Test finished, Peltier OFF");
    peltierOff();
    running = false;
    return;
  }

  if (testState == STATE_DIRECTION_1)
  {
    if (currentCycle == 0 && stateStartMs == 0)
    {
      stateStartMs = millis();
    }

    if (currentCycle >= CYCLE_COUNT)
    {
      testState = STATE_FINISHED;
      return;
    }

    Serial.print("Cycle ");
    Serial.print(currentCycle + 1);
    Serial.println(" / 3");
    Serial.print("Direction 1, PWM = ");
    Serial.println(TEST_POWER);
    directionOne(TEST_POWER);
    testState = STATE_STOP_1;
    stateStartMs = millis();
    return;
  }

  if (testState == STATE_STOP_1)
  {
    if (millis() - stateStartMs >= DIRECTION_1_RUN_MS)
    {
      Serial.println("Peltier OFF");
      peltierOff();
      testState = STATE_DIRECTION_2;
      stateStartMs = millis();
    }
    return;
  }

  if (testState == STATE_DIRECTION_2)
  {
    if (millis() - stateStartMs >= STOP_BETWEEN_DIRECTIONS_MS)
    {
      Serial.print("Direction 2, PWM = ");
      Serial.println(TEST_POWER);
      directionTwo(TEST_POWER);
      testState = STATE_STOP_2;
      stateStartMs = millis();
    }
    return;
  }

  if (testState == STATE_STOP_2)
  {
    if (millis() - stateStartMs >= DIRECTION_2_RUN_MS)
    {
      Serial.println("Peltier OFF");
      peltierOff();
      currentCycle++;
      testState = STATE_DIRECTION_1;
      stateStartMs = millis();
    }
  }
}