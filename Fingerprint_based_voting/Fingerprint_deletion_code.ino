#include <Adafruit_Fingerprint.h>

/* ================= UART ================= */
HardwareSerial mySerial(2);   // UART2
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

uint8_t deleteID;

uint8_t readnumber() {
  uint8_t num = 0;
  while (num == 0) {
    while (!Serial.available());
    num = Serial.parseInt();
  }
  return num;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  mySerial.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);

  Serial.println("\nR307 Fingerprint DELETE by ID");

  if (finger.verifyPassword()) {
    Serial.println("Fingerprint sensor detected!");
  } else {
    Serial.println("Fingerprint sensor NOT found");
    while (1);
  }

  Serial.println("\nEnter Fingerprint ID to DELETE (1–127):");
}

void loop() {
  deleteID = readnumber();
  if (deleteID == 0) return;

  Serial.print("Deleting fingerprint ID #");
  Serial.println(deleteID);

  uint8_t p = finger.deleteModel(deleteID);

  if (p == FINGERPRINT_OK) {
    Serial.println("Fingerprint deleted successfully!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Invalid ID location");
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Flash write error");
  } else {
    Serial.println("Unknown error");
  }

  Serial.println("\nEnter another ID to delete:");
}
