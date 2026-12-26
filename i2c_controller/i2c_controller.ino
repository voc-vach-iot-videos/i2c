// I2C controller - run on ESP32 A. Commands come from Serial Monitor (115200, newline).
//   I2C SCAN | I2C SEND <addr> <text> | I2C READ <addr> [n] | HELP
// Case-insensitive. addr: 0x10 or decimal.
#include <Wire.h>

const int SDA_PIN = 21;
const int SCL_PIN = 22;
const size_t CMD_BUF_SIZE = 96;

char line[CMD_BUF_SIZE];
size_t lineLen = 0;

const char *describeError(uint8_t err) {
  switch (err) {
    case 0: return "OK (co thiet bi tra loi ACK)";
    case 1: return "Du lieu qua dai";
    case 2: return "NACK dia chi (khong ai tra loi)";
    case 3: return "NACK du lieu";
    case 4: return "Loi khac";
    case 5: return "Het thoi gian cho (timeout)";
    default: return "Loi la";
  }
}

void printHelp() {
  Serial.println("Cac lenh (khong phan biet hoa thuong):");
  Serial.println("  I2C SCAN                 quet dia chi 0x08-0x77");
  Serial.println("  I2C SEND <addr> <text>   gui text toi dia chi, vd: I2C SEND 0x10 xin chao");
  Serial.println("  I2C READ <addr> [n]      doc n byte (mac dinh 1) tu dia chi");
  Serial.println("  HELP                     in lai danh sach lenh");
}

// Parse "0x10" or "16" into 0x08..0x77. Returns false if invalid.
bool parseAddr(const char *s, uint8_t &addr) {
  if (!s) return false;
  char *end;
  long v = strtol(s, &end, 0);  // base 0: accepts 0x.. and decimal
  if (end == s || *end != '\0' || v < 0x08 || v > 0x77) return false;
  addr = (uint8_t)v;
  return true;
}

void cmdScan() {
  int found = 0;
  for (uint8_t a = 0x08; a <= 0x77; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Tim thay thiet bi o 0x%02X\n", a);
      found++;
    }
  }
  if (found == 0) Serial.println("Khong tim thay thiet bi nao. Kiem tra day, GND, dien tro keo len.");
  else Serial.printf("Xong: %d thiet bi\n", found);
}

void cmdSend(const char *addrStr, const char *text) {
  uint8_t addr;
  if (!parseAddr(addrStr, addr) || !text || !*text) {
    Serial.println("Cu phap: I2C SEND <addr 0x08-0x77> <text>");
    return;
  }
  size_t n = strlen(text);
  if (n > 32) n = 32;  // Wire buffer limit is about 32 bytes
  Wire.beginTransmission(addr);
  Wire.write((const uint8_t *)text, n);
  uint8_t err = Wire.endTransmission();
  Serial.printf("Gui toi 0x%02X (%u byte) -> ma %u: %s\n", addr, (unsigned)n, err, describeError(err));
}

void cmdRead(const char *addrStr, const char *nStr) {
  uint8_t addr;
  if (!parseAddr(addrStr, addr)) {
    Serial.println("Cu phap: I2C READ <addr 0x08-0x77> [n]");
    return;
  }
  int n = nStr ? atoi(nStr) : 1;
  if (n < 1 || n > 32) n = 1;
  uint8_t got = Wire.requestFrom(addr, (uint8_t)n);
  if (got == 0) {
    Serial.printf("Doc tu 0x%02X: khong co du lieu (khong ai tra loi?)\n", addr);
    return;
  }
  Serial.printf("Doc tu 0x%02X (%u byte):", addr, got);
  while (Wire.available()) Serial.printf(" %d", Wire.read());
  Serial.println();
}

void handleLine(char *s) {
  char *save;
  char *cmd = strtok_r(s, " \t", &save);
  if (!cmd) return;
  if (strcasecmp(cmd, "HELP") == 0) { printHelp(); return; }
  if (strcasecmp(cmd, "I2C") != 0) {
    Serial.printf("Lenh la: %s. Go HELP de xem danh sach.\n", cmd);
    return;
  }
  char *sub = strtok_r(nullptr, " \t", &save);
  if (!sub) { printHelp(); return; }
  if (strcasecmp(sub, "SCAN") == 0) {
    cmdScan();
  } else if (strcasecmp(sub, "SEND") == 0) {
    char *addr = strtok_r(nullptr, " \t", &save);
    while (save && (*save == ' ' || *save == '\t')) save++;  // rest of line = text
    cmdSend(addr, save);
  } else if (strcasecmp(sub, "READ") == 0) {
    char *addr = strtok_r(nullptr, " \t", &save);
    char *n = strtok_r(nullptr, " \t", &save);
    cmdRead(addr, n);
  } else {
    Serial.printf("Lenh con la: %s. Go HELP de xem danh sach.\n", sub);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(500);
  Serial.println("I2C controller san sang. Go HELP de xem lenh.");
}

void loop() {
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
