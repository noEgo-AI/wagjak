#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <RtcDS1302.h>          // rtc 모듈
#include <Servo.h>              // 서보 모터용 라이브러리
#include <avr/wdt.h>

// LCD 설정
LiquidCrystal_I2C lcd(0x27, 16, 2);


//rtc
ThreeWire rtcWire(9,8,10); //dat, clk, rst
RtcDS1302<ThreeWire> rtc(rtcWire);


//서브 모터
Servo myservo;
#define SERVO_PIN 5

// 핀 설정
#define CLK 2
#define DT 3
#define SW 4

// 로터리 엔코더 상태
volatile int lastStateCLK;
int main_step = 0;
int local_step = 0;

// 카테고리0 => 타이머에서 사용하는 변수
int arr_time[2];

int counter = 0;
int times_to_push = 0;


// 위 프로그램이 동작하고 있냐(잠금 이전 이후)          이거 중요
bool is_operate = false;

// 각 카테고리가 작동하는지
bool is_local_operate[] = {false, false, false, false, false};

// 각 카테고리에서 설정을 끝마쳤는지
bool is_local_setting[] = {false, false, false, false, false};

// 깜빡이기 관련 변수
unsigned long previousBlinkMillis = 0;
unsigned long modifyBlinkMillis = 0;  // ✅ 별도의 타이머 변수 추가
bool blinkState = false;

// 버튼 관련 변수
unsigned long pressStartTime = 0;
unsigned long pressDuration = 0;
bool isButtonPressed = false;

// LCD 출력 주기 (500ms)
const unsigned long blinkInterval = 500;
const unsigned long modifyBlinkInterval = 500;  // ✅ 깜빡임 속도 조절 (기존 500ms → 300ms)

// buffer
char buffer[20];

// categorys
int locate_cursor;

// rtc 전용
RtcDateTime start_time;
RtcDateTime end_time(0);
RtcDateTime now(0);

// 초기화
void setup() {
    Serial.begin(9600);
    pinMode(CLK, INPUT_PULLUP);
    pinMode(DT, INPUT_PULLUP);
    pinMode(SW, INPUT_PULLUP);

    myservo.attach(SERVO_PIN);

    lastStateCLK = digitalRead(CLK); // 초기 로터리 엔코더 상태 저장
    lcd.init();
    lcd.backlight();

    rtc.Begin();
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    rtc.SetDateTime(compiled);

    basicLCD();
    delay(500);
    myservo.write(0);
    delay(500);
    myservo.detach();

}

// 로터리 엔코더 입력 처리 (즉각 반응)
void checkRotaryEncoder() {
    
    if (is_local_setting[2]) {
        if (main_step >= 5) main_step = 3;
        if (main_step < 3) main_step = 4;
    } else if (!is_local_operate[main_step]) {
        if (main_step >= 3) main_step = 0;
        if (main_step < 0) main_step = 2;
    } else if (is_local_operate[0] && times_to_push == 0) {
        if (counter > 24) counter = 0;
        if (counter < 0) counter = 24;
    } else if (is_local_operate[0] && times_to_push == 1) {
        if (counter > 60) counter = 0;
        if (counter < 0) counter = 59;
    } else if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) {
        if (!is_operate) {
            local_step = positiveModulo(local_step);
        }
    }
    basicLCD();
}



