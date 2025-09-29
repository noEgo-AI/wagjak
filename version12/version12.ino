#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <RtcDS1302.h>          // RTC 모듈
#include <Servo.h>              // 서보 모터용 라이브러리
#include <avr/wdt.h>
#include <SoftwareSerial.h>

// ------------------ AT 명령어 관련 ------------------
// AT 명령어 상태 관리 열거형
enum ATCommandState {
    IDLE,
    SENDING_COMMAND,
    WAITING_RESPONSE,
    PROCESSING_RESPONSE,
    CHECKING_CONNECTION
};

ATCommandState atCommandState = IDLE;
String commandToSend = "";
String atResponseBuffer = "";
String responseBuffer = "";
unsigned long commandStartTime = 0;
const unsigned long commandTimeout = 1000; // 1초 타임아웃

// 연결 상태 확인을 위한 타이머
unsigned long lastStatusCheckTime = 0;
const unsigned long statusCheckInterval = 5000; // 5초마다 상태 확인

// ------------------ 외부 서버 데이터 관련 ------------------
int receivedNumbers[3] = {0, 0, 0};
bool receivedBoolean = false;
bool isBooleanReceived = false;
bool isArrayReceived = false;
String externalBuffer = "";  // 외부 데이터 전용 버퍼

// ------------------ NeoPixel ------------------
#define np 6
#define nump 8
Adafruit_NeoPixel pixels(nump, np, NEO_GRB + NEO_KHZ800);

// ------------------ 통신 (SoftwareSerial) ------------------
#define BT_RXD 11 
#define BT_TXD 12
SoftwareSerial ESP_wifi(BT_RXD, BT_TXD);

// ------------------ LCD 설정 ------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ------------------ RTC 설정 ------------------
ThreeWire rtcWire(9, 8, 10); // dat, clk, rst
RtcDS1302<ThreeWire> rtc(rtcWire);

// ------------------ 서보 모터 ------------------
Servo myservo;
#define SERVO_PIN 5

// ------------------ 핀 설정 ------------------
#define CLK 2
#define DT 3
#define SW 4
#define BUZZER_PIN 7

// ------------------ 로터리 엔코더, 버튼, LCD, 등 기타 변수 ------------------
volatile int lastStateCLK;
volatile int main_step = 0;
volatile int local_step = 0;
int arr_time[2];
volatile int counter = 0;
int times_to_push = 0;
bool is_operate = false;
bool is_local_operate[] = {false, false, false, false, false};
bool is_local_setting[] = {false, false, false, false, false};
unsigned long previousBlinkMillis = 0;
unsigned long modifyBlinkMillis = 0;
bool blinkState = false;
volatile bool encoderUpdated = false;
unsigned long pressStartTime = 0;
unsigned long pressDuration = 0;
bool isButtonPressed = false;
const unsigned long blinkInterval = 500;
const unsigned long modifyBlinkInterval = 500;
char buffer[20];
int locate_cursor;
RtcDateTime start_time;
RtcDateTime end_time(0);
RtcDateTime now(0);

// ------------------ 기존 코드의 전역 변수 (중복 선언 주의) ------------------
// "statusResponse"는 atResponseBuffer를 사용합니다.

// ------------------ 함수 선언 ------------------
void handleATCommandStateMachine();
void processATResponse(const String& response);
void sendATCommandAsync(const String& command);
void parseIPDData(const String& data);
void setNeoPixelColor(int red, int green, int blue);
void beatiful();
void checkRotaryEncoder();
void re_step();
void checkButtonPress();
void basicLCD();
void updateLCD();
void category_0();
void categorys();
void end_program();
void printDateTime(const RtcDateTime& dt);
void motor_close();
void motor_open();
void modifiy_screen();
bool containsTrue(bool arr[], int size);
int positiveModulo(int value);
void make_end_time();
void resetArduino();
void setRTC();

// ------------------ setup() ------------------
void setup() {
    pinMode(CLK, INPUT);
    pinMode(DT, INPUT);
    pinMode(SW, INPUT_PULLUP);
    Serial.begin(9600);

    pixels.begin();
    pixels.setBrightness(50);
    pixels.show();

    myservo.attach(SERVO_PIN);
    lastStateCLK = digitalRead(CLK); // 초기 로터리 엔코더 상태 저장
    lcd.init();
    lcd.backlight();

    rtc.Begin();
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    rtc.SetDateTime(compiled);

    attachInterrupt(digitalPinToInterrupt(CLK), checkRotaryEncoder, CHANGE);
    pinMode(BUZZER_PIN, OUTPUT);
    
    basicLCD();
    delay(500);
    myservo.write(30);
    delay(500);
    myservo.detach();
    
    ESP_wifi.begin(9600); 
    ESP_wifi.setTimeout(5000); 
    delay(1000);

    // AT 명령어 초기화 및 Wi-Fi/TCP 설정
    sendATCommandAsync("AT+RST");
    sendATCommandAsync("AT+CWMODE=1");
    sendATCommandAsync("AT+CWJAP=\"Lsy\",\"12345678\"");
    sendATCommandAsync("AT+CIPSTART=\"TCP\",\"192.168.144.142\",8000");
}

