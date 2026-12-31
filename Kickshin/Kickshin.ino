#include <Arduboy2.h>
Arduboy2Base device;
#include "game.h"
// Short, nonblocking piezo transients. Respect the system audio setting.
BeepPin1 piezo;
uint8_t playing,age;
uint32_t startMs;
void serviceSound(){
  if(!playing)return;
  uint16_t ms=millis()-startMs;
  if(ms==age)return;
  age=ms;
  uint16_t count=0;
  switch(playing){
    case WHEEL: if(ms<4)count=2400+ms*740;break;
    case POP: if(ms<23)count=620+ms*270;break;
    case METAL: if(ms<47)count=440+((ms*79+road)&511);break;
    case THUD: if(ms<30)count=2100+ms*280;break;
    case CRASH: if(ms<90)count=990+((ms*359)&4095);break;
  }
  if(count){TCNT3=0;piezo.tone(count);}
  else{piezo.noTone();playing=0;}
}
// Use the library's normal boot sequence and logo. Its 88x16 bitmap
// never needs horizontal clipping or the generic bitmap drawing modes.
void drawBootLogo(int16_t top){
  const uint8_t *src=device.arduboy_logo;
  for(uint8_t row=0;row<2;row++,top+=8)
    for(uint8_t x=20;x<108;x++){
      uint8_t bits=readByte(src++);
      for(uint8_t y=top;bits;bits>>=1,y++)if(bits&1)dot(x,y);
    }
}
void setup(){
  device.beginDoFirst();
  pixels=device.getBuffer();
  device.bootLogoShell(drawBootLogo);
  device.waitNoButtons();
  piezo.begin();
  device.setFrameRate(30);
}
void loop(){
  serviceSound();
  if(!device.nextFrame()) return;
  uint8_t k=device.buttonsState();
  if(frame(!!(k&A_BUTTON) | (!!(k&B_BUTTON)<<1) | (!!(k&LEFT_BUTTON)<<2) | (!!(k&RIGHT_BUTTON)<<3) | (!!(k&UP_BUTTON)<<4) | (!!(k&DOWN_BUTTON)<<5)))device.display();
  if(mode!=RIDE || muted){piezo.noTone();playing=0;}
  else if(soundEvent() && device.audio.enabled()){
    playing=effect;startMs=millis();age=255;serviceSound();
  }
}
