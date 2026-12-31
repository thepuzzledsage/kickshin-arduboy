#pragma once
// Sound events shared by the timer-driven piezo and the browser.
enum Effect : uint8_t { QUIET, WHEEL, POP, METAL, THUD, CRASH };
uint8_t effect,crouchAge,restAge,jumpQueue,streak;
bool muted;
extern "C" int soundEvent(){return muted?0:effect;}

// Small silhouettes with their own outlines, in screen-space rows.
// Read left to right in the source, low bit first on the screen.
constexpr uint16_t inkRow(const char *s){
  return *s ? (*s=='#') | (inkRow(s+1)<<1) : 0;
}
enum Stamp : uint8_t { SAUCER, CAP, ROCKET, ROCKET_ALT, BAT, BAT_ALT, CHOPPER, CHOPPER_ALT };
const uint16_t stamps[][11] PROGMEM={
 {0x01f0,0x03f8,0x0238,0x7ffe,0xffff,0xaaaa,0x3ffc,0x0810,0x1008,0x2004,0},
 {0x03e0,0x07f0,0x0ffe},
 {
   inkRow("................"),
   inkRow("........###....."),
   inkRow(".......####....."),
   inkRow("...#######......"),
   inkRow(".###..#####.##.."),
   inkRow("####..#####.####"),
   inkRow(".##########.##.."),
   inkRow("...#######......"),
   inkRow(".......####....."),
   inkRow("........###....."),
   inkRow("................")
 },
 {
   inkRow("................"),
   inkRow("........###....."),
   inkRow(".......####....."),
   inkRow("...#######......"),
   inkRow(".###..#####..#.#"),
   inkRow("####..#####.##.."),
   inkRow(".##########..#.#"),
   inkRow("...#######......"),
   inkRow(".......####....."),
   inkRow("........###....."),
   inkRow("................")
 },
 {
   inkRow("..##........##.."),
   inkRow(".###........###."),
   inkRow("#####.#..#.#####"),
   inkRow("#..##########..#"),
   inkRow("...##########..."),
   inkRow("..####.##.####.."),
   inkRow("..############.."),
   inkRow("..#..######..#.."),
   inkRow("......####......"),
   inkRow(".......##......."),
   inkRow("................")
 },
 {
   inkRow("................"),
   inkRow("................"),
   inkRow("......#..#......"),
   inkRow("......####......"),
   inkRow("...##########..."),
   inkRow(".#####.##.#####."),
   inkRow("################"),
   inkRow("####.######.####"),
   inkRow("##....####....##"),
   inkRow("#......##......#"),
   inkRow("................")
 },
 {
   inkRow(".###########...."),
   inkRow("......#........."),
   inkRow("....#####.....#."),
   inkRow("..########...###"),
   inkRow(".#...######...#."),
   inkRow("##...##########."),
   inkRow("##########......"),
   inkRow(".########......."),
   inkRow("...#...#........"),
   inkRow(".#########......"),
   inkRow("................")
 },
 {
   inkRow("....#####......."),
   inkRow("......#........."),
   inkRow("....#####....#.#"),
   inkRow("..########....#."),
   inkRow(".#...######..#.#"),
   inkRow("##...##########."),
   inkRow("##########......"),
   inkRow(".########......."),
   inkRow("...#...#........"),
   inkRow(".#########......"),
   inkRow("................")
 },
};
void stamp(uint8_t id,uint8_t x,uint8_t y){
  for(uint8_t pass=0;pass<2;pass++)for(uint8_t j=0;j<11;j++){
    uint16_t row=READ(&stamps[id][j]);
    for(uint8_t i=0;row;i++,row>>=1)if(row&1){
      if(pass)dot(x+i,y+j);
      else box(x+i-1,y+j-1,3,3,false);
    }
  }
}
uint8_t visitorTick; // only the low four bits select animation cels
uint8_t hover;
uint8_t visitor(){return spot==4?((courseIndex/4+route)&3):spot;}
void advanceVisitor(uint8_t travel){
  // A rocket accelerates out of its dive. The helicopter stops once,
  // drops into the low lane, then moves off with the street.
  if(visitor()==1 && obstacle<=94)travel++;
  if(visitor()==3 && obstacle<=86 && hover<14){hover++;return;}
  obstacle-=travel;
}
// Lift above the crouch lane at 16-pixel intervals, from x=-16 to 128.
// Alternate passes shift the safe stretch without tracking the player.
// The two passes fit side by side in the high and low nibbles.
const uint8_t flight[4][10] PROGMEM={
  {0x2a,0x54,0x90,0xc1,0xb6,0x7b,0x2d,0x0a,0x45,0x92},
  {0x08,0x01,0x10,0x40,0x90,0xc1,0xc4,0xba,0xbd,0xcd},
  {0x4c,0xb7,0xd0,0x48,0x0d,0x94,0xd0,0x4a,0x0c,0xa3},
  {0x2a,0x43,0xa0,0xb0,0x61,0x11,0x11,0xcc,0xcc,0xcc},
};
uint8_t visitorY(){
  int x=obstacle>119?119:obstacle< -16?-16:obstacle;
  uint8_t u=x+16;
  const uint8_t *path=flight[visitor()]+(u>>4);
  uint8_t a=readByte(path),b=readByte(path+1);
  if((courseIndex>=9)^(route&1)){a>>=4;b>>=4;}
  else {a&=15;b&=15;}
  uint8_t scaled=a*(16-(u&15))+b*(u&15)+8;
  uint8_t rise=scaled>>4;
  if(visitor()==3 && x>80){
    rise=hover<12?12-hover:0;
  }
  return 21-lift(x+8)-rise;
}
void surprise(){
  if(kind!=FLYBY || obstacle<-16)return;
  int x=obstacle>119?119:obstacle;
  int y=visitorY();
  if(!visitor()){
    stamp(SAUCER,x,y);
    if(visitorTick&8)dot(x+8,y+6,false);
  }else{
    // Hold each wing pose longer than the flame and rotor cels.
    uint8_t cel=(visitorTick>>(visitor()==2?2:1))&1;
    stamp(ROCKET+2*(visitor()-1)+cel,x,y);
  }
}

