/*
  ESP32Pocket v2.0 - PRE-ALPHA
  Target: ESP32-S3 N16R8, Arduino-ESP32 4.0.0
  Base: user-tested ESP32Pocket v1.6 source (keyboard, RTC, I2S, RGB, AP/OTA)

  DISPLAY: ST7735 1.8in 128x160, SPI RGB565, software double framebuffer.
  MODULE LABELS CONFIRMED BY USER (viewed with pins on the left, top to bottom):
    LED, SCK, SDA, A0, RESET, CS, GND, VCC.
  VCC confirmed 3.3V. User reports the module backlight LED was tested on a GPIO
  and works; GPIO5 is therefore assigned to BL with PWM brightness control.
  SPI/DC/reset GPIO assignments remain provisional pending board-header check.
  DISPLAY PINS: SCK=12, MOSI(SDA)=11, CS=10, DC(A0)=7, RST=6, BL=5
  Existing pins preserved from v1.6:
    I2C SDA=8 SCL=9; I2S BCLK=16 WS=17 DOUT=18;
    USB D-=19 D+=20; RGB WS2812=48.

  Apps: Launcher, Clock, Calendar, Set Time, Stopwatch, Timer, Snake,
        Wi-Fi, Settings, Security/PIN, Music Studio, WebRadio, System.
  Music Studio: 4-channel 16-step sequencer + piano/chiptune WAV samples.
  WebRadio: presets + four custom stream slots through authenticated web panel.
  Audio playback uses one ESP32-audioI2S engine for both local WAV and internet streams.

  IMPORTANT:
  - This package is a development baseline, NOT yet compiled or hardware-tested.
  - ST7735 module labels and 3.3V VCC were confirmed by the user.
  - Backlight control from a GPIO was tested by the user; firmware assigns GPIO5.
  - Confirm the ST7735 tab color (BLACK/GREEN/RED) if colors/offsets are wrong.
  - ESP32-audioI2S handles internet stream decoding and shares the MAX98357A.
  - Only one audio owner is active at a time: Synth OR WebRadio.
*/

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <EspUsbHost.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <Audio.h>
#include <FFat.h>
#include <mbedtls/md.h>
#include <math.h>

// ---------------- Hardware ----------------
// ST7735 module VCC was confirmed by the user as 3.3V.
// Do not confuse TFT MOSI/SDA with the DS3231 I2C SDA pin.
static constexpr float TFT_VCC_VOLTS=3.3f;
static constexpr int PIN_SDA=8, PIN_SCL=9;
static constexpr int PIN_I2S_BCLK=16, PIN_I2S_WS=17, PIN_I2S_DOUT=18;
static constexpr int PIN_RGB=48;
static constexpr int TFT_SCK=12, TFT_MOSI=11, TFT_CS=10, TFT_DC=7, TFT_RST=6, TFT_BL=5;
static constexpr int TFT_W=128, TFT_H=160;
static constexpr uint32_t AUDIO_RATE=22050;

SPIClass tftSPI(FSPI);
Adafruit_ST7735 tft(&tftSPI, TFT_CS, TFT_DC, TFT_RST);
RTC_DS3231 rtc;
Adafruit_NeoPixel rgb(1, PIN_RGB, NEO_GRB + NEO_KHZ800);
Audio audioEngine;
bool fatReady=false, audioReady=false;
EspUsbHost usb;
WebServer server(80);
Preferences prefs;

// ---------------- Display double framebuffer ----------------
// 2 x 128 x 160 x RGB565 = 81,920 bytes. GFXcanvas16 allocates each canvas.
GFXcanvas16 *fbA=nullptr, *fbB=nullptr, *drawFB=nullptr, *scanFB=nullptr;
uint32_t lastFrame=0;
bool displayReady=false;

// ---------------- Persistent settings ----------------
String apName="PocketESP";
String apPassword="12345678"; // change before using outside a test network
String staSSID="", staPassword="";
static constexpr uint8_t CUSTOM_COUNT=4;
String customRadioNames[CUSTOM_COUNT]={"Radio personalizada 1","Radio personalizada 2","Radio personalizada 3","Radio personalizada 4"};
String customRadioURLs[CUSTOM_COUNT]={"","","",""};
bool wifiEnabled=true, soundEnabled=true, lockEnabled=false;
uint8_t volume=55;
uint8_t backlightBrightness=180; // migrates from v1.6 OLED contrast
uint16_t screenTimeoutSec=60;
uint16_t bpm=110;
uint8_t instrument=0; // 0 melodic, 1 chiptune
uint8_t selectedChannel=0, selectedStep=0;
bool rtcAvailable=false;

// ---------------- USB keyboard ----------------
QueueHandle_t keyQueue=nullptr;
struct KeyEvent { uint8_t key; bool pressed; };
volatile bool keyboardConnected=false;
static constexpr uint8_t KEY_ENTER=0x28, KEY_ESC=0x29, KEY_BACKSPACE=0x2A;
static constexpr uint8_t KEY_SPACE=0x2C, KEY_UP=0x52, KEY_DOWN=0x51, KEY_PLUS=0x2E, KEY_MINUS=0x2D, KEY_F=0x09;
static constexpr uint8_t KEY_LEFT=0x50, KEY_RIGHT=0x4F, KEY_R=0x15, KEY_F1=0x3A, KEY_L=0x0F;
static constexpr uint8_t KEY_Z=0x1D, KEY_X=0x1B, KEY_C=0x06, KEY_V=0x19;
static constexpr uint8_t KEY_B=0x05, KEY_N=0x11, KEY_M=0x10;
static constexpr uint8_t KEY_S=0x16, KEY_D=0x07, KEY_G=0x0A, KEY_H=0x0B, KEY_J=0x0D;

// ---------------- Screens / launcher ----------------
enum Screen : uint8_t { SCR_HOME, SCR_CLOCK, SCR_CALENDAR, SCR_SET_TIME, SCR_STOPWATCH,
  SCR_TIMER, SCR_SNAKE, SCR_SETTINGS, SCR_SYSTEM, SCR_WIFI, SCR_SECURITY,
  SCR_PIN_SETUP, SCR_LOCK, SCR_MUSIC, SCR_RADIO, SCR_MESSAGE };
Screen screenNow=SCR_HOME;
const char* appNames[]={"Relogio","Calendario","Data/Hora","Cronometro","Timer","Snake","Music","Radio","Wi-Fi","Ajustes","Sistema"};
const uint8_t APP_COUNT=sizeof(appNames)/sizeof(appNames[0]);
int appIndex=0, calendarOffset=0;
String messageText="ESP32Pocket v2.0";
uint32_t lastActivity=0;
bool locked=false, displaySleeping=false;

// ---------------- RTC / stopwatch / timer ----------------
int editField=0, editYear=2026, editMonth=1, editDay=1, editHour=12, editMinute=0;
bool stopwatchRunning=false;
uint64_t stopwatchAccumMs=0;
uint32_t stopwatchStartedAt=0;
uint16_t timerMinutes=1;
uint32_t timerDurationMs=60000, timerStartedAt=0, timerPausedRemaining=0;
bool timerRunning=false, timerPaused=false, timerExpired=false;
uint32_t lastAlarmAt=0;

// ---------------- Snake ----------------
static constexpr int CELL=4, GRID_W=32, GRID_H=34, SNAKE_MAX=180;
struct Cell { int8_t x,y; };
Cell snakeBody[SNAKE_MAX], foodCell{20,10};
int snakeLen=5, snakeDX=1, snakeDY=0;
uint32_t snakeTick=0;
uint16_t snakeScore=0;
bool snakeGameOver=false;

