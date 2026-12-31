from pathlib import Path
import re
root=Path(__file__).resolve().parent.parent/"Kickshin"
def raw(name):
 s=(root/(name+'.h')).read_text()
 if name=='poses':
  cols=re.findall(r'0x([a-f0-9]+)UL',s)
  return b''.join(int(c,16).to_bytes(4,'little') for c in cols)
 return bytes(int(i) for m in re.findall(r'=\{(.*?)\};',s,re.S) for i in re.findall(r'\d+',m))
def pack(b,base=None):
 # Reserve the least common range in the art. 161 escapes a literal,
 # 162..175 repeat, 176..187 copy at a distance, 188 keeps base pixels.
 # 145..160 encode runs of 2..17 blank columns.
 ans=[b'']*(len(b)+1)
 for i in reversed(range(len(b))):
  value=b[i]
  choices=[(bytes([value]) if not 145<=value<=188 else bytes([161,value]))+ans[i+1]]
  if value==0:
   n=1
   while n<17 and i+n<len(b) and not b[i+n]:n+=1
   if n>=2:choices.append(bytes([143+n])+ans[i+n])
  if base is not None:
   for end in range(i+1,len(b)+1):
    if b[end-1]!=base[end-1]:break
    if end-i>=3:choices.append(bytes([188,end-i])+ans[end])
  for j in range(1,i+1):
   n=0
   while n<(15 if j==1 else 14) and i+n<len(b) and b[i+n]==b[i+n-j]:n+=1
   if j>1 and n>=3:choices.append(bytes([173+n,j])+ans[i+n])
   if j==1 and n>=2:choices.append(bytes([160+n])+ans[i+n])
  ans[i]=min(choices,key=len)
 return ans[0]
def verify(encoded,original,base=None):
 out=bytearray()
 stream=iter(encoded)
 for c in stream:
  if 145<=c<=160:out.extend(bytes(c-143))
  elif c==161:out.append(next(stream))
  elif c==188:
   n=next(stream)
   assert base is not None
   out.extend(base[len(out):len(out)+n])
  elif 162<=c<=187:
   length,back=(c-160,1) if c<=175 else (c-173,next(stream))
   for _ in range(length):out.append(out[-back])
  else:out.append(c)
 assert out==original
# Four pages per backdrop, eight for the title, four planes per pose.
# Bake the fixed sound prompt into the title pages. Keep the editable art intact.
images=bytearray(raw('garden')+raw('art'))
font=bytes(map(int,re.search(r'tickerColumns\[\] PROGMEM=\{([^}]+)',(root/'game.h').read_text())[1].split(',')))
for x in range(20,108):
 images[2816+x]&=127
 images[2944+x]=0
for x,label in [(22,'A SOUND ON'),(72,'B SILENT')]:
 for dx,column in enumerate([0x038,0x044,0x082,0x101,0x101,0x101,0x082,0x044,0x038]):
  images[2816+x+dx]|=(column&1)<<7
  images[2944+x+dx]|=column>>1
 for i,c in enumerate(label):
  if c==' ':continue
  start=3*(ord(c)-64)
  for j in range(3):images[2944+x+3+i*4+j]|=font[start+j]>>1