// ------------------ loop() ------------------
void loop() {
    // 주기적으로 AT+CIPSTATUS 전송하여 연결 상태 확인
    if (millis() - lastStatusCheckTime >= statusCheckInterval) {
        lastStatusCheckTime = millis();
        sendATCommandAsync("AT+CIPSTATUS");
    }

    // AT 명령어 처리 상태 기계 실행
    handleATCommandStateMachine();

    // 외부 서버에서 수신된 데이터 처리 (줄 단위)
    if (ESP_wifi.available()) {
        String incoming = ESP_wifi.readStringUntil('\n');
        incoming.trim();
        // +IPD로 시작하는 데이터이면 외부 데이터 처리
        if (incoming.startsWith("+IPD")) {
            externalBuffer += incoming;
            // 여기서는 한 줄로 데이터가 완전히 수신된다고 가정
            parseIPDData(externalBuffer);
            externalBuffer = "";
        }
    }

    // 수신된 배열 데이터 -> NeoPixel 색상 변경
    if (isArrayReceived) {
        setNeoPixelColor(receivedNumbers[0], receivedNumbers[1], receivedNumbers[2]);
        isArrayReceived = false;
    }

    // 수신된 부울 데이터 -> NeoPixel 전원 제어
    if (isBooleanReceived) {
        if (receivedBoolean) {
            // true이면 NeoPixel 켜기 (밝기 설정 후 show)
            pixels.setBrightness(50);
        } else {
            // false이면 NeoPixel 끄기
            pixels.clear();
        }
        pixels.show();
        isBooleanReceived = false;
    }

    // 기존 UI 및 버튼, 로터리 엔코더 처리 (기존 코드 호출)
    checkButtonPress();
    re_step();
    if (is_local_setting[0] && is_local_operate[0]) {
        modifiy_screen();
    } else if (is_local_operate[0]) {
        category_0();
    } else if (!is_operate && is_local_operate[main_step]) {
        categorys();
    } else if (is_operate && is_local_operate[main_step]) {
        category_1();
    } else {
        updateLCD();
    }
    
    if (is_operate) {
        end_program();
    }
    
    beatiful(); // AT 명령어 응답 및 +IPD 데이터 외에도 추가적인 데이터 수신 처리
    now = rtc.GetDateTime();
    
    delay(10); // CPU 부하 방지
}

// ------------------ AT 명령어 비동기 처리 상태 기계 ------------------
void handleATCommandStateMachine() {
    switch (atCommandState) {
        case IDLE:
            if (commandToSend != "") {
                ESP_wifi.println(commandToSend);
                commandStartTime = millis();
                atCommandState = SENDING_COMMAND;
            }
            break;
        case SENDING_COMMAND:
            if (millis() - commandStartTime >= 100) {
                atResponseBuffer = "";
                atCommandState = WAITING_RESPONSE;
            }
            break;
        case WAITING_RESPONSE:
            while (ESP_wifi.available()) {
                char c = ESP_wifi.read();
                atResponseBuffer += c;
            }
            if (millis() - commandStartTime >= commandTimeout || atResponseBuffer.endsWith("\r\n")) {
                atCommandState = PROCESSING_RESPONSE;
            }
            break;
        case PROCESSING_RESPONSE:
            processATResponse(atResponseBuffer);
            commandToSend = "";
            atCommandState = IDLE;
            break;
        case CHECKING_CONNECTION:
            sendATCommandAsync("AT+CIPSTATUS");
            atCommandState = WAITING_RESPONSE;
            break;
    }
}

