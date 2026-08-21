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

  test
  test2
*/

const uint8_t PELTIER_COUNT = 2;
const uint8_t IN1[PELTIER_COUNT] = {9, 5};
const uint8_t IN2[PELTIER_COUNT] = {10, 6};

// 动态设置两个方向的 PWM 功率（可通过串口或外部界面修改）。
volatile uint8_t testPower = 100;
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
    char c = Serial.read();

    // 支持：
    //  N - 暂停
    //  Y - 继续
    //  P<value> - 设置 testPower，例如 P50, P100, P150
    char cmd = toupper(c);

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
    else if (cmd == 'P')
    {
      // 读取后续数字直到非数字或超时
      String num = "";
      unsigned long start = millis();
      while (millis() - start < 50 && Serial.available() > 0)
      {
        char nc = Serial.peek();
        if (isDigit(nc))
        {
          num += (char)Serial.read();
        }
        else
        {
          break;
        }
      }
      if (num.length() > 0)
      {
        int v = num.toInt();
        if (v >= 0 && v <= 255)
        {
          testPower = (uint8_t)v;
          Serial.print("Test power set to: ");
          Serial.println(testPower);
        }
        else
        {
          Serial.println("Invalid power value");
        }
      }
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
    Serial.print(" / ");
    Serial.println(CYCLE_COUNT);
    Serial.print("Direction 1, PWM = ");
    Serial.println(testPower);
    directionOne(testPower);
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
      Serial.println(testPower);
      directionTwo(testPower);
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