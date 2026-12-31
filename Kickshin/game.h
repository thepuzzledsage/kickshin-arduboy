#pragma once
#include <stdint.h>
#include "revision.h"
#ifdef __AVR__
uint8_t *pixels;
#define READ(p) pgm_read_word(p)
#define TEXT(s) PSTR(s)
#define LETTER(p) ((char)pgm_read_byte(p))
#else
#define PROGMEM
#define READ(p) (*(p))
#define TEXT(s) s
#define LETTER(p) (*(p))
uint8_t pixels[1024];
#endif

void dot(uint8_t x,uint8_t y,bool ink=true){
  if((unsigned)x>=128 || (unsigned)y>=64)return;
  uint8_t &b=pixels[x+128*(y>>3)], m=1<<(y&7);
  if(ink)b|=m; else b&=~m;
}
void box(uint8_t x,uint8_t y,uint8_t w,uint8_t h,bool ink=true){
  for(uint8_t i=0;i<w;i++)for(uint8_t j=0;j<h;j++)dot(x+i,y+j,ink);
}
// Glyphs aligned to the bottom display page, preserving the pavement at y=56.
const uint8_t tickerColumns[] PROGMEM={0,0,0,120,20,120,124,84,40,122,68,68,124,68,56,124,84,84,124,20,20,124,68,116,124,16,124,68,124,68,96,64,124,124,16,108,124,64,64,124,24,124,124,56,124,56,68,56,124,20,28,56,100,120,124,20,104,92,84,116,4,124,4,124,64,124,60,64,60,124,48,124,108,16,108,12,112,12,100,84,76,0,64,0,0,192,0,0,12,0,0,92,0,4,84,12,12,0,12,16,16,16};

// Every menu label uses the same uppercase glyphs as the ticker.
void label(uint8_t x,uint8_t y,const char *s,uint8_t size=1,bool ink=true){
  while(char c=LETTER(s)){
    ++s;
    if(c!=' '){
      for(uint8_t i=0;i<3;i++){
        uint8_t bits=LETTER(tickerColumns+3*(c-'A'+1)+i);
        for(uint8_t j=0;j<5;j++,bits>>=1)
          if(bits&4)box(x+i*size,y+j*size,size,size,ink);
      }
    }
    x+=4*size;
  }
}
enum Mode : uint8_t {TITLE,RIDE,PAUSE,SELECT_SPOT,COMPLETE,OUT};
enum Kind : uint8_t {RAIL=0,SLOPE=8,CONE,GAP,STAIRS,VAULT,FLYBY,FINISH};
Mode mode;
Kind kind;
#include "story.h"
#include "graphics.h"
uint16_t road,storyTime,storyLength;
uint8_t spot,courseIndex;
const uint8_t *story;
const char names[5][10] PROGMEM={"PALACE","CANYON","PINES","ROOFTOPS","CURFEW"};

