#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <RtcDS1302.h>          // rtc 모듈
#include <Servo.h>              // 서보 모터용 라이브러리
#include <avr/wdt.h>
#include <SoftwareSerial.h> 

// 통신
#define BT_RXD 11 
#define BT_TXD 12 

SoftwareSerial ESP_wifi(BT_RXD, BT_TXD);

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


// 아기공룡 둘리 ㅋㅋㅋ
// 12화음 이름 정의
typedef enum {
  NOTE_C, NOTE_Cs, NOTE_D, NOTE_Eb, NOTE_E, NOTE_F, NOTE_Fs, NOTE_G, NOTE_Gs, 
  NOTE_A, NOTE_Bb, NOTE_B, NOTE_MAX
} note_t;

// 화음별 피에조 부저 진동수 정의 및 옥타브에 따른 값 변경 함수
double ledcWriteNote(note_t note, uint8_t octave){
  const uint16_t noteFrequencyBase[12] = {
  //  1      2      3      4      5      6     7       8     9       10    11      12
  //  C      C#     D      Eb     E      F     F#      G     G#      A     Bb      B
     4186,  4435,  4699,  4978,  5274,  5588,  5920,  6272,  6645,  7040,  7459,  7902
  };
  if(octave > 8 || note >= NOTE_MAX){
    return 0;
  }
  double noteFreq =  (double)noteFrequencyBase[note] / (double)(1 << (8-octave));
  return noteFreq;
}

// ---------------------------------------------------------------------- 아기상어
uint8_t Tempo = 120;
float tempoRatio = float(Tempo)/60.0;
uint8_t KeySign = 0;
uint8_t octaveTemp = 4;
float beatTime = 4/4;

const note_t Mnote[] PROGMEM= {
NOTE_D,NOTE_E,NOTE_D,NOTE_E,NOTE_D,NOTE_E,NOTE_D,NOTE_E,NOTE_D,NOTE_E,NOTE_D,NOTE_E,NOTE_D,NOTE_E,NOTE_D,NOTE_E,
NOTE_G,NOTE_F,NOTE_G,NOTE_A,NOTE_G,NOTE_F,NOTE_D,NOTE_F,NOTE_G,NOTE_F,NOTE_G,NOTE_A,NOTE_G,NOTE_F,NOTE_D,NOTE_F,NOTE_G,NOTE_F,NOTE_G,NOTE_A,NOTE_G,NOTE_F,NOTE_D,NOTE_F,NOTE_A,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_E,
NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_F,NOTE_F,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_E,
NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_F,NOTE_F,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_E,
NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_F,NOTE_F,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_D,NOTE_E,
NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_F,NOTE_F,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_E,
NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_F,NOTE_F,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_E,
NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_D,NOTE_E,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_MAX,NOTE_G,NOTE_G,NOTE_G,NOTE_G,NOTE_F,NOTE_F,NOTE_MAX,NOTE_MAX,NOTE_D,NOTE_F,
NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_A,NOTE_G,NOTE_G,NOTE_MAX,NOTE_MAX,NOTE_E,NOTE_F,
NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_A,NOTE_G,NOTE_MAX,NOTE_MAX,NOTE_MAX,NOTE_E,NOTE_F,
NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_A,NOTE_A,NOTE_B,NOTE_MAX,NOTE_B,NOTE_B,NOTE_B,NOTE_B,NOTE_A,NOTE_E,NOTE_F,NOTE_MAX,NOTE_E,NOTE_F,NOTE_A,NOTE_MAX,NOTE_MAX,
};

const uint8_t Moct[] PROGMEM= {
3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5,
4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,4,4,0,4,4,4,4,4,4,4,0,4,4,4,4,4,
0,
};

const uint8_t localKey[] PROGMEM= {
0,2,0,2,0,2,0,2,0,2,0,2,0,2,0,2,
0,0,0,2,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,3,0,
2,0,2,2,2,0,2,2,2,0,2,0,2,2,2,0,2,2,2,0,2,0,2,2,2,0,2,2,2,2,0,0,0,0,2,0,
2,0,2,2,2,0,2,2,2,0,2,0,2,2,2,0,2,2,2,0,2,0,2,2,2,0,2,2,2,2,0,0,0,0,2,0,
2,0,2,2,2,0,2,2,2,0,2,0,2,2,2,0,2,2,2,0,2,0,2,2,2,0,2,2,2,2,2,2,0,0,2,0,2,0,0,
0,
};

const uint8_t Mdur[] PROGMEM= {
16,
8,8,8,8,4,4,4,4,2,2,2,2,2,2,2,2,
2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,4,4,4,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,2,2,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,4,4,2,2,
2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,2,2,1,1,1,1,2,2,2,2,1,1,1,1,2,2,2,4,
};