// ---------------- Security / PIN ----------------
String pinEntry="", pinFirst="";
bool pinConfirmStage=false;
bool pinWrong=false;
uint8_t pinFailures=0;
uint32_t pinLockoutUntil=0;
uint16_t autoLockSec=60;
uint8_t pinHash[32];
char pinSalt[33];
bool pinConfigured=false;

// ---------------- Wi-Fi / Web ----------------
bool webReady=false, webRoutesConfigured=false;
bool otaStarted=false, otaFinished=false;
String webStatus="Desconectado";
String streamName="";
bool radioPlaying=false;
uint8_t radioIndex=0;
struct Station { const char* name; const char* url; };
// Public direct streams; availability/codecs can change at the broadcaster.
Station presets[]={
  {"CBN Sao Paulo","https://playerservices.streamtheworld.com/api/livestream-redirect/CBN_SPAAC.aac"},
  {"FM O Dia","https://wz7.servidoresbrasil.com:8274/stream"}
};
static constexpr uint8_t PRESET_COUNT=sizeof(presets)/sizeof(presets[0]);
static constexpr uint8_t RADIO_COUNT=PRESET_COUNT+CUSTOM_COUNT;
bool radioFavorites[RADIO_COUNT]={false,false,false,false,false,false};

// ---------------- Music Studio ----------------
static constexpr uint8_t CHANNELS=4, STEPS=16;
uint8_t pattern[CHANNELS][STEPS]={{13,0,0,0,17,0,0,0,20,0,0,0,17,0,0,0},
 {1,0,0,0,0,0,8,0,1,0,0,0,0,0,8,0},
 {0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0},
 {13,0,0,13,0,0,13,0,13,0,0,13,0,0,13,0}};
bool sequencerPlaying=false;
uint32_t nextStepAt=0;
uint8_t playStep=0;
uint8_t sequenceStepsRemaining=0;
uint32_t sequenceEndAt=0;

// ---------------- Helpers ----------------
uint16_t C(uint8_t r,uint8_t g,uint8_t b){ return tft.color565(r,g,b); }
void setRgb(uint8_t r,uint8_t g,uint8_t b){ rgb.setPixelColor(0,rgb.Color(r,g,b)); rgb.show(); }
void applyBacklight(){ analogWrite(TFT_BL,backlightBrightness); }
void touchActivity(){ lastActivity=millis(); if(displaySleeping){displaySleeping=false;applyBacklight();} }
int daysInMonth(int y,int m){ static const uint8_t d[]={31,28,31,30,31,30,31,31,30,31,30,31}; if(m==2 && ((y%4==0&&y%100!=0)||y%400==0)) return 29; return d[m-1]; }
String formatDate(const DateTime& d){ char b[20]; snprintf(b,sizeof(b),"%02d/%02d/%04d",d.day(),d.month(),d.year()); return String(b); }
void saveSettings(){ prefs.begin("pocket2",false); prefs.putUChar("volume",volume); prefs.putUChar("brightness",backlightBrightness); prefs.putBool("sound",soundEnabled); prefs.putBool("wifi",wifiEnabled); prefs.putUShort("timeout",screenTimeoutSec); prefs.putUShort("autolock",autoLockSec); prefs.putBool("lock",lockEnabled); prefs.putUShort("bpm",bpm); prefs.putUChar("inst",instrument); prefs.putString("ssid",staSSID); prefs.putString("stapw",staPassword); for(uint8_t i=0;i<CUSTOM_COUNT;i++){String nk="rn"+String(i),uk="ru"+String(i);prefs.putString(nk.c_str(),customRadioNames[i]);prefs.putString(uk.c_str(),customRadioURLs[i]);} prefs.putBytes("pattern",pattern,sizeof(pattern)); prefs.putBytes("favorites",radioFavorites,sizeof(radioFavorites)); prefs.end(); }
void loadSettings(){
  prefs.begin("pocket2",true);
  bool migrated=prefs.getBool("migrated",false);
  volume=prefs.getUChar("volume",55);
  backlightBrightness=prefs.getUChar("brightness",180);
  soundEnabled=prefs.getBool("sound",true);
  wifiEnabled=prefs.getBool("wifi",true);
  screenTimeoutSec=prefs.getUShort("timeout",60);
  autoLockSec=prefs.getUShort("autolock",60);
  lockEnabled=prefs.getBool("lock",false);
  bpm=prefs.getUShort("bpm",110);
  instrument=prefs.getUChar("inst",0);
  staSSID=prefs.getString("ssid","");
  staPassword=prefs.getString("stapw","");
  for(uint8_t i=0;i<CUSTOM_COUNT;i++){String nk="rn"+String(i),uk="ru"+String(i);String defName="Radio personalizada "+String(i+1); customRadioNames[i]=prefs.getString(nk.c_str(),defName);customRadioURLs[i]=prefs.getString(uk.c_str(),"");}
  if(prefs.getBytesLength("pattern")==sizeof(pattern)) prefs.getBytes("pattern",pattern,sizeof(pattern));
  if(prefs.getBytesLength("favorites")==sizeof(radioFavorites)) prefs.getBytes("favorites",radioFavorites,sizeof(radioFavorites));
  pinConfigured=prefs.getBytesLength("pinHash")==32 && prefs.getString("pinSalt","").length()==32;
  if(pinConfigured){ prefs.getBytes("pinHash",pinHash,32); String s=prefs.getString("pinSalt",""); s.toCharArray(pinSalt,sizeof(pinSalt)); }
  prefs.end();
  if(!migrated){
    Preferences oldPrefs; oldPrefs.begin("pocket",true);
    volume=oldPrefs.getUChar("volume",volume);
    backlightBrightness=oldPrefs.getUChar("contrast",backlightBrightness);
    soundEnabled=oldPrefs.getBool("sound",soundEnabled);
    wifiEnabled=oldPrefs.getBool("wifi",wifiEnabled);
    screenTimeoutSec=oldPrefs.getUShort("timeout",screenTimeoutSec);
    oldPrefs.end();
    prefs.begin("pocket2",false); prefs.putUChar("volume",volume); prefs.putUChar("brightness",backlightBrightness); prefs.putBool("sound",soundEnabled); prefs.putBool("wifi",wifiEnabled); prefs.putUShort("timeout",screenTimeoutSec); prefs.putBool("migrated",true); prefs.end();
  }
  volume=min<uint8_t>(volume,100); backlightBrightness=constrain(backlightBrightness,10,255); bpm=constrain(bpm,60,200);
  autoLockSec=constrain(autoLockSec,15,600); screenTimeoutSec=min<uint16_t>(screenTimeoutSec,600);
}

String makeHash(const String& pin,const char* salt){ const mbedtls_md_info_t* sha256=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256); if(!sha256) return String(); String s=String(salt)+":"+pin; uint8_t h[32]={0}; if(mbedtls_md(sha256,(const unsigned char*)s.c_str(),s.length(),h)!=0) return String(); for(uint16_t round=0;round<5000;round++){ uint8_t block[48]; memcpy(block,h,32); memcpy(block+32,salt,16); if(mbedtls_md(sha256,block,sizeof(block),h)!=0) return String(); } String out; const char hex[]="0123456789abcdef"; for(int i=0;i<32;i++){ out+=hex[h[i]>>4]; out+=hex[h[i]&15]; } return out; }
void savePin(const String& pin){ for(int i=0;i<16;i++) snprintf(pinSalt+i*2,3,"%02x",(unsigned)esp_random()&255); String h=makeHash(pin,pinSalt); prefs.begin("pocket2",false); prefs.putString("pinSalt",pinSalt); prefs.putString("pinDigest",h); uint8_t raw[32]; for(int i=0;i<32;i++){ char b[3]={h[i*2],h[i*2+1],0}; raw[i]=strtoul(b,nullptr,16); } prefs.putBytes("pinHash",raw,32); prefs.end(); memcpy(pinHash,raw,32); pinConfigured=true; }
bool checkPin(const String& pin){ if(!pinConfigured) return false; String h=makeHash(pin,pinSalt); char got[65]; for(int i=0;i<32;i++) snprintf(got+i*2,3,"%02x",pinHash[i]); return h.equalsIgnoreCase(String(got)); }
int keyDigit(uint8_t k){ if(k>=0x1E && k<=0x26) return k-0x1D; if(k==0x27) return 0; return -1; }

