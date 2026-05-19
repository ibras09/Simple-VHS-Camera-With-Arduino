#include <SPI.h>
#include <Wire.h>
#include <max7456.h>
#include <RTClib.h>

Max7456 osd;
RTC_DS3231 rtc;

#define BTN1 2 
#define BTN2 3 

int appMode = 0;

bool showDate = true;
bool showTime   = true;

unsigned long lastDebounce1 = 0;
unsigned long lastDebounce2 = 0;
unsigned long lastBothPress = 0;
const unsigned long debounceDelay = 200;

int lastBtn1State = HIGH;
int lastBtn2State = HIGH;

int  prevHour = -1, prevMinute = -1, prevSecond = -1;
int  prevDay  = -1, prevMonth  = -1, prevYear   = -1;
bool prevShowTime   = true;
bool prevShowDate = true;

int editField  = 0;
int editDay, editMonth, editYear, editHour, editMinute, editSecond;

const int fieldMin[] = { 1,  1, 2000,  0,  0,  0};
const int fieldMax[] = {31, 12, 2099, 23, 59, 59};
const char* fieldLabel[] = {"DAY  ", "MONTH ", "YEAR ", "HOUR   ", "MINUTE ", "SECOND "};

#define EDIT_ROW_LABEL    5
#define EDIT_ROW_VALUE    6
#define EDIT_ROW_PREVIEW  6
#define EDIT_ROW_HINT    10
#define EDIT_COL         7

void handleNormalMode(int btn1, int btn2);
void handleEditMode(int btn1, int btn2);
void enterEditMode();
void exitEditMode(bool save);
void drawEditMenu();
void clearEditMenu();
void incrementField();
int  getCurrentFieldValue();
void clearDate();
void clearTime();
void forceRedrawNormal();

void setup() {
  Serial.begin(115200);
  Wire.begin();

  if (!rtc.begin()) {
    Serial.println("RTC NOT FOUND");
    while (1);
  }
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);

  delay(510);

  SPI.begin();
  SPI.setClockDivider(SPI_CLOCK_DIV4); 
  SPI.setDataMode(SPI_MODE0);        
  SPI.setBitOrder(MSBFIRST);
  osd.init(10);
  osd.setDisplayOffsets(50, 18);
  osd.activateOSD();

  osd.print(":", 16, 10);
  osd.print(":", 19, 10);
  osd.print(":", 16, 9);
  osd.print(":", 19, 9);
}

void loop() {
  int btn1 = digitalRead(BTN1);
  int btn2 = digitalRead(BTN2);

  if (btn1 == LOW && btn2 == LOW) {
    if (millis() - lastBothPress > 600) {
      lastBothPress = millis();

      if (appMode == 0) {
        enterEditMode();
      } else {
        Serial.println("Edit Cancelled");
        exitEditMode(false);
      }

      while (digitalRead(BTN1) == LOW || digitalRead(BTN2) == LOW);
      lastBtn1State = HIGH;
      lastBtn2State = HIGH;
      delay(100);
      return;
    }
  }

  if (appMode == 0) {
    handleNormalMode(btn1, btn2);
  } else {
    handleEditMode(btn1, btn2);
  }

  lastBtn1State = btn1;
  lastBtn2State = btn2;
  delay(50);
}

void handleNormalMode(int btn1, int btn2) {
  if (btn1 == LOW && lastBtn1State == HIGH) {
    if (millis() - lastDebounce1 > debounceDelay) {
      showDate = !showDate;
      lastDebounce1 = millis();
      if (!showDate) clearDate();
      else prevDay = -1; 
    }
  }

  if (btn2 == LOW && lastBtn2State == HIGH) {
    if (millis() - lastDebounce2 > debounceDelay) {
      showTime = !showTime;
      lastDebounce2 = millis();
      if (!showTime) clearTime();
      else prevHour = -1; 
    }
  }

  DateTime now = rtc.now();

  if (showTime) {
    bool change = (now.hour()   != prevHour  ||
                    now.minute() != prevMinute ||
                    now.second() != prevSecond ||
                    showTime    != prevShowTime);
    if (change) {
      osd.print(":", 16, 10);
      osd.print(":", 19, 10);
      osd.print(now.hour(),   14, 10, 2, 0, true, false);
      osd.print(now.minute(), 17, 10, 2, 0, true, false);
      osd.print(now.second(), 20, 10, 2, 0, true, false);
      prevHour      = now.hour();
      prevMinute    = now.minute();
      prevSecond    = now.second();
      prevShowTime = showTime;
    }
  }

  if (showDate) {
    bool change = (now.day()   != prevDay   ||
                    now.month() != prevMonth  ||
                    now.year()  != prevYear   ||
                    showDate != prevShowDate);
    if (change) {
      osd.print(":", 16, 9);
      osd.print(":", 19, 9);
      osd.print(now.day(),   14, 9, 2, 0, true,  false);
      osd.print(now.month(), 17, 9, 2, 0, true,  false);
      osd.print(now.year(),  20, 9, 4, 0, false, false);
      prevDay          = now.day();
      prevMonth        = now.month();
      prevYear         = now.year();
      prevShowDate  = showDate;
    }
  }
}