uint8_t noteNum = 0;

note_t keySignature(note_t note) {
  if (pgm_read_byte(&localKey[noteNum]) == 0) {
    if (KeySign == 1) { 
      if (note == NOTE_B) note = NOTE_Bb;
    } else if (KeySign == 2) { 
      if (note == NOTE_B) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_Eb;
    } else if (KeySign == 3) {
      if (note == NOTE_B) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Gs;
    } else if (KeySign == 4) { 
      if (note == NOTE_B) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Cs;
    } else if (KeySign == 5) { 
      if (note == NOTE_B) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Fs;
    } else if (KeySign == 6) {
      if (note == NOTE_B) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Fs;
      else if (note == NOTE_C) { note = NOTE_B; octaveTemp -= 1; }
    } else if (KeySign == 7) { 
      if (note == NOTE_B) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Fs;
      else if (note == NOTE_C) { note = NOTE_B; octaveTemp -= 1; }
      else if (note == NOTE_F) note = NOTE_E;
    } else if (KeySign == 8) { 
      if (note == NOTE_F) note = NOTE_Fs;
    } else if (KeySign == 9) {
      if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_C) note = NOTE_Cs;
    } else if (KeySign == 10) {
      if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_C) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Gs;
    } else if (KeySign == 11) { 
      if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_C) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Eb;
    } else if (KeySign == 12) {
      if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_C) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Bb;
    } else if (KeySign == 13) {
      if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_C) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_F;
    } else if (KeySign == 14) { 
      if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_C) note = NOTE_Cs;
      else if (note == NOTE_G) note = NOTE_Gs;
      else if (note == NOTE_D) note = NOTE_Eb;
      else if (note == NOTE_A) note = NOTE_Bb;
      else if (note == NOTE_E) note = NOTE_F;
      else if (note == NOTE_B) { note = NOTE_C; octaveTemp += 1; }
    }
  }
  else { // 1. natural
    if (pgm_read_byte(&localKey[noteNum]) == 2) { // 2. b
      if (note == NOTE_C) { note = NOTE_B; octaveTemp -= 1; }
      else if (note == NOTE_D) note = NOTE_Cs;
      else if (note == NOTE_E) note = NOTE_Eb;
      else if (note == NOTE_F) note = NOTE_E;
      else if (note == NOTE_G) note = NOTE_Fs;
      else if (note == NOTE_A) note = NOTE_Gs;
      else if (note == NOTE_B) note = NOTE_Bb;
    }
    else if (pgm_read_byte(&localKey[noteNum]) == 3) { // 2. #
      if (note == NOTE_C) note = NOTE_Cs;
      else if (note == NOTE_D) note = NOTE_Eb;
      else if (note == NOTE_E) note = NOTE_F;
      else if (note == NOTE_F) note = NOTE_Fs;
      else if (note == NOTE_G) note = NOTE_Gs;
      else if (note == NOTE_A) note = NOTE_Bb;
      else if (note == NOTE_B) { note = NOTE_C; octaveTemp += 1; }
    }
    else if (pgm_read_byte(&localKey[noteNum]) == 4) { // 4. bb
      if (note == NOTE_C) { note = NOTE_Bb; octaveTemp -= 1; }
      else if (note == NOTE_D) note = NOTE_C;
      else if (note == NOTE_E) note = NOTE_D;
      else if (note == NOTE_F) note = NOTE_Eb;
      else if (note == NOTE_G) note = NOTE_F;
      else if (note == NOTE_A) note = NOTE_G;
      else if (note == NOTE_B) note = NOTE_A;
    }
    else if (pgm_read_byte(&localKey[noteNum]) == 5) { // 5. ##
      if (note == NOTE_C) note = NOTE_D;
      else if (note == NOTE_D) note = NOTE_E;
      else if (note == NOTE_E) note = NOTE_Fs;
      else if (note == NOTE_F) note = NOTE_G;
      else if (note == NOTE_G) note = NOTE_A;
      else if (note == NOTE_A) note = NOTE_B;
      else if (note == NOTE_B) { note = NOTE_Cs; octaveTemp += 1; }
    }
  }
  return note;
}


int speakerPin = 7;


// 로터리 엔코더 상태
volatile int lastStateCLK;
volatile int main_step = 0;
volatile int local_step = 0;

// 카테고리0 => 타이머에서 사용하는 변수
int arr_time[2];

volatile int counter = 0;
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

