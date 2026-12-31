#include "Kickshin/game.h"
// Ride the same approach on either path. No steering or midair corrections.
uint8_t riderInput(bool high){
  if(kind==FINISH)return 0;
  if(kind==FLYBY)return obstacle<riderX+37 && obstacle>=riderX-21?32:0;
  if(grinding && high && pairedRail()){
    if(transfer==2 && gapLanding() && riderX-obstacle>=169)return 1;
    if(!transfer && riderX-obstacle>=52)return 1;
    if(transfer==1 && railPath==3 && riderX-obstacle>=110)return 1;
  }
  float speed=motion.forward/30;
  int launch=(kind==RAIL || kind==SLOPE)?24+15*speed:
             kind==VAULT?20+12*speed:kind==STAIRS?17+12*speed:26+12*speed;
  launch+=riderX-28;
  int approach=obstacle+(obstacle-riderX< -40?repeatGap:0);
  return approach<=launch && approach>launch-3 && !height16;
}
extern "C" int test(){
  Suspension probe={1,0};
  if(probe.spring()!=-128)return 6;
  probe.bend=2;
  if(probe.spring()!=-256)return 7;
  probe.bend=4;
  if(probe.pressure()!=640 || probe.pressure()*probe.volume()!=2560)return 8;
  float previous=0;
  for(int hit=10;hit<=60;hit++){
    probe.contact(-hit*30.f/16);
    float peak=0;
    for(int n=0;n<20;n++){
      probe.step();
      if(probe.bend>peak)peak=probe.bend;
    }
    if(peak<=previous || peak>=6 || probe.bend || probe.speed)return 9;
    previous=peak;
  }
  Motion m;
  m.reset();
  m.launch(Motion::STREET);
  float launchSpeed=m.forward;
  if(launchSpeed<=60 || m.rise<95 || m.rise>97)return 10;
  float peakHeight=0;
  int distance=0;
  do{
    distance+=m.travel(false);m.fly();
    if(m.height>peakHeight)peakHeight=m.height;
    if(m.forward!=launchSpeed)return 11;
  }while(m.height>0);
  if(peakHeight<20 || peakHeight>21 || distance!=53)return 12;
  for(int i=0;i<20;i++)m.travel(true);
  if(m.forward>=launchSpeed-1.9f || m.forward<launchSpeed-2.1f)return 13;
  frame(0);frame(2);
  if(!muted || mode!=SELECT_SPOT)return 130;
  frame(0);frame(2);frame(0);frame(1);frame(1);
  for(int t=0;t<14;t++){
    if(mode!=SELECT_SPOT)return 317;
    if(t==5 || t==6)for(int i=0;i<1024;i++)if(pixels[i])return 318;
    frame(1);
  }
  if(muted)return 131;
  if(mode!=SELECT_SPOT)return 14;
  uint8_t beforeBlink[1024];
  for(int i=0;i<1024;i++)beforeBlink[i]=pixels[i];
  // One tick has elapsed since opening the menu.
  for(int tick=2;tick<=61;tick++){
    bool changed=frame(0);
    if(changed!=(tick%15==0 || tick%15==8))return 316;
    for(int i=0;i<1024;i++){
      bool selected=i<512 && (i%128)<64;
      if((beforeBlink[i]^pixels[i])!=(selected && tick%15>=8?255:0))return 310;
    }
  }
  frame(8);frame(32);
  if(spot!=3)return 15;
  frame(4);frame(16);frame(1);frame(0);
  frame(2);int pos=obstacle;frame(0);
  if(mode!=PAUSE || obstacle!=pos)return 1;
  frame(2);
  for(int i=0;i<100 && !timer;i++)frame(0);
  if(!timer || effect!=CRASH)return 22;
  int savedX=riderX;
  for(int i=0;i<55;i++)frame(0);

  if(mode!=RIDE || timer || riderX==savedX || courseIndex!=1)return 23;
  frame(2);frame(1);frame(0);

  if(mode!=SELECT_SPOT)return 16;
  for(int course=0;course<4;course++){
    if(spot!=course)return 17;
    frame(1);frame(0);
    if(storyLength<540 || storyTime || newsDelay!=36)return 20;
    for(int high=0;high<2;high++){
      uint16_t savedTime=storyTime;int delay=newsDelay;
      int sectionChains=0,pairs=0;
      int visitors=0,checks=0,ducks=0,chains=0,ticks=0,beats=0,targets=0,catches=0,banks=0;
      while(mode==RIDE && ticks<8500){
        if(kind!=FINISH && obstacle<=-44 && (kind==RAIL || kind==SLOPE) && !rode)return 110+kind;
        uint8_t index=courseIndex;
        bool end=kind==FINISH;
        frame(riderInput(high));ticks++;
        if(timer)return 100+kind;
        if(kind==FLYBY && crouchAge)ducks++;
        if(slideAge==1 && cleanSlide)banks++;
        if(grinding && !grindAge && pairedRail()){
          if(!transfer)targets+=railPath==3?2:1;
          else catches++;
          if(transfer==2){chains++;sectionChains++;}
        }
        if(courseIndex!=index && !end){
          beats++;
          if(repeatGap)pairs++;
          if(kind==FLYBY)visitors++;
          if(index==17){
            if(high && sectionChains<2)return 204;
            sectionChains=0;
          }
        }
        if(grinding && !checks && kind==RAIL && !pairedRail() && !rampStart){
          int position=obstacle;float atPause=legs.bend;float momentum=motion.forward;unsigned storyAtPause=storyTime;
          frame(2);frame(2);frame(0);
          if(momentum!=motion.forward || storyAtPause!=storyTime || !atPause || atPause!=legs.bend || mode!=PAUSE || obstacle!=position || !grinding)return 4;
          frame(2);frame(1);ticks++;
          if(mode!=RIDE || grinding || motion.height<=10)return 5;
          checks++;
        }
      }
      if(storyTime!=(savedTime+ticks-delay+newsDelay)%(8*storyLength))return 21;
      if(visitors!=(course?12:11) || pairs<17 || !ducks || !checks || beats!=54 || mode!=COMPLETE || !(cleared&(1<<spot)))return 30+course;
      if(high && banks!=7)return 190+course;
      if(catches!=(high?targets:0))return 160+course;
      if(chains!=(high?8:0))return 150+course;
      frame(0);
      if(!high){
        frame(32);if(mode!=RIDE || route || courseIndex || spot!=course)return 35;
        frame(0);
      }
    }
    frame(2);frame(0);
    if(mode!=SELECT_SPOT || spot!=course)return 40+course;
    if(course<3){frame(8);frame(0);}
    if(course==1){frame(32);frame(0);}
  }
  if(cleared!=15 || stars!=15)return 45;
  // No credit for unfinished scores, including Five Hearts losses.
  stars=7;spot=3;mode=SELECT_SPOT;frame(32);
  if(spot!=1 || unlocked())return 330;
  spot=3;five=true;startRun();score=85;lives=1;bail();
  for(int i=0;i<60;i++)frame(0);
  if(mode!=OUT || unlocked())return 341;
  five=false;spot=3;startRun();score=79;kind=FINISH;obstacle=-30;frame(0);
  if(unlocked() || mode!=COMPLETE)return 331;
  frame(32);score=79;award(1);frame(0);
  if(unlocked() || score!=80)return 332;
  kind=FINISH;obstacle=-30;frame(0);
  if(mode!=COMPLETE || !unlocked())return 333;
  frame(1);frame(0);if(spot!=4 || mode!=RIDE)return 334;
  frame(2);frame(1);frame(0);if(spot!=4 || mode!=SELECT_SPOT)return 335;
  frame(16);frame(0);if(spot!=3)return 336;
  frame(32);frame(0);if(spot!=4)return 337;
  for(int high=0;high<2;high++){
    frame(1);int triples=0,curves=0;
    for(int t=0;t<8500 && mode==RIDE;t++){
      frame(riderInput(high));
      if(timer)return 338;
      if(transfer==2 && grinding && !grindAge)triples++;
      if(slideAge==1 && cleanSlide)curves++;
    }
    if(mode!=COMPLETE || (high && (triples!=10 || curves!=8)))return 339;
    frame(0);frame(2);frame(0);
  }
  if(!(cleared&16))return 340;
  stars=0;spot=3;
  mode=COMPLETE;frame(1);if(spot || mode!=RIDE)return 46;
  // Every transfer can also be skipped. Even an unattended run recovers
  // after crashes and reaches the flag without requiring a restart.
  for(spot=0;spot<4;spot++){
    for(int idle=0;idle<2;idle++){
      startRun();
      for(int n=0;n<9000 && mode==RIDE;n++){
        uint8_t k=idle || kind==RAIL || kind==SLOPE?0:riderInput(false);
        update(k,k);
        if(!idle && (grinding || timer))return 170+spot;
      }
      if(mode!=COMPLETE)return 180+spot;
    }
  }
  // Neither half of a double can be rolled through unattended.
  for(spot=0;spot<4;spot++)for(int section=0;section<3;section++){
    for(int beat=0;beat<18;beat++)for(int second=0;second<2;second++){
      startRun();route=section;courseIndex=beat;nextObstacle();
      if(!repeatGap)continue;
      if(kind!=CONE && kind!=STAIRS && kind!=GAP && kind!=VAULT)return 205;
      obstacle=riderX+2-second*repeatGap;
      update(0);
      if(!timer)return 206;
    }
  }
  // With no pause or extra rail pop, all curved exits must still work.
  for(spot=0;spot<4;spot++){
    startRun();
    int curves=0,continuous=0,openDrops=0;
    for(int n=0;n<8500 && mode==RIDE;n++){
      uint8_t keys=riderInput(true);
      if(grinding && !grindAge && transfer==2){
        if(rideOut())continuous++;
        else if(!rampStart)openDrops++;
        else{
          // In the reference run, catch the downslope or the flat below it.
          int toe=obstacle+rampStart+rampLength;
          if(lift(toe)>lift(toe-30) || lift(toe)>2)return 229;
        }
      }
      update(keys,keys);
      if(timer)return 207;
      if(slideAge==1 && cleanSlide)curves++;
    }
    if(mode!=COMPLETE || curves!=7 || continuous!=2 || openDrops!=3)return 208+spot;
  }
  // A bail must never drop the rider at the nose of the next hazard.
  for(int x=leftLimit;x<=rightLimit;x++){
    spot=0;startRun();riderX=x;obstacle=x+2;update(0);
    if(!timer)return 212;
    for(int t=0;t<54;t++)update(0);
    if(timer || riderX<leftLimit || riderX>38 || courseIndex!=1)return 213;
  }
  // Move across the whole display, including both sides of a jump.
  spot=0;startRun();obstacle=500;frame(0);
  for(int n=0;n<50;n++)frame(8);
  if(riderX!=rightLimit)return 50;
  frame(8|4);frame(0);
  if(riderX!=rightLimit)return 51;
  frame(1|4);
  if(!height16 || riderX!=rightLimit-2)return 52;
  frame(8);
  if(riderX!=rightLimit)return 53;
  frame(2|4);frame(4);frame(0);frame(2);
  if(riderX!=rightLimit)return 54;
  for(int n=0;n<55;n++)frame(4);
  if(riderX!=leftLimit || mode!=RIDE)return 55;
  for(int x=leftLimit;x<=rightLimit;x+=101){
    for(int k=0;k<2;k++){
      startRun();riderX=x;kind=k?GAP:CONE;obstacle=x+2;
      frame(0);if(!timer || effect!=CRASH)return 56;
    }
    for(int jump=0;jump<=1;jump++){
      startRun();riderX=x;kind=RAIL;obstacle=x+36;
      frame(0);frame(1);
      for(int n=0;n<30 && !grinding;n++)frame(0);
      if(!grinding)return 57;
      int direction=x==leftLimit?8:4;
      for(int n=0;n<7;n++){frame(direction);if(!grinding || riderX!=x)return 58;}
      if(jump)frame(direction|1);
      else{
        for(int n=0;n<40 && grinding;n++){
          frame(direction);if(riderX!=x)return 59;
        }
        frame(direction);
      }
      if(grinding || riderX==x || motion.height<=10)return 60;
    }
  }
  startRun();obstacle=500;
  for(int i=0;i<46;i++)frame(32);
  if(!crouchAge || !news.bit)return 61;
  frame(1);
  if(crouchAge || effect!=POP)return 62;
  while(motion.rise>-80)frame(0);
  frame(1);
  bool buffered=false;
  for(int i=0;i<6;i++){frame(0);if(effect==POP)buffered=true;}
  if(!buffered)return 63;
  frame(2);frame(16);
  if(!muted || soundEvent())return 64;
  frame(0);frame(16);frame(2);
  if(muted || mode!=RIDE)return 65;
  for(int k=0;k<2;k++){
    startRun();kind=k?VAULT:STAIRS;obstacle=30;frame(0);
    if(!timer)return 66;
  }
  startRun();kind=SLOPE;obstacle=62;
  frame(1);
  for(int n=0;n<27&&!grinding;n++)frame(0);
  if(!grinding || effect!=METAL)return 67;
  int entry=int(motion.height);
  for(int n=0;n<8;n++)frame(4);
  if(!grinding || motion.height>=entry || riderX!=28)return 68;
  // Confirm a crouch inserts a live report and returns to the regular feed.
  startRun();obstacle=6000;
  bool inserted=false;
  for(int n=0;n<1500;n++){
    frame(32);
    if(news.live)inserted=true;
    else if(inserted)break;
  }
  if(!inserted || news.live)return 69;
  spot=2;startRun();visitorTick=15;obstacle=30;kind=CONE;frame(0);
  if(!timer)return 70;
  uint16_t atImpact=storyTime+65-newsDelay;
  for(int n=0;n<65;n++){
    if(!frame(0) || visitorTick!=17+n)return 71;
  }
  if(mode!=RIDE)return 72;
  if(storyTime!=(atImpact)%(8*storyLength))return 75;
  frame(2);int frozen=visitorTick;uint16_t pausedNews=storyTime;frame(0);
  if(mode!=PAUSE || visitorTick!=frozen || storyTime!=pausedNews)return 74;
  startRun();kind=RAIL;obstacle=-4;motion.height=14;grinding=true;height16=224;
  frame(32);if(!crouchAge || !grinding || timer)return 132;
  frame(0);if(crouchAge || !grinding || timer)return 133;
  // Sweep each truck position on flat, sloped, paired and triple rails.
  // The first frame must always lift off with the same vertical velocity.
  for(int speed=2;speed<=3;speed++)for(int line=0;line<5;line++){
    for(int step=0;step<=(line==3?2:line==1 || line==2?1:0);step++){
      int h=step==2 || line==2?30:19;
      for(int px=0;px<(step?railWidth(h):54);px++){
        spot=0;startRun();kind=line==4?SLOPE:RAIL;railPath=line&3;
        obstacle=riderX-6-px-(step==2?lastStart:step?upperStart:0);
        grinding=rode=true;transfer=step;
        int base=step?h:railHeight(px);
        motion.height=base;height16=16*base;motion.forward=30*speed;
        lastKeys=0;frame(1);
        if(grinding || effect!=POP || motion.rise<81 || motion.rise>81.2f ||
           motion.height<=base+2 || motion.forward!=30*speed)return 214;
        for(int t=0;t<11;t++)frame(1);
        if(motion.height<base+17 || motion.height>=base+18)return 215;
      }
    }
  }
  // A late press transfers, while a passive exit stays on the lower line.
  spot=3;
  for(int speed=2;speed<=3;speed++){
    for(int line=0;line<2;line++)for(int pop=0;pop<=1;pop++){
      for(int at=51;at<=59;at++){
        startRun();route=line;courseIndex=line?3:0;nextObstacle();obstacle=riderX-at;motion.height=14;motion.forward=30*speed;
        grinding=rode=true;height16=224;update(pop);
        bool landed=false;
        for(int t=0;t<60;t++){
          update(0);
          if(timer)return 140;
          if(grinding && motion.height==upperHeight())landed=true;
        }
        if(landed!=bool(pop) || grinding || height16)return 141;
      }
    }
    // Play both Rooftops approaches from pavement through the second grind.
    for(int line=0;line<2;line++){
      startRun();route=line;courseIndex=line?3:0;nextObstacle();
      motion.forward=30*speed;
      bool jumped=false,landed=false;
      for(int n=0;n<145 && pairedRail();n++){
        bool jump=obstacle<=24+15*speed && !height16 && !rode;
        if(grinding && !jumped && riderX-obstacle>=52)jump=jumped=true;
        frame(jump);
        if(timer)return 143;
        if(grinding && transfer && motion.height==upperHeight())landed=true;
      }
      if(!landed || !jumped)return 144;
    }
    // A second pop can carry the head past the top. The wheels remain
    // visible and drawing above the screen must not wrap onto the ticker.
    startRun();route=1;courseIndex=3;nextObstacle();
    obstacle=riderX-90;grinding=rode=transfer=true;
    motion.height=upperHeight();motion.forward=30*speed;height16=16*upperHeight();
    bool clipped=false;
    for(int n=0;n<45;n++){
      frame(n==0);
      if(timer || motion.height>=48)return 145;
      if(motion.height>31){
        clipped=true;
        uint8_t news[128];
        for(int i=0;i<128;i++)news[i]=pixels[896+i];
        skater(riderX,52-int(motion.height));
        for(int i=0;i<128;i++)if(news[i]!=pixels[896+i])return 146;
      }
    }
    if(!clipped || height16)return 147;
    // An ordinary pavement jump cannot latch onto the upper rail.
    startRun();obstacle=riderX-56;motion.forward=30*speed;update(1);
    for(int t=0;t<40;t++){update(0);if(grinding || timer)return 142;}
  }
  // Replay all twelve gap approaches at several button timings. First
  // contact can reach the lip at high speed. Late pops must land lower.
  const int timing[]={999,0,167,169,171,173,183};
  for(spot=0;spot<4;spot++){
    float reward[3]={};
    for(int at:timing){
      startRun();
      int landings[3]={},jumps[3]={},air[3]={},exits[3]={};
      float peak[3]={};
      for(int tick=0;tick<8500 && mode==RIDE;tick++){
        uint8_t keys=riderInput(true);
        if(gapLanding() && grinding && transfer==2){
          keys=riderX-obstacle>=at;
          if(keys)jumps[route]++;
        }
        int before=courseIndex;
        frame(keys);
        if(timer)return 220;
        if(!gapLanding())continue;
        if(before!=courseIndex)exits[route]++;
        if(jumps[route] && !slideAge && motion.height>30)air[route]++;
        if(slideAge==1){
          landings[route]++;
          if(at>=167 && at<=173 && !cleanSlide)return 221;
        }
        if(boost>peak[route])peak[route]=boost;
      }
      if(mode!=COMPLETE)return 222;
      for(int i=0;i<3;i++){
        if(exits[i]!=1 || jumps[i]!=(at!=999))return 223;
        if(at==999 && landings[i])return 224;
        if(at!=999 && air[i]<20)return 225;
        if(at==0 && !i && landings[i])return 226;
        if(at>=167 && at<=183 && landings[i]!=1)return 227;
        if(at==169)reward[i]=peak[i];
        if(at==183 && peak[i]>=reward[i])return 228;
      }
    }
  }
  // Sweep every terrain phase beneath a triple exit at both speeds.
  for(spot=0;spot<4;spot++)for(int phase=0;phase<256;phase++){
    for(int speed=2;speed<=3;speed++){
      startRun();courseIndex=spot==0?5:spot==2?4:3;nextObstacle();
      if(railPath!=3 || !rampStart)return 216;
      road=phase;obstacle=riderX-rampStart+1;
      grinding=rode=true;transfer=2;motion.height=30;height16=480;
      motion.forward=30*speed;
      update(0);
      if(grinding || slideAge!=1 || motion.height!=30 || effect==POP)return 217;
      int t=0;
      while(slideAge && t++<40){
        float before=motion.height;
        update(0);
        if(timer || motion.height>before || before-motion.height>5 || effect==POP)return 218;
      }
      if(t<10 || slideAge || height16 || boost<=0)return 219;
    }
  }
  // Exercise the lip, the lower curve and a safe miss on every profile.
  int profiles=0;
  for(spot=0;spot<4;spot++)for(int section=0;section<3;section++){
    for(int beat=0;beat<18;beat++){
      route=section;courseIndex=beat;nextObstacle();
      if(!rampStart)continue;
      profiles++;
      for(int drop=0;drop<2;drop++)for(int landing=0;landing<3;landing++){
        startRun();route=section;courseIndex=beat;nextObstacle();road=60;
        int down=landing==0?rampLength/4:landing==1?rampLength*2/3:rampLength+3;
        obstacle=riderX-rampStart-down+2;
        int plane=landing==2?lift(riderX+2):bankHeight(down);
        motion.height=plane+1;motion.rise=-70;height16=16;
        lastKeys=0;frame(drop?32:0);
        if(slam || timer || bool(slideAge)!=(landing!=2))return 194;
        if(!slideAge)continue;
        if(cleanSlide!=(landing==0))return 195;
        int place=obstacle;
        frame(2);frame(0);if(mode!=PAUSE || obstacle!=place || slideAge!=1)return 196;
        frame(2);frame(0);
        if(!landing){
          frame(1);
          if(slideAge || motion.rise<=0 || effect!=POP)return 197;
        }
        for(int t=0;t<35;t++)frame(0);
        if(timer || slideAge || height16 || boost)return 198;
      }
    }
  }
  if(profiles!=28)return 202;
  // Same speed, flat ground and no steering. Higher contact must produce
  // a larger displacement, then fully hand speed back to the rider.
  int previousPush=100;
  for(int d=4;d<=28;d+=12){
    spot=3;startRun();courseIndex=6;nextObstacle();road=60;
    obstacle=riderX-rampStart-d+2;
    motion.height=bankHeight(d)+1;motion.rise=-70;height16=16;
    update(0);
    if(!slideAge)return 199;
    for(int t=0;t<36;t++){
      update(0);
      if(motion.forward!=(courseIndex==6?60:64))return 203;
    }
    int push=riderX-28;
    if(boost || slideAge || push>=previousPush || push<1)return 200;
    previousPush=push;
    update(0,4);if(riderX!=26+push)return 201;
  }
  // Leave an extra 18 pixels before ducking, with no steering. Replay
  // each approach including the transition from the previous landing.
  for(spot=0;spot<5;spot++)for(int high=0;high<2;high++){
    startRun();
    int previous=0,visits=0;
    for(int t=0;t<8500 && mode==RIDE;t++){
      int key=riderInput(high);
      if(kind==FLYBY){
        if(obstacle-riderX<=37 && height16)return 320;
        if(obstacle-riderX>19)key=0;
        if(key && previous!=32)visits++;
      }
      update(key&~previous,key);previous=key;
      if(timer)return 321;
    }
    if(mode!=COMPLETE || visits!=(spot==4?14:spot?12:11))return 322;
  }
  // Every bank and both lines must leave room for the crouch. Also
  // exercise the standing route through a high crossing and a missed duck.
  for(spot=0;spot<4;spot++){
    for(int line=0;line<2;line++){
      bool high=false,low=false;
      for(int speed=2;speed<=3;speed++){
        for(int d=0;d<256;d++){
          for(int side=0;side<2;side++){
            int x=side?rightLimit:leftLimit;
            startRun();route=line;riderX=x;road=d;kind=FLYBY;
            obstacle=x+20;motion.forward=30*speed;motion.height=lift(x);
            for(int step=0;step<40 && obstacle>=x-18;step++){
              update(0,32);
              if(timer || !crouchAge)return 120;
            }
            if(obstacle>=x-18)return 121;
          }
        }
        for(int x=leftLimit;x<=rightLimit;x++){
          startRun();route=line;riderX=x;kind=FLYBY;obstacle=170;
          motion.forward=30*speed;motion.height=lift(x);
          for(int t=0;t<115 && !timer && obstacle>=x-17;t++){
            update(0);
          }
          if(timer){
            low=true;
            for(int n=0;n<48;n++)update(0);
            if(obstacle>=-16 || !timer)return 126;
          }else if(obstacle<x-17)high=true;
          else return 127;
        }
      }
      if(!low || !high)return 130+2*spot+line;
    }
  }
  // A direction on the launch frame still gives a normal ollie.
  // Test the actual button edges including holding A and a second tap.
  spot=0;five=false;
  for(int k=0;k<3;k++){
    startRun();obstacle=400;lastKeys=0;
    uint8_t dir=4<<k;
    frame(dir|1);frame(dir|1);
    if(moveId || !height16)return 300;
    frame(0);frame(dir|1);
    if(moveId!=k+1 || jumpQueue || score)return 301;
    for(int t=0;t<36;t++)frame(0);
    if(moveId || height16 || score!=1 || timer)return 302;
  }
  startRun();obstacle=400;lastKeys=0;frame(1);frame(0);
  while(motion.rise>-75)frame(0);
  frame(5);
  for(int i=0;i<12;i++)frame(0);
  if(height16 || score || moveId)return 303;
  startRun();obstacle=400;lastKeys=0;
  frame(32);if(!crouchAge || slam)return 304;
  frame(1);for(int i=0;i<10;i++)frame(0);
  float apex=motion.height, speed=motion.forward;
  frame(32);
  if(!slam || motion.height!=apex-.375f || motion.rise!=-22.5f || motion.forward!=speed)return 305;
  for(int t=0;t<9;t++)frame(32);
  if(slam || height16 || !crouchAge || score!=1 || timer)return 306;
  frame(0);
  startRun();obstacle=400;lastKeys=0;
  for(int i=0;i<44;i++)frame(0);
  if(news.bit!=saved[spot])return 311;
  frame(0);if(news.bit==saved[spot])return 312;
  startRun();kind=RAIL;railPath=0;obstacle=riderX-8;
  motion.height=railHeight(4)+12;height16=192;motion.rise=-30;lastKeys=0;
  frame(32);frame(2);float frozenHeight=motion.height;frame(0);
  if(!slam || mode!=PAUSE || motion.height!=frozenHeight)return 313;
  frame(2);
  for(int i=0;i<8;i++)frame(32);
  if(!grinding || slam || !crouchAge || timer)return 314;
  for(int i=0;i<30 && grinding;i++)frame(32);
  frame(32);if(slam || grinding)return 315;
  // Both cones count, moving back and forth cannot double-count them.
  startRun();kind=CONE;repeatGap=100;obstacle=riderX-12;
  frame(0);frame(0);if(score!=1)return 307;
  obstacle=riderX-repeatGap-12;frame(0);if(score!=2)return 308;
  startRun();obstacle=riderX+2;frame(0);
  for(int t=0;t<56;t++)frame(0);
  if(score || mode!=RIDE || !courseIndex)return 309;
  mode=TITLE;lastKeys=0;frame(16);frame(0);frame(1);frame(0);frame(1);frame(0);
  if(mode!=RIDE || !five || lives!=5)return 310;
  for(int life=4;life>=0;life--){
    kind=CONE;obstacle=riderX+2;repeatGap=0;frame(0);
    if(!timer || lives!=life)return 311;
    for(int n=0;n<54;n++)frame(0);
    if(mode!=(life?RIDE:OUT))return 312;
  }
  frame(1);if(mode!=RIDE || lives!=5 || score || spot)return 313;
  // Compare clean, trick and unattended runs in every spot.
  five=false;
  for(spot=0;spot<4;spot++){
    int baseline=0;
    for(int style=0;style<3;style++){
      startRun();lastKeys=0;int afterPop=0;
      for(int n=0;n<9500 && mode==RIDE;n++){
        int key=style==2?0:riderInput(true);
        if(style==1 && afterPop==4 && height16 && !grinding && !slideAge)key=17;
        frame(key);
        if(timer && style!=2)return 314;
        afterPop=effect==POP?1:afterPop+1;
      }
      if(mode!=COMPLETE)return 315;
      if(!style)baseline=score;
      if(style==1 && (score<=baseline || best[0][spot]!=score))return 316;
      if(style==2 && score>=baseline)return 317;
    }
  }
  // A group can award one trick and one slam, plus each rail,
  // curve, or ground clear. Include the approach to the finish flag.
  for(spot=0;spot<5;spot++){
    int limit=2;
    for(route=0;route<3;route++)for(courseIndex=0;courseIndex<18;courseIndex++){
      nextObstacle();
      limit+=3+bool(repeatGap)+bool(rampStart)+bool(railPath)+(railPath==3);
    }
    if(limit>255)return 318;
  }
  // Visual easing never postpones an input, shifts a wheel or changes
  // the collision lane. Start on a valid course after the score sweep.
  spot=0;five=false;startRun();obstacle=500;lastKeys=0;
  for(int t=0;t<4;t++){
    frame(32);
    if(riderPose(riderX)!=(t<2?42:11) || !crouchAge)return 350;
  }
  frame(0);if(crouchAge || riderPose(riderX)!=42)return 351;
  frame(1);if(effect!=POP || !height16 || standAge)return 352;
  int tuck=0,reach=0;
  for(int t=0;t<40 && height16;t++){
    int pose=riderPose(riderX);
    tuck+=pose==40;reach+=pose==41;frame(0);
  }
  if(tuck!=3 || reach!=3 || height16)return 353;
  startRun();kind=FLYBY;obstacle=riderX+3;lastKeys=0;
  frame(32);if(timer || riderPose(riderX)!=11)return 354;
  startRun();kind=RAIL;obstacle=riderX-7;motion.height=14;grinding=true;height16=224;
  lastKeys=0;frame(32);if(!grinding || riderPose(riderX)!=43)return 355;
  frame(0);frame(1);if(grinding || effect!=POP || standAge)return 356;
  // No new sparks after a pop. The last ones finish their own arcs.
  startRun();
  grinding=true;
  stepSparks(2,14);
  Spark &ember=sparks[0];
  if(!ember.life || ember.x!=riderX-9 || ember.vy>=0)return 319;
  grinding=false;
  int v=ember.vy, y=ember.y;
  stepSparks(2,0);
  if(ember.y!=y+v || ember.vy!=v+2)return 320;
  for(int i=0;i<7;i++)stepSparks(2,0);
  for(auto &s:sparks)if(s.life)return 321;
  return 0;
}
