#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

// LCD 설정
LiquidCrystal_I2C lcd(0x27, 16, 2);

// 핀 설정
#define CLK 2
#define DT 7
#define SW 4

// 로터리 엔코더 상태
int lastStateCLK;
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
bool blinkState = false;

// 버튼 관련 변수
unsigned long pressStartTime = 0;
unsigned long pressDuration = 0;
bool isButtonPressed = false;

// LCD 출력 주기 (500ms)
const unsigned long blinkInterval = 500;

// buffer
char buffer[20];

// categorys
int locate_cursor;

// 초기화
void setup() {
    Serial.begin(9600);
    pinMode(CLK, INPUT);
    pinMode(DT, INPUT);
    pinMode(SW, INPUT_PULLUP);

    lastStateCLK = digitalRead(CLK); // 초기 로터리 엔코더 상태 저장
    lcd.init();
    lcd.backlight();
    basicLCD();

}

// 로터리 엔코더 입력 처리 (즉각 반응)
void checkRotaryEncoder() {
    int currentStateCLK = digitalRead(CLK);
    int currentStateDt = digitalRead(DT);

    if (currentStateCLK != lastStateCLK) { // 엔코더 회전 감지
        

        if (currentStateDt != currentStateCLK) {
            if (!is_local_operate[main_step]) main_step++;  // main category 시계 방향 증가
            if (is_local_operate[0]) counter++;    // timer 설정시
            if (is_local_operate[main_step] && !is_local_operate[0]) local_step++;
        } else {
            if (!is_local_operate[main_step]) main_step--;  // 반시계 방향 감소
            if (is_local_operate[0]) counter--;    // timer 설정시
            if (is_local_operate[main_step] && !is_local_operate[0]) local_step--;
        }


        // 범위 조정
        if (!is_local_operate[main_step]){
            if (main_step >= 3) main_step = 0;
            if (main_step < 0) main_step = 2;
        } else if(is_local_operate[0] && times_to_push == 0){
            if (counter > 24) counter = 0;
            if (counter < 0) counter = 24;
        } else if(is_local_operate[0] && times_to_push == 1){
            if (counter > 60) counter = 0;
            if (counter < 0) counter = 59;
        } else if(is_local_operate[main_step] && !is_local_operate[0]) {
            local_step = positiveModulo(local_step);
        }
        
        basicLCD();
        // Serial.print("main_step: ");
        // Serial.print(main_step);
        // Serial.print(", counter: ");
        // Serial.println(counter);

        // Serial.print("is_local_operate: ");
        // Serial.print(is_local_operate[0]);
        // Serial.print(is_local_operate[1]);
        // Serial.print(is_local_operate[2]);
        // Serial.print(is_local_operate[3]);
        // Serial.println(is_local_operate[4]);

        Serial.println(local_step);

        lastStateCLK = currentStateCLK; // 마지막 상태 업데이트
    }

    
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
                } else if (main_step == 2 && (!is_local_setting[0] || !is_local_setting[1])){
                      is_local_operate[main_step] = false;
                      basicLCD();
                } else if (is_local_operate[main_step]){
                    if (local_step == 0) {
                      is_local_setting[main_step] = true;
                      is_local_operate[main_step] = false;
                      basicLCD();
                    } else if (local_step == 1) {
                      is_local_operate[main_step] = false;
                      basicLCD();
                    }
                }
            } else {
                Serial.println("길게 눌림!");

                if (is_local_operate[0]){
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
  } else if(!is_operate && !is_local_operate[0]) {
      lcd.setCursor(0,1);
      lcd.print("  Yes       No  ");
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
                lcd.print("operation          ");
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


// 메인 루프
void loop() {
    if (main_step < 0) {  // 🔥 main_step 값 보정
       main_step = 2;
    }
    // local_step %= 2;/
    checkButtonPress();   // 버튼 입력 체크 (짧게/길게)
    checkRotaryEncoder(); // 로터리 엔코더 체크 (즉각 반응)
    if (is_local_operate[0]){
        category_0();

    } else if(is_local_operate[main_step]){
        categorys();
    } else {
      updateLCD();          // LCD 업데이트 (비동기)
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