// ---------------- Audio engine: single I2S owner for synth + radio ----------------
enum AudioOwner : uint8_t { AUDIO_NONE, AUDIO_SYNTH, AUDIO_RADIO };
AudioOwner audioOwner=AUDIO_NONE;

uint16_t noteFreq(uint8_t n){
  static const uint16_t f[]={262,277,294,311,330,349,370,392,415,440,466,494,
    523,554,587,622,659,698,740,784,831,880,932,988};
  return f[n%24];
}
void writeLE16(File& f,uint16_t v){ uint8_t b[2]={(uint8_t)v,(uint8_t)(v>>8)}; f.write(b,2); }
void writeLE32(File& f,uint32_t v){ uint8_t b[4]={(uint8_t)v,(uint8_t)(v>>8),(uint8_t)(v>>16),(uint8_t)(v>>24)}; f.write(b,4); }
void writeWavHeader(File& f,uint32_t dataBytes,uint32_t sampleRate=AUDIO_RATE){
  f.write((const uint8_t*)"RIFF",4); writeLE32(f,36+dataBytes); f.write((const uint8_t*)"WAVE",4);
  f.write((const uint8_t*)"fmt ",4); writeLE32(f,16); writeLE16(f,1); writeLE16(f,1);
  writeLE32(f,sampleRate); writeLE32(f,sampleRate*2); writeLE16(f,2); writeLE16(f,16);
  f.write((const uint8_t*)"data",4); writeLE32(f,dataBytes);
}
void renderToneFile(const char* path,uint16_t freq,uint16_t durationMs,bool square){
  if(!fatReady)return; File f=FFat.open(path,FILE_WRITE); if(!f)return;
  const uint32_t count=AUDIO_RATE*durationMs/1000; writeWavHeader(f,count*2);
  int16_t block[256]; uint32_t phase=0,done=0;
  while(done<count){ uint16_t n=min<uint32_t>(256,count-done); for(uint16_t i=0;i<n;i++){
    phase+=uint32_t((uint64_t)freq*0x100000000ULL/AUDIO_RATE); float p=float(phase)/4294967296.0f;
    uint32_t releaseSamples=min<uint32_t>(AUDIO_RATE/12,max<uint32_t>(1,count/3)); float env=min(1.0f,float(count-done-i)/float(releaseSamples));
    float wave=square?(p<0.5f?1.0f:-1.0f):(sinf(2.0f*PI*p)*0.82f+sinf(4.0f*PI*p)*0.12f);
    block[i]=int16_t(wave*9000.0f*env);
  } f.write((const uint8_t*)block,n*2); done+=n; }
  f.close();
}
void renderAlarmFile(){
  if(!fatReady)return; File f=FFat.open("/alarm.wav",FILE_WRITE);if(!f)return;
  const uint32_t a=AUDIO_RATE*180/1000, gap=AUDIO_RATE*80/1000, b=AUDIO_RATE*180/1000;
  writeWavHeader(f,(a+gap+b)*2);int16_t block[256];uint32_t done=0,total=a+gap+b;
  while(done<total){uint16_t n=min<uint32_t>(256,total-done);for(uint16_t i=0;i<n;i++){
    uint32_t pos=done+i;float sample=0;uint32_t local=0;uint16_t hz=0;
    if(pos<a){local=pos;hz=1400;}else if(pos>=a+gap){local=pos-a-gap;hz=1000;}
    if(hz){float phase=2.0f*PI*hz*float(local)/AUDIO_RATE;uint32_t seg=(hz==1400)?a:b;float env=min(1.0f,float(seg-local)/float(AUDIO_RATE/30));sample=sinf(phase)*8500.0f*env;}
    block[i]=int16_t(sample);
  }f.write((const uint8_t*)block,n*2);done+=n;}f.close();
}
void ensureAudioAssets(){
  if(!fatReady)return;
  if(!FFat.exists("/beep_short.wav"))renderToneFile("/beep_short.wav",1000,50,true);
  if(!FFat.exists("/beep_med.wav"))renderToneFile("/beep_med.wav",1200,100,true);
  if(!FFat.exists("/beep_long.wav"))renderToneFile("/beep_long.wav",1400,180,true);
  if(!FFat.exists("/beep_low.wav"))renderToneFile("/beep_low.wav",180,240,false);
  if(!FFat.exists("/alarm.wav"))renderAlarmFile();
  for(uint8_t mode=0;mode<2;mode++)for(uint8_t n=0;n<24;n++){
    char path[20];snprintf(path,sizeof(path),"/n%02u_%u.wav",n,mode);
    if(!FFat.exists(path))renderToneFile(path,noteFreq(n),260,mode==1);
  }
}
void stopAudio(){ if(audioOwner!=AUDIO_NONE)audioEngine.stopSong(); audioOwner=AUDIO_NONE; radioPlaying=false; sequencerPlaying=false; }
void setAudioVolume(){ audioEngine.setVolume(map(volume,0,100,0,21)); }
void startSynth(){ if(audioOwner==AUDIO_RADIO)stopAudio(); }
void playNoteSample(uint8_t note,uint8_t mode){
  if(!audioReady||!fatReady)return; note%=24; mode%=2; stopAudio(); setAudioVolume();
  char path[20];snprintf(path,sizeof(path),"/n%02u_%u.wav",note,mode);
  if(!FFat.exists(path))renderToneFile(path,noteFreq(note),260,mode==1);
  if(audioEngine.connecttoFS(FFat,path)){audioOwner=AUDIO_SYNTH;}
}
void audioBeep(uint16_t frequency=880,uint16_t durationMs=70){
  if(!soundEnabled||volume==0||!audioReady||!fatReady)return;
  if(audioOwner==AUDIO_RADIO)return;
  stopAudio();setAudioVolume();
  const char* path=frequency<500?"/beep_low.wav":(durationMs<80?"/beep_short.wav":(durationMs<140?"/beep_med.wav":"/beep_long.wav"));
  if(!FFat.exists(path))renderToneFile(path,frequency,durationMs,frequency>500);
  if(audioEngine.connecttoFS(FFat,path))audioOwner=AUDIO_SYNTH;
}
void playAlarmSequence(){
  if(!soundEnabled||volume==0||!audioReady||!fatReady)return;
  stopAudio();setAudioVolume();if(audioEngine.connecttoFS(FFat,"/alarm.wav"))audioOwner=AUDIO_SYNTH;
}
void renderSongFile(){
  if(!fatReady)return; stopAudio();
  File f=FFat.open("/song.wav",FILE_WRITE);if(!f)return;
  const uint32_t stepMs=60000UL/bpm/4;
  const uint32_t steps=STEPS*4; // four bars
  const uint32_t samplesPerStep=AUDIO_RATE*stepMs/1000;
  const uint32_t totalSamples=samplesPerStep*steps;
  writeWavHeader(f,totalSamples*2);
  int16_t block[256];uint32_t done=0;uint32_t noise=0xA341316C;
  while(done<totalSamples){
    uint16_t n=min<uint32_t>(256,totalSamples-done);
    for(uint16_t j=0;j<n;j++){
      uint32_t sample=done+j;uint32_t stepSample=samplesPerStep;
      uint8_t step=(sample/stepSample)%STEPS;uint32_t within=sample%stepSample;float mix=0;
      for(uint8_t ch=0;ch<CHANNELS;ch++){
        uint8_t note=pattern[ch][step];if(!note)continue;
        uint32_t activeSamples=stepSample*9/10;if(within>=activeSamples)continue;
        uint16_t hz=(ch==2)?180:noteFreq((note-1)%24);
        float p=float(within)*hz/AUDIO_RATE;p-=floorf(p);float wave;
        if(ch==2){noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;wave=(noise&1)?0.8f:-0.8f;}
        else if(instrument==1)wave=(p<0.5f?1.0f:-1.0f);
        else if(ch==1)wave=1.0f-4.0f*fabsf(p-0.5f);
        else if(ch==3)wave=2.0f*p-1.0f;
        else wave=sinf(2.0f*PI*p)*0.8f+sinf(4.0f*PI*p)*0.12f;
        float attack=min(1.0f,float(within)/float(max<uint32_t>(1,AUDIO_RATE/100)));
        float release=min(1.0f,float(activeSamples-within)/float(max<uint32_t>(1,AUDIO_RATE/30)));
        mix+=wave*attack*release*0.22f;
      }
      block[j]=int16_t(constrain(mix*32767.0f,-30000.0f,30000.0f));
    }
    f.write((const uint8_t*)block,n*2);done+=n;
  }
  f.close();
}
void startSequencer(){
  if(!audioReady||!fatReady){messageText="FFat/audio indisponivel";screenNow=SCR_MESSAGE;return;}
  renderSongFile();setAudioVolume();
  if(audioEngine.connecttoFS(FFat,"/song.wav")){audioOwner=AUDIO_SYNTH;sequencerPlaying=true;playStep=0;nextStepAt=millis()+60000UL/bpm/4;sequenceStepsRemaining=STEPS*4;}
}
void startRadio(const String& url,const String& name){
  if(url.length()<8||WiFi.status()!=WL_CONNECTED){messageText="Conecte Wi-Fi STA e configure URL";screenNow=SCR_MESSAGE;return;}
  if(!audioReady){messageText="Saida I2S indisponivel";screenNow=SCR_MESSAGE;return;}
  stopAudio();setAudioVolume();
  if(audioEngine.connecttohost(url.c_str())){audioOwner=AUDIO_RADIO;radioPlaying=true;streamName=name;}
}
void updateSequencer(){
  if(!sequencerPlaying||audioOwner!=AUDIO_SYNTH)return;
  uint32_t stepMs=60000UL/bpm/4;
  if((int32_t)(millis()-nextStepAt)>=0){nextStepAt+=stepMs;playStep=(playStep+1)%STEPS;if(sequenceStepsRemaining){sequenceStepsRemaining--;if(!sequenceStepsRemaining)sequencerPlaying=false;}}
}
// ---------------- Wi-Fi + Web panel ----------------
bool webAuthorized(){ if(!server.authenticate("admin",apPassword.c_str())){ server.requestAuthentication(); return false; } return true; }
void setupWeb(){ if(!webRoutesConfigured){ server.on("/",HTTP_GET,[](){ if(!webAuthorized())return; String h="<meta name='viewport' content='width=device-width'><h2>ESP32Pocket v2.0</h2>"; h+="<p>AP "+apName+" / "+WiFi.softAPIP().toString()+"</p><p>STA: "+(WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():"desconectado")+"</p>"; h+="<form method='POST' action='/message'>Mensagem na tela <input name='msg' maxlength='100'><button>Enviar</button></form>"; h+="<form method='POST' action='/wifi'>Wi-Fi SSID <input name='ssid'><br>Senha <input name='pw' type='password'><button>Salvar Wi-Fi</button></form>"; h+="<form method='POST' action='/radio'>Estacao <select name='slot'>"; for(uint8_t i=0;i<CUSTOM_COUNT;i++)h+="<option value='"+String(i)+"'>Slot "+String(i+1)+"</option>"; h+="</select><br>Nome <input name='name'><br>URL direta do stream <input name='url' size='48'><button>Salvar estacao</button></form>"; h+="<form method='POST' action='/pin'>Novo PIN (4-8 digitos) <input name='pin' type='password' maxlength='8'><button>Redefinir PIN</button></form>"; h+="<hr><form method='POST' action='/update' enctype='multipart/form-data'><input type='file' name='firmware' accept='.bin' required><button>OTA firmware</button></form>"; server.send(200,"text/html; charset=utf-8",h); });
 server.on("/message",HTTP_POST,[](){ if(!webAuthorized())return; if(server.hasArg("msg"))messageText=server.arg("msg").substring(0,100); if(!locked){screenNow=SCR_MESSAGE;touchActivity();} server.send(200,"text/plain","Mensagem enviada ao Pocket."); });
 server.on("/wifi",HTTP_POST,[](){ if(!webAuthorized())return; if(server.hasArg("ssid")){staSSID=server.arg("ssid");} if(server.hasArg("pw"))staPassword=server.arg("pw"); prefs.begin("pocket2",false); prefs.putString("ssid",staSSID); prefs.putString("stapw",staPassword); prefs.end(); if(staSSID.length())WiFi.begin(staSSID.c_str(),staPassword.c_str()); server.send(200,"text/plain","Configuracao Wi-Fi salva; conectando."); });
 server.on("/radio",HTTP_POST,[](){ if(!webAuthorized())return; int slot=server.arg("slot").toInt(); if(slot<0||slot>=CUSTOM_COUNT){server.send(400,"text/plain","Slot invalido.");return;} if(server.hasArg("name"))customRadioNames[slot]=server.arg("name").substring(0,24); if(server.hasArg("url"))customRadioURLs[slot]=server.arg("url").substring(0,220); saveSettings(); server.send(200,"text/plain","Estacao personalizada salva."); });
 server.on("/pin",HTTP_POST,[](){ if(!webAuthorized())return; String p=server.arg("pin"); if(p.length()<4||p.length()>8){server.send(400,"text/plain","PIN deve ter 4 a 8 digitos.");return;} for(size_t i=0;i<p.length();i++)if(!isDigit(p[i])){server.send(400,"text/plain","Use apenas numeros.");return;} savePin(p); lockEnabled=true; saveSettings(); server.send(200,"text/plain","PIN redefinido e bloqueio ativado."); });
 server.on("/update",HTTP_POST,[](){ if(!webAuthorized())return; bool ok=otaStarted&&otaFinished&&!Update.hasError(); server.send(200,"text/plain",ok?"Firmware recebido. Reiniciando.":"Falha OTA."); if(ok){delay(400);ESP.restart();} otaStarted=false;otaFinished=false;},[](){ HTTPUpload& u=server.upload(); if(u.status==UPLOAD_FILE_START){ otaStarted=false;otaFinished=false; if(!server.authenticate("admin",apPassword.c_str()))return; otaStarted=Update.begin(UPDATE_SIZE_UNKNOWN); if(!otaStarted)Update.printError(Serial);} else if(u.status==UPLOAD_FILE_WRITE&&otaStarted){ if(Update.write(u.buf,u.currentSize)!=u.currentSize){Update.printError(Serial);Update.abort();otaStarted=false;}} else if(u.status==UPLOAD_FILE_END&&otaStarted){otaFinished=Update.end(true);if(!otaFinished)Update.printError(Serial);} });
 webRoutesConfigured=true; } server.begin(); webReady=true; }
