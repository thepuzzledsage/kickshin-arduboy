#pragma once
// Unit rider mass, pixels and seconds. Integrate the restoring force over
// an active leg extension. The rider supplies this work on each push.
struct Motion {
  float forward, rise, height, fraction;
  void reset(){ forward=60; rise=height=fraction=0; }
  // C++11 constexpr recursion keeps the original 16-sample order and
  // precision while evaluating the fixed pushes at build time.
  static constexpr float force(Suspension sample){
    return -sample.spring()+sample.pressure()-320.f;
  }
  static constexpr float integrate(float dx,int i=0,float sum=0){
    return i==16?sum*dx:integrate(dx,i+1,sum+force({(i+.5f)*dx,0}));
  }
  static constexpr float launchSpeed(float energy,int n=5,float v=80){
    return n?launchSpeed(energy,n-1,.5f*(v+2*energy/v)):v;
  }
  // Keep one shared Newton loop for takeoff, curve speed and landing.
  __attribute__((noinline)) static float speedFromEnergy(float energy){
    // Newton iteration for sqrt(2E) over the launch energy range.
    float v=80;
    for(int i=0;i<5;i++)v=.5f*(v+2*energy/v);
    return v;
  }
  enum Push { STREET, RAIL_JUMP, BANK_JUMP, RAIL_EXIT };
  void launch(Push push){
    constexpr float work=integrate(6.5f/16);
    constexpr float share=.06f;
    constexpr float street=launchSpeed(work*(1-share));
    constexpr float rail=launchSpeed(integrate(6.f/16));
    constexpr float bank=launchSpeed(integrate(4.f/16));
    constexpr float exitSpeed=launchSpeed(integrate(3.3f/16));
    if(push!=STREET){rise=push==RAIL_JUMP?rail:push==BANK_JUMP?bank:exitSpeed;return;}
    rise=street;
    float purchase=1-forward/90;
    if(purchase>0)
      forward=speedFromEnergy(.5f*forward*forward+work*share*purchase);
  }
  int travel(bool rail){
    float before=forward;
    // Kinetic friction acts on the truck only. No airborne drag.
    if(rail){
      forward-=3.f/30;
      if(forward<0)forward=0;
    }
    fraction+=(before+forward)/60;
    int pixelsMoved=int(fraction);
    fraction-=pixelsMoved;
    return pixelsMoved;
  }
  static float gravity(bool slam){return slam?675.f:225.f;}
  void fly(bool slam=false){
    // Constant acceleration at 30 Hz. Use the same g for impact energy.
    float dv=gravity(slam)/30;
    height+=(rise-.5f*dv)/30;
    rise-=dv;
  }
};
