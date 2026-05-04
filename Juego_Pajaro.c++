
//Se realizó en ArduinoIDE

//Integrantes
//Astrid
//Soots
//Cristiano 
//Montse

#include <WiFi.h>
#include <WebServer.h>

// WIFI
const char* ssid = "LaSalleBajio";

WebServer server(80);

// TOUCH (2 pines)
#define TOUCH_UP T0    // GPIO4
#define TOUCH_DOWN T7  // GPIO15

#define THR_UP 20
#define THR_DOWN 20

const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
<title>Flappy ESP32</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Press+Start+2P&display=swap');
  *{margin:0;padding:0;box-sizing:border-box;touch-action:none;}
  body{
    background:#0a0a1a;
    display:flex;flex-direction:column;
    align-items:center;justify-content:center;
    height:100vh;
    font-family:'Press Start 2P',monospace;
    overflow:hidden;
  }
  #wrap{position:relative;}
  canvas{display:block;background:#0a0a1a;border:2px solid #00ff88;box-shadow:0 0 24px #00ff8844;}
  #ui{
    position:absolute;top:10px;left:0;right:0;
    display:flex;justify-content:space-between;
    padding:0 14px;pointer-events:none;
  }
  #score,#best{color:#00ff88;font-size:9px;text-shadow:0 0 8px #00ff88;}
  #overlay{
    position:absolute;inset:0;
    background:rgba(0,0,0,0.85);
    display:flex;flex-direction:column;
    align-items:center;justify-content:center;gap:14px;
  }
  #overlay h1{color:#00ff88;font-size:16px;text-shadow:0 0 16px #00ff88;letter-spacing:2px;}
  #overlay h2{color:#ff6b35;font-size:16px;text-shadow:0 0 16px #ff6b35;}
  #overlay p{color:#88ffcc;font-size:7px;line-height:2;text-align:center;}
  .btn{
    background:transparent;border:2px solid #00ff88;
    color:#00ff88;font-family:'Press Start 2P',monospace;
    font-size:8px;padding:10px 18px;cursor:pointer;
    text-shadow:0 0 8px #00ff88;
    box-shadow:0 0 12px #00ff8844;
    transition:all .2s;
  }
  .btn:hover{background:#00ff8822;box-shadow:0 0 24px #00ff88;}
  #status{
    margin-top:10px;color:#00ff8866;
    font-size:7px;text-align:center;
  }
</style>
</head>
<body>
<div id="wrap">
<canvas id="c"></canvas>
<div id="ui">
<div id="score">SCORE: 0</div>
<div id="best">BEST: 0</div>
</div>
<div id="overlay">
<h1>FLAPPY</h1>
<h2>ESP32</h2>
<p>Toca GPIO4 para subir<br>GPIO15 para bajar</p>
<button class="btn" onclick="startGame()">▶ JUGAR</button>
</div>
</div>
<div id="status">Conectando a ESP32...</div>

<script>
const canvas = document.getElementById('c');
const ctx    = canvas.getContext('2d');

function resize() {
  const maxW = Math.min(window.innerWidth  - 20, 380);
  const maxH = Math.min(window.innerHeight - 60, 600);
  const ratio = 380 / 600;
  let w = maxW, h = maxW / ratio;
  if (h > maxH) { h = maxH; w = h * ratio; }
  canvas.width  = 380;
  canvas.height = 600;
  canvas.style.width  = w + 'px';
  canvas.style.height = h + 'px';
}
resize();
window.addEventListener('resize', resize);

const W = 380, H = 600;

let state = 'idle';
let score = 0, best = 0, frames = 0;

// CONTROL
let moveUp = false;
let moveDown = false;

// BIRD SIN GRAVEDAD
const bird = {
  x:80, y:H/2,
  r:14,
  speed:4
};

// PIPES
const PIPE_W=52, GAP=160, SPEED=2.8;
let pipes=[];

function spawnPipe(){
  pipes.push({ x:W+10, top:80+Math.random()*(H-GAP-160), scored:false });
}

function drawBg(){
  ctx.fillStyle='#0a0a1a';
  ctx.fillRect(0,0,W,H);
}

function drawBird(){
  const b=bird;
  ctx.beginPath();
  ctx.arc(b.x,b.y,b.r,0,Math.PI*2);
  ctx.fillStyle='#ffdd00';
  ctx.fill();
}

function drawPipes(){
  pipes.forEach(p=>{
    const bot=p.top+GAP;
    ctx.fillStyle='#00cc55';
    ctx.fillRect(p.x,0,PIPE_W,p.top);
    ctx.fillRect(p.x,bot,PIPE_W,H-bot);
  });
}

function checkCollision(){
  const b=bird;
  if(b.y+b.r>H || b.y-b.r<0) return true;
  for(const p of pipes){
    if(b.x+b.r>p.x && b.x-b.r<p.x+PIPE_W){
      if(b.y-b.r<p.top || b.y+b.r>p.top+GAP) return true;
    }
  }
  return false;
}

function startGame(){
  bird.y=H/2;
  pipes=[]; score=0; frames=0; state='playing';
  document.getElementById('overlay').style.display='none';
  spawnPipe();
}

function update(){
  if(state!=='playing') return;

  frames++;

  if(moveUp)   bird.y -= bird.speed;
  if(moveDown) bird.y += bird.speed;

  if(bird.y < 0) bird.y = 0;
  if(bird.y > H) bird.y = H;

  if(frames%95===0) spawnPipe();

  pipes.forEach(p=>{ p.x-=SPEED; });
  pipes=pipes.filter(p=>p.x>-PIPE_W);

  if(checkCollision()){
    state='dead';
    document.getElementById('overlay').style.display='flex';
  }
}

function draw(){
  drawBg();
  drawPipes();
  drawBird();
}

function loop(){ update(); draw(); requestAnimationFrame(loop); }
loop();

// ESP32
async function pollTouch(){
  try{
    const r = await fetch('/touch');
    const d = await r.json();

    moveUp   = d.up;
    moveDown = d.down;

    document.getElementById('status').textContent =
      'UP:'+d.upVal+' DOWN:'+d.downVal;

  }catch(e){
    document.getElementById('status').textContent='Sin conexión ESP32';
  }
}
setInterval(pollTouch,80);

</script>
</body>
</html>
)rawliteral";

// SERVIDOR
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleTouch() {
  int upVal = touchRead(TOUCH_UP);
  int downVal = touchRead(TOUCH_DOWN);

  bool up = (upVal < THR_UP);
  bool down = (downVal < THR_DOWN);

  String json = "{";
  json += "\"up\":";
  json += up ? "true" : "false";
  json += ",\"down\":";
  json += down ? "true" : "false";
  json += ",\"upVal\":";
  json += String(upVal);
  json += ",\"downVal\":";
  json += String(downVal);
  json += "}";

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/touch", handleTouch);
  server.begin();
}

void loop() {
  server.handleClient();
}