// 버튼 입력 처리 (짧게/길게 눌렀을 때 동작)
void checkButtonPress() {
    if (digitalRead(SW) == LOW) { // 버튼이 눌렸을 때
        if (!isButtonPressed) {  // 처음 눌렀을 때만 실행
            pressStartTime = millis();
            isButtonPressed = true;
        }
    } else {  // 버튼이 떼어졌을 때
        if (isButtonPressed) {
            pressDuration = millis() - pressStartTime;
            if (pressDuration < 500) {
                Serial.println("짧게 눌림!");
                Serial.println(main_step);
                Serial.println(is_local_operate[main_step]);

                if (!containsTrue(is_local_operate, 5)) {
                  is_local_operate[main_step] = true;
                  lcd.clear();
                  basicLCD();

                } else if (is_local_operate[0] && is_local_setting[0]){
                    if (local_step == 0) {
                      is_local_setting[main_step] = false;
                      times_to_push = 0;
                      category_0();
                    } else if (local_step == 1) {
                      is_local_operate[main_step] = false;
                      basicLCD();
                    }
                } else if (is_local_operate[0]){
                      arr_time[times_to_push] = counter;
                      times_to_push++;
                      counter = 0;
                      // 숫자가 고정된 상태로 보여주기 위해 잠깐 대기
                      lcd.setCursor(0, 1);
                      if (times_to_push == 2){
                        lcd.print("START     ");

                      } else{
                        lcd.print("Confirm   ");
                      }
                } else if ((main_step == 2 && (!is_local_setting[0] || !is_local_setting[1])) || is_operate){
                      is_local_operate[main_step] = false;
                      basicLCD();
                } else if (is_local_operate[main_step]){
                    if (local_step == 0) {
                      is_local_setting[main_step] = true;
                      is_local_operate[main_step] = false;
                      if (is_local_setting[2]) {
                          is_operate = true;
                          make_end_time();
                          motor_close();
                          main_step = 3;
                      }
                      
                      basicLCD();
                    } else if (local_step == 1) {
                      is_local_operate[main_step] = false;
                      basicLCD();
                    }
                }
            } else {
                Serial.println("길게 눌림!");

                if (is_local_operate[0] && !is_local_setting[0]){
                    if (times_to_push > 0) {  // 0보다 작아지지 않도록 방지
                        times_to_push--;
                        counter = arr_time[times_to_push];
                        arr_time[times_to_push] = 0;  // 값 초기화
                  }
                  // 숫자가 고정된 상태로 보여주기 위해 잠깐 대기
                  lcd.setCursor(0, 1);
                  lcd.print("Back      ");
                }
            }
            isButtonPressed = false;
        }
    }
}

