#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_Fingerprint.h>

/* ===== WIFI ===== */
const char* ssid = "Texoham_5G";
const char* password = "T3x0h@m@2020";

/* ===== WIFI LED ===== */
#define WIFI_LED 2   // Built-in LED (ESP32)

/* ===== ADMIN ===== */
const char* adminID = "sai";
const char* adminPASS = "sai";

/* ===== FINGERPRINT ===== */
HardwareSerial FingerSerial(2);   // UART2
Adafruit_Fingerprint finger(&FingerSerial);

/* ===== SERVER ===== */
WebServer server(80);

/* ===== VOTING ===== */
String options[10] = {
  "Candidate 1","Candidate 2","Candidate 3","Candidate 4","Candidate 5",
  "Candidate 6","Candidate 7","Candidate 8","Candidate 9","Candidate 10"
};
int votes[10] = {0};

/* ===== SYSTEM STATE ===== */
enum STATE {
  WAIT_FINGER,
  VOTING,
  THANK_YOU,
  INVALID_FINGER
};

STATE currentState = WAIT_FINGER;
unsigned long stateTimer = 0;
int currentFingerID = -1;

/* ===== FINGER TRACKING ===== */
bool hasVoted[128] = {false};

/* ================= HTML PAGES ================= */

String pageFinger() {
  return R"rawliteral(
  <html>
  <head>
    <meta http-equiv="refresh" content="2">
    <style>
      body{background:#0f172a;color:white;font-family:Arial;text-align:center;}
      h1{margin-top:35%;}
    </style>
  </head>
  <body>
    <h1>Place Finger to Start Voting</h1>
  </body>
  </html>
  )rawliteral";
}

String pageInvalid() {
  return "<html><body style='background:#450a0a;color:white;text-align:center;'>"
         "<h1>Invalid Finger – Access Denied</h1>"
         "<meta http-equiv='refresh' content='4; url=/' />"
         "</body></html>";
}

/* ✅ AUTO-REFRESH TO HOME AFTER VOTING */
String pageThanks() {
  return R"rawliteral(
  <html>
  <head>
    <meta http-equiv="refresh" content="4; url=/" />
    <style>
      body{background:#022c22;color:white;font-family:Arial;text-align:center;}
    </style>
  </head>
  <body>
    <h1>Thank You for Voting</h1>
    <p>Redirecting to home...</p>
  </body>
  </html>
  )rawliteral";
}

String pageVote() {
  String html = "<html><body style='background:#020617;color:white;font-family:Arial;'>";
  html += "<h2>Select ONE Candidate</h2>";
  html += "<form action='/submit' method='POST'>";
  for (int i = 0; i < 10; i++) {
    html += "<input type='radio' name='vote' value='" + String(i) + "' required> ";
    html += options[i] + "<br><br>";
  }
  html += "<button type='submit'>Vote</button></form></body></html>";
  return html;
}

String pageLogin() {
  return R"rawliteral(
  <html><body style="background:#020617;color:white;text-align:center;">
  <h2>Admin Login</h2>
  <form action="/login" method="POST">
    ID:<br><input name="id"><br><br>
    Password:<br><input type="password" name="pass"><br><br>
    <button type="submit">Login</button>
  </form>
  </body></html>
  )rawliteral";
}

String pageResult() {
  int maxVotes = 0, winner = 0;
  for (int i = 0; i < 10; i++) {
    if (votes[i] > maxVotes) {
      maxVotes = votes[i];
      winner = i;
    }
  }

  String html = "<html><body style='background:#020617;color:white;'>";
  html += "<h2>Voting Result</h2><ul>";
  for (int i = 0; i < 10; i++) {
    html += "<li>" + options[i] + ": " + String(votes[i]) + "</li>";
  }
  html += "</ul><h3>Winner: " + options[winner] + "</h3>";
  html += "</body></html>";
  return html;
}

/* ================= FINGERPRINT ================= */

int getFingerprintID() {
  if (finger.getImage() != FINGERPRINT_OK) return -1;
  if (finger.image2Tz() != FINGERPRINT_OK) return -1;
  if (finger.fingerSearch() != FINGERPRINT_OK) return -1;
  return finger.fingerID;
}

/* ================= ROUTES ================= */

void setupRoutes() {

  server.on("/", []() {
    if (currentState == WAIT_FINGER)
      server.send(200, "text/html", pageFinger());
    else if (currentState == VOTING)
      server.send(200, "text/html", pageVote());
    else if (currentState == INVALID_FINGER)
      server.send(200, "text/html", pageInvalid());
    else
      server.send(200, "text/html", pageThanks());
  });

  server.on("/submit", HTTP_POST, []() {
    if (currentState != VOTING) {
      server.send(403, "text/plain", "Access Denied");
      return;
    }

    int choice = server.arg("vote").toInt();
    if (choice < 0 || choice >= 10) {
      server.send(400, "text/plain", "Invalid Vote");
      return;
    }

    votes[choice]++;
    hasVoted[currentFingerID] = true;

    Serial.println("🗳 Vote cast by Finger ID: " + String(currentFingerID));

    currentFingerID = -1;
    currentState = THANK_YOU;
    stateTimer = millis();

    server.send(200, "text/html", pageThanks());
  });

  server.on("/login", HTTP_GET, []() {
    server.send(200, "text/html", pageLogin());
  });

  server.on("/login", HTTP_POST, []() {
    if (server.arg("id") == adminID && server.arg("pass") == adminPASS) {
      server.send(200, "text/html", pageResult());
    } else {
      server.send(401, "text/plain", "Wrong ID or Password");
    }
  });
}

/* ================= SETUP ================= */

void setup() {
  Serial.begin(115200);

  pinMode(WIFI_LED, OUTPUT);
  digitalWrite(WIFI_LED, LOW);

  memset(hasVoted, false, sizeof(hasVoted));

  FingerSerial.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);
  if (!finger.verifyPassword()) {
    Serial.println("❌ Fingerprint sensor not found");
    while (1);
  }

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(WIFI_LED, LOW);
    delay(300);
  }

  digitalWrite(WIFI_LED, HIGH);   // ✅ WiFi connected
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  setupRoutes();
  server.begin();
}

/* ================= LOOP ================= */

void loop() {
  server.handleClient();

  /* WIFI LED STATUS */
  digitalWrite(WIFI_LED, WiFi.status() == WL_CONNECTED ? HIGH : LOW);

  /* WAIT FOR FINGER */
  if (currentState == WAIT_FINGER) {
    int id = getFingerprintID();
    if (id >= 0) {
      Serial.println("🔍 Fingerprint detected: ID = " + String(id));

      if (id >= 128 || hasVoted[id]) {
        Serial.println("❌ Invalid or already voted finger");
        currentState = INVALID_FINGER;
        stateTimer = millis();
      } else {
        currentFingerID = id;
        currentState = VOTING;
      }

      delay(1200);
    }
  }

  /* AUTO RESET STATE */
  if (currentState == THANK_YOU || currentState == INVALID_FINGER) {
    if (millis() - stateTimer > 4000) {
      Serial.println("🔁 Returning to voter home page");
      currentState = WAIT_FINGER;
    }
  }
}
