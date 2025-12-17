#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int btnHour = 10;
const int btnMinute = 9;
const int potPin = A0;
const int buzzerPin = 13;

int currentHour = 8;
int currentMinute = 30;
int currentSecond = 0;
int currentDay = 1;

bool isSchoolTime = false;
bool isLesson = true;
int lessonNumber = 1;
bool alarmActive = false;

int lessonStarts[] = {
  8*60 + 30,
  9*60 + 15,
  10*60 + 0,
  10*60 + 45,
  11*60 + 30,
  13*60 + 0,
  13*60 + 45,
  14*60 + 30,
  15*60 + 15,
  16*60 + 0
};

int lessonEnds[] = {
  9*60 + 10,
  9*60 + 55,
  10*60 + 40,
  11*60 + 25,
  12*60 + 10,
  13*60 + 40,
  14*60 + 25,
  15*60 + 10,
  15*60 + 55,
  16*60 + 40
};

const char* daysOfWeek[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};

unsigned long lastSecondTime = 0;
unsigned long alarmStartTime = 0;
const int alarmDuration = 2000;

bool lastHourState = HIGH;
bool lastMinuteState = HIGH;
unsigned long lastHourPress = 0;
unsigned long lastMinutePress = 0;
const unsigned long buttonDebounce = 300;

