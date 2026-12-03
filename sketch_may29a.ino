#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Stepper.h>

// --- Wi-Fi ---
const char* ssid = "Tbb";
const char* password = "11235813";

// --- ПИНЫ ---
const int VIBRATION_MOTOR_PIN = 5;
const int BUTTON_VIBRO_PIN = 12;
const int BUTTON_STEPPER_PIN = 13;
const int BUZZER_PIN = 14;

// --- ПАТТЕРНЫ ---
#define PATTERN_OFF 0
#define PATTERN_PULSE 1
#define PATTERN_WAVE 2
#define PATTERN_RANDOM 3

// --- ШАГОВИК ---
const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, 1, 3, 2, 4);

int stepperSpeed = 10;
bool stepperState = false;
unsigned long lastStepTime = 0;

// --- ВИБРАЦИЯ ---
int vibrationIntensity = 0;
int vibrationPattern = PATTERN_OFF;
unsigned long timer1 = 0;

// --- КНОПКИ ---
bool lastButtonVibroState = HIGH;
bool lastButtonStepperState = HIGH;

ESP8266WebServer server(80);

// --- ПИЩАЛКА ---
void beep() {
  tone(BUZZER_PIN, 2000);
  delay(40);
  noTone(BUZZER_PIN);
}

// --- HTML ---
String getHTML() {
return R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Управление</title>

<style>
body{
 margin:0;
 font-family:-apple-system;
 background:linear-gradient(#0f172a,#020617);
 color:white;
}
.container{padding:20px;}
.card{
 backdrop-filter:blur(20px);
 background:rgba(255,255,255,0.08);
 border-radius:20px;
 padding:20px;
 margin-bottom:15px;
}
button{
 width:100%;
 padding:15px;
 border:none;
 border-radius:14px;
 margin-top:10px;
 font-size:18px;
 background:rgba(255,255,255,0.1);
 color:white;
}
button.active{background:#22c55e;}
.value{color:#94a3b8;margin-top:8px;}
</style>
</head>

<body>
<div class="container">

<h2>⚡ Управление Игрушкой</h2>

<div class="card">
<button id="stepperBtn" onclick="toggleStepper()">Мотор </button>
<div id="stepperState">Пассивен</div>
</div>

<div class="card">
<input type="range" min="1" max="20" id="speed"
oninput="setSpeed(this.value)">
<div class="value">Скорость: <span id="speedVal">10</span></div>
</div>

<div class="card">
<input type="range" min="0" max="255" id="vibro"
oninput="setVibration(this.value)">
<div class="value">Мощность: <span id="vibroVal">0</span></div>
</div>

<div class="card">
<button id="p0" onclick="setPattern(0)">Статично</button>
<button id="p1" onclick="setPattern(1)">Импульс</button>
<button id="p2" onclick="setPattern(2)">Волна</button>
<button id="p3" onclick="setPattern(3)">Случайно</button>
<div id="mode">Режим: Статично</div>
</div>

</div>

<script>
function toggleStepper(){ fetch('/toggleStepper'); }

function setSpeed(v){
 document.getElementById('speedVal').innerText=v;
 fetch('/setStepper?val='+v);
}

function setVibration(v){
 document.getElementById('vibroVal').innerText=v;
 fetch('/setVibration?val='+v);
}

function setPattern(p){ fetch('/setPattern?p='+p); }

function updateUI(d){
 let btn=document.getElementById('stepperBtn');
 let state=document.getElementById('stepperState');

 if(d.stepper){
  btn.classList.add("active");
  state.innerText="Активен";
 } else {
  btn.classList.remove("active");
  state.innerText="Пассивен";
 }

 document.getElementById('speed').value=d.speed;
 document.getElementById('speedVal').innerText=d.speed;

 document.getElementById('vibro').value=d.vibration;
 document.getElementById('vibroVal').innerText=d.vibration;

 ["p0","p1","p2","p3"].forEach(id=>document.getElementById(id).classList.remove("active"));

 let names=["Статично","Импульс","Волна","Случайно"];
 document.getElementById('p'+d.pattern).classList.add("active");
 document.getElementById('mode').innerText="Режим: "+names[d.pattern];
}

setInterval(()=>{
 fetch('/status').then(r=>r.json()).then(updateUI);
},500);
</script>

</body>
</html>
)rawliteral";
}

// --- API ---
void handleRoot(){ server.send(200,"text/html",getHTML()); }

void handleStatus(){
 String json="{";
 json+="\"stepper\":"+String(stepperState?"true":"false")+",";
 json+="\"speed\":"+String(stepperSpeed)+",";
 json+="\"vibration\":"+String(vibrationIntensity)+",";
 json+="\"pattern\":"+String(vibrationPattern);
 json+="}";
 server.send(200,"application/json",json);
}

void handleToggleStepper(){ stepperState=!stepperState; beep(); server.send(200,"text/plain","OK"); }

void handleSetStepper(){
 if(server.hasArg("val")){
  stepperSpeed=server.arg("val").toInt();
  beep();
  server.send(200,"text/plain","OK");
 }
}

void handleSetVibration(){
 if(server.hasArg("val")){
  vibrationIntensity=server.arg("val").toInt();
  vibrationPattern=PATTERN_OFF;
  analogWrite(VIBRATION_MOTOR_PIN,vibrationIntensity);
  beep();
  server.send(200,"text/plain","OK");
 }
}

void handleSetPattern(){
 if(server.hasArg("p")){
  vibrationPattern=server.arg("p").toInt();
  timer1=millis();
  beep();
  server.send(200,"text/plain","OK");
 }
}

// --- SETUP ---
void setup(){
 Serial.begin(115200);

 pinMode(VIBRATION_MOTOR_PIN,OUTPUT);
 pinMode(BUTTON_VIBRO_PIN,INPUT_PULLUP);
 pinMode(BUTTON_STEPPER_PIN,INPUT_PULLUP);
 pinMode(BUZZER_PIN,OUTPUT);

 WiFi.begin(ssid,password);
 while(WiFi.status()!=WL_CONNECTED){ delay(500); }

 server.on("/",handleRoot);
 server.on("/status",handleStatus);
 server.on("/toggleStepper",handleToggleStepper);
 server.on("/setStepper",handleSetStepper);
 server.on("/setVibration",handleSetVibration);
 server.on("/setPattern",handleSetPattern);

 server.begin();
}

// --- ВИБРАЦИЯ ---
void controlVibration(){
 unsigned long now=millis();

 switch(vibrationPattern){

  case PATTERN_PULSE:
    if(now-timer1>800){
      analogWrite(VIBRATION_MOTOR_PIN,255);
      delay(100);
      analogWrite(VIBRATION_MOTOR_PIN,0);
      timer1=now;
    }
    break;

  case PATTERN_WAVE:
    analogWrite(VIBRATION_MOTOR_PIN,(sin(now/200.0)+1)*127);
    break;

  case PATTERN_RANDOM:
    if(now-timer1>200){
      analogWrite(VIBRATION_MOTOR_PIN,random(0,255));
      timer1=now;
    }
    break;

  default:
    analogWrite(VIBRATION_MOTOR_PIN,vibrationIntensity);
 }
}

// --- LOOP ---
void loop(){
 server.handleClient();

 if(stepperState){
  unsigned long now=micros();
  if(now-lastStepTime>2000){
   myStepper.step(1);
   lastStepTime=now;
  }
 }

 controlVibration();
}