void processATResponse(const String& response) {
    int statusIndex = response.indexOf("STATUS:");
    if (statusIndex != -1) {
        char statusCode = response.charAt(statusIndex + 7);
        Serial.print("statusCode: ");
        Serial.println(statusCode);
        if (statusCode == '4' || statusCode == '5') {
            sendATCommandAsync("AT+RST");
            delay(1000);
            sendATCommandAsync("AT+CWMODE=1");
            delay(1000);
            sendATCommandAsync("AT+CWJAP=\"Lsy\",\"12345678\"");
            delay(5000);
            sendATCommandAsync("AT+CIPSTART=\"TCP\",\"192.168.144.142\",8000");
            delay(5000);
        } else if (statusCode == '2') {
            sendATCommandAsync("AT+CIPSTART=\"TCP\",\"192.168.144.142\",8000");
            delay(5000);
        }
    }
}

void sendATCommandAsync(const String& command) {
    if (atCommandState == IDLE) {
        commandToSend = command;
    } else {
        Serial.println("AT 명령어가 이미 처리 중입니다.");
    }
}

// ------------------ +IPD 데이터 파싱 ------------------
void parseIPDData(const String& data) {
    int colonIndex = data.indexOf(':');
    if (colonIndex != -1) {
        String payload = data.substring(colonIndex + 1);
        payload.trim();
        // 숫자 배열인지 확인 (예: [0, 0, 0])
        if (payload.startsWith("[") && payload.endsWith("]")) {
            payload = payload.substring(1, payload.length() - 1); // 대괄호 제거
            payload.trim();
            int index = 0;
            while (payload.length() > 0 && index < 3) {
                int commaIndex = payload.indexOf(',');
                String numberStr;
                if (commaIndex != -1) {
                    numberStr = payload.substring(0, commaIndex);
                    payload = payload.substring(commaIndex + 1);
                } else {
                    numberStr = payload;
                    payload = "";
                }
                numberStr.trim();
                receivedNumbers[index++] = numberStr.toInt();
            }
            isArrayReceived = true;
        }
        // 불리언 값인지 확인 (예: true 또는 false)
        else if (payload == "true" || payload == "false") {
            receivedBoolean = (payload == "true");
            isBooleanReceived = true;
        }
        else {
            Serial.print("Unknown payload: ");
            Serial.println(payload);
        }
    }
}

// ------------------ NeoPixel 색상 변경 함수 ------------------
void setNeoPixelColor(int red, int green, int blue) {
    for (int i = 0; i < nump; i++) {
        pixels.setPixelColor(i, pixels.Color(red, green, blue));
    }
    pixels.show();
}

// ------------------ 기존 함수들 (로터리 엔코더, 버튼, LCD 등) ------------------
// 아래 함수들은 기존에 작성하신 코드를 그대로 포함합니다.

void checkRotaryEncoder() {
    int currentStateCLK = digitalRead(CLK);
    int currentStateDt = digitalRead(DT); 

    if (currentStateCLK != lastStateCLK) {
        if (currentStateDt != currentStateCLK) {
            if (!is_local_operate[main_step]) main_step++;
            if (is_local_operate[0]) counter++;
            if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0]))
                local_step++;
        } else {
            if (!is_local_operate[main_step]) main_step--;
            if (is_local_operate[0]) counter--;
            if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0]))
                local_step--;
        }
        lastStateCLK = currentStateCLK;
        encoderUpdated = true;
    }
}