// 인코더 바꿨는지
volatile bool encoderUpdated = false;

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
    pinMode(CLK, INPUT);
    pinMode(DT, INPUT);
    pinMode(SW, INPUT_PULLUP);

    myservo.attach(SERVO_PIN);

    lastStateCLK = digitalRead(CLK); // 초기 로터리 엔코더 상태 저장
    lcd.init();
    lcd.backlight();

    rtc.Begin();
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    rtc.SetDateTime(compiled);

    attachInterrupt(digitalPinToInterrupt(CLK), checkRotaryEncoder, CHANGE);

    pinMode(10,OUTPUT);
    
    basicLCD();
    delay(500);
    myservo.write(30);
    delay(500);
    myservo.detach();

    Serial.begin(9600); 
    ESP_wifi.begin(9600); 
    ESP_wifi.setTimeout(5000); 
    delay(1000);

    sendATCommand("AT");
    delay(1000);
    sendATCommand("AT+CWMODE=1");
    delay(1000);
    sendATCommand("AT+CWMODE=1");
    delay(1000);
    sendATCommand("AT+CWJAP=\"Lsy\",\"12345678\"");ㅑ

}

void sendATCommand(String command) {
  espSerial.println(command);
  delay(500); // 명령어 처리 시간을 위해 대기
  while (espSerial.available()) {
    String response = espSerial.readString();
    Serial.println(response); // PC의 시리얼 모니터에 응답 출력
  }
}

// 로터리 엔코더 입력 처리 (즉각 반응)
void checkRotaryEncoder() {
    int currentStateCLK = digitalRead(CLK);
    int currentStateDt = digitalRead(DT); 

    if (currentStateCLK != lastStateCLK) { // 엔코더 회전 감지
        if (currentStateDt != currentStateCLK) {
            if (!is_local_operate[main_step]) main_step++;  // main category 시계 방향 증가
            if (is_local_operate[0]) counter++;    // timer 설정시
            if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) local_step++;
        } else {  
            if (!is_local_operate[main_step]) main_step--;  // 반시계 방향 감소
            if (is_local_operate[0]) counter--;    // timer 설정시
            if ((is_local_operate[main_step] && !is_local_operate[0]) || (is_local_operate[0] && is_local_setting[0])) local_step--;
        }

        lastStateCLK = currentStateCLK; // 마지막 상태 업데이트
        encoderUpdated = true;
        // 범위 조정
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
  } else if (is_operate && !is_local_operate[main_step]){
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
        buzzer_j();
        resetArduino(); // 강제 리셋
    }
}

void category_1() {
    static unsigned long lastUpdateMillis = 0;
    unsigned long currentMillis = millis();

    // ✅ 500ms마다 업데이트 (너무 자주 실행되지 않도록)
    if (currentMillis - lastUpdateMillis >= 100) {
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
}

void motor_close() {  // servomo loop 함수
  myservo.attach(SERVO_PIN);
  for (int pos = 30; pos <= 100; pos++) {
    myservo.write(pos);
    delay(10);
  }
  myservo.detach();
}

void motor_open() {  // servomo loop 함수
  myservo.attach(SERVO_PIN);
  for (int pos = 100; pos <= 30; pos--) {
    myservo.write(pos);
    delay(10);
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
    now = rtc.GetDateTime();
    if (main_step < 0) {  // 🔥 main_step 값 보정
       main_step = 2;
    }
    // local_step %= 2;/
    checkButtonPress();   // 버튼 입력 체크 (짧게/길게)
    re_step();
    // checkRotaryEncoder(); // 로터리 엔코더 체크 (즉각 반응)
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

    printDateTime(start_time);

    printDateTime(end_time);
}




void resetArduino() {
    wdt_enable(WDTO_15MS);  // 15ms 내 강제 리셋
    while (1);  // 무한 루프 (워치독 타이머 트리거)
}

void setRTC() {
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    rtc.SetDateTime(compiled);
}

void buzzer_j() {
    int beepPin = 7;  // 부저 핀 설정
    uint8_t noteNum = 0;
    uint8_t octaveTemp;
    unsigned long int beepTime = millis();

    while (noteNum < sizeof(Mdur)) {
        if (millis() - beepTime >= pgm_read_byte(&Mdur[noteNum]) * (1000 / (4 * tempoRatio))) {
            beepTime = millis();
            noTone(beepPin);
            octaveTemp = pgm_read_byte(&Moct[noteNum]);
            note_t KeyNote = pgm_read_word(&Mnote[noteNum]);
            tone(beepPin, ledcWriteNote(KeyNote, octaveTemp));

            noteNum++;
        }
    }
    noTone(beepPin);  // 노래 종료 후 부저 정지
}
