#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <AnimatedGIF.h>

// ============================================================
// 1. WI-FI AYARLARI (Ev Wi-Fi aginiz - 2.4 GHz olmalidir)
// ============================================================
// Ag adini bos birakirsaniz veya baglanamazsa ESP32 otomatik
// olarak kendi "Hologram-Kutu" Wi-Fi agini (192.168.4.1) acar
// ve telefon/bilgisayara otomatik giris (Captive Portal) bildirimi gonderir.
const char *WIFI_SSID = "WIFI_ADINIZ";
const char *WIFI_PASS = "WIFI_SIFRENIZ";

const char *AP_SSID = "Hologram-Kutu";
const char *AP_PASS = "12345678";

// ============================================================
// 2. EKRAN PIN BAGLANTILARI (ESP32 DevKit V1 -> 1.3" ST7789)
// ============================================================
#define TFT_SCLK 18  // SCL / SCK
#define TFT_MOSI 23  // SDA / MOSI
#define TFT_RST  4   // RES / RST
#define TFT_DC   2   // DC / RS
#define TFT_CS   5   // CS / SS (7 pinli CS'siz ekranda da sorunsuz calisir; isterseniz -1 yazabilirsiniz)

#define SCREEN_W 240
#define SCREEN_H 240

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
AnimatedGIF gif;
WebServer server(80);
DNSServer dnsServer;
Preferences prefs;

// ============================================================
// 3. DURUM VE AYAR DEGISKENLERI
// ============================================================
String currentMedia = "";
bool mirrorX = true;       // Hologram prizma yansimasi icin yatay ayna (varsayilan acik)
uint8_t rotation = 0;      // 0, 1, 2, 3
bool invertColors = true;  // Bazi 1.3" ST7789 panellerde dogru renk icin true gerekir
String uiLang = "tr";      // Arayuz dili: "tr" veya "en"

bool gifOpen = false;
bool isUploading = false;
bool needReloadMedia = false;

int gifCanvasW = SCREEN_W;
int gifCanvasH = SCREEN_H;
int gifCropX = 0;
int gifCropY = 0;
int gifCropW = SCREEN_W;
int gifCropH = SCREEN_H;

File uploadFile;
String uploadPath = "";
bool uploadSuccess = false;
String uploadError = "";
String activeIpText = "";
bool isApMode = false;