void basicLCD() {
  if(!is_operate && !is_local_operate[main_step]){
      lcd.setCursor(0, 0);
      lcd.print("Time Phone Start");
  } else if (main_step == 2 && (!is_local_setting[0] || !is_local_setting[1])) {
      lcd.setCursor(0,1);
      lcd.print("     PRESS!     ");
  } else if((!is_operate && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) {
      lcd.setCursor(0,1);
      lcd.print("  Yes       No  ");
  } else if (is_operate){
      lcd.setCursor(0, 0);
      lcd.print(" RTime   RCount ");
  }
}


// LCD 깜빡이기 처리 (비동기) main 화면
void updateLCD() {
    static unsigned long lastUpdateMillis = 0;
    unsigned long currentMillis = millis();

    if (currentMillis - lastUpdateMillis >= 100) { // 100ms마다 UI 업데이트
        lastUpdateMillis = currentMillis;

        // lcd.clear(); // 화면 초기화
        lcd.setCursor(0, 1);
        switch (main_step) {
            case 0:
                if (is_local_setting[0]) {
                    lcd.print("Complete            ");  
                } else {
                    lcd.print("set time            ");
                }
                break;
            case 1:
                if (is_local_setting[1]) {
                    lcd.print("Complete            ");  
                } else {
                    lcd.print("insert phone      ");
                }
                break;
            case 2:
                lcd.print("Starting jail   ");
                break;
            case 3:
                lcd.print("Remaining Time");
                break;
            case 4:
                lcd.print("Remaining Count");
                break;
        }
    }

    // 깜빡이는 효과 처리
    if (currentMillis - previousBlinkMillis >= blinkInterval) {
        previousBlinkMillis = currentMillis;
        blinkState = !blinkState; // 깜빡이기 상태 토글

        switch (main_step) {
            case 0:
                lcd.setCursor(0,0);
                if (blinkState) {
                    lcd.print("    ");  // 공백 출력
                } else {
                    lcd.print("Time"); // 원래 텍스트 출력
                }
                break;
            case 1:
                lcd.setCursor(5,0);
                if (blinkState) {
                    lcd.print("     ");  // 공백 출력
                } else {
                    lcd.print("Phone"); // 원래 텍스트 출력
                }
                break;
            case 2:
                lcd.setCursor(11,0);
                if (blinkState) {
                    lcd.print("     ");  // 공백 출력
                } else {
                    lcd.print("Start"); // 원래 텍스트 출력
                }
                break;
            case 3:
                lcd.setCursor(0,0);
                if (blinkState) {
                    lcd.print("      ");  // 공백 출력
                } else {
                    lcd.print(" RTime"); // 원래 텍스트 출력
                }
                break;
            case 4:
                lcd.setCursor(9,0);
                if (blinkState) {
                    lcd.print("      ");  // 공백 출력
                } else {
                    lcd.print("RCount"); // 원래 텍스트 출력
                }
                break;
        }
    }
}

// 0번 timer 설정
void category_0() {               // 시간 설정
  if (times_to_push >= 3) {
    is_local_operate[main_step] = false;
    is_local_setting[main_step] = true;
    basicLCD();
    return;
  }
  // 화면 표시
  lcd.setCursor(0, 0);
  if (times_to_push == 0) {
      sprintf(buffer, "%d:         ", counter);
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      lcd.print("Set hour");
  } else if (times_to_push == 1) {
      sprintf(buffer, "%d:%d            ", arr_time[0], counter);
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      lcd.print("Set min");
  } else {
      sprintf(buffer, "Time set> %d:%d", arr_time[0], arr_time[1]);
      lcd.print(buffer);
  }
}

void categorys() {
    static unsigned long cclastUpdateMillis = 0;
    unsigned long currentMillis = millis();
    char* msg = "";
    int len_size = 0;

    if (currentMillis - cclastUpdateMillis >= 750) { // 1초마다 UI 업데이트
        cclastUpdateMillis = currentMillis;
    
        switch (main_step) {
            case 1:
                msg = "    Did you put your phone inside?    ";
                break;
            case 2:
                if (!is_local_setting[0] || !is_local_setting[1]) {
                    msg = "    Did you set both the timer and your phone?    ";  
                } else {
                    msg = "    Are you sure you want to start locking?    ";
                }
                break;
            default:
                msg = ""; // 예외 처리: main_step이 1, 2가 아닐 경우 빈 문자열 유지
        }

        len_size = strlen(msg);

        if (len_size > 0) {  // msg가 비어있지 않을 때만 실행
            char displaytext[17];
            strncpy(displaytext, msg + locate_cursor, 16);
            displaytext[16] = '\0';  // 안전한 문자열 종료

            lcd.setCursor(0, 0);
            lcd.print(displaytext);
        }

        // 🔥 locate_cursor를 UI 갱신 주기(1000ms)와 함께 변경
        if (len_size > 14) {
            locate_cursor++;
            if (locate_cursor >= len_size - 10) {
                locate_cursor = 0;  // 문자열이 끝까지 이동하면 처음으로 리셋
            }
        }
    }
    
    if (main_step == 2 && (!is_local_setting[0] || !is_local_setting[1])) {
        if (currentMillis - previousBlinkMillis >= blinkInterval) {
            previousBlinkMillis = currentMillis;
            blinkState = !blinkState; // 깜빡이기 상태 토글

            lcd.setCursor(0,1);
            if (blinkState) {
                lcd.print("                ");  // 공백 출력
            } else {
                lcd.print("     PRESS!     "); // 원래 텍스트 출력
            }
        }
    } else {
        if (currentMillis - previousBlinkMillis >= blinkInterval) {
            previousBlinkMillis = currentMillis;
            blinkState = !blinkState; // 깜빡이기 상태 토글

            switch (local_step) {
                case 0:
                    lcd.setCursor(0,1);
                    if (blinkState) {
                        lcd.print("      ");  // 공백 출력
                    } else {
                        lcd.print("  Yes"); // 원래 텍스트 출력
                    }
                    break;
                case 1:
                    lcd.setCursor(12,1);
                    if (blinkState) {
                        lcd.print("     ");  // 공백 출력
                    } else {
                        lcd.print("No"); // 원래 텍스트 출력
                    }
                    break;
            }
        }
    }
}


void end_program(){
    if (now.Epoch32Time() >= end_time.Epoch32Time()) {
        motor_open();
        resetArduino(); // 강제 리셋
    }
}

void category_1() {
    static unsigned long lastUpdateMillis = 0;
    unsigned long currentMillis = millis();

    // ✅ 500ms마다 업데이트 (너무 자주 실행되지 않도록)
    if (currentMillis - lastUpdateMillis >= 500) {
        lastUpdateMillis = currentMillis;

        lcd.setCursor(0, 0);

        if (is_local_operate[3]) {
            // ✅ 종료 시간
            int Eyear = end_time.Year();
            int Emonth = end_time.Month();
            int Eday = end_time.Day();
            int Ehour = end_time.Hour();
            int Eminute = end_time.Minute();
            int Esecond = end_time.Second();

            // ✅ 현재 시간
            int nyear = now.Year();
            int nmonth = now.Month();
            int nday = now.Day();
            int nhour = now.Hour();
            int nminute = now.Minute();
            int nsecond = now.Second();

            // ✅ 1. 초 차이 계산 (음수면 1분에서 빌려오기)
            int RSecs = Esecond - nsecond;
            if (RSecs < 0) {
                RSecs += 60;
                Eminute--; // 분에서 1 감소
            }

            // ✅ 2. 분 차이 계산 (음수면 1시간에서 빌려오기)
            int RMins = Eminute - nminute;
            if (RMins < 0) {
                RMins += 60;
                Ehour--; // 시간에서 1 감소
            }

            // ✅ 3. 시간 차이 계산 (음수면 1일에서 빌려오기)
            int RHours = Ehour - nhour;
            if (RHours < 0) {
                RHours += 24;
                Eday--; // 날짜에서 1 감소
            }

            // ✅ 4. 날짜 차이 계산 (음수면 이전 달에서 빌려오기)
            int RDays = Eday - nday;
            if (RDays < 0) {
                // ✅ 이전 달의 마지막 날짜 계산
                int daysInPreviousMonth;
                if (nmonth == 1) {  // 1월이면 작년 12월로 돌아감
                    daysInPreviousMonth = 31;
                } else {
                    switch (nmonth - 1) {
                        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
                            daysInPreviousMonth = 31;
                            break;
                        case 4: case 6: case 9: case 11:
                            daysInPreviousMonth = 30;
                            break;
                        case 2:
                            daysInPreviousMonth = (nyear % 4 == 0) ? 29 : 28; // 윤년 고려
                            break;
                        default:
                            daysInPreviousMonth = 30;
                    }
                }

                RDays += daysInPreviousMonth;
                Emonth--; // 월에서 1 감소
            }

            // ✅ 5. 월 차이 계산 (음수면 1년에서 빌려오기)
            int RMonths = Emonth - nmonth;
            if (RMonths < 0) {
                RMonths += 12;
                Eyear--; // 연도에서 1 감소
            }

            // ✅ 6. 연도 차이 계산
            int RYears = Eyear - nyear;

            // ✅ 두 자리 숫자로 출력하여 정렬 유지
            lcd.setCursor(0, 0);
            sprintf(buffer, " D%02d H%02d M%02d S%02d ",RDays, RHours, RMins, RSecs);
            lcd.print(buffer);

            // ✅ 시리얼 모니터 출력
            Serial.print("남은 시간: ");
            Serial.print(RYears); Serial.print("Y ");
            Serial.print(RMonths); Serial.print("M ");
            Serial.print(RDays); Serial.print("D ");
            Serial.print(RHours); Serial.print("H ");
            Serial.print(RMins); Serial.print("M ");
            Serial.print(RSecs); Serial.println("S");
        } else if (is_local_operate[4]) {
            lcd.print("not enough");
        }

        // ✅ "Return to PRESS!" 줄도 잔상이 남지 않도록 정리
        lcd.setCursor(0, 1);
        lcd.print("Return to PRESS!");
    }
}


void printDateTime(const RtcDateTime& dt)
{
    char datestring[26];

    snprintf_P(datestring, 
            countof(datestring),
            PSTR("%02u/%02u/%04u %02u:%02u:%02u"),
            dt.Month(),
            dt.Day(),
            dt.Year(),
            dt.Hour(),
            dt.Minute(),
            dt.Second() );
    Serial.println(datestring);
}

void motor_close() {  // servomo loop 함수
  myservo.attach(SERVO_PIN);
  for (int pos = 0; pos <= 180; pos += 1) {
    myservo.write(pos);
    delay(5);
  }
  myservo.detach();
}

void motor_open() {  // servomo loop 함수
  myservo.attach(SERVO_PIN);
  for (int pos = 0; pos <= 180; pos += 1) {
    myservo.write(pos);
    delay(5);
  }
  myservo.detach();
}

void modifiy_screen() {
    unsigned long mmcurrentMillis = millis();
    lcd.setCursor(0, 0);
    lcd.print("Modify timer?");

    // ✅ 별도 깜빡임 타이머 사용 (다른 UI와 충돌 방지)
    if (mmcurrentMillis - modifyBlinkMillis >= modifyBlinkInterval) {
        modifyBlinkMillis = mmcurrentMillis;
        blinkState = !blinkState;  // 깜빡이기 상태 변경

        switch (local_step) {
            case 0:
                lcd.setCursor(0, 1);
                if (blinkState) {
                    lcd.print("      ");  // 공백 출력 (Yes 깜빡이게)
                } else {
                    lcd.print("  Yes");  // 원래 텍스트 출력
                }
                break;
            case 1:
                lcd.setCursor(12, 1);
                if (blinkState) {
                    lcd.print("     ");  // 공백 출력 (No 깜빡이게)
                } else {
                    lcd.print("No");  // 원래 텍스트 출력
                }
                break;
        }
    }
}


// 메인 루프
void loop() {
    // int currentStateCLK = digitalRead(CLK);

    // if (currentStateCLK != lastStateCLK) {
    //     int currentStateDT = digitalRead(DT);  // ✅ DT 신호를 `digitalRead()`로 읽기

    //     if (currentStateDT != currentStateCLK) {  
    //         Serial.println("Clockwise Rotation (Right)");
    //         if (!is_local_operate[main_step]) main_step++;  // main category 증가
    //         if (is_local_operate[0]) counter++;    // timer 설정 시 증가
    //         if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) local_step++;
    //     } else {  
    //         Serial.println("Counterclockwise Rotation (Left)");
    //         if (!is_local_operate[main_step]) main_step--;  // main category 감소
    //         if (is_local_operate[0]) counter--;    // timer 설정 시 감소
    //         if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) local_step--;
    //     }
    // }

    // lastStateCLK = currentStateCLK; // ✅ 이전 CLK 상태 업데이트

    int currentStateCLK = digitalRead(CLK); // 현재 CLK 상태 읽기

    // ✅ CLK 신호가 LOW → HIGH로 변할 때 방향 판별
    if (currentStateCLK != lastStateCLK) {  
        int currentStateDT = digitalRead(DT);  // ✅ DT 신호를 `digitalRead()`로 읽기

        if (currentStateDT != currentStateCLK) {  
            Serial.println("Clockwise Rotation (Right)");
            if (!is_local_operate[main_step]) main_step++;  // main category 증가
            if (is_local_operate[0]) counter++;    // timer 설정 시 증가
            if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) local_step++;
        } else {  
            Serial.println("Counterclockwise Rotation (Left)");
            if (!is_local_operate[main_step]) main_step--;  // main category 감소
            if (is_local_operate[0]) counter--;    // timer 설정 시 감소
            if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) local_step--;
        }

        Serial.print("Position: ");
        Serial.println(counter);
    }

    lastStateCLK = currentStateCLK; // ✅ 이전 CLK 상태 업데이트


    now = rtc.GetDateTime();
    if (main_step < 0) {  // 🔥 main_step 값 보정
       main_step = 2;
    }
    // local_step %= 2;/
    checkButtonPress();   // 버튼 입력 체크 (짧게/길게)
    checkRotaryEncoder(); // 로터리 엔코더 체크 (즉각 반응)
    if (is_local_setting[0] && is_local_operate[0]){
        modifiy_screen();
    }else if (is_local_operate[0]){
        category_0();

    } else if(!is_operate && is_local_operate[main_step]){
        categorys();
    } else if(is_operate && is_local_operate[main_step]){
        category_1();
    } else {
      updateLCD();          // LCD 업데이트 (비동기)
    }
    
    if(is_operate){
        end_program();
    }
    
    // sprintf(buffer, "Time set> %d:%d", arr_time[0], arr_time[1]);
    // Serial.println(buffer);
    delay(10);            // CPU 부하 방지
}