void re_step(){
  if (is_local_setting[2]) {
      if (main_step >= 5) main_step = 3;
      if (main_step < 3) main_step = 4;
  }
  else if (!is_local_operate[main_step]){
      if (main_step >= 3) main_step = 0;
      if (main_step < 0) main_step = 2;
  } else if(is_local_operate[0] && times_to_push == 0){
      if (counter > 24) counter = 0;
      if (counter < 0) counter = 24;
  } else if(is_local_operate[0] && times_to_push == 1){
      if (counter >= 60) counter = 0;
      if (counter < 0) counter = 59;
  } else if((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) {
      if (!is_operate){
          local_step = positiveModulo(local_step);
      }
  }
  if (encoderUpdated){
      basicLCD();
      encoderUpdated = false;
  }
}

void checkButtonPress() {
    if (digitalRead(SW) == LOW) {
        if (!isButtonPressed) {
            pressStartTime = millis();
            isButtonPressed = true;
        }
    } else {
        if (isButtonPressed) {
            pressDuration = millis() - pressStartTime;
            if (pressDuration < 500) {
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
                if (is_local_operate[0] && !is_local_setting[0]){
                    if (times_to_push > 0) {
                        times_to_push--;
                        counter = arr_time[times_to_push];
                        arr_time[times_to_push] = 0;
                  }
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
  } else if (is_operate && !is_local_operate[main_step]){
      lcd.setCursor(0, 0);
      lcd.print(" RTime   RCount ");
  }
}

void updateLCD() {
    static unsigned long lastUpdateMillis = 0;
    unsigned long currentMillis = millis();

    if (currentMillis - lastUpdateMillis >= 100) {
        lastUpdateMillis = currentMillis;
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

    if (currentMillis - previousBlinkMillis >= blinkInterval) {
        previousBlinkMillis = currentMillis;
        blinkState = !blinkState;
        switch (main_step) {
            case 0:
                lcd.setCursor(0,0);
                if (blinkState) {
                    lcd.print("    ");
                } else {
                    lcd.print("Time");
                }
                break;
            case 1:
                lcd.setCursor(5,0);
                if (blinkState) {
                    lcd.print("     ");
                } else {
                    lcd.print("Phone");
                }
                break;
            case 2:
                lcd.setCursor(11,0);
                if (blinkState) {
                    lcd.print("     ");
                } else {
                    lcd.print("Start");
                }
                break;
            case 3:
                lcd.setCursor(0,0);
                if (blinkState) {
                    lcd.print("      ");
                } else {
                    lcd.print(" RTime");
                }
                break;
            case 4:
                lcd.setCursor(9,0);
                if (blinkState) {
                    lcd.print("      ");
                } else {
                    lcd.print("RCount");
                }
                break;
        }
    }
}

void category_0() {
  if (times_to_push >= 3) {
    is_local_operate[main_step] = false;
    is_local_setting[main_step] = true;
    basicLCD();
    return;
  }
  lcd.setCursor(0, 0);
  if (times_to_push == 0) {
      sprintf(buffer, "%d:              ", counter);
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

    if (currentMillis - cclastUpdateMillis >= 750) {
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
                msg = "";
        }
        len_size = strlen(msg);
        if (len_size > 0) {
            char displaytext[17];
            strncpy(displaytext, msg + locate_cursor, 16);
            displaytext[16] = '\0';
            lcd.setCursor(0, 0);
            lcd.print(displaytext);
        }
        if (len_size > 14) {
            locate_cursor++;
            if (locate_cursor >= len_size - 10) {
                locate_cursor = 0;
            }
        }
    }
    
    if (main_step == 2 && (!is_local_setting[0] || !is_local_setting[1])) {
        if (currentMillis - previousBlinkMillis >= blinkInterval) {
            previousBlinkMillis = currentMillis;
            blinkState = !blinkState;
            lcd.setCursor(0,1);
            if (blinkState) {
                lcd.print("                ");
            } else {
                lcd.print("     PRESS!     ");
            }
        }
    } else {
        if (currentMillis - previousBlinkMillis >= blinkInterval) {
            previousBlinkMillis = currentMillis;
            blinkState = !blinkState;
            switch (local_step) {
                case 0:
                    lcd.setCursor(0,1);
                    if (blinkState) {
                        lcd.print("      ");
                    } else {
                        lcd.print("  Yes");
                    }
                    break;
                case 1:
                    lcd.setCursor(12,1);
                    if (blinkState) {
                        lcd.print("     ");
                    } else {
                        lcd.print("No");
                    }
                    break;
            }
        }
    }
}

void end_program(){
    if (now.Epoch32Time() >= end_time.Epoch32Time()) {
        motor_open();
        buzzer_j();
        resetArduino();
    }
}

void category_1() {
    static unsigned long lastUpdateMillis = 0;
    unsigned long currentMillis = millis();
    if (currentMillis - lastUpdateMillis >= 100) {
        lastUpdateMillis = currentMillis;
        lcd.setCursor(0, 0);
        if (is_local_operate[3]) {
            int Eyear = end_time.Year();
            int Emonth = end_time.Month();
            int Eday = end_time.Day();
            int Ehour = end_time.Hour();
            int Eminute = end_time.Minute();
            int Esecond = end_time.Second();
            int nyear = now.Year();
            int nmonth = now.Month();
            int nday = now.Day();
            int nhour = now.Hour();
            int nminute = now.Minute();
            int nsecond = now.Second();
            int RSecs = Esecond - nsecond;
            if (RSecs < 0) {
                RSecs += 60;
                Eminute--;
            }
            int RMins = Eminute - nminute;
            if (RMins < 0) {
                RMins += 60;
                Ehour--;
            }
            int RHours = Ehour - nhour;
            if (RHours < 0) {
                RHours += 24;
                Eday--;
            }
            int RDays = Eday - nday;
            if (RDays < 0) {
                int daysInPreviousMonth;
                if (nmonth == 1) {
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
                            daysInPreviousMonth = (nyear % 4 == 0) ? 29 : 28;
                            break;
                        default:
                            daysInPreviousMonth = 30;
                    }
                }
                RDays += daysInPreviousMonth;
                Emonth--;
            }
            int RMonths = Emonth - nmonth;
            if (RMonths < 0) {
                RMonths += 12;
                Eyear--;
            }
            int RYears = Eyear - nyear;
            lcd.setCursor(0, 0);
            sprintf(buffer, " D%02d H%02d M%02d S%02d ", RDays, RHours, RMins, RSecs);
            lcd.print(buffer);
        } else if (is_local_operate[4]) {
            lcd.print("not enough");
        }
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

void motor_close() {
  myservo.attach(SERVO_PIN);
  for (int pos = 30; pos <= 100; pos++) {
    myservo.write(pos);
    delay(10);
  }
  myservo.detach();
}

void motor_open() {
  myservo.attach(SERVO_PIN);
  for (int pos = 100; pos >= 30; pos--) {
    myservo.write(pos);
    delay(10);
  }
  myservo.detach();
}

void modifiy_screen() {
    unsigned long mmcurrentMillis = millis();
    lcd.setCursor(0, 0);
    lcd.print("Modify timer?");
    if (mmcurrentMillis - modifyBlinkMillis >= modifyBlinkInterval) {
        modifyBlinkMillis = mmcurrentMillis;
        blinkState = !blinkState;
        switch (local_step) {
            case 0:
                lcd.setCursor(0, 1);
                if (blinkState) {
                    lcd.print("      ");
                } else {
                    lcd.print("  Yes");
                }
                break;
            case 1:
                lcd.setCursor(12, 1);
                if (blinkState) {
                    lcd.print("     ");
                } else {
                    lcd.print("No");
                }
                break;
        }
    }
}

void beatiful(){
  if (ESP_wifi.available()) {
        char c = ESP_wifi.read();
        responseBuffer += c;
        if (c == '\n') {
            responseBuffer.trim();
            if (responseBuffer.startsWith("+IPD")) {
                parseIPDData(responseBuffer);
            }
            responseBuffer = "";
        }
    }
    if (isArrayReceived) {
        setNeoPixelColor(receivedNumbers[0], receivedNumbers[1], receivedNumbers[2]);
        isArrayReceived = false;
    }
    if (isBooleanReceived) {
        if (receivedBoolean) {
            pixels.setBrightness(50);
        } else {
            pixels.clear();
        }
        pixels.show();
        isBooleanReceived = false;
    }
}

// 기존 함수 containsTrue, positiveModulo, make_end_time, resetArduino, setRTC
bool containsTrue(bool arr[], int size) {
    for (int i = 0; i < size; i++) {
        if (arr[i]) return true;
    }
    return false;
}

int positiveModulo(int value) {
    int remainder = value % 2;
    return (remainder < 0) ? remainder + 2 : remainder;
}

void make_end_time() {
    start_time = rtc.GetDateTime();
    if (!rtc.IsDateTimeValid()) {
        setRTC();
        start_time = rtc.GetDateTime();
    }
    int year = start_time.Year();
    int month = start_time.Month();
    int day = start_time.Day();
    int hour = start_time.Hour();
    int minute = start_time.Minute();
    int second = start_time.Second();
    minute += arr_time[1];
    if (minute >= 60) {
        hour += minute / 60;
        minute %= 60;
    }
    hour += arr_time[0];
    if (hour >= 24) {
        day += hour / 24;
        hour %= 24;
    }
    int daysInMonth;
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            daysInMonth = 31; break;
        case 4: case 6: case 9: case 11:
            daysInMonth = 30; break;
        case 2:
            daysInMonth = (year % 4 == 0) ? 29 : 28; break;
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
    end_time = RtcDateTime(year, month, day, hour, minute, second);
    printDateTime(start_time);
    printDateTime(end_time);
}

void resetArduino() {
    wdt_enable(WDTO_15MS);
    while (1);
}

void setRTC() {
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    rtc.SetDateTime(compiled);
}

void buzzer_j() {
    int duration = 200;
    int pause = 100;
    int repetitions = 10;
    for (int i = 0; i < repetitions; i++) {
        tone(BUZZER_PIN, 1000);
        delay(duration);
        noTone(BUZZER_PIN);
        delay(pause);
        tone(BUZZER_PIN, 1200);
        delay(duration);
        noTone(BUZZER_PIN);
        delay(pause);
        delay(500);
    }
}
