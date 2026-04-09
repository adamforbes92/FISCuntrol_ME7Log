#include "Arduino.h"

#ifndef GetBootMessage_h
#define GetBootMessage_h

extern String fisLine1;
extern String fisLine2;
extern String fisLine3;
extern String fisLine4;
extern String fisLine5;
extern String fisLine6;
extern String fisLine7;
extern String fisLine8;

extern class VW2002FISWriter fisWriter;
extern class RTC_DS1307 rtc_time;
extern class RTC_Millis rtc;

class GetBootMessage
{
  public:
    void returnBootMessage();
    void displayBootMessage();
    void displayBootImage();
  private:

};
#endif

