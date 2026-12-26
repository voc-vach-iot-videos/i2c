// I2C target - same code for ESP32 B and C.
// Set the address at runtime from Serial Monitor (115200, newline): "ADDR 0x11".
// The address is saved in NVS, so it survives power loss. Default: 0x10.
#include <Wire.h>
#include <Preferences.h>

const int SDA_PIN = 21;
const int SCL_PIN = 22;
const uint32_t I2C_FREQ = 100000;
const uint8_t DEFAULT_ADDR = 0x10;
const size_t CMD_BUF_SIZE = 64;

Preferences prefs;
uint8_t myAddr = DEFAULT_ADDR;

volatile uint8_t counter = 0;
volatile bool gotMessage = false;
volatile uint8_t rxLen = 0;
char rxBuf[32];

char line[CMD_BUF_SIZE];
size_t lineLen = 0;

// Callbacks only copy data into a buffer: no Serial, no delay.
void onReceiveHandler(int numBytes) {
  uint8_t n = 0;
  while (Wire.available() && n < sizeof(rxBuf) - 1) rxBuf[n++] = Wire.read();
  while (Wire.available()) Wire.read();  // drop the rest
  rxBuf[n] = 0;
  rxLen = n;
  gotMessage = true;
}

void onRequestHandler() {
  Wire.write((uint8_t)counter);
  counter++;
}

void startWire() {
  Wire.end();
  Wire.onReceive(onReceiveHandler);
  Wire.onRequest(onRequestHandler);
  Wire.begin(myAddr, SDA_PIN, SCL_PIN, I2C_FREQ);
}

void printHelp() {
  Serial.println("Cac lenh (khong phan biet hoa thuong):");
  Serial.println("  ADDR           in dia chi hien tai");
  Serial.println("  ADDR <addr>    dat dia chi moi (0x08-0x77), vd: ADDR 0x11");
  Serial.println("  HELP           in lai danh sach lenh");
}

void handleLine(char *s) {
  char *save;
  char *cmd = strtok_r(s, " \t", &save);
  if (!cmd) return;
  if (strcasecmp(cmd, "HELP") == 0) {
    printHelp();
  } else if (strcasecmp(cmd, "ADDR") == 0) {
    char *arg = strtok_r(nullptr, " \t", &save);
    if (!arg) {
      Serial.printf("Dia chi hien tai: 0x%02X\n", myAddr);
      return;
    }
    char *end;
    long v = strtol(arg, &end, 0);  // base 0: accepts 0x.. and decimal
    if (end == arg || *end != '\0' || v < 0x08 || v > 0x77) {
      Serial.println("Dia chi sai: chi nhan 0x08-0x77 (dang 0x11 hoac so thap phan)");
      return;
    }
    myAddr = (uint8_t)v;
    prefs.putUChar("addr", myAddr);
    startWire();
    Serial.printf("Da doi dia chi thanh 0x%02X (da luu)\n", myAddr);
  } else {
    Serial.printf("Lenh la: %s. Go HELP de xem danh sach.\n", cmd);
  }
}

void setup() {
  Serial.begin(115200);
  prefs.begin("i2c", false);
  myAddr = prefs.getUChar("addr", DEFAULT_ADDR);
  startWire();
  delay(500);
  Serial.printf("Thiet bi dia chi 0x%02X san sang. Go HELP de xem lenh.\n", myAddr);
}

void loop() {
  if (gotMessage) {
    gotMessage = false;
    Serial.printf("[0x%02X] Nhan: %s\n", myAddr, rxBuf);
  }
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[lineLen] = '\0';
      handleLine(line);
      lineLen = 0;
    } else if (lineLen < CMD_BUF_SIZE - 1) {
      line[lineLen++] = c;
    }
  }
}