poses=raw('poses')
assert len(images)==3072 and len(poses)==2100
chunks=[images[i:i+128] for i in range(0,len(images),128)]
chunks.extend(b''.join(poses[i+j:i+100:4] for j in range(4)) for i in range(0,len(poses),100))
# Additional 25x32 cels. Reuse the upper body and draw each foot,
# deck edge and wheel by hand in the remaining rows.
def cel(src,cut,rows):
 block=bytearray(chunks[24+src])
 for y in range(cut,32):
  row=rows[y-cut] if y-cut<len(rows) else ''
  assert len(row)<=25,row
  for x in range(25):
   i=25*(y//8)+x
   block[i]&=255^(1<<(y%8))
   if x<len(row) and row[x]=='#':block[i]|=1<<(y%8)
 chunks.append(bytes(block))
# Plant both feet with the arms spread for a slam.
cel(3,18,[
 '     ###       ###','      ###      ###','      ###      ###',
 '       ##      ###','       ##      ###','      ####     #####',
 '  ##                 ##','   ###################','     ##          ##','     ##          ##'])
feet=['    ###         ###','    #####       #####']
# Kickflip shows griptape first. Heelflip exposes the trucks first.
for phase,deck in enumerate([
 ['  ##                 ##','   #######     #######','    #################'],
 ['   ###################','    #  ######  #####','    #################','   ##               ##'],
 ['    ##          ##','    ################','   ###    ###     ###','  #####################'],
 ['     ##          ##','  #####################']]):
 # Front toe dips one pixel, then two, and pulls back up for the catch.
 front=[['                ###','                #####'],
        ['                 ###','                 ###','                 #####'],
        ['                 ###','                  ##','                  ###','                   ####'],
        ['                ###','                #####']][phase]
 rows=[(back.ljust(14)+toe[14:]).rstrip() for back,toe in zip(
       ['    ###','    #####','',''],front+['']*(4-len(front)))]
 cel(2,20,rows+deck)
# Six distinct silhouettes for the impossible. Fold up the front
# knee as the deck wraps around the trailing shoe, then catch it.
for deck in [
 [(3,2),(3,17),(5,2),(15,2)],
 [(16,3),(13,3),(10,3),(7,3),(4,3),(3,1)],
 [(5,1),(5,2),(6,1),(6,2),(7,1),(7,2),(8,1),(8,2)],
 [(3,2),(4,3),(7,3),(10,3),(13,3),(16,3),(18,1)],
 [(4,2),(3,19),(5,2),(16,2)],
 [(2,2),(3,19),(5,2),(17,2)]]:
 cols=[]
 for x,w in deck:cols.append(' '*x+'#'*w)
 if deck[0][0]==5:
  # Continue the upright deck past the back knee.
  cel(2,15,['  #    ########','  #    ##  #######','  ## ########  ####',
            '   #####         ###','   ####          ###','    ###        #####','    #####']+cols)
 else:
  cel(2,20,feet+['']+cols)
# Heelflip. Kick the heel past the nose and lift the far edge.
for legs,deck in [
 (['    ###           ###','    ###            ####','    #####            ##'],
  ['                  ###','    ##      #######','     ########     ##','      ##']),
 (['    ###            ###','    #####           ####','                      ##'],
  ['     ##         ##','     ##############','     ###    #######','    ###############']),
 (['    ###           ###','    #####          ####','                     ##'],
  ['     ##############','   ##################','    ##    ####    ##','    ##            ##']),
 (['    ###          ###','    ###         ###','    #####       #####'],
  ['   ###################','     ###        ###','    ################'])]:
 cel(2,20,legs+['']+deck)
# Curfew. Crescent, radio mast and a river crossed by a suspension bridge.
assert len(chunks)==60
sky=bytearray(512)
def light(x,y):
 sky[128*(y//8)+x]|=1<<(y%8)
for x,y in [(1,9),(12,3),(26,8),(38,4),(51,10),(62,3),(76,6),(98,3),(108,7),(125,4)]:
 light(x,y)
for x,y in [(32,3),(67,9),(118,6)]:
 for i in [-1,0,1]:light(x+i,y);light(x,y+i)
for y,row in enumerate(['   ###','  ##',' ##','##','##','##     #',' ###  ##','  #####']):
 for x,c in enumerate(row):
  if c=='#':light(84+x,y+2)
for x,w,y in [(0,8,22),(8,7,16),(15,6,19),(21,9,13),(30,7,21),(37,6,17),(43,8,23),(98,8,21),(106,7,15),(113,8,19),(121,7,11)]:
 for u in range(w):light(x+u,y)
 for v in range(y,27):
  light(x,v)
  if v%3==0 and v>y:
   for u in range(2,w-1,3):light(x+u,v)
for j in range(7,13):light(24,j)
light(24,5)
for x in range(128):
 light(x,27)
 if x%13 in (2,3,4,9):light(x,30)
for x in range(51,98):
 d=min(abs(x-58),abs(x-90))
 top=14+d*(32-d)//30
 light(x,top);light(x,25)
 if x%4==2:
  for y in range(top,25):light(x,y)
for x in [58,59,90,91]:
 for y in range(12,28):light(x,y)
chunks.extend(bytes(sky[i:i+128]) for i in range(0,512,128))
# Indices 36..39 hold Curfew's skyline pages. The four transition
# poses start at 40. Keep all wheels and trucks tied to their terrain.
assert len(chunks)==64
def upper(src,rows):
 block=bytearray(chunks[24+src])
 for y,row in enumerate(rows):
  assert len(row)<=25,row
  for x in range(25):
   i=25*(y//8)+x
   block[i]&=255^(1<<(y%8))
   if x<len(row) and row[x]=='#':block[i]|=1<<(y%8)
 chunks.append(bytes(block))

# Lead shoe carries the nose forward as the tail comes up.
cel(2,0,[
 '','','',
 '             ####',
 '            ######',
 '           ###########',
 '            ###  #',
 '            ######',
 '             ####       #',
 '             ###      ###',
 '##        ########  ###',
 ' ########## #########',
 '          #######',
 '         #######',
 '        #######',
 '        ## #######',
 '      ########  ###',
 '     ####        ###',
 '    ####         ###',
 '    ###          ###',
 '    ###          ##',
 '    ###         ####',
 '    ###               ##',
 '    ###         #######',
 '    #####   ####  ##',
 '        ####      ##',
 '  ######',
 '     ##',
 '     ##'])
# Open the shoulders before the landing reach. Keep the catch level.
upper(2,[
 '','','','',
 '             ####',
 '            ######',
 '           ###########',
 '            ###  #',
 '##          ######',
 ' ###         ####',
 '   ###       ###       ##',
 '     #############  ####',
 '         ############',
 '         ########',
 '        ########'])
# A half bend. Back knee folds first, feet stay planted.
upper(9,[
 '','','','','','',
 '              ####',
 '             ######',
 '            ###########',
 '             ###  #',
 '             ######',
 '              ####',
 '            #####',
 '          ########',
 ' ##    #############',
 '  ##############  ###',
 '        #######     ###',
 '      #####   ####    ##'])
# Same transition over the rear truck. Keep the board angle from pose 7.
upper(7,[
 '','','','','','',
 '          ####',
 '         ######',
 '        ###########',
 '##       ###  #',
 ' ###     ######',
 '   ###    ####',
 '     ########',
 '      #########',
 '     #######  ###',
 '    #######     ##',
 '    #########    ##'])
offsets=[]
data=bytearray()
# In a pose offset the high nibble selects a shared base cel (1..15).
# Bases are full blocks, so decoding never needs recursion or extra RAM.
# Keep standing, airborne, descending and grind cels independent. These have the
# largest shared regions across the animation set.
bases={i+1:chunks[24+i] for i in (0,2,3,7)}
for i,block in enumerate(chunks):
 encoded=pack(block)
 ref=0
 if (24<=i<60 or i>=64) and i-23 not in bases:
  for candidate,base in bases.items():
   delta=pack(block,base)
   if len(delta)<len(encoded):
    encoded,ref=delta,candidate
 verify(encoded,block,bases.get(ref))
 assert len(data)<4096
 offsets.append(len(data)|(ref<<12))
 data.extend(encoded)
print(len(data),'packed graphic bytes')
with (root/'graphics.h').open('w') as f:
 print('// Generated from garden.h, art.h and poses.h by Mockups/pack_graphics.py',file=f)
 print('const uint16_t offsets[] PROGMEM={'+','.join(map(str,offsets))+'};',file=f)
 print('const uint8_t graphics[] PROGMEM={',file=f)
 for i in range(0,len(data),32):print(','.join(map(str,data[i:i+32]))+',',file=f)
 print('};',file=f)
print(len(chunks),'verified graphics blocks.')
