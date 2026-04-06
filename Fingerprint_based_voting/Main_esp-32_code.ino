#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_Fingerprint.h>
#include <LiquidCrystal_I2C.h>

/* ================= WIFI ================= */
const char* ssid = "Texoham_5G";
const char* password = "T3x0h@m@2020";

/* ================= ADMIN ================= */
const char* adminID = "sai";
const char* adminPASS = "sai";

/* ================= LED ================= */
#define WIFI_LED 2

/* ================= UART ================= */
#define PICO_RX 16
#define PICO_TX 17
#define FP_RX 26
#define FP_TX 27

HardwareSerial PicoSerial(2);
HardwareSerial FingerSerial(1);

/* ================= DEVICES ================= */
Adafruit_Fingerprint finger(&FingerSerial);
LiquidCrystal_I2C lcd(0x27, 16, 2);
WebServer server(80);

/* ================= STATE ================= */
bool waitingForVote = false;
int votes[4] = {0,0,0,0};
bool votedID[200] = {false};
int votedCount = 0;
int totalRegistered = 0;
int invalidAttempts = 0;

/* ================= LCD ================= */
void lcdMsg(const char* l1, const char* l2="") {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(l1);
  lcd.setCursor(0,1); lcd.print(l2);
}

/* ================= ADMIN PAGE ================= */
String adminPage() {

  String html =
  "<!DOCTYPE html><html><head>"
  "<meta name='viewport' content='width=device-width, initial-scale=1'>"
  "<meta http-equiv='refresh' content='5'>"
  "<title>Voting Dashboard</title>"
  "<script src='https://cdn.jsdelivr.net/npm/chart.js'></script>"
  "<style>"
  "body{margin:0;background:#020617;color:white;font-family:Arial;}"
  ".container{max-width:1000px;margin:auto;padding:20px;text-align:center;}"
  ".row{display:flex;flex-wrap:wrap;justify-content:space-around;}"
  ".card{border:1px solid #334155;border-radius:14px;padding:20px;margin:15px;background:#020617;box-shadow:0 0 15px #000;}"
  ".stat{margin:10px;font-size:18px;}"
  "canvas{max-width:420px;}"
  "</style></head><body>";

  html += "<div class='container'>";
  html += "<h2>🗳️ Voting Dashboard</h2>";

  html += "<div class='row'>";
  html += "<div class='stat'>Total Registered<br><b>" + String(totalRegistered) + "</b></div>";
  html += "<div class='stat'>Total Voted<br><b>" + String(votedCount) + "</b></div>";
  html += "<div class='stat' style='color:#ef4444;'>Invalid Attempts<br><b>" + String(invalidAttempts) + "</b></div>";
  html += "</div>";

  html += "<div class='row'>";
  html += "<div class='card'><h3>Results</h3><canvas id='voteChart'></canvas></div>";
  html += "<div class='card'><h3>Registered vs Voted</h3><canvas id='regChart'></canvas></div>";
  html += "</div>";

  html += "<script>";

  html += "new Chart(voteChart,{type:'pie',data:{labels:['C1','C2','C3','C4'],datasets:[{data:[";
  html += String(votes[0]) + "," + String(votes[1]) + "," + String(votes[2]) + "," + String(votes[3]);
  html += "],backgroundColor:['#ef4444','#22c55e','#3b82f6','#facc15']}]}});";

  html += "new Chart(regChart,{type:'pie',data:{labels:['Voted','Not Voted'],datasets:[{data:[";
  html += String(votedCount) + "," + String(totalRegistered - votedCount);
  html += "],backgroundColor:['#22c55e','#64748b']}]}});";

  html += "</script>";
  html += "<p style='opacity:0.6;'>Auto refresh every 5 seconds</p>";
  html += "</div></body></html>";

  return html;
}

/* ================= ROUTES ================= */
void setupRoutes() {

  server.on("/", HTTP_GET, [](){
    server.send(200,"text/html",
      "<!DOCTYPE html><html><head>"
      "<meta name='viewport' content='width=device-width, initial-scale=1'>"
      "<style>"
      "body{margin:0;background:#020617;color:white;font-family:Arial;"
      "display:flex;justify-content:center;align-items:center;height:100vh;}"
      ".card{border:1px solid #334155;border-radius:14px;padding:30px;"
      "width:90%;max-width:350px;text-align:center;box-shadow:0 0 20px #000;}"
      "input{width:100%;padding:12px;margin:10px 0;border-radius:8px;"
      "border:1px solid #334155;background:#020617;color:white;}"
      "button{width:100%;padding:12px;border:none;border-radius:8px;"
      "background:#22c55e;font-size:16px;font-weight:bold;}"
      "</style></head><body>"
      "<div class='card'>"
      "<h2>🔐 Admin Login</h2>"
      "<form method='POST' action='/login'>"
      "<input name='id' placeholder='Admin ID' required>"
      "<input type='password' name='pass' placeholder='Password' required>"
      "<button>Login</button>"
      "</form></div></body></html>");
  });

  server.on("/login", HTTP_POST, [](){
    if(server.arg("id")==adminID && server.arg("pass")==adminPASS)
      server.send(200,"text/html",adminPage());
    else
      server.send(401,"text/plain","Wrong credentials");
  });
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);

  pinMode(WIFI_LED, OUTPUT);
  digitalWrite(WIFI_LED, LOW);

  PicoSerial.begin(115200, SERIAL_8N1, PICO_RX, PICO_TX);
  FingerSerial.begin(57600, SERIAL_8N1, FP_RX, FP_TX);

  lcd.begin();
  lcd.backlight();
  lcdMsg("Booting...");

  finger.begin(57600);
  if(!finger.verifyPassword()){
    lcdMsg("FP ERROR");
    while(1);
  }

  finger.getTemplateCount();
  totalRegistered = finger.templateCount;

  WiFi.begin(ssid,password);
  while(WiFi.status()!=WL_CONNECTED) delay(300);
  digitalWrite(WIFI_LED, HIGH);

  setupRoutes();
  server.begin();

  lcdMsg("Place Finger");
}

/* ================= LOOP ================= */
void loop() {
  server.handleClient();

  if(!waitingForVote){
    if(finger.getImage()==FINGERPRINT_OK &&
       finger.image2Tz()==FINGERPRINT_OK &&
       finger.fingerSearch()==FINGERPRINT_OK){

      int fid = finger.fingerID;

      if(!votedID[fid]){
        votedID[fid]=true;
        votedCount++;
        lcdMsg("Vote: 1 2 3 4");
        PicoSerial.println("OK");
        waitingForVote=true;
      } else {
        lcdMsg("Already Voted");
        PicoSerial.println("INVALID");
        delay(1500);
        lcdMsg("Place Finger");
      }

      while(finger.getImage()!=FINGERPRINT_NOFINGER) delay(200);
    }
    else if(finger.getImage()==FINGERPRINT_OK){
      invalidAttempts++;
      PicoSerial.println("INVALID");
      lcdMsg("Invalid Finger");
      delay(1500);
      lcdMsg("Place Finger");
    }
  }

  if(waitingForVote && PicoSerial.available()){
    char v=PicoSerial.read();
    if(v>='1' && v<='4'){
      votes[v-'1']++;
      lcdMsg("Thank You");
      delay(1500);
      lcdMsg("Place Finger");
      waitingForVote=false;
    }
  }
}
