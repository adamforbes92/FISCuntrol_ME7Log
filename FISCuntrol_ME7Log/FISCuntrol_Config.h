// Define ECU Pins
#define logFrequency 1              // logs Per Second
#define RXPin 19
#define TXPin 18
#define connectionAttempts 3             // attempt to reconnect to ECU x times
#define stateDebug 1                // if 1, will Serial print
#define showBootScreen 1            // 0 = off, 1 = Welcome message, 2 = Custom Logo
#define checkLED 1                 // 0 = off, 1 = do LED check

// Define FIS Screen Pins
#define fisCLK 49                   // - Arduino 13 - PB5.  FIS Clock Output
#define fisDATA 51                  // - Arduino 11 - PB3  FIS Data Output
#define fisENA 50                   // - Arduino 8 - PB0  FIS Enable Output

// Define Stalk Buttons
#define stalkPushUp 44              // input stalk UP
#define stalkPushDown 42            // input stalk DOWN
#define stalkPushReset 40           // input stalk RESET

#define stalkPushUpMonitor 44       // input stalk UP (to monitor when FIS Disabled)
#define stalkPushDownMonitor 42     // input stalk DOWN (to monitor when FIS Disabled)
#define stalkPushResetMonitor 40    // input stalk RESET (to monitor when FIS Disabled)

#define stalkPushUpReturn 48        // if FIS disable - use this to match stalk UP
#define stalkPushDownReturn 47      // if FIS disable - use this to match stalk DOWN
#define stalkPushResetReturn 46     // if FIS disable - use this to match stalk RESET

// Define Other Pins
#define ignitionMonitorPin 19       // pins 2, 3, 18, 19, 20, 21 are interrupt friendly.  Consider changing...
#define powerMonitorPin 17
#define chipEnable 15               // output for K-Line chip enable
#define output1 52                  // ancillary output (unused currently)

extern bool ignitionState = false;         // variable for reading the ignition pin status
extern bool ignitionStateRunOnce = false;  // variable for reading the first run loop
extern bool fisDisable = false;            // is the FIS turned off?
extern bool fisBeenToggled = false;        // been toggled on/off?  Don't display welcome if!

const uint32_t seedData[64] = {
  0x0A221289, 0x144890A1, 0x24212491, 0x290A0285,
  0x42145091, 0x504822C1, 0x0A24C4C1, 0x14252229,
  0x24250525, 0x2510A491, 0x28488863, 0x29148885,
  0x422184A5, 0x49128521, 0x50844A85, 0x620CC211,
  0x124452A9, 0x18932251, 0x2424A459, 0x29149521,
  0x42352621, 0x4A512289, 0x52A48911, 0x11891475,
  0x22346523, 0x4A3118D1, 0x64497111, 0x0AE34529,
  0x15398989, 0x22324A67, 0x2D12B489, 0x132A4A75,
  0x19B13469, 0x25D2C453, 0x4949349B, 0x524E9259,
  0x1964CA6B, 0x24F5249B, 0x28979175, 0x352A5959,
  0x3A391749, 0x51D44EA9, 0x564A4F25, 0x6AD52649,
  0x76493925, 0x25DE52C9, 0x332E9333, 0x68D64997,
  0x494947FB, 0x33749ACF, 0x5AD55B5D, 0x7F272A4F,
  0x35BD5B75, 0x3F5AD55D, 0x5B5B6DAD, 0x6B5DAD6B,
  0x75B57AD5, 0x5DBAD56F, 0x6DBF6AAD, 0x75775EB5,
  0x5AEDFED5, 0x6B5F7DD5, 0x6F757B6B, 0x5FBD5DBD
};

uint8_t KWPConnectionStatus;
int variableQuantity;
const unsigned long int KWPReconnectWait = 5500;
unsigned long int sampleDelay = 500;
unsigned long int timeoutClock, elapsed, logClock, retryClock;
byte rxBuf[0x90];
byte txBuf[0x90];
uint8_t loggingArray[0x80];
uint8_t checksum;
uint8_t returnLength;
uint8_t memoryErrors;
int16_t signedTemp;
char ECUPartNumber[0x0F];
char ECU1A94[0x0F];
uint8_t ecuID;
uint32_t seed;
const byte ECUAddress = 0x01;
int currentCard = 1;
int delayTime = 5;