uint8_t readByte(const uint8_t *p){
#ifdef __AVR__
  return pgm_read_byte(p);
#else
  return *p;
#endif
}
// Decode one 128-byte page or one 100-byte pose. A repeat copies
// from the previous byte, while longer references carry their distance.
void decodeBlock(uint16_t offset,uint8_t *dest,uint8_t count){
  const uint8_t *src=graphics+offset;
  uint8_t *end=dest+count;
  while(dest<end){
    uint8_t op=readByte(src++);
    if(op>=145 && op<=160){
      uint8_t n=op-143;
      do{*dest++=0;}while(--n);
      continue;
    }
    if(op==161)op=readByte(src++);
    else if(op==188){dest+=readByte(src++);continue;}
    else if(op>161 && op<188){
      uint8_t back=1;
      if(op>175){back=readByte(src++);op-=173;}
      else op-=160;
      do{*dest=*(dest-back);++dest;}while(--op);
      continue;
    }
    *dest++=op;
  }
}
void unpack(uint8_t id,uint8_t *dest,uint8_t count=128){
  uint16_t offset=READ(offsets+id);
  uint8_t base=offset>>12;
  if(base)decodeBlock(READ(offsets+23+base),dest,count);
  decodeBlock(offset&4095,dest,count);
}
// Three 18-beat sections. C cone, R rail, G gap, B vault, S stairs,
// L sloped rail, V visitor. T raised pair, F floating pair, H three rails.
// D and P add a downhill landing to a flat rail or a floating pair.
// J ends a triple with a continuous ride-out. H leaves an open drop.
// K adds a separate downhill landing across a gap after the third rail.
// Each digit adds four pixels of clear approach to the corresponding beat.
// Lowercase ground items repeat once. Bit 7 stores the repeat flag.
// Pack each beat at compile time. Low nibble 0..7 encodes rails
// (5 is the detached triple exit), 8..14 the remaining obstacle types.
constexpr uint8_t itemCode(char c){
  return c=='R'?0:c=='T'?1:c=='F'?2:c=='H'?3:c=='D'?4:c=='P'?6:c=='J'?7:c=='K'?5:
         c=='L'?SLOPE:c=='C'?CONE:c=='G'?GAP:c=='S'?STAIRS:
         c=='B'?VAULT:c=='V'?FLYBY:FINISH;
}
constexpr uint8_t beat(char item,char delay){
  return (item>='a'?128|itemCode(item-'a'+'A'):itemCode(item)) | ((delay-'0')<<4);
}
struct Line {
  uint8_t data[18];
  constexpr Line(const char (&a)[19],const char (&b)[19]):data{
    beat(a[0],b[0]),beat(a[1],b[1]),beat(a[2],b[2]),beat(a[3],b[3]),
    beat(a[4],b[4]),beat(a[5],b[5]),beat(a[6],b[6]),beat(a[7],b[7]),
    beat(a[8],b[8]),beat(a[9],b[9]),beat(a[10],b[10]),beat(a[11],b[11]),
    beat(a[12],b[12]),beat(a[13],b[13]),beat(a[14],b[14]),beat(a[15],b[15]),beat(a[16],b[16]),beat(a[17],b[17])}{}
};
constexpr Line lines[5][3] PROGMEM={
  // Palace opens with a cone, two vaults and a grind before the saucer.
  {{"CbRVcJgVSLVDHcKVgT","001010001301010003"},{"bHTVcGKRVsJscPVLbT","002002300020200123"},{"csHVTLVgsVKbCRVFcG","023023002002100000"}},
  // Canyon pairs broken ground between grinds.
  {{"RgcJVLgTVgKVLbFsGV","001106660540552220"},{"cgVFKgVgDCVHLgHsCV","060210001501035100"},{"LgbVJcLVgKVgPLsVCH","420064200002154022"}},
  // Pines alternates stair runs and vaults on rolling banks.
  {{"gcDVJsCTVKbVLbRHVs","010032220020332302"},{"bsVHLPSgVKcVRLbVGF","230102110310132020"},{"cbLsVKTbVsVcHgVCSJ","313200320202330013"}},
  // Rooftops breaks longer transfer runs with quick jumps.
  {{"TgsJVbDgVCKLVsFHVg","010103110301021003"},{"sHgFVcTLVgRVPcKVLb","010202210310010002"},{"JgVTHsLVgKFcVbLVsF","030110101022031001"}},
  // Curfew. Night run with visitors from all four spots.
  {{"cTVgsJVbDgVHscVKbV","020222023002000000"},{"gHVsbFVgKVcPLsVbJc","020331003000010331"},{"sJVgcHVbTVsHcgVbVK","200302003010300203"}}
};
uint8_t route,repeatGap,runUp,railPath,cleared;
uint8_t rampStart,slideAge;
bool cleanSlide;
int entrySquare;
float boost,carry;
// Each pair gives the length and toe position relative to its rail.
// The same parabola reaches a taller lip when extended uphill.
struct Ramp {uint8_t length,toe;};
const Ramp ramps[5][2] PROGMEM={
  {{36,119},{46,198}}, // Palace
  {{40,124},{56,202}}, // Canyon
  {{44,123},{52,201}}, // Pines
  {{48,121},{58,201}}, // Rooftops
  {{40,124},{56,202}} // Curfew
};
uint8_t rampLength;
bool rideOut(){return rampStart==186;}
bool gapLanding(){return rampStart>186;}
void nextObstacle(){
  if(courseIndex==18){courseIndex=0;++route;}
  repeatGap=railPath=rampStart=slideAge=0;
  if(route==3){kind=FINISH;runUp=24;return;}
  uint8_t code=readByte(&lines[spot][route].data[courseIndex]);
  runUp=(code&0x70)>>2;
  // Open with two distinct jumps. Late pairs leave only a short roll
  // between landing and the next pop. Delay digits break up the rhythm.
  if(code&128)repeatGap=96-8*route+runUp;
  code&=15;
  if(code>=8){kind=Kind(code);return;}
  kind=RAIL;
  // At cruise speed the full pop reaches the lip around frame 26.
  // The faster last section needs another eight pixels of runway.
  if(code==5){
    railPath=3;
    rampStart=224+route*4;
    rampLength=54;
    return;
  }
  railPath=code&3;
  if(code&4){
    if(railPath==3){rampStart=186;rampLength=64;return;}
    const Ramp &bank=ramps[spot][railPath>>1];
    rampLength=readByte(&bank.length);
    rampStart=readByte(&bank.toe)-rampLength;
  }
}
uint8_t gapWidth(){
  // Canyon alternates short and long crossings. Roofs have wide seams.
  if(spot==1)return courseIndex==1 || courseIndex>6?18:30;
  return spot==3?28:23;
}
// Line endings and live-report boundaries share the space context,
// so a saved headline needs only its starting bit offset.
uint8_t previousGlyph;
uint8_t nextGlyph(const uint8_t *source,uint16_t &bit){
  uint8_t node=readByte(roots+previousGlyph);
  do{
    uint8_t branch=(readByte(source+(bit>>3))>>(bit&7))&1;
    ++bit;
    node=readByte(decodeTree+2*node+branch);
  }while(node<128);
  return previousGlyph=node-128;
}
int obstacle,height16;
uint8_t riderX;
// Fold world distance into a bank, a level crest and a return ramp.
// Use the same height field for both wheel contact and drawing.
uint8_t lift(uint8_t x){
  uint8_t d=road+x+spot*53;
  if(spot==2)d*=2; // two rolling hills
  if(d>=128)d=255-d;
  if(spot==1)d=127-d; // start on a mesa and descend
  if(spot==2)return d/24;
  if(spot==3){ // low terrace, landing, upper roof
    if(d<30)return 0;
    if(d<54)return (d-30)/8;
    if(d<90)return 3;
    return d<100?4:5;
  }
  if(d<26)return 0;
  if(d>=76)return 5;
  return (d-26)/10+1;
}
// A parabola with a horizontal tangent at the toe. Keep the unrounded
// square for energy calculations and round only for pixel contact.
uint8_t bankHeight(uint8_t distance,uint8_t toe){
  uint8_t u=rampLength-distance;
  if(rideOut()){
    // Two parabolas meet at the midpoint with matching slopes.
    // Horizontal tangents at the truck exit and at pavement level.
    uint8_t t=distance<32?distance:u;
    uint8_t change=(t*t*(30-toe)+1024)>>11;
    return distance<32?30-change:toe+change;
  }
  return toe+((u*u+64)>>7);
}
uint8_t bankHeight(uint8_t distance){
  return bankHeight(distance,lift(obstacle+rampStart+rampLength));
}
#include "extras.h"

