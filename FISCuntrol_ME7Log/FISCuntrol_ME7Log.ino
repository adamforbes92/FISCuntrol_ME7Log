#include "FISCuntrol_Config.h"
#include <arduino-timer.h>
#include "bootMessage.h"
#include "buttonClick.h"
#include "FISWriter.h"
#include "KWP2000.h"
#include "test.h"

VW2002FISWriter fisWriter(fisCLK, fisDATA, fisENA);
GetBootMessage getBootMessage;
GetButtonClick stalkPushUpButton(stalkPushUp, LOW, CLICKBTN_PULLUP);
GetButtonClick stalkPushDownButton(stalkPushDown, LOW, CLICKBTN_PULLUP);
GetButtonClick stalkPushResetButton(stalkPushReset, LOW, CLICKBTN_PULLUP);

String fisLine1;
String fisLine2;
String fisLine3;
String fisLine4;
String fisLine5;
String fisLine6;
String fisLine7;
String fisLine8;

auto timer = timer_create_default();

void setup() {
#if stateDebug
  Serial.begin(115200);
#endif

  stalkPushUpButton.debounceTime = 20;     // Debounce timer in ms
  stalkPushUpButton.multiclickTime = 350;  // Time limit for multi clicks
  stalkPushUpButton.longClickTime = 2500;  // time until "held-down clicks" register

  stalkPushDownButton.debounceTime = 20;     // Debounce timer in ms
  stalkPushDownButton.multiclickTime = 350;  // Time limit for multi clicks
  stalkPushDownButton.longClickTime = 2500;  // time until "held-down clicks" register

  stalkPushResetButton.debounceTime = 20;     // Debounce timer in ms
  stalkPushResetButton.multiclickTime = 350;  // Time limit for multi clicks
  stalkPushResetButton.longClickTime = 2500;  // time until "held-down clicks" register

  pinMode(TXPin, OUTPUT);  // Configure TX of K-line as Digital Output (only required for Slow Init)
  pinMode(RXPin, INPUT);   // Configure TX of K-line as Digital Output (only required for Slow Init)

  digitalWrite(TXPin, HIGH);  // Idle K Line High

  pinMode(chipEnable, OUTPUT);     // Set Pin 15 (Chip Enable)
  digitalWrite(chipEnable, HIGH);  // Drive Chip Enable High (to allow transmission)

  pinMode(stalkPushUpReturn, OUTPUT);     // Configure TX of K-line as Digital Output (only required for Slow Init)
  pinMode(stalkPushDownReturn, OUTPUT);   // Configure TX of K-line as Digital Output (only required for Slow Init)
  pinMode(stalkPushResetReturn, OUTPUT);  // Configure TX of K-line as Digital Output (only required for Slow Init)

  pinMode(stalkPushUp, OUTPUT);     // Configure TX of K-line as Digital Output (only required for Slow Init)
  pinMode(stalkPushDown, OUTPUT);   // Configure TX of K-line as Digital Output (only required for Slow Init)
  pinMode(stalkPushReset, OUTPUT);  // Configure TX of K-line as Digital Output (only required for Slow Init)
  pinMode(13, OUTPUT);              // Configure TX of K-line as Digital Output (only required for Slow Init)
  simulateOutputTest();
}//

void loop() {
  ignitionState = digitalRead(ignitionMonitorPin);

  stalkPushDownButton.Update();
  stalkPushUpButton.Update();
  stalkPushResetButton.Update();
  timer.tick();  // click the timer over

  //If the ignition is currently "on" then work out the message
  if (ignitionState == HIGH && !ignitionStateRunOnce) {  //&& !fisBeenToggled)
#if stateDebug
    Serial.println(F("Return & Display Boot Message"));
#endif
    ignitionStateRunOnce = true;  // set ignStateRunOnce to stop redisplay of welcome message until ign. off.

    getBootMessage.returnBootMessage();  //find out the boot message
#if stateDebug
    Serial.println(fisLine1);
    Serial.println(fisLine2);
    Serial.println(fisLine3);
    Serial.println(fisLine4);
    Serial.println(fisLine5);
    Serial.println(fisLine6);
    Serial.println(fisLine7);
    Serial.println(fisLine8);
#endif
    getBootMessage.displayBootImage();  //display the boot message
    //getBootMessage.displayBootMessage();  //TODO: build graph support!

    fisWriter.write_text_full(0, 24, "Connecting to ECU...");

#if stateDebug
    Serial.println(F("Serial Connection Established"));
    Serial.println(F("Declaring Structures..."));
#endif

    declareStructures();

#if stateDebug
    Serial.println(F("Logged Variables:"));
    printLabels();
    Serial.println(F(""));
#endif

#if stateDebug
    Serial.println(F("Producing Logger Array..."));
    Serial.println(F(""));
#endif
    produceLoggerArray();

#if stateDebug
    Serial.println(F("Populate Card 1..."));
#endif
    populateCard1();
#if stateDebug
    Serial.println(F("Populate Card 2..."));
#endif
    populateCard2();
#if stateDebug
    Serial.println(F("Populate Card 3..."));
#endif
    populateCard3();
#if stateDebug
    Serial.println(F("Populate Card 4..."));
#endif
    populateCard4();
#if stateDebug
    Serial.println(F("Populate Card 5..."));
#endif
    populateCard5();

    if (KWPInit() == true) {
      fisWriter.write_text_full(0, 24, "Connected to ECU...");
    } else {
      fisWriter.write_text_full(0, 24, "Unable to Connect...");
    }
  }

  if (ignitionState == LOW) {
    // turned off ignition, reset runonce and KWP status
    ignitionStateRunOnce = false;
    KWPConnectionStatus = 0;
  }
}