void setup() {
  pinMode(btnHour, INPUT_PULLUP);
  pinMode(btnMinute, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  
  lcd.init();
  lcd.backlight();
  
  lcd.setCursor(0, 0);
  lcd.print("School Timer");
  lcd.setCursor(0, 1);
  lcd.print("2 buttons only");
  delay(2000);
  lcd.clear();
}

void loop() {
  unsigned long currentMillis = millis();
  
  if (currentMillis - lastSecondTime >= 1000) {
    lastSecondTime = currentMillis;
    updateTime();
  }
  
  checkButtons();
  checkSchedule();
  checkForBell();
  
  if (alarmActive) {
    int potValue = analogRead(potPin);
    int volume = map(potValue, 0, 1023, 50, 255);
    
    if ((currentMillis / 250) % 2 == 0) {
      analogWrite(buzzerPin, volume);
      tone(buzzerPin, 800);
    } else {
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
    }
    
    if (currentMillis - alarmStartTime >= alarmDuration) {
      alarmActive = false;
      noTone(buzzerPin);
      digitalWrite(buzzerPin, LOW);
    }
  } else {
    noTone(buzzerPin);
    digitalWrite(buzzerPin, LOW);
  }
  
  updateDisplay();
  delay(50);
}

void updateTime() {
  currentSecond++;
  if (currentSecond >= 60) {
    currentSecond = 0;
    currentMinute++;
    
    if (currentMinute >= 60) {
      currentMinute = 0;
      currentHour++;
      
      if (currentHour >= 24) {
        currentHour = 0;
        currentDay++;
        
        if (currentDay > 7) {
          currentDay = 1;
        }
      }
    }
  }
}

void checkSchedule() {
  bool isWorkDay = (currentDay >= 1 && currentDay <= 6);
  int currentTimeInMinutes = currentHour * 60 + currentMinute;
  
  isSchoolTime = isWorkDay && (currentTimeInMinutes >= 8*60+30) && 
                 (currentTimeInMinutes <= 16*60+40);
  
  if (isSchoolTime) {
    for (int i = 0; i < 10; i++) {
      if (currentTimeInMinutes >= lessonStarts[i] && 
          currentTimeInMinutes < lessonEnds[i]) {
        isLesson = true;
        lessonNumber = i + 1;
        return;
      }
    }
    isLesson = false;
  } else {
    isLesson = false;
    lessonNumber = 0;
  }
}

void checkForBell() {
  if (!isSchoolTime || alarmActive) return;
  
  int currentTimeInMinutes = currentHour * 60 + currentMinute;
  
  for (int i = 0; i < 10; i++) {
    if (currentTimeInMinutes == lessonStarts[i] && currentSecond == 0) {
      startAlarm();
      return;
    }
  }
  
  for (int i = 0; i < 10; i++) {
    if (currentTimeInMinutes == lessonEnds[i] && currentSecond == 0) {
      startAlarm();
      return;
    }
  }
}

void startAlarm() {
  if (!alarmActive) {
    alarmActive = true;
    alarmStartTime = millis();
  }
}

void checkButtons() {
  unsigned long currentMillis = millis();
  
  bool currentHourState = digitalRead(btnHour);
  if (currentHourState == LOW && lastHourState == HIGH) {
    if (currentMillis - lastHourPress > buttonDebounce) {
      lastHourPress = currentMillis;
      
      int oldHour = currentHour;
      currentHour++;
      
      if (oldHour == 23 && currentHour == 24) {
        currentHour = 0;
        currentDay++;
        if (currentDay > 7) currentDay = 1;
      } else if (currentHour >= 24) {
        currentHour = 0;
      }
      
      currentSecond = 0;
    }
  }
  lastHourState = currentHourState;
  
  bool currentMinuteState = digitalRead(btnMinute);
  if (currentMinuteState == LOW && lastMinuteState == HIGH) {
    if (currentMillis - lastMinutePress > buttonDebounce) {
      lastMinutePress = currentMillis;
      
      int oldHour = currentHour;
      currentMinute += 5;
      
      if (currentMinute >= 60) {
        currentMinute = currentMinute - 60;
        currentHour++;
        
        if (oldHour == 23 && currentHour == 24) {
          currentHour = 0;
          currentDay++;
          if (currentDay > 7) currentDay = 1;
        } else if (currentHour >= 24) {
          currentHour = 0;
        }
      }
      
      currentSecond = 0;
    }
  }
  lastMinuteState = currentMinuteState;
  
  static unsigned long hourPressStart = 0;
  if (currentHourState == LOW) {
    if (hourPressStart == 0) {
      hourPressStart = currentMillis;
    } else if (currentMillis - hourPressStart > 2000) {
      currentHour = 8;
      currentMinute = 30;
      currentSecond = 0;
      hourPressStart = 0;
    }
  } else {
    hourPressStart = 0;
  }
  
  static unsigned long minutePressStart = 0;
  if (currentMinuteState == LOW) {
    if (minutePressStart == 0) {
      minutePressStart = currentMillis;
    } else if (currentMillis - minutePressStart > 2000) {
      currentDay = 1;
      minutePressStart = 0;
    }
  } else {
    minutePressStart = 0;
  }
}

void updateDisplay() {
  lcd.setCursor(0, 0);
  lcd.print(daysOfWeek[currentDay - 1]);
  lcd.print(" ");
  
  if (currentHour < 10) lcd.print("0");
  lcd.print(currentHour);
  lcd.print(":");
  if (currentMinute < 10) lcd.print("0");
  lcd.print(currentMinute);
  lcd.print(":");
  if (currentSecond < 10) lcd.print("0");
  lcd.print(currentSecond);
  
  lcd.setCursor(0, 1);
  
  for (int i = 0; i < 16; i++) {
    lcd.print(" ");
  }
  lcd.setCursor(0, 1);
  
  if (alarmActive) {
    lcd.print("BELL! L");
    lcd.print(lessonNumber);
  } else if (isSchoolTime) {
    if (isLesson) {
      lcd.print("L");
      lcd.print(lessonNumber);
      lcd.print(" ");
      
      int timeNow = currentHour * 60 + currentMinute;
      int remaining = lessonEnds[lessonNumber-1] - timeNow;
      if (remaining >= 0) {
        lcd.print(remaining);
        lcd.print("m left");
      }
    } else {
      lcd.print("Break");
      
      if (lessonNumber > 0) {
        lcd.print(" ");
        lcd.print(lessonNumber);
        
        if (lessonNumber == 5) {
          lcd.print(" Lnch");
        }
      }
    }
  } else {
    if (currentDay == 7) {
      lcd.print("Sunday - Rest");
    } else if (currentHour < 8 || (currentHour == 8 && currentMinute < 30)) {
      lcd.print("Before school");
    } else {
      lcd.print("School over");
    }
  }
}