void enterEditMode() {
  Serial.println("Enter mode edit RTC");
  appMode   = 1;
  editField = 0;

  DateTime now = rtc.now();
  editDay    = now.day();
  editMonth  = now.month();
  editYear   = now.year();
  editHour   = now.hour();
  editMinute = now.minute();
  editSecond = now.second();

  clearDate();
  clearTime();

  drawEditMenu();
}

void exitEditMode(bool save) {
  if (save) {
    rtc.adjust(DateTime(editYear, editMonth, editDay,
                        editHour, editMinute, editSecond));
    Serial.println("RTC Saved!");
  }

  appMode = 0;
  clearEditMenu();
  forceRedrawNormal();

  if (showTime)   { osd.print(":", 16, 10); osd.print(":", 19, 10); }
  if (showDate) { osd.print(":", 16, 9);  osd.print(":", 19, 9);  }
}

void handleEditMode(int btn1, int btn2) {
  if (btn1 == LOW && lastBtn1State == HIGH) {
    if (millis() - lastDebounce1 > debounceDelay) {
      lastDebounce1 = millis();
      editField++;

      if (editField > 5) {
        Serial.println("Auto Saved");
        exitEditMode(true);
        return;
      }
      drawEditMenu();
    }
  }

  if (btn2 == LOW && lastBtn2State == HIGH) {
    if (millis() - lastDebounce2 > debounceDelay) {
      lastDebounce2 = millis();
      incrementField();
      drawEditMenu();
    }
  }
}

void incrementField() {
  switch (editField) {
    case 0: editDay++;    if (editDay    > fieldMax[0]) editDay    = fieldMin[0]; break;
    case 1: editMonth++;  if (editMonth  > fieldMax[1]) editMonth  = fieldMin[1]; break;
    case 2: editYear++;   if (editYear   > fieldMax[2]) editYear   = fieldMin[2]; break;
    case 3: editHour++;   if (editHour   > fieldMax[3]) editHour   = fieldMin[3]; break;
    case 4: editMinute++; if (editMinute > fieldMax[4]) editMinute = fieldMin[4]; break;
    case 5: editSecond++; if (editSecond > fieldMax[5]) editSecond = fieldMin[5]; break;
  }
}

void drawEditMenu() {
  osd.print("SET ", EDIT_COL, EDIT_ROW_LABEL);
  osd.print(fieldLabel[editField], EDIT_COL + 4, EDIT_ROW_LABEL);

  int val = getCurrentFieldValue();
  if (editField == 2) {
    osd.print(val, EDIT_COL + 2, EDIT_ROW_VALUE, 4, 0, false, false);
  } else {
    osd.print("    ", EDIT_COL + 2, EDIT_ROW_VALUE);
    osd.print(val,    EDIT_COL + 3, EDIT_ROW_VALUE, 2, 0, true, false);
  }

  osd.print(editDay,    EDIT_COL,      EDIT_ROW_PREVIEW, 2, 0, true,  false);
  osd.print(":",        EDIT_COL + 2,  EDIT_ROW_PREVIEW);
  osd.print(editMonth,  EDIT_COL + 3,  EDIT_ROW_PREVIEW, 2, 0, true,  false);
  osd.print(":",        EDIT_COL + 5,  EDIT_ROW_PREVIEW);
  osd.print(editYear,   EDIT_COL + 6,  EDIT_ROW_PREVIEW, 4, 0, false, false);
  osd.print(" ",        EDIT_COL + 10, EDIT_ROW_PREVIEW);
  osd.print(editHour,   EDIT_COL + 11, EDIT_ROW_PREVIEW, 2, 0, true,  false);
  osd.print(":",        EDIT_COL + 13, EDIT_ROW_PREVIEW);
  osd.print(editMinute, EDIT_COL + 14, EDIT_ROW_PREVIEW, 2, 0, true,  false);
  osd.print(":",        EDIT_COL + 16, EDIT_ROW_PREVIEW);
  osd.print(editSecond, EDIT_COL + 17, EDIT_ROW_PREVIEW, 2, 0, true,  false);

  osd.print("T1:NEXT  T2:+", EDIT_COL, EDIT_ROW_HINT);
}

void clearEditMenu() {
  osd.print("              ", EDIT_COL, EDIT_ROW_LABEL);
  osd.print("              ", EDIT_COL, EDIT_ROW_VALUE);
  osd.print("                   ", EDIT_COL, EDIT_ROW_PREVIEW);
  osd.print("              ", EDIT_COL, EDIT_ROW_HINT);
}

int getCurrentFieldValue() {
  switch (editField) {
    case 0: return editDay;
    case 1: return editMonth;
    case 2: return editYear;
    case 3: return editHour;
    case 4: return editMinute;
    case 5: return editSecond;
  }
  return 0;
}

void clearDate() {
  osd.print("  ", 14, 9);
  osd.print("  ", 17, 9);
  osd.print("    ", 20, 9);
  osd.print(" ", 16, 9);
  osd.print(" ", 19, 9);
}

void clearTime() {
  osd.print("  ", 14, 10);
  osd.print("  ", 17, 10);
  osd.print("  ", 20, 10);
  osd.print(" ", 16, 10);
  osd.print(" ", 19, 10);
}

void forceRedrawNormal() {
  prevHour    = -1; prevMinute = -1; prevSecond = -1;
  prevDay     = -1; prevMonth  = -1; prevYear   = -1;
  prevShowTime   = !showTime;
  prevShowDate = !showDate;
}