void blinkLED(int duration, int pinRef) {
  digitalWrite(pinRef, LOW);
  delay(duration);
  digitalWrite(pinRef, HIGH);
  delay(duration);
}

void simulateOutputTest() {
#if stateDebug
  Serial.println(F("LED Dance"));
#endif
  digitalWrite(stalkPushUpReturn, HIGH);
  digitalWrite(stalkPushDownReturn, HIGH);
  digitalWrite(stalkPushResetReturn, HIGH);

  digitalWrite(stalkPushUp, HIGH);
  digitalWrite(stalkPushDown, HIGH);
  digitalWrite(stalkPushReset, HIGH);
  digitalWrite(13, HIGH);

  blinkLED(150, stalkPushUp);
  blinkLED(150, stalkPushDown);
  blinkLED(150, stalkPushReset);

  blinkLED(150, stalkPushUpReturn);
  blinkLED(150, stalkPushDownReturn);
  blinkLED(150, stalkPushResetReturn);
}

bool KWPInit() {
  while (KWPConnectionStatus == 0) {  //slow init process
    if (KWPConnect()) {
      KWPConnectionStatus = 1;
    } else {
      Serial.println("Unable to establish connection");
      while (1) {
        //stop program
      }
    }
  }

  while (KWPConnectionStatus == 1) {  //Configure Development Session and Set Speed
                                      //if (KWPGetSeed() == 1) {
                                      //if (KWPGetSecurityAccess() == 1) {
    StartDiagnosticDevelopmentSession();
    //if (accessTimingParameters() == 1) {
    KWPConnectionStatus = 2;
    //}
    //}
    //}
  }

  while (KWPConnectionStatus == 2) {  //configure Memory blocks
    Serial.println("Reading Memory Addresses");
    //readMemoryByAddress(0x00E1B0, 4);
    //readMemoryByAddress(0x00E228, 4);
    Serial.println("Writing Memory Addresses");
    writeMemoryArrayByAddress(0x387A00, 1, 0x80);
    writeMemoryArrayByAddress(0x387A80, 2, 0x80);
    writeMemoryArrayByAddress(0x387B00, 3, 0x80);
    writeMemoryArrayByAddress(0x387B80, 4, 0x80);
    writeMemoryArrayByAddress(0x387C00, 5, 0x46);
    memoryErrors = verifyWrittenData(0x387A00, 1, 0x80);
    if (memoryErrors) {
      Serial.print("0x");
      Serial.print(memoryErrors, HEX);
      Serial.println(" in block 1");
    }
    memoryErrors = verifyWrittenData(0x387A80, 2, 0x80);
    if (memoryErrors) {
      Serial.print("0x");
      Serial.print(memoryErrors, HEX);
      Serial.println(" in block 2");
    }
    memoryErrors = verifyWrittenData(0x387B00, 3, 0x80);
    if (memoryErrors) {
      Serial.print("0x");
      Serial.print(memoryErrors, HEX);
      Serial.println(" in block 3");
    }
    memoryErrors = verifyWrittenData(0x387B80, 4, 0x80);
    if (memoryErrors) {
      Serial.print("0x");
      Serial.print(memoryErrors, HEX);
      Serial.println(" in block 4");
    }
    memoryErrors = verifyWrittenData(0x387C00, 5, 0x46);
    if (memoryErrors) {
      Serial.print("0x");
      Serial.print(memoryErrors, HEX);
    } else {
      Serial.println("No");
    }
    Serial.println(" errors in block 5");
    Serial.println("Rereading Memory Address");
    readMemoryByAddress(0x00E228, 4);
    Serial.println("Writing Memory Address");
    writeMemoryByAddressFourBytes(0x00E228, 0x003AE100);
    Serial.println("Sending Tester Present Message");
    testerPresent();
    Serial.println("Configuring Logging Messages");
    writeLoggingArray();
    KWPConnectionStatus = 3;
    Serial.println("Setting Timing Clock");
    logClock = millis() + sampleDelay;
  }

  while (KWPConnectionStatus == 3) {
    if (logClock <= millis()) {
      Serial.println("getting Log");
      getLogData();
      for (int t = 0; t < variableQuantity; t++) {
        for (int n = 0; n < 0x0F; n++) {
          Serial.print(variables[t].variableName[n]);
        }
        Serial.print("= ");
        Serial.println(variables[t].variableValue, 6);
      }
      logClock = millis() + sampleDelay;
      while (1) {
      }
    }
  }
}
