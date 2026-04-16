#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal.h>

#define SS_PIN 10
#define RST_PIN 9
#define BUTTON_PIN 8

#define MAX_TAGS 20
#define UID_SIZE 4   // najczęściej 4 bajty

MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

enum Mode { ADD, DRAW };
Mode mode = ADD;

// dane breloków
byte uids[MAX_TAGS][UID_SIZE];
uint16_t numbers[MAX_TAGS];
bool drawn[MAX_TAGS];
uint8_t tagCount = 0;
uint16_t nextNumber = 1;

// przycisk
unsigned long buttonTime = 0;
bool buttonHeld = false;

// POMOCNICZE
bool sameUID(byte *a, byte *b) {
  for (byte i = 0; i < UID_SIZE; i++)
    if (a[i] != b[i]) return false;
  return true;
}

int findUID(byte *uid) {
  for (int i = 0; i < tagCount; i++)
    if (sameUID(uid, uids[i])) return i;
  return -1;
}

void waitForRemove() {
  while (rfid.PICC_IsNewCardPresent() || rfid.PICC_ReadCardSerial());
  delay(300);
}

void showMode() {
  lcd.clear();
  if (mode == ADD) {
    lcd.print("TRYB:DODAWANIE");
    lcd.setCursor(0, 1);
    lcd.print("Razem: ");
    lcd.print(tagCount);
  } else {
    lcd.print("TRYB:LOSOWANIE");
    lcd.setCursor(0, 1);
    lcd.print("Przyloz brelok");
  }
}


void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  lcd.begin(16, 2);
  lcd.print("Maszyna LOSU");
  delay(1500);

  SPI.begin();
  rfid.PCD_Init();

  showMode();
}


void loop() {
  // PRZYCISK
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (!buttonHeld) {
      buttonHeld = true;
      buttonTime = millis();
    }
    if (millis() - buttonTime > 2000) {
    tagCount = 0;
nextNumber = 1;

for (int i = 0; i < MAX_TAGS; i++) {
  drawn[i] = false;
}

      lcd.clear();
      lcd.print("NOWA SERIA");
      lcd.setCursor(0, 1);
      lcd.print("Losowanie ON");
      delay(1500);
      showMode();
      while (digitalRead(BUTTON_PIN) == LOW);
      buttonHeld = false;
    }
  } else if (buttonHeld) {
    if (millis() - buttonTime < 2000) {
      mode = (mode == ADD) ? DRAW : ADD;
      showMode();
    }
    buttonHeld = false;
  }

  // RFID
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  byte *uid = rfid.uid.uidByte;
  int index = findUID(uid);

  lcd.clear();

  if (mode == ADD) {
    if (index >= 0) {
      lcd.print("Brelok juz");
      lcd.setCursor(0, 1);
      lcd.print("w puli! #");
      lcd.print(numbers[index]);
    } else if (tagCount >= MAX_TAGS) {
      lcd.print("Pula pelna!");
    } else {
      memcpy(uids[tagCount], uid, UID_SIZE);
      numbers[tagCount] = nextNumber;
      drawn[tagCount] = false;

      lcd.print("Dodano brelok");
      lcd.setCursor(0, 1);
      lcd.print("Nr: ");
      lcd.print(nextNumber);

      tagCount++;
      nextNumber++;
    }
  } else { // LOSOWANIE
    if (index < 0) {
      lcd.print("Brelok");
      lcd.setCursor(0, 1);
      lcd.print("nieznany!");
    } else if (drawn[index]) {
      lcd.print("Ten brelok");
      lcd.setCursor(0, 1);
      lcd.print("juz byl!");
    } else {
      drawn[index] = true;
      lcd.print("Wylosowano:");
      lcd.setCursor(0, 1);
      lcd.print("Brelok #");
      lcd.print(numbers[index]);
    }
  }

  delay(2000);
  showMode();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  waitForRemove();
}
