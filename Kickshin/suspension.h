#pragma once
// Relative motion of the rider above a planted board. Positive is down.
// Unit mass, px, seconds. The pressure term models progressive resistance.
struct Suspension {
  float bend, speed;
  constexpr float spring() const { return -128.f*bend; }
  constexpr float volume() const { return 8.f-bend; }
  constexpr float pressure() const { return 320.f*8.f/volume(); }
  void reset(){ bend=speed=0; }
  void contact(float incoming){
    bend=0;
    speed=-incoming;
  }
  void step(){
    if(!bend && !speed)return;
    for(int i=0;i<8;i++){
      float force=spring()-(pressure()-320.f)-12.f*speed;
      speed+=force/240.f;
      bend+=speed/240.f;
      if(bend<=0){reset();break;}
      if(bend>=6){bend=6;speed=0;}
    }
  }
};
