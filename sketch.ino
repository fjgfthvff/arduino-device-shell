// Device Shell: control an Arduino Uno by typing commands
#include <Servo.h>
#include <string.h>
#include <stdlib.h>

const uint8_t LED_PIN = 13, SERVO_PIN = 9, POT_PIN = A0;
Servo servo;

// ----- Ring buffer for incoming characters -----
#define BUF_SIZE 32
typedef struct {
  char data[BUF_SIZE];
  uint8_t head, tail;
} RingBuffer;

RingBuffer rx = {{0}, 0, 0};

bool rbPush(RingBuffer *rb, char c) {
  uint8_t next = (rb->head + 1) % BUF_SIZE;
  if (next == rb->tail) return false;   // full
  rb->data[rb->head] = c;
  rb->head = next;
  return true;
}

bool rbPop(RingBuffer *rb, char *out) {
  if (rb->head == rb->tail) return false;   // empty
  *out = rb->data[rb->tail];
  rb->tail = (rb->tail + 1) % BUF_SIZE;
  return true;
}

// ----- Status flags: one byte, also readable as bits -----
typedef union {
  uint8_t all;
  struct {
    uint8_t led : 1;
    uint8_t servoMoved : 1;
    uint8_t error : 1;
  } bit;
} Status;

Status status = {0};

// ----- Commands, dispatched through function pointers -----
typedef void (*Handler)(const char *arg);
typedef struct {
  const char *name;
  Handler run;
} Command;

void cmdHelp(const char *arg);

void cmdLed(const char *arg) {
  if (arg && strcmp(arg, "on") == 0) status.bit.led = 1;
  else if (arg && strcmp(arg, "off") == 0) status.bit.led = 0;
  else { Serial.println(F("usage: led on|off")); status.bit.error = 1; return; }
  digitalWrite(LED_PIN, status.bit.led);
  Serial.println(F("ok"));
}

void cmdServo(const char *arg) {
  char *end;
  long angle = arg ? strtol(arg, &end, 10) : -1;
  if (!arg || *end != '\0' || angle < 0 || angle > 180) {
    Serial.println(F("usage: servo 0-180"));
    status.bit.error = 1;
    return;
  }
  servo.write(angle);
  status.bit.servoMoved = 1;
  Serial.println(F("ok"));
}

void cmdRead(const char *arg) {
  Serial.print(F("pot = "));
  Serial.println(analogRead(POT_PIN));
}

void cmdStatus(const char *arg) {
  Serial.print(F("status byte = 0b"));
  Serial.println(status.all, BIN);
}

const Command commands[] = {
  {"help", cmdHelp}, {"led", cmdLed}, {"servo", cmdServo},
  {"read", cmdRead}, {"status", cmdStatus}
};
const uint8_t COMMAND_COUNT = sizeof(commands) / sizeof(commands[0]);

void cmdHelp(const char *arg) {
  for (uint8_t i = 0; i < COMMAND_COUNT; i++) Serial.println(commands[i].name);
}

void execute(char *line) {
  char *name = strtok(line, " ");
  if (!name) return;
  char *arg = strtok(NULL, " ");
  for (uint8_t i = 0; i < COMMAND_COUNT; i++) {
    if (strcmp(name, commands[i].name) == 0) {
      commands[i].run(arg);
      return;
    }
  }
  Serial.println(F("unknown command, type help"));
  status.bit.error = 1;
}

void setup() {
  Serial.begin(9600);
  pinMode(LED_PIN, OUTPUT);
  servo.attach(SERVO_PIN);
  Serial.println(F("Device Shell ready. Type help"));
}

void loop() {
  static char line[BUF_SIZE];
  static uint8_t len = 0;
  static bool tooLong = false;

  while (Serial.available()) {
    if (!rbPush(&rx, Serial.read())) break;
  }

  char c;
  while (rbPop(&rx, &c)) {
    if (c == '\n' || c == '\r') {
      line[len] = '\0';
      if (tooLong) Serial.println(F("line too long"));
      else execute(line);
      len = 0;
      tooLong = false;
    } else if (len < BUF_SIZE - 1) {
      line[len++] = c;
    } else {
      tooLong = true;
    }
  }
}