void startWiFi(){ if(!wifiEnabled)return; WiFi.mode(WIFI_AP_STA); WiFi.softAP(apName.c_str(),apPassword.c_str()); if(staSSID.length())WiFi.begin(staSSID.c_str(),staPassword.c_str()); if(!webReady)setupWeb(); }
void stopWiFi(){ if(webReady){server.stop();webReady=false;} WiFi.softAPdisconnect(true); WiFi.disconnect(true,true); WiFi.mode(WIFI_OFF); }

// ---------------- USB ----------------
void setupKeyboard(){ keyQueue=xQueueCreate(32,sizeof(KeyEvent)); usb.setKeyboardLayout(ESP_USB_HOST_KEYBOARD_LAYOUT_PT_BR); usb.onKeyboard([](const EspUsbHostKeyboardEvent& e){KeyEvent k{e.keycode,e.pressed};if(keyQueue)xQueueSend(keyQueue,&k,0);}); usb.onDeviceConnected([](const EspUsbHostDeviceInfo& d){if(d.supported)keyboardConnected=true;}); usb.onDeviceDisconnected([](const EspUsbHostDeviceInfo&){keyboardConnected=false;}); if(!usb.begin())Serial.printf("USB Host error: %s\n",usb.lastErrorName()); }

// ---------------- Time and app helpers ----------------
void startEditTime(){ if(!rtcAvailable)return; DateTime n=rtc.now(); editYear=n.year();editMonth=n.month();editDay=n.day();editHour=n.hour();editMinute=n.minute();editField=0; }
void adjustTime(int delta){ switch(editField){case 0:editYear=constrain(editYear+delta,2000,2099);break;case 1:editMonth=constrain(editMonth+delta,1,12);break;case 2:editDay=constrain(editDay+delta,1,daysInMonth(editYear,editMonth));break;case 3:editHour=(editHour+delta+24)%24;break;case 4:editMinute=(editMinute+delta+60)%60;break;} editDay=min(editDay,daysInMonth(editYear,editMonth)); }
void saveTime(){if(!rtcAvailable)return;editDay=min(editDay,daysInMonth(editYear,editMonth));rtc.adjust(DateTime(editYear,editMonth,editDay,editHour,editMinute,0));audioBeep(1200,100);screenNow=SCR_HOME;}
void startSnake(){snakeLen=5;snakeDX=1;snakeDY=0;snakeScore=0;snakeGameOver=false;for(int i=0;i<snakeLen;i++)snakeBody[i]={int8_t(8-i),int8_t(12)};foodCell={int8_t(random(GRID_W)),int8_t(random(GRID_H))};snakeTick=millis();}
void spawnFood(){bool hit;do{hit=false;foodCell={int8_t(random(GRID_W)),int8_t(random(GRID_H))};for(int i=0;i<snakeLen;i++)if(snakeBody[i].x==foodCell.x&&snakeBody[i].y==foodCell.y)hit=true;}while(hit);}
void updateSnake(){if(snakeGameOver||millis()-snakeTick<140)return;snakeTick=millis();Cell n{int8_t(snakeBody[0].x+snakeDX),int8_t(snakeBody[0].y+snakeDY)};if(n.x<0||n.x>=GRID_W||n.y<0||n.y>=GRID_H){snakeGameOver=true;audioBeep(180,220);return;}bool ate=n.x==foodCell.x&&n.y==foodCell.y;for(int i=0;i<snakeLen-(ate?0:1);i++)if(snakeBody[i].x==n.x&&snakeBody[i].y==n.y){snakeGameOver=true;audioBeep(180,220);return;}if(ate&&snakeLen<SNAKE_MAX)snakeLen++;for(int i=snakeLen-1;i>0;i--)snakeBody[i]=snakeBody[i-1];snakeBody[0]=n;if(ate){snakeScore++;spawnFood();audioBeep(1100,40);}}