bool containsTrue(bool arr[], int size) {
    for (int i = 0; i < size; i++) {
        if (arr[i]) return true; // 하나라도 true면 즉시 반환
    }
    return false; // 모두 false이면 false 반환
}

int positiveModulo(int value) {
    int remainder = value % 2;
    return (remainder < 0) ? remainder + 2 : remainder;
}

void make_end_time() {
    start_time = rtc.GetDateTime();

    if (!rtc.IsDateTimeValid()) {
        Serial.println("RTC 시간이 올바르지 않습니다! 기본 시간으로 설정합니다.");
        setRTC();  // RTC 시간 설정
        start_time = rtc.GetDateTime();  // 다시 읽기
    }

    // ✅ 현재 날짜 및 시간 가져오기
    int year = start_time.Year();
    int month = start_time.Month();
    int day = start_time.Day();
    int hour = start_time.Hour();
    int minute = start_time.Minute();
    int second = start_time.Second();

    Serial.println("===== 기존 시간 설정 =====");
    Serial.print("현재 시간: ");
    Serial.print(year); Serial.print("/");
    Serial.print(month); Serial.print("/");
    Serial.print(day); Serial.print(" ");
    Serial.print(hour); Serial.print(":");
    Serial.print(minute); Serial.print(":");
    Serial.println(second);

    // ✅ 추가할 시간과 분을 더하기 전에 값 검증
    Serial.println("===== 추가할 시간 및 분 =====");
    Serial.print("추가할 시간: ");
    Serial.println(arr_time[0]);  // ✅ 추가할 시간
    Serial.print("추가할 분: ");
    Serial.println(arr_time[1]);  // ✅ 추가할 분

    // ✅ 1. `minute` 먼저 더하고 변환
    minute += arr_time[1];

    if (minute >= 60) {
        hour += minute / 60;
        minute = minute % 60;
    }

    // ✅ 2. `hour` 추가 후 변환
    hour += arr_time[0];

    if (hour >= 24) {
        day += hour / 24;
        hour = hour % 24;
    }

    // ✅ 3. 월별 최대 일수를 고려하여 날짜 자동 조정
    int daysInMonth;
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            daysInMonth = 31;
            break;
        case 4: case 6: case 9: case 11:
            daysInMonth = 30;
            break;
        case 2:
            daysInMonth = (year % 4 == 0) ? 29 : 28; // 윤년 고려
            break;
        default:
            daysInMonth = 30;
    }

    if (day > daysInMonth) {
        day -= daysInMonth;
        month++;
    }

    if (month > 12) {
        month = 1;
        year++;
    }

    // ✅ 4. `end_time` 생성
    end_time = RtcDateTime(year, month, day, hour, minute, second);

    Serial.println("===== 새롭게 계산된 시간 =====");
    Serial.print("종료 시간: ");
    Serial.print(year); Serial.print("/");
    Serial.print(month); Serial.print("/");
    Serial.print(day); Serial.print(" ");
    Serial.print(hour); Serial.print(":");
    Serial.print(minute); Serial.print(":");
    Serial.println(second);

    // ✅ 결과 확인
    Serial.print("start_time (Epoch): ");
    Serial.println(start_time.Epoch32Time());
    printDateTime(start_time);

    Serial.print("end_time (Epoch): ");
    Serial.println(end_time.Epoch32Time());
    printDateTime(end_time);

    // ✅ 차이 확인
    Serial.print("Difference (seconds): ");
    Serial.println(end_time.Epoch32Time() - start_time.Epoch32Time());

    Serial.print("Expected difference: ");
    Serial.println((arr_time[0] * 3600) + (arr_time[1] * 60));

    Serial.print("RTC Year: ");
    Serial.println(start_time.Year());
}




void resetArduino() {
    wdt_enable(WDTO_15MS);  // 15ms 내 강제 리셋
    while (1);  // 무한 루프 (워치독 타이머 트리거)
}

void setRTC() {
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    Serial.println("RTC 시간 설정 중...");
    rtc.SetDateTime(compiled);
    Serial.println("RTC 시간이 설정되었습니다!");
}