int card1Pos = 0; int card1Count = 0;
int card2Pos = 0; int card2Count = 0;
int card3Pos = 0; int card3Count = 0;
int card4Pos = 0; int card4Count = 0;
int card5Pos = 0; int card5Count = 0;

struct variable {
  uint8_t variableCount;
  char variableName[0x0F];
  char variableAlias[0x0F];
  char variableUnit[0x08];
  uint32_t variableAddress;
  uint8_t variableSize;
  uint16_t variableBitmask;
  bool variableSigned;
  float variableConversionA;
  float variableConversionB;
  uint16_t variableRaw;
  float variableValue;
};

struct card1 {
  char variableName[0x0F];
  int variablePos;
  int FISline;
};

struct card2 {
  char variableName[0x0F];
  int variablePos;
  int FISline;
};

struct card3 {
  char variableName[0x0F];
  int variablePos;
  int FISline;
};

struct card4 {
  char variableName[0x0F];
  int variablePos;
  int FISline;
};

struct card5 {
  char variableName[0x0F];
  int variablePos;
  int FISline;
};

struct variable variables[42];
struct card1 card1[7];
struct card2 card2[7];
struct card3 card3[7];
struct card4 card4[7];
struct card5 card5[7];

//Memory Array 1
const int PROGMEM memoryArray[5][0x80] = { {0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0, 
                                            0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x0} ,
//Memory Array 2
                                    {0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 
                                    0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 
                                    0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 
                                    0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 0xC6, 0x7A, 0x38, 0x00, 
                                    0x6E, 0xA8, 0x81, 0x00, 0x00, 0x00, 0xF2, 0xF4, 0xCE, 0xE1, 0xA9, 0x84, 0x47, 0xF8, 0xB7, 0x00, 
                                    0x2D, 0x26, 0xD7, 0x10, 0x38, 0x00, 0xF2, 0xF4, 0xC0, 0x7A, 0xF2, 0xF5, 0xC2, 0x7A, 0x2D, 0x1D, 
                                    0x88, 0x80, 0x88, 0x70, 0x88, 0x60, 0xE6, 0xF8, 0x5E, 0x00, 0xE6, 0xF7, 0x04, 0x7A, 0x08, 0x44, 
                                    0xDC, 0x05, 0x98, 0x64, 0xD7, 0x00, 0x38, 0x00, 0xB8, 0x67, 0x08, 0x72, 0x02, 0xF8, 0x1E, 0xFF} ,
//Memory Array 3
                                   {0x70, 0x88, 0xED, 0xF6, 0xF2, 0xF4, 0x1C, 0xFF, 0xD7, 0x10, 0x38, 0x00, 0xF6, 0xF4, 0xC0, 0x7A, 
                                    0xF6, 0xF4, 0xC2, 0x7A, 0x98, 0x60, 0x98, 0x70, 0x98, 0x80, 0xFA, 0x00, 0x66, 0x3B, 0x88, 0xB0, 
                                    0x88, 0xA0, 0x88, 0x90, 0x88, 0x80, 0x88, 0x70, 0x88, 0x60, 0xE1, 0x0F, 0xF2, 0xF4, 0xCA, 0xE1, 
                                    0x49, 0x81, 0x2D, 0x04, 0xF2, 0xF4, 0xCE, 0xE1, 0x08, 0x41, 0x99, 0xF4, 0x49, 0xF0, 0x2D, 0x05, 
                                    0x49, 0xF3, 0x2D, 0x31, 0x49, 0xF4, 0x2D, 0x2F, 0x0D, 0x6C, 0xF0, 0x9C, 0xE7, 0xF8, 0xF7, 0x00, 
                                    0xB9, 0x89, 0x08, 0x91, 0xE6, 0xFA, 0x80, 0x7C, 0xE6, 0xFB, 0x38, 0x00, 0xD7, 0x00, 0x38, 0x00, 
                                    0xF3, 0xFC, 0xC4, 0x7A, 0x67, 0xFC, 0x7F, 0x00, 0x2D, 0x11, 0xDC, 0x1B, 0x98, 0x4A, 0x98, 0x5A, 
                                    0xF1, 0xEB, 0xE1, 0x0B, 0x49, 0xE2, 0x2D, 0x04, 0xDC, 0x05, 0x99, 0xD4, 0xB9, 0xD9, 0x08, 0x91} ,
//Memory Array 4
                                   {0xDC, 0x05, 0x99, 0xD4, 0xB9, 0xD9, 0x08, 0x91, 0x29, 0xC1, 0x3D, 0xEF, 0xF0, 0x49, 0x20, 0x4C, 
                                    0xE6, 0xF6, 0x00, 0x08, 0x74, 0xF6, 0x74, 0xE0, 0x98, 0x60, 0x98, 0x70, 0x98, 0x80, 0x98, 0x90, 
                                    0x98, 0xA0, 0x98, 0xB0, 0xDB, 0x00, 0xF2, 0xF4, 0xCA, 0xE1, 0x29, 0x82, 0xF1, 0xA8, 0xE1, 0x0B, 
                                    0xE6, 0xFA, 0x80, 0x7C, 0xE6, 0xFB, 0x38, 0x00, 0x49, 0xF3, 0x2D, 0x09, 0x06, 0xFA, 0x00, 0x01, 
                                    0xD7, 0x00, 0x38, 0x00, 0xF3, 0xFB, 0xC4, 0x7A, 0x47, 0xFB, 0x40, 0x00, 0x3D, 0xFE, 0xF2, 0xF4, 
                                    0xCE, 0xE1, 0x08, 0x42, 0x49, 0xA3, 0x8D, 0x19, 0x99, 0xE4, 0x99, 0xD4, 0x99, 0xC4, 0xF1, 0xFE, 
                                    0x67, 0xFE, 0xBF, 0x00, 0xDC, 0x2B, 0xB9, 0xCA, 0x08, 0xA1, 0xB9, 0xDA, 0x08, 0xA1, 0xDC, 0x0B, 
                                    0xB9, 0xEA, 0x08, 0xA1, 0xE1, 0x1E, 0x67, 0xFF, 0x40, 0x00, 0x3D, 0x01, 0x09, 0xE1, 0xDC, 0x0B} ,
//Memory Array 5
                                   {0xB9, 0xEA, 0x08, 0xA1, 0x09, 0xB1, 0x29, 0xA3, 0x0D, 0xE5, 0x67, 0xFB, 0x7F, 0x00, 0xD7, 0x00, 
                                    0x38, 0x00, 0xF7, 0xFB, 0xC4, 0x7A, 0xF0, 0x9C, 0xE7, 0xF8, 0xF7, 0x00, 0xB9, 0x89, 0xE0, 0x14, 
                                    0x0D, 0xB7, 0xE6, 0xF4, 0xFF, 0xF7, 0x64, 0xF4, 0x74, 0xE0, 0xF0, 0xE9, 0xE7, 0xF8, 0x7F, 0x00, 
                                    0xB9, 0x8E, 0x08, 0xE1, 0xE7, 0xF8, 0xB7, 0x00, 0xB9, 0x8E, 0x08, 0xE1, 0xE7, 0xF8, 0x12, 0x00, 
                                    0xB9, 0x8E, 0xE1, 0x38, 0x0D, 0xA9, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,} };

