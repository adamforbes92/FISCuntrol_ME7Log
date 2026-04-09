/* Special dates:
    Birthday
    Christmas
    Friday
    Normal (Good morning, good evening...)
*/
#include "BootMessage.h"
#include "FISWriter.h"
#include "Wire.h"
#include "RTC.h"
#include "Bitmap.h"

RTC_DS1307 rtc_time;    //  Real Time Clock DS1307 for actual date/time functions

const char daysOfTheWeek[7][12] PROGMEM = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const char chrAdam[] = "ADAM!";
const char chrSmile[] = ":)";

String CurrentMonth = "";
String CurrentDay = "";
String CurrentMinute = "";
String CombinedDayMonth = "";
byte currentHour = 0;

void GetBootMessage::returnBootMessage()
{
  //Get the current hour.  Minute not required.
  //Failsafe incase time can't be calculated
  fisLine3 = "WELCOME";
  fisLine4 = "ADAM!";

  rtc_time.begin();
  rtc_time.adjust(DateTime(F(__DATE__), F(__TIME__)));

  DateTime now_time = rtc_time.now();

  CurrentMonth = String(now_time.month(), DEC);
  CurrentDay = String(now_time.day(), DEC);
  CurrentMinute = String(now_time.minute(), DEC);

  currentHour = now_time.hour(), DEC;
  CombinedDayMonth = CurrentDay + CurrentMonth;

  switch (CombinedDayMonth.toInt()) {
    //C drops leading zero.  Compare for special dates.  DayMonth.  So Jan 01 is 11, Jan 02 is 12
    //Birthday
    case 2512:
      fisLine3 = "MERRY";
      fisLine4 = "CHRISTMAS!";

      fisLine6 = chrSmile;
      break;

    case 11:
      fisLine3 = "HAPPY NEW";
      fisLine4 = "YEAR ADAM!";

      fisLine6 = chrSmile;
      break;

    case 145:
      fisLine3 = "HAPPY BIRTHDAY";
      fisLine4 = "ADAM!";

      fisLine6 = chrSmile;
      break;

    case 205:
      fisLine3 = "ENJOY THE";
      fisLine4 = "WEDDING!";

      fisLine6 = chrSmile;
      break;

    //Today (for debug!)
    case 255:
      fisLine3 = "ENJOY";
      fisLine4 = "VOLKSFLING!";

      fisLine6 = chrSmile;
      break;

    //Today (for debug!)
    case 227:
      fisLine3 = "HAPPY";
      fisLine4 = "ANNIVERSARY!";

      fisLine6 = chrSmile;
      break;

    //Today (for debug!)
    case 318:
      fisLine3 = "ENJOY";
      fisLine4 = "EDITION 38!";

      fisLine6 = chrSmile;
      break;

    //Default (if not special day!)
    default:
      if (currentHour >= 0 && currentHour < 12)
      {
        fisLine3 = "GOOD MORNING";
        fisLine4 = chrAdam;
      }

      if (currentHour >= 12 && currentHour < 18)
      {
        fisLine3 = "GOOD AFTERNOON";
        fisLine4 = chrAdam;
      }

      if (currentHour >= 18 && currentHour < 24)
      {
        fisLine3 = "GOOD EVENING";
        fisLine4 = chrAdam;
      }
      break;
  }
}

void GetBootMessage::displayBootMessage()
{
  //Init the display and clear the screen
  fisWriter.FIS_init();
  delay(200);
  fisWriter.init_graphic();

  //Display the greeting.  40/48 is the height.
  fisWriter.write_text_full(0, 24, fisLine1);
  fisWriter.write_text_full(0, 32, fisLine2); delay(5);
  fisWriter.write_text_full(0, 40, fisLine3); delay(5);
  fisWriter.write_text_full(0, 48, fisLine4); delay(5);
  fisWriter.write_text_full(0, 56, fisLine5); delay(5);
  fisWriter.write_text_full(0, 64, fisLine6); delay(5);
  fisWriter.write_text_full(0, 72, fisLine7); delay(5);
  fisWriter.write_text_full(0, 80, fisLine8); delay(5);
  delay(3500);
}

void GetBootMessage::displayBootImage()
{
  //Init the display and clear the screen
  fisWriter.FIS_init();
  delay(200);
  fisWriter.init_graphic();
  //delay(5);

  //Display the greeting.  40/48 is the height.
  fisWriter.GraphicFromArray(0, 0, 64, 65, Q, 1);
  fisWriter.GraphicFromArray(0, 70, 64, 16, QBSW, 1);
  delay(3500);
}