// ---------------- PIN state ----------------
void beginPinSetup(){pinEntry="";pinFirst="";pinConfirmStage=false;pinWrong=false;screenNow=SCR_PIN_SETUP;}
void lockNow(){displaySleeping=false;applyBacklight();if(!pinConfigured){beginPinSetup();return;}locked=true;pinEntry="";screenNow=SCR_LOCK;}
void handlePinKey(uint8_t k){if(millis()<pinLockoutUntil)return;int d=keyDigit(k);if(k==KEY_BACKSPACE){if(pinEntry.length())pinEntry.remove(pinEntry.length()-1);return;}if(d>=0&&pinEntry.length()<8){pinWrong=false;pinEntry+=char('0'+d);return;}if(k==KEY_ESC){pinEntry="";if(screenNow==SCR_PIN_SETUP){pinFirst="";pinConfirmStage=false;screenNow=SCR_SECURITY;}return;}if(k!=KEY_ENTER)return;
 if(screenNow==SCR_PIN_SETUP){if(pinEntry.length()<4){pinEntry="";return;}if(!pinConfirmStage){pinFirst=pinEntry;pinEntry="";pinConfirmStage=true;}else{if(pinEntry==pinFirst){savePin(pinEntry);lockEnabled=true;saveSettings();screenNow=SCR_SECURITY;pinWrong=false;audioBeep(1300,100);}else{pinFirst="";pinEntry="";pinConfirmStage=false;pinWrong=true;}}}
 else if(screenNow==SCR_LOCK){if(checkPin(pinEntry)){locked=false;pinFailures=0;pinEntry="";screenNow=SCR_HOME;touchActivity();audioBeep(1200,60);}else{pinEntry="";pinWrong=true;pinFailures++;if(pinFailures>=5){pinLockoutUntil=millis()+30000;pinFailures=0;}audioBeep(220,150);}}
}