// Allow for the 25-pixel sprite and its one-pixel outline.
constexpr int leftLimit=13, rightLimit=114;
#include "suspension.h"
#include "motion.h"
Motion motion;
Suspension legs;
uint8_t lastKeys,grindAge,timer;
__attribute__((noinline)) uint8_t railHeight(uint8_t distance){return kind==SLOPE?16-distance/6:14;}
// The lower step needs six more pixels for a full-strength late pop
// at 90 px/s. The floating rail keeps its original ramp exit.
constexpr int upperStart=68,lastStart=134;
uint8_t railWidth(uint8_t height){return height==19?52:46;}
uint8_t upperHeight(){return railPath==2?30:19;}
bool pairedRail(){return kind==RAIL && railPath;}
bool grinding,rode;
uint8_t transfer;

void resetRider(){
  motion.reset();legs.reset();
  motion.height=lift(riderX);
  height16=timer=0;
}
// Each bit records a distinct clear within this obstacle group.
enum Move : uint8_t {NONE,KICK,HEEL,WRAP};
uint8_t moveId,airAge,earned,lives,flash,standAge;
bool five,slam,missed;
// One byte covers every attainable award on a course (checked in test.cpp).
uint8_t score,best[2][5];
uint8_t stars;
constexpr uint8_t goal=80;
bool unlocked(){return (stars&15)==15;}
void award(uint8_t bit){
  if(earned&bit)return;
  earned|=bit;score++;flash=7;
  if(score>best[five][spot])best[five][spot]=score;
}
// Rear truck ejecta. Vertical position and velocity use quarter pixels.
// Each spark keeps its launch height independent of subsequent rider motion.
struct Spark {
  uint8_t x,y,life,drift;
  int8_t vy;
};
Spark sparks[3];
uint8_t sparkSeed,sparkWait;
void stepSparks(uint8_t travel,uint8_t surface){
  bool emit=grinding && (!grindAge || !sparkWait);
  if(sparkWait)--sparkWait;
  for(auto &s:sparks){
    if(s.life){
      s.x-=travel+(s.drift & s.life);
      s.y+=s.vy;
      s.vy+=2;
      --s.life;
    }
    if(emit && !s.life){
      // Separate full-period byte generator, advanced only at emission.
      sparkSeed=sparkSeed*109+89;
      uint8_t speed=4+(sparkSeed>>6);
      s.x=riderX-9;
      s.y=(51-surface)*4;
      s.vy=-speed;
      s.life=speed+1;
      s.drift=(sparkSeed>>5)&1;
      sparkWait=1+((sparkSeed>>3)%3);
      emit=false;
    }
  }
}
void startRun(){
  for(auto &s:sparks)s.life=0;
  lives=5;score=earned=moveId=flash=0;
  missed=slam=false;
  news=News{};storyTime=0;newsDelay=37;
  visible=saved[spot];remaining=0;
  news.bit=visible;previousGlyph=0;
  boost=carry=0;visitorTick=0;mode=RIDE;riderX=28;obstacle=122;
  road=0;resetRider();
  story=(const uint8_t *)READ(feeds+spot);storyLength=READ(lengths+spot);
  jumpQueue=crouchAge=restAge=streak=standAge=0;
  transfer=rode=grinding=false;route=hover=0;
  grindAge=courseIndex=0;nextObstacle();
}
int8_t bailDirection;
void bail(){
  for(auto &s:sparks)s.life=0;
  bailDirection=riderX>=49?-1:1;
  timer=1;effect=CRASH;
  missed=true;slam=false;moveId=0;
  if(five && lives)--lives;
  grinding=false;standAge=streak=crouchAge=restAge=jumpQueue=0;
  if(kind==VAULT)report(vaultReport);
  else if(kind==STAIRS)report(stairsReport);
  else if(kind==GAP)report(gapReport);
  else report(bailReport);
}
void update(uint8_t press,uint8_t held=0){
  effect=QUIET;
  if(mode==TITLE){if(press&16)five=!five;if(press&3){muted=!(press&1);mode=SELECT_SPOT;}return;}
  if(mode==SELECT_SPOT){
    if(press&2){mode=TITLE;return;}
    if(spot==4){
      if(press&60)spot=3;
      else if(press&1)startRun();
      return;
    }
    if(unlocked() && (press&32) && spot>=2){spot=4;return;}
    if(press&12)spot^=1;
    if(press&48)spot^=2;
    if(press&1)startRun();
    return;
  }
  if(mode==COMPLETE || mode==OUT){
    if(press&2)mode=SELECT_SPOT;
    else if(press&33){
      if(mode==COMPLETE && (press&1)){
        if(spot==4){spot=0;mode=SELECT_SPOT;return;}
        spot=unlocked()?4:(spot+1)&3;
      }
      startRun();
    }
    return;
  }
  if(mode==PAUSE){
    if(press&1)mode=SELECT_SPOT;
    else if(press&2)mode=RIDE;
    else if(press&16)muted=!muted;
    return;
  }
  if(press&2){mode=PAUSE;return;}
  if(flash)--flash;
  ++visitorTick;
  rollNews();
  if(timer){
    timer++;
    if(timer==10 || timer==17)effect=THUD;
    if(timer<19){road+=2;obstacle-=2;}
    else if(kind==FLYBY)obstacle-=4;
    // Follow the board during pickup. Scroll the whole scene so the
    // next approach is readable even after a crash at the right edge.
    if(timer>=32 && riderX+bailDirection*36>37){
      riderX-=2;road+=2;obstacle-=2;
    }
    if(timer>=54){
      if(five && !lives){mode=OUT;timer=0;resetRider();return;}
      riderX+=bailDirection*36;obstacle=-56-repeatGap;resetRider();
    }
    return;
  }
  bool airborne=height16 && !grinding && !slideAge;
  if(press&1){
    uint8_t dir=held&60;
    if(airborne && dir){
      // A trick press never leaks into the normal landing buffer.
      jumpQueue=0;
      if(!slam && !moveId && (dir==4 || dir==8 || dir==16)){
        moveId=dir==4?KICK:dir==8?HEEL:WRAP;
        airAge=0;
      }
    }else jumpQueue=5;
  }
  if(moveId && airAge<16)++airAge;
  // A fresh Down input plants the deck. Holding a crouch off a lip is safe.
  if(airborne && !slam && (press&32)){
    slam=true;jumpQueue=0;
    if(motion.rise>0)motion.rise=0;
  }
  if(jumpQueue && (!height16 || grinding || slideAge)){
    effect=POP;jumpQueue=0;slam=false;
    // Every grind gets the same immediate pop. Airborne, transfer
    // only marks eligibility. The rear truck determines the landing.
    transfer=grinding && pairedRail();
    motion.launch(grinding?Motion::RAIL_JUMP:slideAge?Motion::BANK_JUMP:Motion::STREET);
    slideAge=0;
    grinding=false;legs.reset();
  }
  if(jumpQueue)jumpQueue--;
  uint8_t travel=motion.travel(grinding);
  // Integrate the extra horizontal velocity independently of cruising.
  // At the right edge move the road instead so no distance is lost.
  if(boost>0){
    carry+=boost/30;
    uint8_t push=uint8_t(carry);
    carry-=push;
    // Scroll the extra distance once the skater has room behind him.
    if(railPath==3 && riderX>=40)travel+=push;
    else riderX+=push;
    if(riderX>rightLimit){travel+=riderX-rightLimit;riderX=rightLimit;}
    if(!slideAge)boost=boost>5?boost-5:0;
  }
  road+=travel;
  if(kind==FLYBY)advanceVisitor(travel);
  else obstacle-=travel;
  // Keep the rear truck fixed on rails. On the curve the rider can
  // still lean against the push, with half the normal steering rate.
  if(!grinding){
    int8_t direction=!!(held&8)-!!(held&4);
    riderX+=(slideAge?1:2)*direction;
    if(riderX<leftLimit)riderX=leftLimit;
    if(riderX>rightLimit)riderX=rightLimit;
  }
  int offset=obstacle-riderX;
  bool overRail=(kind==RAIL || kind==SLOPE) && offset<=-6 && offset>=-59;
  int truck=-offset-6;
  bool last=railPath==3 && truck>=lastStart;
  uint8_t target=last?lastStart:upperStart;
  uint8_t level=last?30:upperHeight();
  bool upper=transfer && truck>=target && truck<target+railWidth(level);
  overRail|=upper;
  uint8_t ground=lift(riderX);
  uint8_t surface=upper?level:overRail?railHeight(truck):0;
  int down=-offset-rampStart;
  bool overBank=rampStart && down>=0 && down<rampLength;
  uint8_t bank=overBank?bankHeight(down):ground;
  bool joining=grinding && transfer==2 && rideOut() && overBank;
  if(joining){
    grinding=false;transfer=0;slideAge=1;cleanSlide=true;
    entrySquare=30*128;carry=boost=0;motion.rise=0;legs.reset();
  }
  if(slideAge){
    // Height in 1/128 px and slope in 1/64. Convert the drop into kinetic
    // energy (g=225 px/s^2), then project tangent speed onto x.
    uint8_t u=overBank?rampLength-down:0;
    int sq=u*u;
    int slopeSquare=sq;
    if(rideOut()){
      sq=128*bank;
      uint8_t tangent=overBank?((down<32?down:u)*(30-lift(obstacle+rampStart+rampLength))>>4):0;
      slopeSquare=tangent*tangent;
    }
    float e=.5f*motion.forward*motion.forward+(225.f/128)*(entrySquare-sq);
    float vx=Motion::speedFromEnergy(e/(1+slopeSquare/4096.f));
    boost=vx>motion.forward?vx-motion.forward:0;
    if(bank>ground){
      motion.height=bank;
      if(!joining && slideAge<255)++slideAge;
    }else{
      slideAge=0;
      if(down<0){motion.rise=-1;boost=0;}
      else{motion.height=ground;height16=0;legs.reset();}
    }
  }
  if(grinding && !overRail){
    grinding=false;motion.launch(Motion::RAIL_EXIT);
    legs.reset();effect=POP;
  }
  if(!slideAge && !grinding && (height16 || motion.rise>0)){
    float before=motion.height;
    motion.fly(slam);
    bool lock=overRail && before>=surface && motion.height<=surface;
    bool land=bank>ground && before>=bank && motion.height<=bank && motion.rise<0;
    if(lock || land || motion.height<=ground){
      // Resolve contact at the plane, excluding the overshoot.
      float plane=lock?surface:land?bank:ground;
      float energy=.5f*motion.rise*motion.rise-Motion::gravity(slam)*(plane-motion.height);
      legs.contact(-Motion::speedFromEnergy(energy));
      motion.height=plane;motion.rise=0;
      grinding=lock;grindAge=0;
      if(land){
        slideAge=1;cleanSlide=down*2<rampLength;
        uint8_t u=rampLength-down;
        entrySquare=rideOut()?128*bank:u*u;carry=boost=0;
      }
      transfer=lock && upper?(last?2:1):0;
      if(lock){
        rode=true;
        award(1<<transfer);
      }
      effect=lock?METAL:THUD;
      if(lock && ++streak==3){
        report(railReport);
        streak=0;
      }
    }
  }else if(grinding){
    motion.height=surface;grindAge++;
    if(!(grindAge%3))effect=METAL;
  }else if(!slideAge)motion.height=ground;
  int absolute16=int(motion.height*16+.5f);
  height16=absolute16-16*ground;
  if(!height16 && motion.rise)height16=1;
  stepSparks(travel,surface);
  legs.step();
  // Switch targets after the widest hazard clears the rear wheels.
  if(repeatGap && offset< -40)offset+=repeatGap;
  int clearance=absolute16-16*lift(riderX+offset+4);
  // Each visitor gets an empty stretch of road. Duck until its tail clears.
  if(kind==FLYBY && offset<=2 && offset>=-17 &&
     visitorY()+9>=52-int(motion.height)-((held&32)&&!height16?17:25)){bail();return;}
  if(kind==CONE && offset<=6 && offset>=-12 && clearance<144){bail();return;}
  if(kind==GAP && offset<=0 && offset>-int(gapWidth()) && !height16){bail();return;}
  // Test the raised obstacles against the inside of the wheels.
  // The curved tips of the deck may overhang either lip.
  if(kind==VAULT && offset<=2 && offset>=-24 && clearance<128){bail();return;}
  if(kind==STAIRS && offset<=2 && offset>=-24 && clearance<(offset>-4?48:offset>-10?96:offset>-16?144:192)){bail();return;}
  if(slideAge==1 && cleanSlide)award(8);
  if(moveId && (!height16 || grinding || slideAge)){
    if(airAge>=12){
      award(16);
      report(moveId==KICK?kickReport:moveId==HEEL?heelReport:wrapReport);
    }
    moveId=0;
  }
  if(slam && (!height16 || grinding || slideAge)){
    slam=false;award(32);report(slamReport);
  }
  if(!missed && kind>=CONE && kind<=FLYBY){
    int passed=riderX-obstacle;
    int end=kind==CONE?13:kind==GAP?gapWidth():kind==FLYBY?18:25;
    if(passed>=end)award(1);
    if(repeatGap && passed>=repeatGap+end)award(2);
  }
  if(!height16 && !effect && ((road&31)<travel))effect=WHEEL;
  if((!height16 || grinding || slideAge) && (held&32)){
    if(crouchAge<250)crouchAge++;
    if(crouchAge==36)report(duckReport);
    standAge=3;
  }else{
    crouchAge=0;
    if(height16 && !grinding)standAge=0;
    else if(standAge)--standAge;
  }
  if(!height16 && !held && !legs.bend && offset < -27)restAge++;
  else restAge=0;
  // Let the last visible pixel leave before cueing the next approach.
  if(kind==FINISH){
    if(obstacle< -23 && !height16){
      saved[spot]=visible;mode=COMPLETE;cleared|=1<<spot;
      if(score>=goal)stars|=1<<spot;
    }
    return;
  }
  // Detached curves end beyond pixel 255. Keep the full offset.
  int tail=pairedRail()?(railPath==3?lastStart:upperStart)+railWidth(railPath==3?30:upperHeight()):(kind==RAIL || kind==SLOPE)?55:kind==CONE?12:kind==FLYBY?22:32;
  if(rampStart)tail=rampStart+rampLength;
  if(obstacle< -tail-repeatGap){
    if((kind==SLOPE || kind==RAIL) && !rode)streak=0;
    transfer=rode=false;
    earned=0;missed=false;
    ++courseIndex;
    nextObstacle();
    // Restore cruising pace between features after long grinds.
    uint8_t pace=64+route*6;
    if(motion.forward<pace)motion.forward=pace;
    obstacle=kind==FLYBY?156:128+runUp;
    hover=0;
  }
}
void courtyard(){
  // Four pages of distant scenery above a clear strip for the rail.
  // On Rooftops move the windows above the upper rail. Use the blank
  // page for unpacking so the skyline stays fixed across both routes.
  uint8_t *pageData=spot>=3?pixels+512:pixels;
  for(uint8_t page=0;page<4;page++){
    unpack((spot==4?60:4*spot)+page,pageData);
    uint8_t *dest=pixels+128*(page+(spot<3));
    uint8_t shift=road>>5;
    for(uint8_t x=0;x<128;x++)dest[x]=pageData[(x+shift)&127];
  }
  for(uint8_t x=0;x<128;x++){
    pageData[x]=0;
    uint8_t h=lift(x);
    pixels[768+x]=0x60>>h;
    if(!((road+x)&31))box(x,55-h,1,2);
  }
}