// ============================================================
// 4. MOBIL UYUMLU WEB ARAYUZU + KIRPMA EDITORU (PROGMEM)
// ============================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Hologram Kutu</title>
<style>
  :root{--bg:#090d16;--card:#131b2b;--border:#23314d;--acc:#38bdf8;--txt:#f1f5f9;--mut:#94a3b8;--red:#ef4444;--grn:#22c55e;}
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;}
  body{margin:0;padding:12px 12px 28px;background:var(--bg);color:var(--txt);display:flex;justify-content:center;}
  .wrap{width:100%;max-width:480px;display:flex;flex-direction:column;gap:12px;}
  .card{background:var(--card);border:1px solid var(--border);border-radius:16px;padding:14px;}
  h1{margin:0 0 4px;font-size:19px;display:flex;align-items:center;justify-content:space-between;gap:8px;}
  .sub{font-size:12px;color:var(--mut);line-height:1.4;}
  .bar-bg{width:100%;height:8px;background:#070a11;border-radius:99px;overflow:hidden;margin-top:8px;}
  .bar-fill{height:100%;width:0%;background:var(--acc);transition:width .15s;}

  .pick-box{position:relative;border:2px dashed var(--border);border-radius:14px;padding:14px;background:#0c1320;text-align:center;}
  .pick-box.drag{border-color:var(--acc);background:#102238;}
  .pick-btn{position:relative;overflow:hidden;display:flex;align-items:center;justify-content:center;min-height:56px;width:100%;border-radius:12px;background:var(--acc);color:#041320;font-size:16px;font-weight:700;cursor:pointer;}
  .pick-btn input[type=file]{position:absolute;inset:0;width:100%;height:100%;opacity:0;cursor:pointer;font-size:100px;}

  #cropCard{display:none;}
  .crop-head{display:flex;align-items:center;justify-content:space-between;margin-bottom:10px;}
  .crop-stage{position:relative;width:240px;height:240px;margin:0 auto;background:#000;overflow:hidden;touch-action:none;border:2px solid var(--acc);border-radius:10px;user-select:none;}
  #cropCanvas,#gifPreview{position:absolute;top:0;left:0;}
  #gifPreview{left:50%;top:50%;max-width:none;max-height:none;transform-origin:center center;pointer-events:none;display:none;}
  .grid-ov{position:absolute;inset:0;pointer-events:none;background-image:linear-gradient(to right,rgba(255,255,255,.16) 1px,transparent 1px),linear-gradient(to bottom,rgba(255,255,255,.16) 1px,transparent 1px);background-size:80px 80px;}

  .zoom-row{display:flex;align-items:center;gap:10px;margin-top:12px;}
  .zoom-row input[type=range]{flex:1;height:28px;accent-color:var(--acc);}
  .tool-row{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:10px;}
  .act-row{display:grid;grid-template-columns:1fr 2fr;gap:8px;margin-top:12px;}

  button{border:none;border-radius:10px;min-height:42px;padding:8px 12px;font-size:14px;font-weight:600;cursor:pointer;background:#1e293b;color:var(--txt);}
  button.pri{background:var(--acc);color:#04121f;}
  button.grn{background:var(--grn);color:#031a0c;font-weight:700;}
  button.del{background:#3f1822;color:#fecaca;}
  button.act{background:var(--acc);color:#04121f;}

  .row{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:10px 0;border-bottom:1px solid #1d273b;}
  .row:last-child{border-bottom:none;}
  .fname-wrap{min-width:0;flex:1;}
  .fname{font-size:14px;font-weight:600;word-break:break-all;}
  .tags{display:flex;align-items:center;gap:6px;margin-top:3px;flex-wrap:wrap;}
  .tag{font-size:11px;padding:2px 7px;border-radius:99px;background:#1c2940;color:var(--mut);}
  .tag.on{background:#12384f;color:var(--acc);font-weight:600;}
  .btns{display:flex;gap:6px;flex-shrink:0;}
  .btns button{min-height:38px;padding:6px 12px;font-size:13px;}

  .grid4{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-top:8px;}
  .toggle{display:flex;align-items:center;justify-content:space-between;padding:8px 0;font-size:14px;}
  .switch{width:50px;height:28px;appearance:none;background:#263248;border-radius:99px;position:relative;cursor:pointer;outline:none;transition:.2s;flex-shrink:0;}
  .switch:checked{background:var(--acc);}
  .switch::after{content:'';position:absolute;top:3px;left:3px;width:22px;height:22px;background:#fff;border-radius:50%;transition:.2s;}
  .switch:checked::after{left:25px;}
  .msg{font-size:13px;margin-top:8px;min-height:18px;color:var(--acc);text-align:center;}
  .hdr-r{display:flex;align-items:center;gap:8px;}
  .lang-sw{display:inline-flex;background:#090d16;border:1px solid var(--border);border-radius:8px;padding:2px;gap:2px;}
  .lang-sw button{min-height:28px;padding:3px 9px;font-size:12px;border-radius:6px;background:transparent;color:var(--mut);}
  .lang-sw button.on{background:var(--acc);color:#04121f;}
</style>
</head>
<body>
<div class="wrap">
  <div class="card">
    <h1>
      <span data-i18n="title">Hologram Kutu</span>
      <span class="hdr-r">
        <span class="sub" id="ipTxt">...</span>
        <span class="lang-sw">
          <button type="button" id="langTr">TR</button>
          <button type="button" id="langEn">EN</button>
        </span>
      </span>
    </h1>
    <div class="sub" id="memTxt">Depolama yükleniyor...</div>
    <div class="bar-bg"><div class="bar-fill" id="memBar"></div></div>
  </div>

  <div class="card">
    <div class="pick-box" id="dropZone">
      <div class="pick-btn">
        <span data-i18n="pickBtn">Fotoğraf veya GIF Seç</span>
        <input type="file" id="fileInput" accept="image/*">
      </div>
      <div class="sub" style="margin-top:8px;" data-i18n="pickDesc">
        Fotoğraf (JPG/PNG) veya hareketli .GIF seçip 240x240 kırpabilirsiniz.
      </div>
      <div class="sub" style="margin-top:4px;color:#cbd5e1;" id="portalHint">
        Otomatik açılan pencerede galeri açılmazsa sağ üst menüden "Tarayıcıda aç" deyin veya Chrome/Safari'de <b>192.168.4.1</b> açın.
      </div>
    </div>
    <div class="bar-bg" id="upBarWrap" style="display:none;"><div class="bar-fill" id="upBar"></div></div>
    <div class="msg" id="upMsg"></div>
  </div>

  <div class="card" id="cropCard">
    <div class="crop-head">
      <strong style="font-size:15px;" data-i18n="cropTitle">240x240 Kırpma Editörü</strong>
      <span class="sub" id="cropInfo">Parmakla kaydır / yakınlaştır</span>
    </div>
    <div class="crop-stage" id="cropStage">
      <canvas id="cropCanvas" width="240" height="240"></canvas>
      <img id="gifPreview" alt="GIF">
      <div class="grid-ov"></div>
    </div>
    <div class="zoom-row">
      <span class="sub" data-i18n="zoom">Yakınlaştır</span>
      <input type="range" id="zoomRange" min="0.2" max="4" step="0.02" value="1">
    </div>
    <div class="tool-row">
      <button type="button" id="fitBtn" data-i18n="fit">Sığdır</button>
      <button type="button" id="fillBtn" data-i18n="fill">Doldur</button>
      <button type="button" id="rotImgBtn" data-i18n="rot90">90&deg; Döndür</button>
    </div>
    <div class="act-row">
      <button type="button" class="del" id="cancelCropBtn" data-i18n="cancel">İptal</button>
      <button type="button" class="grn" id="sendCropBtn" data-i18n="send">Kırp ve Ekrana Gönder</button>
    </div>
  </div>

  <div class="card">
    <div style="font-weight:700;margin-bottom:4px;" data-i18n="mediaTitle">Yüklü Medyalar</div>
    <div id="fileList" class="sub">Yükleniyor...</div>
  </div>

  <div class="card">
    <div style="font-weight:700;margin-bottom:6px;" data-i18n="settingsTitle">Hologram Ayarları</div>
    <div class="toggle">
      <span data-i18n="mirrorLbl">Ayna Modu (Hologram Prizma)</span>
      <input type="checkbox" class="switch" id="mirrorSw">
    </div>
    <div class="toggle">
      <span data-i18n="invertLbl">Renk Tersleme (Invert)</span>
      <input type="checkbox" class="switch" id="invertSw">
    </div>
    <div style="margin-top:6px;">
      <span class="sub" data-i18n="rotLbl">Ekran Yönü</span>
      <div class="grid4" id="rotBtns">
        <button type="button" data-r="0">0&deg;</button>
        <button type="button" data-r="1">90&deg;</button>
        <button type="button" data-r="2">180&deg;</button>
        <button type="button" data-r="3">270&deg;</button>
      </div>
    </div>
  </div>
</div>

<script>
const $ = id => document.getElementById(id);
const S = 240;
let state = {mirror:true, rotation:0, invert:true};
let lang = (localStorage.getItem('lang') === 'en') ? 'en' : 'tr';
let lastStatus = null;

const I18N = {
  tr: {
    title:'Hologram Kutu',
    memLoading:'Depolama yükleniyor...',
    mem:'Bellek: {u} KB / {t} KB (%{p})',
    pickBtn:'Fotoğraf veya GIF Seç',
    pickDesc:'Fotoğraf (JPG/PNG) veya hareketli .GIF seçip 240x240 kırpabilirsiniz.',
    portalHint:'Otomatik açılan pencerede galeri açılmazsa sağ üst menüden "Tarayıcıda aç" deyin veya Chrome/Safari\'de <b>192.168.4.1</b> açın.',
    cropTitle:'240x240 Kırpma Editörü',
    cropGif:'GIF kırpma (animasyon korunur)',
    cropPhoto:'Fotoğraf kırpma (240x240)',
    zoom:'Yakınlaştır',
    fit:'Sığdır',
    fill:'Doldur',
    rot90:'90\u00B0 Döndür',
    cancel:'İptal',
    send:'Kırp ve Ekrana Gönder',
    mediaTitle:'Yüklü Medyalar',
    loading:'Yükleniyor...',
    empty:'Henüz fotoğraf veya GIF yüklenmedi.',
    photoBadge:'FOTO',
    activeBadge:'Ekranda',
    showBtn:'Göster',
    delBtn:'Sil',
    delConfirm:'Bu dosya silinsin mi?',
    settingsTitle:'Hologram Ayarları',
    mirrorLbl:'Ayna Modu (Hologram Prizma)',
    invertLbl:'Renk Tersleme (Invert)',
    rotLbl:'Ekran Yönü',
    sending:'Gönderiliyor...',
    uploading:'Yükleniyor: %{p}',
    uploaded:'Yüklendi ve ekranda gösteriliyor!',
    errPrefix:'Hata: ',
    connErr:'Bağlantı hatası!',
    gifOpenErr:'GIF açılamadı.',
    imgOpenErr:'Görsel açılamadı.'
  },
  en: {
    title:'Hologram Box',
    memLoading:'Loading storage...',
    mem:'Storage: {u} KB / {t} KB ({p}%)',
    pickBtn:'Choose Photo or GIF',
    pickDesc:'Pick a photo (JPG/PNG) or animated .GIF and crop it to 240x240.',
    portalHint:'If the gallery does not open in the popup window, tap the top-right menu -> "Open in browser" or go to <b>192.168.4.1</b> in Chrome/Safari.',
    cropTitle:'240x240 Crop Editor',
    cropGif:'GIF crop (animation preserved)',
    cropPhoto:'Photo crop (240x240)',
    zoom:'Zoom',
    fit:'Fit',
    fill:'Fill',
    rot90:'Rotate 90\u00B0',
    cancel:'Cancel',
    send:'Crop & Send to Display',
    mediaTitle:'Uploaded Media',
    loading:'Loading...',
    empty:'No photos or GIFs uploaded yet.',
    photoBadge:'PHOTO',
    activeBadge:'Active',
    showBtn:'Show',
    delBtn:'Delete',
    delConfirm:'Delete this file?',
    settingsTitle:'Hologram Settings',
    mirrorLbl:'Mirror Mode (Hologram Prism)',
    invertLbl:'Invert Colors',
    rotLbl:'Screen Rotation',
    sending:'Sending...',
    uploading:'Uploading: {p}%',
    uploaded:'Uploaded and showing on display!',
    errPrefix:'Error: ',
    connErr:'Connection error!',
    gifOpenErr:'Could not open GIF.',
    imgOpenErr:'Could not open image.'
  }
};

function t(k){ return (I18N[lang] && I18N[lang][k]) || I18N.tr[k] || k; }

// Kirpma editoru durumu
let crop = {
  active:false, isGif:false, file:null, img:null, objUrl:'',
  w:0, h:0, panX:0, panY:0, scale:1, minScale:0.1, maxScale:5, rot:0
};

function esc(s){return s.replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}

function renderStatus(){
  if(!lastStatus) return;
  const d = lastStatus;
  $('ipTxt').textContent = d.ip;
  const usedKB = (d.used/1024).toFixed(0), totKB = (d.total/1024).toFixed(0);
  const pct = d.total ? Math.min(100, Math.round(d.used*100/d.total)) : 0;
  $('memTxt').textContent = t('mem').replace('{u}', usedKB).replace('{t}', totKB).replace('{p}', pct);
  $('memBar').style.width = pct + '%';
  $('mirrorSw').checked = d.mirror;
  $('invertSw').checked = d.invert;
  document.querySelectorAll('#rotBtns button').forEach(b=>{
    b.classList.toggle('act', Number(b.dataset.r) === d.rotation);
  });
  const list = $('fileList');
  if(!d.files.length){
    list.innerHTML = `<div class="sub">${esc(t('empty'))}</div>`;
    return;
  }
  list.innerHTML = d.files.map(f=>{
    const active = f.name === d.current;
    const kb = (f.size/1024).toFixed(1);
    const badge = f.type === 'photo' ? t('photoBadge') : 'GIF';
    return `<div class="row">
      <div class="fname-wrap">
        <div class="fname">${esc(f.name.replace(/^\//,''))}</div>
        <div class="tags">
          <span class="tag">${badge}</span>
          <span class="tag">${kb} KB</span>
          ${active ? `<span class="tag on">${esc(t('activeBadge'))}</span>` : ''}
        </div>
      </div>
      <div class="btns">
        <button type="button" class="pri" onclick="playFile('${encodeURIComponent(f.name)}')">${esc(t('showBtn'))}</button>
        <button type="button" class="del" onclick="delFile('${encodeURIComponent(f.name)}')">${esc(t('delBtn'))}</button>
      </div>
    </div>`;
  }).join('');
}

function applyLang(){
  document.documentElement.lang = lang;
  document.title = t('title');
  $('langTr').classList.toggle('on', lang === 'tr');
  $('langEn').classList.toggle('on', lang === 'en');
  document.querySelectorAll('[data-i18n]').forEach(el => {
    el.textContent = t(el.dataset.i18n);
  });
  $('portalHint').innerHTML = t('portalHint');
  if(crop.active){
    $('cropInfo').textContent = crop.isGif ? t('cropGif') : t('cropPhoto');
  }
  if(lastStatus){
    renderStatus();
  }else{
    $('memTxt').textContent = t('memLoading');
    $('fileList').textContent = t('loading');
  }
}

async function setLang(next){
  if(next !== 'tr' && next !== 'en') return;
  lang = next;
  localStorage.setItem('lang', lang);
  applyLang();
  try{ await fetch('/api/settings?lang=' + lang, {method:'POST'}); }catch(e){}
}

$('langTr').onclick = () => setLang('tr');
$('langEn').onclick = () => setLang('en');

async function refresh(){
  try{
    const r = await fetch('/api/status');
    const d = await r.json();
    lastStatus = d;
    state = {mirror:d.mirror, rotation:d.rotation, invert:d.invert};
    if(d.lang && (d.lang === 'tr' || d.lang === 'en') && d.lang !== lang){
      lang = d.lang;
      localStorage.setItem('lang', lang);
      applyLang();
      return;
    }
    renderStatus();
  }catch(e){console.error(e);}
}

async function playFile(encName){
  await fetch('/api/play?file=' + encName, {method:'POST'});
  refresh();
}
async function delFile(encName){
  if(!confirm(t('delConfirm'))) return;
  await fetch('/api/delete?file=' + encName, {method:'POST'});
  refresh();
}
async function saveSettings(){
  const q = `mirror=${state.mirror?1:0}&rotation=${state.rotation}&invert=${state.invert?1:0}&lang=${lang}`;
  await fetch('/api/settings?' + q, {method:'POST'});
  refresh();
}

$('mirrorSw').onchange = e => { state.mirror = e.target.checked; saveSettings(); };
$('invertSw').onchange = e => { state.invert = e.target.checked; saveSettings(); };
document.querySelectorAll('#rotBtns button').forEach(b=>{
  b.onclick = () => { state.rotation = Number(b.dataset.r); saveSettings(); };
});

function setFit(mode){
  if(!crop.active) return;
  const effW = (crop.rot % 2 === 1) ? crop.h : crop.w;
  const effH = (crop.rot % 2 === 1) ? crop.w : crop.h;
  const fitS = Math.min(S / effW, S / effH);
  const fillS = Math.max(S / effW, S / effH);
  crop.minScale = Math.max(0.05, fitS * 0.4);
  crop.maxScale = Math.max(4, fillS * 4);
  crop.scale = (mode === 'fill') ? fillS : fitS;
  crop.panX = 0;
  crop.panY = 0;
  $('zoomRange').min = crop.minScale.toFixed(3);
  $('zoomRange').max = crop.maxScale.toFixed(2);
  $('zoomRange').value = crop.scale;
  renderCrop();
}

function renderCrop(){
  if(!crop.active) return;
  if(crop.isGif){
    const gp = $('gifPreview');
    gp.style.transform = `translate(-50%,-50%) translate(${crop.panX}px,${crop.panY}px) scale(${crop.scale})`;
  }else{
    const cv = $('cropCanvas');
    const ctx = cv.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, S, S);
    ctx.save();
    ctx.translate(S/2 + crop.panX, S/2 + crop.panY);
    ctx.rotate(crop.rot * Math.PI / 2);
    ctx.scale(crop.scale, crop.scale);
    ctx.drawImage(crop.img, -crop.w/2, -crop.h/2);
    ctx.restore();
  }
}

function closeCrop(){
  crop.active = false;
  if(crop.objUrl){ URL.revokeObjectURL(crop.objUrl); crop.objUrl = ''; }
  $('cropCard').style.display = 'none';
}

function openCropper(file){
  if(!file) return;
  const nameLow = (file.name || '').toLowerCase();
  const isGif = file.type === 'image/gif' || nameLow.endsWith('.gif');
  if(crop.objUrl) URL.revokeObjectURL(crop.objUrl);

  const url = URL.createObjectURL(file);
  crop.active = true;
  crop.isGif = isGif;
  crop.file = file;
  crop.objUrl = url;
  crop.rot = 0;

  $('upMsg').textContent = '';
  $('rotImgBtn').style.display = isGif ? 'none' : 'block';
  $('cropInfo').textContent = isGif ? t('cropGif') : t('cropPhoto');

  const finishOpen = (w, h, imgEl) => {
    crop.w = w;
    crop.h = h;
    crop.img = imgEl;
    if(isGif){
      $('cropCanvas').style.display = 'none';
      $('gifPreview').style.display = 'block';
    }else{
      $('gifPreview').style.display = 'none';
      $('cropCanvas').style.display = 'block';
    }
    $('cropCard').style.display = 'block';
    setFit('fill');
    $('cropCard').scrollIntoView({behavior:'smooth', block:'nearest'});
  };

  if(isGif){
    const gp = $('gifPreview');
    gp.onload = () => finishOpen(gp.naturalWidth || S, gp.naturalHeight || S, gp);
    gp.onerror = () => { $('upMsg').textContent = t('gifOpenErr'); closeCrop(); };
    gp.src = url;
  }else{
    const im = new Image();
    im.onload = () => finishOpen(im.naturalWidth || S, im.naturalHeight || S, im);
    im.onerror = () => { $('upMsg').textContent = t('imgOpenErr'); closeCrop(); };
    im.src = url;
  }
}

// Dokunmatik (surukle + 2 parmak zoom) ve Fare destegi
const stage = $('cropStage');
let dragPts = new Map();
let lastPanDist = 0, lastCenter = null;

function ptCenter(){
  const pts = Array.from(dragPts.values());
  if(pts.length === 1) return {x:pts[0].x, y:pts[0].y, d:0};
  const dx = pts[1].x - pts[0].x, dy = pts[1].y - pts[0].y;
  return {x:(pts[0].x+pts[1].x)/2, y:(pts[0].y+pts[1].y)/2, d:Math.hypot(dx, dy)};
}

stage.addEventListener('pointerdown', e => {
  e.preventDefault();
  stage.setPointerCapture(e.pointerId);
  dragPts.set(e.pointerId, {x:e.clientX, y:e.clientY});
  const c = ptCenter();
  lastCenter = {x:c.x, y:c.y};
  lastPanDist = c.d;
});
stage.addEventListener('pointermove', e => {
  if(!dragPts.has(e.pointerId) || !crop.active) return;
  dragPts.set(e.pointerId, {x:e.clientX, y:e.clientY});
  const c = ptCenter();
  if(lastCenter){
    crop.panX += (c.x - lastCenter.x);
    crop.panY += (c.y - lastCenter.y);
  }
  if(dragPts.size >= 2 && lastPanDist > 0 && c.d > 0){
    const nextScale = Math.min(crop.maxScale, Math.max(crop.minScale, crop.scale * (c.d / lastPanDist)));
    crop.scale = nextScale;
    $('zoomRange').value = nextScale;
  }
  lastCenter = {x:c.x, y:c.y};
  lastPanDist = c.d;
  renderCrop();
});
const endPtr = e => {
  dragPts.delete(e.pointerId);
  if(dragPts.size > 0){
    const c = ptCenter();
    lastCenter = {x:c.x, y:c.y};
    lastPanDist = c.d;
  }else{
    lastCenter = null;
    lastPanDist = 0;
  }
};
stage.addEventListener('pointerup', endPtr);
stage.addEventListener('pointercancel', endPtr);

$('zoomRange').oninput = e => {
  crop.scale = Number(e.target.value);
  renderCrop();
};
$('fitBtn').onclick = () => setFit('fit');
$('fillBtn').onclick = () => setFit('fill');
$('rotImgBtn').onclick = () => { crop.rot = (crop.rot + 1) % 4; setFit('fill'); };
$('cancelCropBtn').onclick = closeCrop;

function sendBlob(blob, uploadName, queryStr){
  $('upBarWrap').style.display = 'block';
  $('upBar').style.width = '0%';
  $('upMsg').textContent = t('sending');
  const fd = new FormData();
  fd.append('file', blob, uploadName);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/upload' + (queryStr || ''));
  xhr.upload.onprogress = e => {
    if(e.lengthComputable){
      const p = Math.round(e.loaded * 100 / e.total);
      $('upBar').style.width = p + '%';
      $('upMsg').textContent = t('uploading').replace('{p}', p);
    }
  };
  xhr.onload = () => {
    if(xhr.status === 200){
      $('upMsg').textContent = t('uploaded');
      closeCrop();
      refresh();
    }else{
      $('upMsg').textContent = t('errPrefix') + xhr.responseText;
    }
  };
  xhr.onerror = () => { $('upMsg').textContent = t('connErr'); };
  xhr.send(fd);
}

$('sendCropBtn').onclick = () => {
  if(!crop.active) return;
  let base = (crop.file.name || 'medya').replace(/\.[^.]+$/, '');
  if(!base) base = 'medya';

  if(crop.isGif){
    const imgLeft = S/2 + crop.panX - (crop.w * crop.scale) / 2;
    const imgTop  = S/2 + crop.panY - (crop.h * crop.scale) / 2;
    const cx = Math.round((0 - imgLeft) / crop.scale);
    const cy = Math.round((0 - imgTop)  / crop.scale);
    const cw = Math.max(1, Math.round(S / crop.scale));
    const ch = Math.max(1, Math.round(S / crop.scale));
    sendBlob(crop.file, base + '.gif', `?cx=${cx}&cy=${cy}&cw=${cw}&ch=${ch}`);
  }else{
    renderCrop();
    const ctx = $('cropCanvas').getContext('2d');
    const rgba = ctx.getImageData(0, 0, S, S).data;
    const rgb565 = new Uint8Array(S * S * 2);
    for(let i = 0, j = 0; i < rgba.length; i += 4, j += 2){
      const c = ((rgba[i] & 0xF8) << 8) | ((rgba[i+1] & 0xFC) << 3) | (rgba[i+2] >> 3);
      rgb565[j] = c & 0xFF;
      rgb565[j + 1] = (c >> 8) & 0xFF;
    }
    const blob = new Blob([rgb565], {type:'application/octet-stream'});
    sendBlob(blob, base + '.rgb', '');
  }
};

const fi = $('fileInput');
fi.addEventListener('change', e => {
  const f = e.target.files && e.target.files[0];
  if(f) openCropper(f);
  e.target.value = '';
});

const dz = $('dropZone');
dz.addEventListener('dragover', e => { e.preventDefault(); dz.classList.add('drag'); });
dz.addEventListener('dragleave', () => dz.classList.remove('drag'));
dz.addEventListener('drop', e => {
  e.preventDefault();
  dz.classList.remove('drag');
  if(e.dataTransfer.files && e.dataTransfer.files[0]) openCropper(e.dataTransfer.files[0]);
});

applyLang();
refresh();
</script>
</body>
</html>
)rawliteral";

// ============================================================
// 5. YARDIMCI FONKSIYONLAR
// ============================================================
String normalizePath(String p) {
  if (!p.startsWith("/")) p = "/" + p;
  return p;
}

bool isGifFile(const String &path) {
  String low = path;
  low.toLowerCase();
  return low.endsWith(".gif");
}

bool isPhotoFile(const String &path) {
  String low = path;
  low.toLowerCase();
  return low.endsWith(".rgb");
}

bool isMediaFile(const String &path) {
  return isGifFile(path) || isPhotoFile(path);
}

String sanitizeMediaFilename(String rawName) {
  int slash = rawName.lastIndexOf('/');
  if (slash >= 0) rawName = rawName.substring(slash + 1);
  int bslash = rawName.lastIndexOf('\\');
  if (bslash >= 0) rawName = rawName.substring(bslash + 1);

  String rawLow = rawName;
  rawLow.toLowerCase();
  String ext = rawLow.endsWith(".rgb") ? ".rgb" : ".gif";

  int dot = rawName.lastIndexOf('.');
  String stem = (dot > 0) ? rawName.substring(0, dot) : rawName;

  String clean = "";
  for (size_t i = 0; i < stem.length(); i++) {
    char c = stem[i];
    if (isalnum((unsigned char)c) || c == '_' || c == '-') {
      clean += c;
    } else if (c == ' ' || c == '.') {
      clean += '_';
    }
  }
  if (clean.length() == 0) clean = "medya";
  // Sidecar .crp dosyasiyla birlikte LittleFS 31 karakter sinirini asmasin
  if (clean.length() > 20) clean = clean.substring(0, 20);
  return "/" + clean + ext;
}

void serviceNetwork() {
  if (isApMode) dnsServer.processNextRequest();
  server.handleClient();
}

void closeActiveGif() {
  if (gifOpen) {
    gif.close();
    gifOpen = false;
  }
}

void showInfoScreen(const String &title, const String &l1, const String &l2, const String &l3) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(true);

  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(2);
  tft.setCursor(12, 24);
  tft.println(title);

  tft.drawFastHLine(12, 50, SCREEN_W - 24, ST77XX_BLUE);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(12, 70);
  tft.println(l1);

  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(12, 120);
  tft.println(l2);

  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(1);
  tft.setCursor(12, 185);
  tft.println(l3);
}

String findFirstMedia() {
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) return "";
  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String name = normalizePath(String(f.name()));
      if (isMediaFile(name)) {
        f.close();
        root.close();
        return name;
      }
    }
    f = root.openNextFile();
  }
  root.close();
  return "";
}

// ============================================================
// 6. FOTOGRAF (.rgb) VE ANIMATEDGIF (KIRPMALI) CIZIM MOTORU
// ============================================================
bool displayRgbPhoto(const String &path) {
  closeActiveGif();
  File f = LittleFS.open(path, "r");
  if (!f || f.size() < (size_t)(SCREEN_W * SCREEN_H * 2)) {
    if (f) f.close();
    return false;
  }

  uint16_t rowBuf[SCREEN_W];
  tft.startWrite();
  for (int y = 0; y < SCREEN_H; y++) {
    size_t n = f.read((uint8_t *)rowBuf, SCREEN_W * 2);
    if (n != SCREEN_W * 2) break;
    if (mirrorX) {
      for (int x = 0; x < SCREEN_W / 2; x++) {
        uint16_t tmp = rowBuf[x];
        rowBuf[x] = rowBuf[SCREEN_W - 1 - x];
        rowBuf[SCREEN_W - 1 - x] = tmp;
      }
    }
    tft.setAddrWindow(0, y, SCREEN_W, 1);
    tft.writePixels(rowBuf, SCREEN_W, true, false);
    if ((y & 31) == 31) {
      tft.endWrite();
      serviceNetwork();
      yield();
      tft.startWrite();
    }
  }
  tft.endWrite();
  f.close();
  return true;
}

void *GIFOpenFile(const char *fname, int32_t *pSize) {
  File *f = new File(LittleFS.open(fname, "r"));
  if (!f || !(*f)) {
    if (f) delete f;
    return NULL;
  }
  *pSize = (int32_t)f->size();
  return (void *)f;
}

void GIFCloseFile(void *pHandle) {
  File *f = static_cast<File *>(pHandle);
  if (f) {
    f->close();
    delete f;
  }
}

int32_t GIFReadFile(GIFFILE *pFile, uint8_t *pBuf, int32_t iLen) {
  File *f = static_cast<File *>(pFile->fHandle);
  if (!f) return 0;
  int32_t remain = pFile->iSize - pFile->iPos;
  if (remain <= 0) return 0;
  int32_t toRead = (iLen < remain) ? iLen : remain;
  int32_t bytesRead = (int32_t)f->read(pBuf, toRead);
  pFile->iPos = (int32_t)f->position();
  return bytesRead;
}

int32_t GIFSeekFile(GIFFILE *pFile, int32_t iPosition) {
  File *f = static_cast<File *>(pFile->fHandle);
  if (!f) return 0;
  f->seek(iPosition);
  pFile->iPos = (int32_t)f->position();
  return pFile->iPos;
}

inline int ceilDiv(int num, int den) {
  return (num >= 0) ? ((num + den - 1) / den) : (num / den);
}

void GIFDraw(GIFDRAW *pDraw) {
  if (pDraw->iWidth <= 0 || gifCropW <= 0 || gifCropH <= 0) return;

  int gy = pDraw->iY + pDraw->y;
  int dyStart = ceilDiv((gy - gifCropY) * SCREEN_H, gifCropH);
  int dyEnd   = ceilDiv((gy + 1 - gifCropY) * SCREEN_H, gifCropH);
  if (dyStart < 0) dyStart = 0;
  if (dyEnd > SCREEN_H) dyEnd = SCREEN_H;
  if (dyStart >= dyEnd) return;

  uint8_t *s = pDraw->pPixels;
  uint16_t *palette = pDraw->pPalette;
  uint16_t bgColor = palette[pDraw->ucBackground];
  uint8_t transp = pDraw->ucTransparent;
  bool useTransp = (pDraw->ucHasTransparency != 0);
  bool fillBg = (pDraw->ucDisposalMethod == 2);

  uint16_t rowPixels[SCREEN_W];
  uint8_t rowMask[SCREEN_W];
  int minGx = pDraw->iX;
  int maxGx = pDraw->iX + pDraw->iWidth;

  for (int dx = 0; dx < SCREEN_W; dx++) {
    int effDx = mirrorX ? (SCREEN_W - 1 - dx) : dx;
    int gx = gifCropX + (effDx * gifCropW) / SCREEN_W;
    if (gx < minGx || gx >= maxGx) {
      rowMask[dx] = 0;
      continue;
    }
    uint8_t idx = s[gx - minGx];
    if (useTransp && idx == transp) {
      if (fillBg) {
        rowPixels[dx] = bgColor;
        rowMask[dx] = 1;
      } else {
        rowMask[dx] = 0;
      }
    } else {
      rowPixels[dx] = palette[idx];
      rowMask[dx] = 1;
    }
  }

  tft.startWrite();
  for (int dy = dyStart; dy < dyEnd; dy++) {
    int x = 0;
    while (x < SCREEN_W) {
      while (x < SCREEN_W && rowMask[x] == 0) x++;
      int rStart = x;
      while (x < SCREEN_W && rowMask[x] == 1) x++;
      int rLen = x - rStart;
      if (rLen > 0) {
        tft.setAddrWindow(rStart, dy, rLen, 1);
        tft.writePixels(rowPixels + rStart, rLen, true, false);
      }
    }
  }
  tft.endWrite();
}

void loadGifCropRect(const String &gifPath) {
  bool loaded = false;
  String crpPath = gifPath + ".crp";
  if (LittleFS.exists(crpPath)) {
    File f = LittleFS.open(crpPath, "r");
    if (f) {
      String line = f.readStringUntil('\n');
      f.close();
      int cx = 0, cy = 0, cw = 0, ch = 0;
      if (sscanf(line.c_str(), "%d %d %d %d", &cx, &cy, &cw, &ch) == 4 && cw > 0 && ch > 0) {
        gifCropX = cx;
        gifCropY = cy;
        gifCropW = cw;
        gifCropH = ch;
        loaded = true;
      }
    }
  }
  if (!loaded) {
    if (gifCanvasW <= SCREEN_W && gifCanvasH <= SCREEN_H) {
      gifCropW = SCREEN_W;
      gifCropH = SCREEN_H;
      gifCropX = -(SCREEN_W - gifCanvasW) / 2;
      gifCropY = -(SCREEN_H - gifCanvasH) / 2;
    } else {
      int maxDim = (gifCanvasW > gifCanvasH) ? gifCanvasW : gifCanvasH;
      gifCropW = maxDim;
      gifCropH = maxDim;
      gifCropX = (gifCanvasW - maxDim) / 2;
      gifCropY = (gifCanvasH - maxDim) / 2;
    }
  }
}

bool openActiveMedia(bool clearScreen) {
  closeActiveGif();
  if (currentMedia.length() == 0 || !LittleFS.exists(currentMedia)) {
    currentMedia = findFirstMedia();
  }
  if (currentMedia.length() == 0) {
    return false;
  }

  if (isPhotoFile(currentMedia)) {
    return displayRgbPhoto(currentMedia);
  }

  if (gif.open(currentMedia.c_str(), GIFOpenFile, GIFCloseFile, GIFReadFile, GIFSeekFile, GIFDraw)) {
    gifOpen = true;
    gifCanvasW = gif.getCanvasWidth();
    gifCanvasH = gif.getCanvasHeight();
    loadGifCropRect(currentMedia);
    if (clearScreen) {
      tft.fillScreen(ST77XX_BLACK);
    }
    return true;
  }
  return false;
}

// ============================================================
// 7. WEB SUNUCU & CAPTIVE PORTAL HANDLER'LARI
// ============================================================
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCaptiveRedirect() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.sendHeader("Location", "http://" + activeIpText + "/", true);
  server.send(302, "text/plain", "");
}

void handleNotFound() {
  if (isApMode && !server.uri().startsWith("/api/")) {
    handleCaptiveRedirect();
    return;
  }
  server.send(404, "text/plain", "Bulunamadi");
}

void handleStatus() {
  String json = "{";
  json += "\"current\":\"" + currentMedia + "\",";
  json += "\"mirror\":" + String(mirrorX ? "true" : "false") + ",";
  json += "\"rotation\":" + String(rotation) + ",";
  json += "\"invert\":" + String(invertColors ? "true" : "false") + ",";
  json += "\"lang\":\"" + uiLang + "\",";
  json += "\"used\":" + String((uint32_t)LittleFS.usedBytes()) + ",";
  json += "\"total\":" + String((uint32_t)LittleFS.totalBytes()) + ",";
  json += "\"ip\":\"" + activeIpText + "\",";
  json += "\"files\":[";

  File root = LittleFS.open("/");
  bool first = true;
  if (root && root.isDirectory()) {
    File f = root.openNextFile();
    while (f) {
      if (!f.isDirectory()) {
        String name = normalizePath(String(f.name()));
        if (isMediaFile(name)) {
          if (!first) json += ",";
          String ftype = isPhotoFile(name) ? "photo" : "gif";
          json += "{\"name\":\"" + name + "\",\"size\":" + String((uint32_t)f.size()) + ",\"type\":\"" + ftype + "\"}";
          first = false;
        }
      }
      f = root.openNextFile();
    }
    root.close();
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handleUploadComplete() {
  isUploading = false;
  if (uploadSuccess) {
    server.send(200, "text/plain", "OK");
  } else {
    server.send(500, "text/plain", uploadError.length() ? uploadError : "Yukleme basarisiz");
  }
}

void handleFileUpload() {
  HTTPUpload &up = server.upload();

  if (up.status == UPLOAD_FILE_START) {
    isUploading = true;
    uploadSuccess = false;
    uploadError = "";
    closeActiveGif();

    uploadPath = sanitizeMediaFilename(up.filename);
    if (LittleFS.exists(uploadPath)) LittleFS.remove(uploadPath);
    if (LittleFS.exists(uploadPath + ".crp")) LittleFS.remove(uploadPath + ".crp");

    uploadFile = LittleFS.open(uploadPath, "w");
    if (!uploadFile) {
      uploadError = "Dosya olusturulamadi (bellek dolu olabilir)";
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
      size_t written = uploadFile.write(up.buf, up.currentSize);
      if (written != up.currentSize) {
        uploadError = "LittleFS alani yetersiz";
        uploadFile.close();
        LittleFS.remove(uploadPath);
      }
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (uploadFile) {
      uploadFile.close();
      if (uploadError.length() == 0) {
        if (isGifFile(uploadPath) && server.hasArg("cx") && server.hasArg("cy") && server.hasArg("cw") && server.hasArg("ch")) {
          int cx = server.arg("cx").toInt();
          int cy = server.arg("cy").toInt();
          int cw = server.arg("cw").toInt();
          int ch = server.arg("ch").toInt();
          if (cw > 0 && ch > 0) {
            File cf = LittleFS.open(uploadPath + ".crp", "w");
            if (cf) {
              cf.printf("%d %d %d %d\n", cx, cy, cw, ch);
              cf.close();
            }
          }
        }
        currentMedia = uploadPath;
        prefs.putString("media", currentMedia);
        uploadSuccess = true;
        needReloadMedia = true;
      }
    }
    isUploading = false;
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) uploadFile.close();
    if (uploadPath.length() && LittleFS.exists(uploadPath)) {
      LittleFS.remove(uploadPath);
    }
    uploadError = "Yukleme iptal edildi";
    isUploading = false;
  }
}

void handlePlay() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Eksik parametre");
    return;
  }
  String target = normalizePath(server.arg("file"));
  if (!LittleFS.exists(target)) {
    server.send(404, "text/plain", "Dosya bulunamadi");
    return;
  }
  currentMedia = target;
  prefs.putString("media", currentMedia);
  needReloadMedia = true;
  server.send(200, "text/plain", "OK");
}

void handleDelete() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Eksik parametre");
    return;
  }
  String target = normalizePath(server.arg("file"));
  if (target == currentMedia) {
    closeActiveGif();
  }
  if (LittleFS.exists(target)) LittleFS.remove(target);
  if (LittleFS.exists(target + ".crp")) LittleFS.remove(target + ".crp");

  if (target == currentMedia) {
    currentMedia = findFirstMedia();
    prefs.putString("media", currentMedia);
    needReloadMedia = true;
    if (currentMedia.length() == 0) {
      showInfoScreen("Hologram Hazir", activeIpText, isApMode ? String("Ag: ") + AP_SSID : "http://hologram.local", "Tarayicidan yukleyin");
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleSettings() {
  bool displayChanged = false;
  if (server.hasArg("mirror")) {
    mirrorX = (server.arg("mirror") == "1");
    prefs.putBool("mirror", mirrorX);
    displayChanged = true;
  }
  if (server.hasArg("rotation")) {
    rotation = (uint8_t)(server.arg("rotation").toInt() & 0x03);
    prefs.putUChar("rot", rotation);
    tft.setRotation(rotation);
    displayChanged = true;
  }
  if (server.hasArg("invert")) {
    invertColors = (server.arg("invert") == "1");
    prefs.putBool("inv", invertColors);
    tft.invertDisplay(invertColors);
    displayChanged = true;
  }
  if (server.hasArg("lang")) {
    uiLang = (server.arg("lang") == "en") ? "en" : "tr";
    prefs.putString("lang", uiLang);
  }
  if (displayChanged) {
    tft.fillScreen(ST77XX_BLACK);
    needReloadMedia = true;
  }
  server.send(200, "text/plain", "OK");
}

// ============================================================
// 8. WI-FI & CAPTIVE PORTAL BASLATMA
// ============================================================
void setupWiFi() {
  bool trySta = (strlen(WIFI_SSID) > 0 && strcmp(WIFI_SSID, "WIFI_ADINIZ") != 0);

  if (trySta) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    showInfoScreen("Wi-Fi Baglaniyor", String("Ag: ") + WIFI_SSID, "Lutfen bekleyin...", "2.4 GHz ag kullanin");

    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 12000) {
      delay(250);
    }

    if (WiFi.status() == WL_CONNECTED) {
      isApMode = false;
      activeIpText = WiFi.localIP().toString();
      MDNS.begin("hologram");
      Serial.println("Wi-Fi baglandi! IP: " + activeIpText);
      showInfoScreen("Baglanti Hazir!", "http://" + activeIpText, "http://hologram.local", "Tarayicidan acip yukleyin");
      return;
    }
    Serial.println("Wi-Fi baglanamadi, AP + Captive Portal moduna geciliyor...");
  }

  isApMode = true;
  IPAddress apIP(192, 168, 4, 1);
  IPAddress netMsk(255, 255, 255, 0);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, netMsk);
  WiFi.softAP(AP_SSID, AP_PASS);
  activeIpText = WiFi.softAPIP().toString();

  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(53, "*", apIP);

  Serial.println("AP + Captive Portal aktif! SSID: " + String(AP_SSID) + " IP: " + activeIpText);
  showInfoScreen("Wi-Fi Hotspot", String("Ag: ") + AP_SSID, String("Sifre: ") + AP_PASS, "Tarayici: http://" + activeIpText);
}

// ============================================================
// 9. SETUP & LOOP
// ============================================================
void setup() {
  Serial.begin(115200);

  prefs.begin("hologram", false);
  currentMedia = prefs.getString("media", "");
  if (currentMedia.length() == 0) {
    currentMedia = prefs.getString("gif", "");
  }
  mirrorX = prefs.getBool("mirror", true);
  rotation = prefs.getUChar("rot", 0);
  invertColors = prefs.getBool("inv", true);
  uiLang = prefs.getString("lang", "tr");
  if (uiLang != "en") uiLang = "tr";

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(SCREEN_W, SCREEN_H, SPI_MODE3);
  tft.setSPISpeed(40000000);  // Kablolar uzunsa ve goruntu bozulursa 20000000 yapin
  tft.setRotation(rotation);
  tft.invertDisplay(invertColors);
  tft.fillScreen(ST77XX_BLACK);

  if (!LittleFS.begin(true)) {
    showInfoScreen("HATA", "LittleFS baslatilamadi", "Partition ayarini", "kontrol edin!");
    while (true) delay(1000);
  }

  gif.begin(LITTLE_ENDIAN_PIXELS);

  setupWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/upload", HTTP_POST, handleUploadComplete, handleFileUpload);
  server.on("/api/play", HTTP_POST, handlePlay);
  server.on("/api/delete", HTTP_POST, handleDelete);
  server.on("/api/settings", HTTP_POST, handleSettings);

  // Android / iOS / Windows otomatik giris (Captive Portal) adresleri
  server.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/gen_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/library/test/success.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/canonical.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/success.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/ncsi.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/redirect", HTTP_GET, handleCaptiveRedirect);
  server.on("/fwlink", HTTP_GET, handleCaptiveRedirect);
  server.on("/wpad.dat", HTTP_GET, []() { server.send(404); });
  server.onNotFound(handleNotFound);
  server.begin();

  if (currentMedia.length() == 0 || !LittleFS.exists(currentMedia)) {
    currentMedia = findFirstMedia();
  }

  if (currentMedia.length() > 0) {
    unsigned long t0 = millis();
    while (millis() - t0 < 4000) {
      serviceNetwork();
      delay(5);
    }
    openActiveMedia(true);
  }
}

void loop() {
  serviceNetwork();

  if (isUploading) {
    delay(2);
    return;
  }

  if (needReloadMedia) {
    needReloadMedia = false;
    openActiveMedia(true);
  }

  if (gifOpen) {
    int frameDelayMs = 0;
    int res = gif.playFrame(false, &frameDelayMs);

    if (res == 0) {
      closeActiveGif();
      openActiveMedia(false);
      return;
    }

    if (res < 0) {
      closeActiveGif();
      return;
    }

    unsigned long waitStart = millis();
    while ((millis() - waitStart) < (unsigned long)frameDelayMs) {
      serviceNetwork();
      if (isUploading || needReloadMedia) break;
      yield();
    }
  } else {
    delay(5);
  }
}