void declareStructures() {
  int t = 0;

  // define variables for logging here.  Use ME7 Output as a base.

//Engine Speed
#if 1
  strncpy(variables[t].variableName, "nmot_w", 0x0F);
  variables[t].variableAddress = 0x00F89C;
  variables[t].variableSize = 2;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = .025;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "RPM", 0x08);
  strncpy(variables[t].variableAlias, "EngineSpeed", 0x0F);
  t++;
#endif

//Mass Air Flow
#if 1
  strncpy(variables[t].variableName, "mshfm_w", 0x0F);
  variables[t].variableAddress = 0x00F9A4;
  variables[t].variableSize = 2;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = .0277778;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "g/s", 0x08);
  strncpy(variables[t].variableAlias, "MassAirFlow", 0x0F);
  t++;
#endif

//Engine Load
#if 1
  strncpy(variables[t].variableName, "rl_w", 0x0F);
  variables[t].variableAddress = 0x00F9B6;
  variables[t].variableSize = 2;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = .0234375;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "%", 0x08);
  strncpy(variables[t].variableAlias, "EngineLoad", 0x0F);
  t++;
#endif

//Ignition Reatard Knock Control Cylinder 1
#if 1
  strncpy(variables[t].variableName, "wkr_0", 0x0F);
  variables[t].variableAddress = 0x00F9D0;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = -0.75;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "KW", 0x08);
  strncpy(variables[t].variableAlias, "KnockCyl1", 0x0F);
  t++;