// Choose the visible cel before doing any lower-priority pose math.
uint8_t riderPose(uint8_t x){
  if(timer)return timer<7?14:timer<14?15:timer<32?16:timer<46?17:4;
  if(slideAge){
    uint8_t remaining=rampStart+rampLength+obstacle-x;
    if(rideOut() && remaining>36)return remaining>56?9:remaining>46?19:18;
    return remaining>28?18:remaining>19?19:remaining>10?20:crouchAge?11:9;
  }
  if(slam && (!moveId || airAge>12))return 21;
  if(moveId && airAge<=12){
    if(moveId==WRAP)return 26+(airAge-1)/2;
    uint8_t phase=(airAge-1)/3;
    return (moveId==KICK?22:32)+phase;
  }
  // The controls react immediately. Drop straight to the full tuck
  // under a close visitor so the cap stays below the actual hazard.
  if(standAge && crouchAge<3 && !(kind==FLYBY && obstacle-riderX<11 && obstacle-riderX>=-21))
    return grinding?43:42;
  if(crouchAge)return grinding?12:11;
  if(restAge>=2 && restAge<12)return 13;
  if(grinding){
    int end=transfer?(transfer==2?lastStart:upperStart)+railWidth(transfer==2?30:upperHeight()):54;
    if(!grindAge || x-obstacle>=end-1)return 5;
    return legs.bend>=2.25f?6:legs.bend>=0.8f?10:grindAge<14?7:8;
  }
  if(!height16)return legs.bend>=3.f?4:legs.bend>=1.f?9:0;
  // At 30 Hz the two 22.5 px/s bands each last three frames.
  return motion.rise>=61.875f?1:motion.rise>=39.375f?40:
         motion.rise<=-50.625f?3:motion.rise<=-28.125f?41:2;
}
void skater(uint8_t x,uint8_t y){
  uint8_t pose=riderPose(x);
  uint8_t planes[100];
  unpack(24+pose,planes,100);
  // Merge each column with its neighbors to form the ink and
  // one-pixel outline directly into five screen pages per column.
  // Clip above the display after computing the outline and carry bits.
  uint8_t shift=(y+5)&7;
  int8_t first=((y+5)>>3)-4;
  // A pair of adjacent bytes gives one aligned display byte. Carry the
  // vertical outline across page boundaries, including the last wheel.
  for(uint8_t col=0;col<27;col++){
    uint8_t ink=0,edge=0,carry=0;
    for(uint8_t page=0;page<5;page++){
      uint8_t next=0,rim=0;
      if(page<4){
        const uint8_t *row=planes+25*page;
        if(col && col<=25)next=row[col-1];
        rim=next;
        if(col<25)rim|=row[col];
        if(col>=2)rim|=row[col-2];
        if(page==3 && !grinding && !slideAge && !moveId && !slam)rim&=7;
      }
      uint16_t pair=edge|(uint16_t(rim)<<8);
      uint16_t mask=pair|(pair<<1)|(pair>>1)|carry;
      uint16_t white=ink|(uint16_t(next)<<8);
      int8_t screenPage=first+page;
      if(screenPage>=0){
        uint8_t &dst=pixels[128*screenPage+x-13+col];
        dst=(dst & ~(mask>>(8-shift))) | (white>>(8-shift));
        // A page-aligned top outline falls into the preceding byte.
        if(!shift && page && screenPage && (rim&1) && !(ink&128))
          pixels[128*(screenPage-1)+x-13+col]&=127;
      }
      carry=edge>>7;edge=rim;ink=next;
    }
  }
  if(grinding){dot(x-6,y-1);dot(x-6,y);}
}
void upperRail(int start,uint8_t height){
  uint8_t upperWidth=railWidth(height);
  if(start>=130 || start< -upperWidth-2)return;
  uint8_t top=52-height;
  box(start-2,top-2,upperWidth+4,6,false);
  box(start,top,upperWidth,2);
  for(uint8_t i=3;i<=upperWidth-4;i+=upperWidth-7){
    uint8_t post=start+i;
    box(post-1,top+2,4,5,false);
    box(post,top+2,2,height==30?3:51-top-lift(post));
  }
}
__attribute__((noinline)) void drawObstacle(int pos){
  if(pos>=129 || (repeatGap && pos< -32))return;
  // Off-screen x values wrap to 128..255 and are clipped by dot().
  uint8_t x=pos;
  uint8_t base=53-lift(x+4);
  if(kind==CONE){
    // Keep a one-pixel outline around the stepped cone, leaving scenery visible.
    box(x+3,base-10,3,3,false);
    box(x+2,base-7,5,3,false);
    box(x+1,base-4,7,1,false);
    box(x-1,base-3,11,3,false);
    for(uint8_t i=0;i<9;i++)box(x+4-i/3,base-9+i,1+2*(i/3),1,i!=5);
    box(x,base-2,9,2);
  }else if(kind==VAULT){
    // Solid vault with a padded lip and diagonal cutouts.
    box(x,base-9,23,2);
    for(uint8_t i=1;i<22;i++){
      box(x+i,base-6,1,59-lift(x+i)-base);
      for(uint8_t j=0;j<4;j++)if(((i+j)%6)<3)dot(x+i,base-6+j,false);
    }
  }else if(kind==STAIRS){
    for(uint8_t i=0;i<4;i++){
      uint8_t top=base-3*(i+1);
      box(x+6*i,top,6,1);
      box(x+6*i+5,top,1,53-lift(x+6*i+5)-top);
    }
  }else if(kind==SLOPE || kind==RAIL){
    if(obstacle>=-54){
      for(uint8_t i=0;i<54;i+=6){
        int top=52-railHeight(i);
        box(x+i,top-1,6,4,false);box(x+i,top,6,2);
      }
      for(uint8_t i=3;i<=50;i+=47){
        int post=54-railHeight(i);
        box(x+i,post,2,53-lift(x+i)-post);
      }
    }
    if(pairedRail()){
      upperRail(obstacle+upperStart,upperHeight());
      if(railPath==3)upperRail(obstacle+lastStart,30);
    }
    if(rampStart){
      int start=obstacle+rampStart;
      uint8_t toe=lift(start+rampLength);
      if(rideOut() && start>=0 && start<134){
        box(start-6,21,6,4,false);box(start-6,22,6,2);
      }
      for(uint8_t i=0;i<rampLength;i++){
        int px=start+i;
        if((unsigned)px>=128)continue;
        uint8_t y=53-bankHeight(i,toe);
        uint8_t floor=53-lift(px);
        if(y>=floor)continue;
        if(railPath==3){
          box(px,y-2,1,4,false);box(px,y-1,1,2);
          // Four posts follow the local pavement under each curve.
          uint8_t step=gapLanding()?10:12;
          if(i==0 || i==step || i==2*step || i==3*step){
            box(px-1,y+1,3,floor-y-1,false);
            box(px,y+1,1,floor-y);
          }
          continue;
        }
        box(px,y-1,1,floor-y+1,false);
        dot(px,y);dot(px,y+1);
        if(!i)box(px,y,1,floor-y);
        else for(uint8_t j=3+((-i-3)&3);j<floor-y;j+=4)dot(px,y+j);
      }
    }
  }else if(kind==FINISH){
    box(x-1,14,4,base-14,false);box(x,15,2,base-15);
    box(x+1,14,22,14,false);
    for(uint8_t i=0;i<5;i++)for(uint8_t j=0;j<3;j++)
      if(!((i+j)&1))box(x+2+4*i,15+4*j,4,4);
    for(uint8_t i=0;i<8;i++)box(x-7+2*i,base-1+(i&1),2,1,false);
  }else if(kind==GAP){
    uint8_t width=gapWidth();
    box(x,48,width,9,false);
    box(x-1,53-lift(x-1),1,4);box(x+width,53-lift(x+width),1,4);
  }
}
__attribute__((noinline)) void scene(){
  courtyard();
  surprise();
  drawObstacle(obstacle);
  if(repeatGap)drawObstacle(obstacle+repeatGap);
  drawStory();
  if(timer){
    const int8_t dir=bailDirection;
    uint8_t roll=timer<18?timer*2:36;
    uint8_t slide=timer<14?timer:timer<30?14:timer<46?14+(timer-30)*22/16:36;
    uint8_t body=riderX+dir*slide;
    if(timer<46){
      uint8_t bx=riderX+dir*roll;
      uint8_t by=timer<5?49-timer:timer<10?40+timer:50;
      by-=lift(bx);
      box(bx-8,by,17,1);dot(bx-9,by-1);dot(bx+9,by-1);
      box(bx-6,by+1,2,2);box(bx+5,by+1,2,2);
    }
    skater(body,(timer<7?48:52)-lift(body));
    if(timer<46){
      // The loose cap lands behind the skater, then comes up with the crouch.
      int t=timer<22?timer:22;
      int hx=riderX-dir*5-8,hy=28-t*(12-t)/10;
      if(timer>=31){
        int grab=timer-31;
        hx+=(body-4-hx)*grab/14;
        hy=50-grab*17/14;
      }
      stamp(CAP,hx,hy-lift(hx+5));
    }
    return;
  }
  uint8_t boardY=52-int(motion.height);
  skater(riderX,boardY);
  if(slideAge && cleanSlide && slideAge<=7){
    uint8_t sx=riderX-8-slideAge;
    uint8_t sy=boardY-4-slideAge/2;
    box(sx,sy,3,1);dot(sx-2,sy-2);dot(sx+4,sy-3);
    if(gapLanding()){
      // A short fan of wheel sparks trails a high catch.
      uint8_t dx=slideAge*2;
      box(sx-dx,sy-3,5,1);box(sx-dx+3,sy-6,3,1);
      dot(sx-dx+8,sy-8);
    }
  }
  // Cut a narrow outline into bright scenery before lighting the sparks.
  for(const auto &s:sparks)if(s.life && s.x<128 && s.vy>=-3)
    box(s.x-1,(s.y>>2)-1,3,3,false);
  for(const auto &s:sparks)if(s.life && s.x<128){
    dot(s.x,s.y>>2);
    if(s.vy<0)dot(s.x+1,s.y>>2);
  }

}
static const uint8_t digits[][3] PROGMEM={
    {31,17,31},{18,31,16},{29,21,23},{21,21,31},{7,4,31},
    {23,21,29},{31,21,29},{1,1,31},{31,21,31},{23,21,31}
  };
