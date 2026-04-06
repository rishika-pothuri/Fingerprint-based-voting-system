#include <Adafruit_Fingerprint.h>

/* ================= UART ================= */
HardwareSerial mySerial(2);   // UART2 (RX2=16, TX2=17)

/* ================= FINGERPRINT ================= */
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

uint8_t id;

void setup() {
  Serial.begin(115200);
  delay(1000);

  mySerial.begin(57600, SERIAL_8N1, 16, 17);

  Serial.println("\nR307 Fingerprint Enrollment");

  finger.begin(57600);

  if (finger.verifyPassword()) {
    Serial.println("Fingerprint sensor detected!");
  } else {
    Serial.println("Fingerprint sensor NOT found :(");
    while (1);
  }

  Serial.println("\nReady to enroll fingerprint!");
}

uint8_t readnumber() {
  uint8_t num = 0;
  while (num == 0) {
    while (!Serial.available());
    num = Serial.parseInt();
  }
  return num;
}

void loop() {
  Serial.println("\nEnter ID # (1 to 127) to register:");
  id = readnumber();
  if (id == 0) return;

  Serial.print("Enrolling ID #");
  Serial.println(id);

  enrollFingerprint(id);
}

uint8_t enrollFingerprint(uint8_t id) {
  int p = -1;
  Serial.println("Place finger on sensor");

  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (p == FINGERPRINT_OK)
      Serial.println("Image taken");
    else if (p == FINGERPRINT_NOFINGER)
      Serial.print(".");
    delay(100);
  }

  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    Serial.println("Image conversion failed");
    return p;
  }

  Serial.println("Remove finger");
  delay(2000);
  while (finger.getImage() != FINGERPRINT_NOFINGER);

  Serial.println("Place same finger again");

  p = -1;
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (p == FINGERPRINT_OK)
      Serial.println("Image taken");
    delay(100);
  }

  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
    Serial.println("Image conversion failed");
    return p;
  }

  p = finger.createModel();
  if (p == FINGERPRINT_OK)
    Serial.println("Fingerprint matched!");
  else {
    Serial.println("Fingerprints did NOT match");
    return p;
  }

  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK)
    Serial.println("Fingerprint stored successfully!");
  else
    Serial.println("Error storing fingerprint");

  return p;
}