// ---------------- Input ----------------
void openApp(int i){switch(i){case 0:screenNow=SCR_CLOCK;break;case 1:calendarOffset=0;screenNow=SCR_CALENDAR;break;case 2:startEditTime();screenNow=SCR_SET_TIME;break;case 3:screenNow=SCR_STOPWATCH;break;case 4:screenNow=SCR_TIMER;break;case 5:startSnake();screenNow=SCR_SNAKE;break;case 6:screenNow=SCR_MUSIC;startSynth();break;case 7:screenNow=SCR_RADIO;break;case 8:screenNow=SCR_WIFI;break;case 9:screenNow=SCR_SETTINGS;break;case 10:screenNow=SCR_SYSTEM;break;}}
void handleKey(uint8_t k){touchActivity();if(screenNow==SCR_LOCK||screenNow==SCR_PIN_SETUP){handlePinKey(k);return;}if(k==KEY_F1){screenNow=SCR_SYSTEM;audioBeep(1000,50);return;}if(k==KEY_ESC){if(screenNow==SCR_HOME)return;if(screenNow==SCR_TIMER){timerRunning=false;timerPaused=false;timerExpired=false;setRgb(0,15,0);}if(screenNow==SCR_STOPWATCH){stopwatchRunning=false;stopwatchAccumMs=0;}if(screenNow==SCR_RADIO){stopAudio();}if(screenNow==SCR_MUSIC){sequencerPlaying=false;stopAudio();}if(screenNow==SCR_SETTINGS||screenNow==SCR_SECURITY)saveSettings();screenNow=(screenNow==SCR_SECURITY)?SCR_SETTINGS:SCR_HOME;return;}
 switch(screenNow){case SCR_HOME: if(k==KEY_LEFT)appIndex=(appIndex+APP_COUNT-1)%APP_COUNT;else if(k==KEY_RIGHT)appIndex=(appIndex+1)%APP_COUNT;else if(k==KEY_UP)appIndex=(appIndex-3+APP_COUNT)%APP_COUNT;else if(k==KEY_DOWN)appIndex=(appIndex+3)%APP_COUNT;else if(k==KEY_ENTER)openApp(appIndex);else if(k==KEY_L)lockNow();break;
 case SCR_CLOCK:if(k==KEY_LEFT)screenNow=SCR_CALENDAR;break;
 case SCR_CALENDAR:if(k==KEY_LEFT)calendarOffset--;else if(k==KEY_RIGHT)calendarOffset++;break;
 case SCR_SET_TIME:if(k==KEY_LEFT)editField=(editField+4)%5;else if(k==KEY_RIGHT)editField=(editField+1)%5;else if(k==KEY_UP)adjustTime(1);else if(k==KEY_DOWN)adjustTime(-1);else if(k==KEY_ENTER)saveTime();break;
 case SCR_STOPWATCH:if(k==KEY_ENTER||k==KEY_SPACE){if(stopwatchRunning){stopwatchAccumMs+=millis()-stopwatchStartedAt;stopwatchRunning=false;}else{stopwatchStartedAt=millis();stopwatchRunning=true;}}else if(k==KEY_R){stopwatchRunning=false;stopwatchAccumMs=0;}break;
 case SCR_TIMER:if(!timerRunning&&!timerPaused&&k==KEY_UP)timerMinutes=min<uint16_t>(999,timerMinutes+1);else if(!timerRunning&&!timerPaused&&k==KEY_DOWN)timerMinutes=max<uint16_t>(1,timerMinutes-1);else if(k==KEY_ENTER){if(timerExpired){timerExpired=false;setRgb(0,12,0);}else if(timerRunning){timerPausedRemaining=timerDurationMs-(millis()-timerStartedAt);timerRunning=false;timerPaused=true;}else if(timerPaused){timerDurationMs=timerPausedRemaining;timerStartedAt=millis();timerRunning=true;timerPaused=false;}else{timerDurationMs=uint32_t(timerMinutes)*60000UL;timerStartedAt=millis();timerRunning=true;}}break;
 case SCR_SNAKE:if(k==KEY_R)startSnake();else if(k==KEY_UP&&snakeDY!=1){snakeDX=0;snakeDY=-1;}else if(k==KEY_DOWN&&snakeDY!=-1){snakeDX=0;snakeDY=1;}else if(k==KEY_LEFT&&snakeDX!=1){snakeDX=-1;snakeDY=0;}else if(k==KEY_RIGHT&&snakeDX!=-1){snakeDX=1;snakeDY=0;}break;
 case SCR_SETTINGS:if(k==KEY_UP){backlightBrightness=min<int>(255,backlightBrightness+10);applyBacklight();}else if(k==KEY_DOWN){backlightBrightness=max<int>(10,backlightBrightness-10);applyBacklight();}else if(k==KEY_LEFT)volume=max<int>(0,volume-5);else if(k==KEY_RIGHT)volume=min<int>(100,volume+5);else if(k==KEY_PLUS)screenTimeoutSec=min<int>(600,screenTimeoutSec+15);else if(k==KEY_MINUS)screenTimeoutSec=max<int>(0,screenTimeoutSec-15);else if(k==KEY_ENTER)screenNow=SCR_SECURITY;else if(k==KEY_SPACE)soundEnabled=!soundEnabled;break;
 case SCR_SECURITY:if(k==KEY_UP)autoLockSec=min<int>(600,autoLockSec+15);else if(k==KEY_DOWN)autoLockSec=max<int>(15,autoLockSec-15);else if(k==KEY_ENTER)beginPinSetup();else if(k==KEY_SPACE)lockEnabled=!lockEnabled;else if(k==KEY_R)lockNow();break;
 case SCR_WIFI:if(k==KEY_ENTER){if(WiFi.status()==WL_CONNECTED)WiFi.disconnect();else if(staSSID.length())WiFi.begin(staSSID.c_str(),staPassword.c_str());}else if(k==KEY_SPACE){wifiEnabled=!wifiEnabled;if(wifiEnabled)startWiFi();else stopWiFi();saveSettings();}break;
 case SCR_MUSIC: if(k==KEY_UP)selectedChannel=(selectedChannel+CHANNELS-1)%CHANNELS;else if(k==KEY_DOWN)selectedChannel=(selectedChannel+1)%CHANNELS;else if(k==KEY_LEFT)selectedStep=(selectedStep+STEPS-1)%STEPS;else if(k==KEY_RIGHT)selectedStep=(selectedStep+1)%STEPS;else if(k==KEY_ENTER){pattern[selectedChannel][selectedStep]=pattern[selectedChannel][selectedStep]?0:13;saveSettings();}else if(k==KEY_SPACE){if(sequencerPlaying||audioOwner==AUDIO_SYNTH)stopAudio();else startSequencer();}else if(k==KEY_PLUS){bpm=min<int>(200,bpm+5);saveSettings();}else if(k==KEY_MINUS){bpm=max<int>(60,bpm-5);saveSettings();}else if(k==KEY_R){instrument^=1;saveSettings();}else{int note=-1;switch(k){case KEY_Z:note=0;break;case KEY_S:note=1;break;case KEY_X:note=2;break;case KEY_D:note=3;break;case KEY_C:note=4;break;case KEY_V:note=5;break;case KEY_G:note=6;break;case KEY_B:note=7;break;case KEY_H:note=8;break;case KEY_N:note=9;break;case KEY_J:note=10;break;case KEY_M:note=11;break;}if(note>=0){pattern[selectedChannel][selectedStep]=uint8_t(note+13);saveSettings();playNoteSample(uint8_t(note+12),instrument);selectedStep=(selectedStep+1)%STEPS;}}break;
 case SCR_RADIO:if(k==KEY_UP)radioIndex=(radioIndex+RADIO_COUNT)%(RADIO_COUNT+1);else if(k==KEY_DOWN)radioIndex=(radioIndex+1)%(RADIO_COUNT+1);else if(k==KEY_F&&radioIndex<RADIO_COUNT){radioFavorites[radioIndex]=!radioFavorites[radioIndex];saveSettings();}else if(k==KEY_ENTER){if(radioIndex<PRESET_COUNT)startRadio(presets[radioIndex].url,presets[radioIndex].name);else if(radioIndex<RADIO_COUNT){uint8_t c=radioIndex-PRESET_COUNT;startRadio(customRadioURLs[c],customRadioNames[c]);}else stopAudio();}break;
 case SCR_SYSTEM:break;case SCR_MESSAGE:screenNow=SCR_HOME;break;default:break;}}
void pollKeyboard(){if(!keyQueue)return;KeyEvent e;while(xQueueReceive(keyQueue,&e,0)==pdTRUE)if(e.pressed)handleKey(e.key);}

