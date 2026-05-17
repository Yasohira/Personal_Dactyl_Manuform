#include <Arduino.h>
#include <MCP23017.h>
#include <Keypad.h>

MCP23017 mcp = MCP23017(0x20);

uint8_t bitLookup[6] = {0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF};
uint8_t bitOutput[6];
bool bitMatrixRight[6][6];
bool lastCycleMatrixRight[6][6];
bool bitMatrixLeft[6][6];
bool lastCycleMatrixLeft[6][6];
int setupCount = 1;
bool setupDone = false;
uint8_t output;
#define CLEARFLAG true
uint16_t rightMap[6][6];
uint16_t leftMap[6][6];
byte rowPins[6] = {0, 1, 2, 3, 4, 5}; //1.Gets pullup; //3.Gets read
byte colPins[6] = {7, 8, 9,10,11,12}; //2. output low  //4.Output high (default high)

uint16_t leftSetup[6][6] = {
{KEY_ESC,         KEY_1, KEY_2,   KEY_3,      KEY_4,      KEY_5},
{KEY_TAB,         KEY_Q, KEY_W,   KEY_E,      KEY_R,      KEY_T},
{KEY_CAPS_LOCK,   KEY_A, KEY_S,   KEY_D,      KEY_F,      KEY_G},
{MODIFIERKEY_CTRL,KEY_Z, KEY_X,   KEY_C,      KEY_V,      KEY_B},
{'*','*',                KEY_LEFT,KEY_RIGHT,  KEY_SPACE,  MODIFIERKEY_SHIFT},
{'*','*',         MODIFIERKEY_GUI,MODIFIERKEY_ALT,KEY_TILDE, KEY_PRINTSCREEN}
};

// 1 2 3 4 on matrix

//On thumb cluster
// 2 3 
// 1 4

uint16_t rightSetup[6][6] = {
{KEY_6,           KEY_7,  KEY_8,      KEY_9,      KEY_0,          KEY_MINUS},
{KEY_Y,           KEY_U,  KEY_I,      KEY_O,      KEY_P,          KEY_EQUAL},
{KEY_H,           KEY_J,  KEY_K,      KEY_L,      KEY_SEMICOLON,  KEY_QUOTE},
{KEY_N,           KEY_M,  KEY_COMMA,  KEY_PERIOD, KEY_SLASH,      KEY_ENTER},
{KEY_DELETE,      KEY_BACKSPACE,      KEY_UP,     KEY_DOWN,         '*','*'},
{'0',             KEY_BACKSLASH,          KEY_LEFT_BRACE,KEY_RIGHT_BRACE,'*','*'}
};




void startContact() {
  Wire.begin();
  mcp.init();

  mcp.writeRegister(MCP23017Register::IODIR_A, 0xFF); //Bank A becomes an input
  mcp.writeRegister(MCP23017Register::IODIR_B, 0x81); //Bank B becomes an output

  Serial.begin(9600);
}

void flip(){
  for (int i = 0; i < 6; i++) { for (int j = 0; j < 6; j++) {
    rightMap[i][j] = rightSetup[5-i][j];
    leftMap[i][j] = leftSetup[i][5-j];
    
  }}
}

void setup() {
    startContact();  
    flip();
    for (int j = 0; j < 6; j++) {
      pinMode(rowPins[j], INPUT_PULLUP);
    }

}



void loop() {
  LOOPSTART:
  for (int i = 0; i < 6; i++) {
    mcp.writeRegister(MCP23017Register::OLAT_B, bitLookup[i]);
    pinMode(colPins[i], OUTPUT);
    digitalWrite(colPins[i], LOW);
    
    
    bitOutput[i] = ~mcp.readRegister(MCP23017Register::GPIO_A);
    for (int j = 0; j < 6; j++) {
      bitMatrixLeft[i][j] = !digitalRead(rowPins[j]);
    }

    digitalWrite(colPins[i], HIGH);
    pinMode(colPins[i], INPUT);

  
  if(bitOutput[i] == 81  || bitOutput[i] == 255) {
    Serial.println("MCP Setup error");
    Serial.end();
    delay(100);
    startContact();
    Serial.println("Attempting setup");
    setupDone = false;
    setupCount++;
    goto LOOPSTART;
  } else { 
    if (!setupDone) {
    Serial.print("Setup succesfull after attempt #");
    Serial.print(setupCount);
    Serial.println();
    setupDone = true;
    }
  }

  for (int j = 0; j < 6; j++) {
    bitMatrixRight[i][j] = bitRead(bitOutput[i], j+1);
  }

    if (CLEARFLAG) {
      bitOutput[i] = 00000000;
    }
  }

  //Keyboard execution, double stacked loop
  for (int i = 0; i < 6; i++) { for (int j = 0; j < 6; j++) {
  
    if (bitMatrixRight[i][j] != lastCycleMatrixRight[i][j]) { //Detect keypress by change
      if (bitMatrixRight[i][j]) {
        //Case Press
        Keyboard.press(rightMap[i][j]);
        Serial.print("Pressed  ");   Serial.println(rightMap[i][j], HEX);  
      } else {
        //Case Release
        Keyboard.release(rightMap[i][j]);
        Serial.print("Released ");   Serial.println(rightMap[i][j]);
      }
    }

    if (bitMatrixLeft[i][j] != lastCycleMatrixLeft[i][j]) {
      if (bitMatrixLeft[i][j]) {
        //Case Press
        Keyboard.press(leftMap[i][j]);
        Serial.print("Pressed  ");   Serial.println(leftMap[i][j], HEX);  
      } else {
        //Case Release
        Keyboard.release(leftMap[i][j]);
        Serial.print("Released ");   Serial.println(leftMap[i][j]);
      }
      
    }
  }}
  
  memcpy(lastCycleMatrixLeft,  bitMatrixLeft,  sizeof(bitMatrixLeft));
  memcpy(lastCycleMatrixRight, bitMatrixRight, sizeof(bitMatrixRight));
}