#endif

//Ignition Reatard Knock Control Cylinder 2
#if 1
  strncpy(variables[t].variableName, "wkr_1", 0x0F);
  variables[t].variableAddress = 0x00F9D1;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = -0.75;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "KW", 0x08);
  strncpy(variables[t].variableAlias, "KnockCyl2", 0x0F);
  t++;
#endif

//Ignition Reatard Knock Control Cylinder 3
#if 1
  strncpy(variables[t].variableName, "wkr_2", 0x0F);
  variables[t].variableAddress = 0x00F9D2;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = -0.75;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "KW", 0x08);
  strncpy(variables[t].variableAlias, "KnockCyl3", 0x0F);
  t++;
#endif

//Ignition Reatard Knock Control Cylinder 4
#if 1
  strncpy(variables[t].variableName, "wkr_3", 0x0F);
  variables[t].variableAddress = 0x00F9D3;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = -0.75;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "KW", 0x08);
  strncpy(variables[t].variableAlias, "KnockCyl4", 0x0F);
  t++;
#endif

//Ignition Timing Angle
#if 1
  strncpy(variables[t].variableName, "zwist", 0x0F);
  variables[t].variableAddress = 0x00FA04;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = 0.75;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "Degrees", 0x08);
  strncpy(variables[t].variableAlias, "Ign Angle Req", 0x0F);
  t++;
#endif

//Ignition Timing Angle Overall
#if 1
  strncpy(variables[t].variableName, "zwout", 0x0F);
  variables[t].variableAddress = 0x00FA06;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = 0.75;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "Degrees", 0x08);
  strncpy(variables[t].variableAlias, "Ign Angle Overall", 0x0F);
  t++;
#endif

//Battery Voltage
#if 1
  strncpy(variables[t].variableName, "ub", 0x0F);
  variables[t].variableAddress = 0x3808B2;
  variables[t].variableSize = 1;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = 0.0704;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "V", 0x08);
  strncpy(variables[t].variableAlias, "BatteryVoltage", 0x0F);
  t++;
#endif

//CPU Load
#if 1
  strncpy(variables[t].variableName, "perffilt_w", 0x0F);
  variables[t].variableAddress = 0x3825EA;
  variables[t].variableSize = 2;
  variables[t].variableBitmask = 0x00;
  variables[t].variableSigned = 0;
  variables[t].variableConversionA = 0.025;
  variables[t].variableConversionB = 0.00;
  strncpy(variables[t].variableUnit, "%", 0x08);
  strncpy(variables[t].variableAlias, "CPU Load", 0x0F);
  t++;
#endif

  variableQuantity = t;
}

void produceLoggerArray() {
  for (int t = 0; t < variableQuantity; t++) {
    if (variables[t].variableSize == 2) {
      loggingArray[t * 3] = 0x40 + (variables[t].variableAddress >> 16);
    } else {
      loggingArray[t * 3] = variables[t].variableAddress >> 16;
    }
    loggingArray[(t * 3) + 1] = variables[t].variableAddress >> 8;
    loggingArray[(t * 3) + 2] = variables[t].variableAddress;
  }
}

void populateCard1() {
  int card1Pos = 0;

  strncpy(card1[0].variableName, "perffilt_w", 0x0F);
  strncpy(card1[1].variableName, "rl_w", 0x0F);
  strncpy(card1[2].variableName, "NULL", 0x0F);
  strncpy(card1[3].variableName, "NULL", 0x0F);
  strncpy(card1[4].variableName, "NULL", 0x0F);
  strncpy(card1[5].variableName, "NULL", 0x0F);
  strncpy(card1[6].variableName, "NULL", 0x0F);
  strncpy(card1[7].variableName, "NULL", 0x0F);

  card1Count = 0;

  for (int card1Pos = 0; card1Pos < 7; card1Pos++) {
    for (int t = 0; t < variableQuantity; t++) {
      char *p;

      p = strstr(variables[t].variableName, card1[card1Pos].variableName);
      if (p) {
        card1[card1Pos].variablePos = t;
        card1[card1Pos].FISline = card1Count + 1;
        card1Count++;
      }
    }
  }
}