void digit(uint8_t x,uint8_t y,uint8_t d,bool ink){
  for(uint8_t u=0;u<3;u++){
    uint8_t bits=readByte(digits[d]+u);
    for(uint8_t v=0;v<5;v++)if(bits&(1<<v))dot(x+u,y+v,ink);
  }
}
void number(uint8_t x,uint8_t y,uint8_t value,bool ink=true){
  for(int i=2;i>=0;i--){
    digit(x+4*i,y,value%10,ink);
    value/=10;
  }
}
void revisionLabel(){
  const char *id=TEXT(CRUISE_REVISION);
  box(27,3,80,9,false);
  label(32,5,muted?TEXT("UP SOUND OFF"):TEXT("UP SOUND ON"));
  label(85,5,TEXT("R"));
  for(uint8_t i=1;LETTER(id+i);i++)digit(85+4*i,5,LETTER(id+i)-'0',true);
}
// 30 fps: 8 frames inverted, 7 normal, two cycles per second.
uint8_t blink;
void selector(){
  if(spot==4){
    for(uint8_t i=0;i<4;i++)unpack(60+i,pixels+128*i);
    box(0,33,128,17,blink<8);
    label(41,37,TEXT("CURFEW"),2,blink>=8);
    label(12,55,TEXT("UP SPOTS"),1);
    label(80,55,cleared&16?TEXT("A REPLAY"):TEXT("A START"));
    return;
  }
  // The four thumbnails end at y=54. Use the last page as scratch,
  // then replace it with the lower labels before presenting the frame.
  uint8_t *pageData=pixels+896;
  for(uint8_t i=0;i<4;i++){
    uint8_t x=64*(i&1),y=32*(i>>1);
    for(uint8_t v=0;v<21;v++){
      uint8_t sy=v*3/2;
      if(v==0 || v==6 || v==11 || v==16)unpack(i*4+sy/8,pageData);
      uint8_t mask=1<<(sy&7);
      for(uint8_t u=0;u<60;u++){
        if((pageData[u*2+4]|pageData[u*2+5])&mask)dot(x+2+u,y+2+v);
      }
    }
  }
  for(uint8_t j=0;j<128;j++)pageData[j]=0;
  for(uint8_t i=0;i<4;i++){
    uint8_t x=64*(i&1),y=32*(i>>1);
    bool active=i==spot;
    box(x,y,64,1);box(x,y+31,64,1);
    box(x,y,1,32);box(x+63,y,1,32);
    if(active)for(int j=0;j<3;j++)box(x+4+j,y+25+j,1,5-2*j);
    label(x+(i==3?16:i==2?22:20),y+25,names[i]);
    if(unlocked() && i>=2){
      box(x+27,y+16,11,8,false);
      box(x+32,y+17,1,5);
      for(uint8_t j=0;j<4;j++)box(x+29+j,y+19+j,7-2*j,1);
    }
    if(stars&(1<<i)){
      const uint8_t star[]={4,36,28,15,28,36,4};
      for(uint8_t j=0;j<7;j++)pixels[(y/8+3)*128+x+53+j]=star[j];
    }else if(cleared&(1<<i)){
      for(uint8_t j=0;j<5;j++)dot(x+55+j,y+28-j);
      dot(x+54,y+27);dot(x+53,y+26);
    }
    if(active && blink<8)
      for(uint8_t k=0;k<4;k++)
        for(uint8_t j=0;j<64;j++)pixels[(y/8+k)*128+x+j]^=255;
  }
}
extern "C" __attribute__((noinline)) bool frame(int keys){
  static bool initialized=false;
  Mode old=mode;uint8_t oldSpot=spot;
  uint8_t press=keys&~lastKeys;lastKeys=keys;
  static uint8_t fade;
  update(press,keys);
  // A fresh menu input can skip the dissolve. Holding Start never selects.
  if(old==TITLE && mode==SELECT_SPOT)fade=14;
  else if(press)fade=0;
  else if(fade){if(!--fade)blink=14;}
  if(mode==SELECT_SPOT){
    if(fade || old!=mode || oldSpot!=spot || ++blink==15)blink=0;
    else if(blink!=8)return false;
  }
  if(initialized && mode!=SELECT_SPOT && mode!=RIDE && mode==old && spot==oldSpot && !(press&16))return false;
  initialized=true;
  if(mode==SELECT_SPOT){
    for(int i=0;i<1024;i++)pixels[i]=0;
  }else if(mode!=TITLE){
    // The scenery and pavement overwrite five entire pages.
    for(int i=0;i<128;i++)pixels[640+i]=pixels[896+i]=0;
  }
  if(mode==TITLE || fade>8){
    for(uint8_t i=0;i<8;i++)unpack(16+i,pixels+128*i);
    box(0,0,five?60:40,8,false);
    label(1,1,five?TEXT("UP FIVE HEARTS"):TEXT("UP CRUISE"));
  }else if(mode==SELECT_SPOT){
    if(fade<7)selector();
  }
  else{
    scene();
    // The score and hearts fit in the ticker page. Preserve bit 0
    // (the pavement) and replace the seven rows underneath in one pass.
    uint8_t *hud=pixels+896;
    for(uint8_t x=0;x<(five?46:16);x++)
      hud[x]=(hud[x]&1)|(flash && x<13?0xfe:0);
    number(1,58,score,!flash);
    if(five)for(uint8_t i=0;i<lives;i++){
      uint8_t *h=hud+15+6*i;
      h[0]|=24;h[1]|=60;h[2]|=120;h[3]|=60;h[4]|=24;
    }
    if(mode!=RIDE){
      box(17,11,94,40,false);box(18,12,92,38);box(19,13,90,36,false);
      if(mode==COMPLETE || mode==OUT){
        for(uint8_t i=0;i<5 && mode==COMPLETE;i++){
          for(uint8_t j=0;j<2;j++){
            box(23+4*i+2*j,15+2*j,2,2);
            box(85+4*i+2*j,15+2*j,2,2);
          }
        }
        if(mode==OUT)label(40,15,TEXT("OUT OF HEARTS"));
        else label(spot==2?54:spot==3?48:52,15,spot==4?TEXT("LEGEND"):names[spot]);
        label(22,23,TEXT("SCORE"));
        number(45,23,score);label(67,23,TEXT("BEST"));number(88,23,best[five][spot]);
        if(mode==OUT)label(40,34,TEXT("A TRY AGAIN"));
        else{
          if(spot==4 || unlocked())
            label(spot==4?26:34,30,spot==4?TEXT("SKATE GOD CONFIRMED"):TEXT("CURFEW UNLOCKED"));
          else{
            if(stars&(1<<spot))label(23,30,TEXT("STAR EARNED"));
            else{
              label(23,30,TEXT("STAR AT"));
              digit(55,30,goal/10,true);digit(59,30,goal%10,true);
            }
            for(uint8_t i=0;i<4;i++){
              uint8_t x=74+8*i;
              if(stars&(1<<i)){
                box(x,31,5,2);box(x+2,30,1,4);
                dot(x+1,33);dot(x+3,33);dot(x,34);dot(x+4,34);
              }else box(x+1,33,3,1);
            }
          }
          label(24,37,spot==4?TEXT("A MAP    DOWN REPLAY"):unlocked()?TEXT("A CURFEW DOWN REPLAY"):TEXT("A NEXT   DOWN REPLAY"));
        }
        label(38,44,TEXT("B SPOT SELECT"));
        return true;
      }
      revisionLabel();
      for(uint8_t i=0;i<3;i++){
        box(26+26*i,45,24,2);
        uint8_t fill=i<route?24:i==route?courseIndex*4/3:0;
        box(26+26*i+fill,45,24-fill,1,false);
      }
      label(40,18,TEXT("PAUSED"),2);
      label(38,31,TEXT("B  RESUME"));
      label(38,39,TEXT("A  SPOT SELECT"));
    }
  }
  if(fade){
    // Nested 2x2 masks, two ticks per shade on the monochrome OLED.
    static const uint8_t masks[] PROGMEM={0x77,0xbb,0x55,0xaa,0x11,0x88,0,0};
    uint8_t i=(fade>7?14-fade:fade-1)&6;
    uint8_t a=LETTER(masks+i),b=LETTER(masks+i+1);
    for(int j=0;j<1024;j+=2){pixels[j]&=a;pixels[j+1]&=b;}
  }
  return true;
}


