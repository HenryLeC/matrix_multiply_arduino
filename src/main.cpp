#include <Arduino.h>

#define CLK 3
#define RST 4

#define M_READY 15 // 17 on FPGA
#define M_VALID 14 // 48 on FPGA

#define S_VALID 20
#define S_READY 17

// put function declarations here:
void clock_pulse(void);

volatile int current_index = -1;

byte interlacedMatries[18];
byte matrixA[9];
byte matrixB[9];
bool matricesInput = false;

volatile byte result[9];
volatile int current_res_index = 0;

bool output = false;

String inputString = "";     // a String to hold incoming data
bool stringComplete = false; // whether the string is complete

inline byte float_to_fixed(float input)
{
  return (byte)(round(input * (1 << 4)));
}

inline float fixed_to_float(byte input)
{
  return ((double)input / (double)(1 << 4));
}

bool inputMatrix()
{
  static byte aIndex = 0;
  static byte bIndex = 0;

  if (stringComplete)
  {
    if (aIndex < 9)
    {
      float num = atof(inputString.c_str());
      matrixA[aIndex] = float_to_fixed(num);
      Serial.print("MatrixA[");
      Serial.print(aIndex);
      Serial.print("] = ");
      Serial.println(matrixA[aIndex], 16);
      aIndex++;
    }
    else if (bIndex < 9)
    {
      float num = atof(inputString.c_str());
      matrixB[bIndex] = float_to_fixed(num);
      Serial.print("MatrixB[");
      Serial.print(bIndex);
      Serial.print("] = ");
      Serial.println(matrixB[bIndex], 16);
      bIndex++;
    }
    stringComplete = false;
    inputString = "";
  }
  else if (aIndex == 9 && bIndex == 9)
  {
    interlacedMatries[0] = matrixB[0];
    interlacedMatries[1] = matrixB[1];
    interlacedMatries[2] = matrixB[2];

    interlacedMatries[3] = matrixA[0];
    interlacedMatries[4] = matrixA[3];
    interlacedMatries[5] = matrixA[6];

    interlacedMatries[6] = matrixB[3];
    interlacedMatries[7] = matrixB[4];
    interlacedMatries[8] = matrixB[5];

    interlacedMatries[9] = matrixA[1];
    interlacedMatries[10] = matrixA[4];
    interlacedMatries[11] = matrixA[7];

    interlacedMatries[12] = matrixB[6];
    interlacedMatries[13] = matrixB[7];
    interlacedMatries[14] = matrixB[8];

    interlacedMatries[15] = matrixA[2];
    interlacedMatries[16] = matrixA[5];
    interlacedMatries[17] = matrixA[8];
    return true;
  }

  return false;
}

void setup()
{
  Serial.begin(9600);
  delay(100);
  Serial.println("Initializing!");

  DDRB = 0xFF;
  DDRC = 0x00;

  pinMode(CLK, INPUT);
  pinMode(RST, OUTPUT);

  pinMode(M_READY, INPUT);
  pinMode(M_VALID, OUTPUT);
  pinMode(S_VALID, INPUT);
  pinMode(S_READY, OUTPUT);

  digitalWrite(RST, LOW);
  digitalWrite(M_VALID, LOW);
  digitalWrite(S_READY, LOW);

  delay(50);
  // noInterrupts();
}

void loop()
{
  if (!matricesInput)
  {
    if (Serial.available())
    {
      // get the new byte:
      char inChar = (char)Serial.read();
      Serial.print(inChar);
      // add it to the inputString:
      inputString += inChar;
      // if the incoming character is a newline, set a flag so the main loop can
      // do something about it:
      if (inChar == '\n')
      {
        stringComplete = true;
      }
    }
    matricesInput = inputMatrix();
    if (matricesInput)
    {
      attachInterrupt(digitalPinToInterrupt(CLK), clock_pulse, RISING);
      PORTB = interlacedMatries[0];
      digitalWrite(M_VALID, HIGH);
      digitalWrite(S_READY, HIGH);
      digitalWrite(RST, HIGH);
    }
  }
  else
  {
    if (!output && current_index == 18 && current_res_index == 9)
    {
      output = true;
      for (int i = 0; i < 9; i++)
      {
        Serial.print(result[i], 16);
        Serial.print(' ');
      }
      Serial.println();
      for (int i = 0; i < 3; i++)
      {
        for (int j = 0; j < 3; j++)
        {
          Serial.print(fixed_to_float(result[3 * i + j]), 4);
          Serial.print(' ');
        }
        Serial.print('\n');
      }
      digitalWrite(M_VALID, LOW);
    }
  }
}

void clock_pulse()
{
  if (digitalRead(M_READY) && current_index < 18)
  {
    current_index += 1;
    PORTB = interlacedMatries[current_index];
  }

  if (digitalRead(S_VALID) && current_res_index < 9)
  {
    result[current_res_index] = *portInputRegister(3);
    current_res_index += 1;
  }
}