// ---------------- UI drawing helpers ----------------
void textAt(int x,int y,const String& s,uint16_t color,uint8_t size=1){drawFB->setTextSize(size);drawFB->setTextColor(color);drawFB->setCursor(x,y);drawFB->print(s);}
void header(const char* title){drawFB->fillRect(0,0,128,17,C(13,20,36));textAt(4,5,title,C(240,245,255),1);drawFB->drawFastHLine(0,17,128,C(40,65,95));}
void statusBar(){drawFB->fillRect(0,0,128,16,C(10,16,29));if(rtcAvailable){DateTime n=rtc.now();char b[8];snprintf(b,sizeof(b),"%02d:%02d",n.hour(),n.minute());textAt(4,4,b,C(245,248,255),1);}else textAt(4,4,"--:--",C(180,190,205),1);if(WiFi.status()==WL_CONNECTED){drawFB->drawCircle(103,8,3,C(60,220,140));drawFB->drawLine(103,8,103,3,C(60,220,140));drawFB->drawLine(99,8,107,8,C(60,220,140));}else{drawFB->drawCircle(103,8,3,C(110,120,140));}if(wifiEnabled)textAt(112,4,"AP",C(80,180,255),1);else textAt(112,4," ",C(80,180,255),1);}
void footer(const char* s){textAt(3,150,s,C(150,170,195),1);}
void drawHome(){statusBar();textAt(5,20,"ESP32Pocket",C(95,190,255),1);for(int i=0;i<APP_COUNT;i++){int col=i%3,row=i/3;int x=5+col*42,y=30+row*29;uint16_t colors[]={C(40,120,220),C(25,155,125),C(120,90,210),C(45,150,180),C(210,110,35),C(40,160,90),C(180,70,150),C(35,135,170),C(30,145,180),C(110,115,140),C(80,105,140)};drawFB->fillRoundRect(x,y,34,20,6,colors[i]);if(i==appIndex)drawFB->drawRoundRect(x-2,y-2,38,24,7,C(255,220,80));const char* glyph[]={"CLK","CAL","SET","SW","TMR","SNA","MUS","RAD","NET","CFG","SYS"};drawFB->setTextColor(ST77XX_WHITE);drawFB->setTextSize(1);drawFB->setCursor(x+5,y+7);drawFB->print(glyph[i]);String nm=appNames[i];if(nm.length()>6)nm=nm.substring(0,6);textAt(x-1,y+21,nm,C(220,230,245),1);}footer("Setas move ENTER abre");}
void drawClock(){statusBar();if(!rtcAvailable){textAt(12,65,"DS3231 indisponivel",ST77XX_RED);return;}DateTime n=rtc.now();char b[16];snprintf(b,sizeof(b),"%02d:%02d:%02d",n.hour(),n.minute(),n.second());textAt(10,55,b,C(80,210,255),2);textAt(18,95,formatDate(n),C(230,235,245),1);footer("ESC volta LEFT cal.");}
void drawCalendar(){statusBar();if(!rtcAvailable){textAt(8,70,"DS3231 indisponivel",ST77XX_RED);return;}DateTime now=rtc.now();int mi=int(now.year())*12+int(now.month())-1+calendarOffset;int y=mi/12,m=mi%12+1;DateTime first(y,m,1,0,0,0);int days=daysInMonth(y,m);char title[20];snprintf(title,sizeof(title),"%02d/%04d",m,y);textAt(45,22,title,C(100,205,255));const char* wd[]={"D","S","T","Q","Q","S","S"};for(int i=0;i<7;i++)textAt(7+i*17,42,wd[i],C(150,180,210));int offset=first.dayOfTheWeek();for(int d=1;d<=days;d++){int cell=offset+d-1,x=7+(cell%7)*17,y0=58+(cell/7)*15;if(y==now.year()&&m==now.month()&&d==now.day())drawFB->fillCircle(x+3,y0+4,7,C(35,135,220));textAt(x,y0,String(d),(y==now.year()&&m==now.month()&&d==now.day())?ST77XX_WHITE:C(220,230,245));}footer("LEFT/RIGHT muda mes");}
void drawSetTime(){statusBar();const char* l[]={"Ano","Mes","Dia","Hora","Min"};int v[]={editYear,editMonth,editDay,editHour,editMinute};for(int i=0;i<5;i++){int x=8+(i%2)*62,y=40+(i/2)*30;textAt(x,y,l[i],C(140,180,220));String s=String(v[i]);if(i==editField)s="["+s+"]";textAt(x,y+12,s,C(255,220,100));}footer("L/R campo UP/DN valor");}
void drawStopwatch(){statusBar();uint64_t e=stopwatchAccumMs;if(stopwatchRunning)e+=millis()-stopwatchStartedAt;char b[24];snprintf(b,sizeof(b),"%02lu:%02lu.%02lu",(unsigned long)(e/60000),(unsigned long)((e/1000)%60),(unsigned long)((e/10)%100));textAt(8,68,b,C(100,220,255),2);footer(stopwatchRunning?"ENTER pausa R zera":"ENTER inicia R zera");}
void drawTimer(){statusBar();uint32_t rem=timerPaused?timerPausedRemaining:(timerRunning?timerDurationMs-min(timerDurationMs,millis()-timerStartedAt):0);char b[20];if(timerExpired)strcpy(b,"FIM!");else if(!timerRunning&&!timerPaused)snprintf(b,sizeof(b),"%03u:00",timerMinutes);else snprintf(b,sizeof(b),"%02lu:%02lu",(unsigned long)(rem/60000),(unsigned long)((rem/1000)%60));textAt(20,65,b,timerExpired?ST77XX_RED:C(255,210,100),2);footer("UP/DN ajusta ENTER start");}
void drawSnake(){statusBar();textAt(3,19,"SNAKE",C(100,210,255));for(int i=0;i<snakeLen;i++)drawFB->fillRect(snakeBody[i].x*4,34+snakeBody[i].y*3,3,3,C(70,220,130));drawFB->fillRect(foodCell.x*4,34+foodCell.y*3,3,3,C(255,80,90));textAt(82,19,"Pts:"+String(snakeScore),C(255,220,100));if(snakeGameOver)textAt(28,90,"FIM DE JOGO",ST77XX_RED);footer("Setas movem R reset");}
void drawSettings(){statusBar();textAt(5,23,"Luz: "+String(backlightBrightness),C(220,230,245));textAt(5,41,"Volume: "+String(volume)+"%",C(220,230,245));textAt(5,59,"Som: "+String(soundEnabled?"ON":"OFF"),C(220,230,245));textAt(5,77,"Tela: "+String(screenTimeoutSec)+"s",C(220,230,245));textAt(5,95,"ENTER: seguranca",C(100,200,255));textAt(3,119,"UP/DN luz  LEFT/RIGHT volume",C(150,170,195));textAt(3,133,"+/- tela  SPACE som  ESC salva",C(150,170,195));}
void drawSecurity(){statusBar();textAt(5,28,"PIN: "+String(pinConfigured?"configurado":"nao definido"),C(220,230,245));textAt(5,48,"Bloqueio: "+String(lockEnabled?"ON":"OFF"),C(220,230,245));textAt(5,68,"Auto: "+String(autoLockSec)+"s",C(220,230,245));textAt(5,90,"ENTER define/altera PIN",C(100,200,255));textAt(5,108,"SPACE ativa/desativa",C(180,195,215));textAt(5,126,"R bloqueia agora",C(180,195,215));footer("ESC volta");}
void drawPin(bool setup){statusBar();textAt(10,35,setup?(pinConfirmStage?"Confirme o PIN":"Novo PIN 4-8 digitos"):"Dispositivo bloqueado",C(100,205,255));String dots;for(size_t i=0;i<pinEntry.length();i++)dots+="* ";textAt(25,70,dots,C(255,220,100),2);textAt(10,98,"Digite no teclado USB",C(210,220,235));textAt(10,112,"ENTER confirma BACKSPACE apaga",C(150,175,200));if(pinWrong)textAt(10,128,setup?"PINs diferentes":"PIN incorreto",ST77XX_RED);if(!setup&&millis()<pinLockoutUntil)textAt(10,138,"Aguarde 30 segundos",ST77XX_RED);footer("Teclado USB");}
void drawWifi(){statusBar();textAt(5,26,WiFi.status()==WL_CONNECTED?"STA conectado":"STA desconectado",WiFi.status()==WL_CONNECTED?C(60,220,140):ST77XX_RED);textAt(5,48,"SSID: "+(staSSID.length()?staSSID:"nao configurado"),C(220,230,245));textAt(5,68,"IP: "+(WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():"--"),C(220,230,245));textAt(5,88,"RSSI: "+(WiFi.status()==WL_CONNECTED?String(WiFi.RSSI())+" dBm":"--"),C(220,230,245));textAt(5,106,"AP: "+WiFi.softAPIP().toString(),C(180,195,215));textAt(5,124,"Painel: 192.168.4.1",C(100,200,255));footer("ENTER recon. SPACE Wi-Fi");}
void drawMusic(){statusBar();textAt(4,19,"MUSIC STUDIO",C(100,205,255));textAt(90,19,String(bpm)+" BPM",C(255,220,100));for(int ch=0;ch<CHANNELS;ch++){textAt(2,37+ch*22,"C"+String(ch+1),ch==selectedChannel?C(255,220,100):C(180,195,215));for(int st=0;st<STEPS;st++){int x=18+st*6,y=35+ch*22;if(pattern[ch][st])drawFB->fillRect(x,y,4,12,C(60,190,160));else drawFB->drawRect(x,y,4,12,C(55,75,100));if(st==selectedStep)drawFB->drawRect(x-1,y-1,6,14,C(255,220,80));if(sequencerPlaying&&st==playStep)drawFB->drawRect(x-1,y-1,6,14,ST77XX_WHITE);}}textAt(4,118,instrument?"CHIPTUNE":"PIANO",C(200,215,235));textAt(54,118,"R mode +/- BPM",C(170,190,215));int wx[7]={5,22,39,56,73,90,107};for(int i=0;i<7;i++)drawFB->fillRoundRect(wx[i],129,16,16,2,C(225,232,242));int blacks[5]={0,1,3,4,5};for(int i=0;i<5;i++)drawFB->fillRoundRect(wx[blacks[i]]+11,129,9,10,1,C(25,32,48));footer("Setas passo ENTER mark");}
void drawRadio(){statusBar();textAt(4,22,"WEBRADIO",C(100,205,255));for(int i=0;i<RADIO_COUNT+1;i++){int y=40+i*14;String n;if(i<PRESET_COUNT)n=presets[i].name;else if(i<RADIO_COUNT)n=customRadioNames[i-PRESET_COUNT];else n="Parar audio";if(i<RADIO_COUNT&&radioFavorites[i])n="*"+n;if(i==radioIndex)drawFB->fillRoundRect(2,y-2,124,13,4,C(30,90,145));if(n.length()>18)n=n.substring(0,18);textAt(7,y,n,i==radioIndex?ST77XX_WHITE:C(210,220,235));}textAt(5,137,radioPlaying?streamName:"Parado",radioPlaying?C(60,220,140):C(170,185,205));footer("UP/DN ENTER toca F fav.");}
void drawSystem(){statusBar();textAt(5,25,"ESP32-S3 N16R8",C(220,230,245));textAt(5,45,"CPU: "+String(getCpuFrequencyMhz())+" MHz",C(220,230,245));textAt(5,65,"Heap: "+String(ESP.getFreeHeap()),C(220,230,245));textAt(5,85,"PSRAM: "+String(ESP.getPsramSize()/1024)+" KB",C(220,230,245));textAt(5,105,"Flash: "+String(ESP.getFlashChipSize()/(1024*1024))+" MB",C(220,230,245));textAt(5,125,"USB: "+String(keyboardConnected?"OK":"--"),C(220,230,245));textAt(5,140,"RTC: "+String(rtcAvailable?"OK":"--"),C(220,230,245));footer("ESC volta");}
void drawMessage(){statusBar();drawFB->setTextWrap(true);textAt(5,42,messageText,C(240,240,245));drawFB->setTextWrap(false);footer("ENTER/ESC volta");}
void render(){if(!displayReady||!drawFB)return;drawFB->fillScreen(C(5,9,18));switch(screenNow){case SCR_HOME:drawHome();break;case SCR_CLOCK:drawClock();break;case SCR_CALENDAR:drawCalendar();break;case SCR_SET_TIME:drawSetTime();break;case SCR_STOPWATCH:drawStopwatch();break;case SCR_TIMER:drawTimer();break;case SCR_SNAKE:drawSnake();break;case SCR_SETTINGS:drawSettings();break;case SCR_SECURITY:drawSecurity();break;case SCR_PIN_SETUP:drawPin(true);break;case SCR_LOCK:drawPin(false);break;case SCR_WIFI:drawWifi();break;case SCR_MUSIC:drawMusic();break;case SCR_RADIO:drawRadio();break;case SCR_SYSTEM:drawSystem();break;case SCR_MESSAGE:drawMessage();break;} tft.drawRGBBitmap(0,0,drawFB->getBuffer(),TFT_W,TFT_H); GFXcanvas16* tmp=drawFB;drawFB=scanFB;scanFB=tmp;}