// Feed a 33-glyph window. Insert a report only between complete stories.
struct News {
  uint8_t glyph[33],head,spaces;
  uint16_t bit;
  uint16_t pending,live;
  uint8_t reports;
};
// Keep a separate reading position for each course until power off.
using Bookmark=uint16_t;
Bookmark saved[5],visible,upcoming;
uint8_t remaining;
News news;
uint8_t newsDelay;
void report(uint16_t message){
  News &n=news;
  if(!n.pending && !n.live && (!n.reports || (n.reports==1 && storyTime>1800))){n.pending=message;++n.reports;}
}
uint8_t incoming(News &n){
  if(n.spaces==1 && n.pending){
    n.live=n.pending;n.pending=0;n.spaces=0;
  }
  if(n.live){
    uint8_t glyph=nextGlyph(updates,n.live);
    if(glyph<34)return glyph;
    n.live=0;
  }
  // After the period, count down from 5 to 1 for four spaces before any live report.
  uint8_t glyph=0;
  if(n.spaces>1)--n.spaces;
  else{
    n.spaces=0;
    glyph=nextGlyph(story,n.bit);
    if(glyph==37)n.bit=0;
    if(glyph>=35){glyph=glyph==36?32:27;n.spaces=5;}
  }
  // The previous line must pass the HUD before its successor is saved.
  // All story headlines are longer than the 33-column ticker window.
  if(n.spaces==1){upcoming=n.bit;remaining=33;}
  return glyph;
}
void rollNews(){
  if(newsDelay){--newsDelay;return;}
  News &n=news;
  if(++storyTime>=8*storyLength)storyTime=0;
  if(!(storyTime&7)){
    if(remaining && !--remaining)visible=upcoming;
    n.glyph[n.head]=incoming(n);
    if(++n.head==33)n.head=0;
  }
}
void drawStory(){
  News &n=news;
  uint8_t pos=n.head;
  for(int x=-int((storyTime/2)%4);x<128;x+=4){
    const uint8_t *src=tickerColumns+3*n.glyph[pos];
    for(int i=0;i<3;i++)if((unsigned)(x+i)<128)
      pixels[896+x+i]|=readByte(src+i);
    if(++pos==33)pos=0;
  }
}