void populateCard2() {
  int card2Pos = 0;

  strncpy(card2[0].variableName, "wkr_0", 0x0F);
  strncpy(card2[1].variableName, "wkr_1", 0x0F);
  strncpy(card2[2].variableName, "wkr_2", 0x0F);
  strncpy(card2[3].variableName, "wkr_3", 0x0F);
  strncpy(card2[4].variableName, "NULL", 0x0F);
  strncpy(card2[5].variableName, "NULL", 0x0F);
  strncpy(card2[6].variableName, "NULL", 0x0F);
  strncpy(card2[7].variableName, "NULL", 0x0F);

  card2Count = 0;

  for (int card2Pos = 0; card2Pos < 7; card2Pos++) {
    for (int t = 0; t < variableQuantity; t++) {
      char *p;

      p = strstr(variables[t].variableName, card2[card2Pos].variableName);
      if (p) {
        card2[card2Pos].variablePos = t;
        card2[card2Pos].FISline = card2Count + 1;
        card2Count++;
      }
    }
  }
}

void populateCard3() {
  int card3Pos = 0;

  strncpy(card3[0].variableName, "zwist", 0x0F);
  strncpy(card3[1].variableName, "zwout", 0x0F);
  strncpy(card3[2].variableName, "NULL", 0x0F);
  strncpy(card3[3].variableName, "NULL", 0x0F);
  strncpy(card3[4].variableName, "NULL", 0x0F);
  strncpy(card3[5].variableName, "NULL", 0x0F);
  strncpy(card3[6].variableName, "NULL", 0x0F);
  strncpy(card3[7].variableName, "NULL", 0x0F);

  card3Count = 0;

  for (int card3Pos = 0; card3Pos < 7; card3Pos++) {
    for (int t = 0; t < variableQuantity; t++) {
      char *p;

      p = strstr(variables[t].variableName, card3[card3Pos].variableName);
      if (p) {
        card3[card3Pos].variablePos = t;
        card3[card3Pos].FISline = card3Count + 1;
        card3Count++;
      }
    }
  }
}

void populateCard4() {
  int card4Pos = 0;

  strncpy(card4[0].variableName, "ub", 0x0F);
  strncpy(card4[1].variableName, "rl_w", 0x0F);
  strncpy(card4[2].variableName, "NULL", 0x0F);
  strncpy(card4[3].variableName, "NULL", 0x0F);
  strncpy(card4[4].variableName, "NULL", 0x0F);
  strncpy(card4[5].variableName, "NULL", 0x0F);
  strncpy(card4[6].variableName, "NULL", 0x0F);
  strncpy(card4[7].variableName, "NULL", 0x0F);

  card4Count = 0;

  for (int card4Pos = 0; card4Pos < 7; card4Pos++) {
    for (int t = 0; t < variableQuantity; t++) {
      char *p;

      p = strstr(variables[t].variableName, card4[card4Pos].variableName);
      if (p) {
        card4[card4Pos].variablePos = t;
        card4[card4Pos].FISline = card4Count + 1;
        card4Count++;
      }
    }
  }
}

void populateCard5() {
  int card5Pos = 0;

  strncpy(card5[0].variableName, "mshfm_w", 0x0F);
  strncpy(card5[1].variableName, "nmot_w", 0x0F);
  strncpy(card5[2].variableName, "NULL", 0x0F);
  strncpy(card5[3].variableName, "NULL", 0x0F);
  strncpy(card5[4].variableName, "NULL", 0x0F);
  strncpy(card5[5].variableName, "NULL", 0x0F);
  strncpy(card5[6].variableName, "NULL", 0x0F);
  strncpy(card5[7].variableName, "NULL", 0x0F);

  card5Count = 0;

  for (int card5Pos = 0; card5Pos < 7; card5Pos++) {
    for (int t = 0; t < variableQuantity; t++) {
      char *p;

      p = strstr(variables[t].variableName, card5[card5Pos].variableName);
      if (p) {
        card5[card5Pos].variablePos = t;
        card5[card5Pos].FISline = card5Count + 1;
        card5Count++;
      }
    }
  }
}