// ---------------- Setup / loop ----------------
void setup(){Serial.begin(115200);delay(250);randomSeed(esp_random());rgb.begin();rgb.setBrightness(40);setRgb(0,0,25);
 pinMode(TFT_BL,OUTPUT);analogWrite(TFT_BL,backlightBrightness);tftSPI.begin(TFT_SCK,-1,TFT_MOSI,TFT_CS);tft.initR(INITR_BLACKTAB);tft.setRotation(0);tft.setSPISpeed(27000000);tft.fillScreen(ST77XX_BLACK);
 fbA=new GFXcanvas16(TFT_W,TFT_H);fbB=new GFXcanvas16(TFT_W,TFT_H);if(!fbA||!fbB||!fbA->getBuffer()||!fbB->getBuffer()){Serial.println("ERRO: sem memoria para framebuffer duplo");setRgb(80,0,0);while(true)delay(1000);}drawFB=fbA;scanFB=fbB;displayReady=true;
 Wire.begin(PIN_SDA,PIN_SCL);rtcAvailable=rtc.begin();if(rtcAvailable&&rtc.lostPower())rtc.adjust(DateTime(F(__DATE__),F(__TIME__)));
 loadSettings();applyBacklight();if(lockEnabled&&pinConfigured){locked=true;screenNow=SCR_LOCK;}
 fatReady=FFat.begin(true); if(!fatReady)Serial.println("AVISO: particao FFat indisponivel; Music Studio sem armazenamento local."); audioReady=audioEngine.setPinout(PIN_I2S_BCLK,PIN_I2S_WS,PIN_I2S_DOUT); if(audioReady){audioEngine.forceMono(true);setAudioVolume();} else Serial.println("AVISO: falha ao inicializar saida I2S."); if(fatReady&&audioReady)ensureAudioAssets();
 setupKeyboard();if(wifiEnabled)startWiFi();lastActivity=millis();setRgb(0,15,0);render();Serial.println("ESP32Pocket v2.0 PRE-ALPHA iniciado"); }
void loop(){pollKeyboard();if(webReady)server.handleClient();if(audioOwner!=AUDIO_NONE){audioEngine.loop();if(audioOwner==AUDIO_SYNTH)updateSequencer();if(!audioEngine.isRunning()){audioOwner=AUDIO_NONE;radioPlaying=false;sequencerPlaying=false;}}
 if(timerRunning&&millis()-timerStartedAt>=timerDurationMs){timerRunning=false;timerPaused=false;timerExpired=true;setRgb(70,0,0);if(audioOwner==AUDIO_RADIO)stopAudio();lastAlarmAt=millis();playAlarmSequence();}
 if(timerExpired&&millis()-lastAlarmAt>=1200){lastAlarmAt=millis();audioBeep(1200,90);setRgb((millis()/300)%2?70:0,0,0);}
 if(screenNow==SCR_SNAKE)updateSnake();
 if(lockEnabled&&pinConfigured&&!locked&&autoLockSec>0&&millis()-lastActivity>uint32_t(autoLockSec)*1000UL){lockNow();}
 if(screenTimeoutSec>0&&screenNow!=SCR_TIMER&&!displaySleeping&&millis()-lastActivity>uint32_t(screenTimeoutSec)*1000UL){displaySleeping=true;analogWrite(TFT_BL,0);}
 if(!displaySleeping&&millis()-lastFrame>=60){lastFrame=millis();render();}
 delay(1);
}