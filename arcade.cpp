
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <queue>
#include <string>
#include <vector>
extern "C" uint32_t arcade_rng(uint32_t*);
extern "C" int arcade_overlap(int,int,int,int);
using std::min;using std::max;
constexpr int W=960,H=640,X=80,Y=99,AW=800,AH=480,N=12;
struct Info{const wchar_t* name;const wchar_t* tag;const wchar_t* rule;const wchar_t* key; COLORREF col;};
const Info games[N]={
{L"霓虹迷宫",L"MAZE",L"集齐三枚能量芯片，躲开巡逻机，进入右下角出口。",L"方向键 / WASD 移动 · 空格脉冲",RGB(66,226,249)},
{L"像素贪吃蛇",L"SNAKE",L"吃掉 12 枚果实。别撞墙，也别撞到自己的尾巴。",L"WASD / 方向键 转向",RGB(95,242,150)},
{L"光轨乒乓",L"PONG",L"对战电脑，率先拿到 5 分。球拍击球位置会改变反弹角。",L"W / S 或 ↑ / ↓ 移动",RGB(192,148,255)},
{L"棱镜打砖块",L"BREAKOUT",L"打碎全部砖块。接不住球会消耗生命，你有三次机会。",L"A / D 或 ← / → 移动",RGB(255,157,104)},
{L"星舰防线",L"STARFIRE",L"击毁 24 架来袭飞行器。别让敌机撞到你或越过防线。",L"左右移动 · 空格射击",RGB(118,175,255)},
{L"流星躲避",L"METEORS",L"在越来越密集的流星雨中坚持 30 秒。",L"WASD / 方向键 移动",RGB(255,117,154)},
{L"晶矿快递",L"COURIER",L"25 秒内采集 12 枚晶体。红色警戒球会扣掉时间。",L"WASD / 方向键 移动",RGB(108,247,200)},
{L"记忆矩阵",L"MEMORY",L"看完亮灯顺序后重放，从 2 格挑战到 7 格。",L"按 1–4 或点击发光区域",RGB(236,127,242)},
{L"闪电反应",L"REFLEX",L"等屏幕变绿再按键。完成 5 次，抢跑会增加 800 毫秒。",L"空格 / 点击",RGB(135,240,102)},
{L"熄灯回路",L"LIGHTS OUT",L"每次翻转选中灯与其上下左右的灯。熄灭全部灯通关。",L"箭头 + 空格 / 点击",RGB(255,211,112)},
{L"八格拼图",L"SLIDE",L"把数字拼成 1 至 8，空格留在右下角。",L"方向键移动空格 / 点击邻格",RGB(103,212,255)},
{L"跃过天际线",L"RUNNER",L"跳过路障，坚持 24 秒。速度随时间加快。",L"空格 / ↑ / 点击 跳跃",RGB(255,144,103)}
};
struct P{int x=0,y=0;bool operator==(const P& p)const{return x==p.x&&y==p.y;}};
struct Body{float x=0,y=0,vx=0,vy=0;int kind=0;bool live=true;};
struct Spark{float x,y,vx,vy,t;COLORREF c;};
struct State{
 int pulseCharges=0; float pulse=0; int mode=-1,choice=0,score=0,hp=3,other=0,round=0,steps=0,remaining=0,selected=0,blank=8,dir=0,outcome=0,progress=0,lastHit=0;
 bool pause=false;
 float t=0,phase=0,delay=0,shot=0,spawn=0,flash=0,px=400,py=400,cx=0,cy=0,bx=400,by=234,bvx=0,bvy=0,sum=0;
 uint32_t rng=1;
 std::array<int,375> grid{};
 std::array<int,25> cells{};
 std::array<int,8> seq{};
 std::vector<P> chips;
 std::vector<Body> ents,bullets;
 std::deque<P> snake;
 std::vector<Spark> sparks;
 P player{1,1},food{};
}g;
bool down[256]{}; float introTime=0; bool intro=false;
HWND window=nullptr; HDC frame=nullptr; HBITMAP canvas=nullptr; HGDIOBJ oldCanvas=nullptr;
HFONT fonts[5]{};
std::array<int,N> best{};
constexpr COLORREF ink=RGB(233,243,255), dim=RGB(137,161,194), panel=RGB(15,27,46), field=RGB(7,14,28);
uint32_t seed=1337;
int random(int n){return int(arcade_rng(&g.rng)%unsigned(n));}
float clampf(float x,float a,float b){return std::clamp(x,a,b);}
bool key(int k){return down[k];} 
int hx(){return (key('D')||key(VK_RIGHT))-(key('A')||key(VK_LEFT));}
int hy(){return (key('S')||key(VK_DOWN))-(key('W')||key(VK_UP));}
bool hit(float ax,float ay,float aw,float ah,float bx,float by,float bw,float bh){
 return arcade_overlap(int(ax),int(ax+aw),int(bx),int(bx+bw))&&arcade_overlap(int(ay),int(ay+ah),int(by),int(by+bh));
}
COLORREF mix(COLORREF a,COLORREF b,float t){
 auto f=[t](int x,int y){return int(x+(y-x)*t);};
 return RGB(f(GetRValue(a),GetRValue(b)),f(GetGValue(a),GetGValue(b)),f(GetBValue(a),GetBValue(b)));
}
std::wstring savepath(){
 wchar_t b[32768]; DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",b,32768);
 if(!n||n>=32768)return L"";
 std::wstring p=std::wstring(b)+L"\\MC1271-Neon-Arcade";CreateDirectoryW(p.c_str(),nullptr);return p+L"\\scores.dat";
}
void save(bool write){
 auto p=savepath();if(p.empty())return;
 HANDLE h=CreateFileW(p.c_str(),write?GENERIC_WRITE:GENERIC_READ,FILE_SHARE_READ,nullptr,write?CREATE_ALWAYS:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return;
 DWORD n=0;std::array<int,N> tmp{};
 if(write)WriteFile(h,best.data(),DWORD(sizeof(best)),&n,nullptr);
 else if(ReadFile(h,tmp.data(),DWORD(sizeof(tmp)),&n,nullptr)&&n==sizeof(tmp))for(int i=0;i<N;++i)best[i]=std::clamp(tmp[i],0,1000000);
 CloseHandle(h);
}
void burst(float x,float y,COLORREF c){
 for(int i=0;i<12&&g.sparks.size()<150;++i){float a=random(628)/100.f,v=25.f+random(110);g.sparks.push_back({x,y,cosf(a)*v,sinf(a)*v,.28f+random(25)/100.f,c});}
}
void finish(int result){
 if(g.outcome)return;
 g.outcome=result;
 if(window&&g.mode>=0&&g.score>best[g.mode]){best[g.mode]=g.score;save(true);}
}
bool path(P p){return p.x>=0&&p.x<25&&p.y>=0&&p.y<15&&g.grid[p.y*25+p.x]==0;}
const P dirs[4]={{1,0},{0,1},{-1,0},{0,-1}};
P add(P a,P b,int mul=1){return {a.x+b.x*mul,a.y+b.y*mul};}
void maze(){
 g.grid.fill(1);std::vector<P> trace{{1,1}},open;
 g.grid[26]=0;
 while(!trace.empty()){
  auto p=trace.back();int start=random(4);bool moved=false;
  for(int i=0;i<4;++i){auto d=dirs[(i+start)%4],q=add(p,d,2);
   if(q.x<1||q.x>23||q.y<1||q.y>13||path(q))continue;
   auto mid=add(p,d);g.grid[mid.y*25+mid.x]=0;g.grid[q.y*25+q.x]=0;trace.push_back(q);moved=true;break;
  }
  if(!moved)trace.pop_back();
 }
 for(int i=0;i<15;++i){
  int x=2+random(21),y=2+random(11);
  if(((x%2==0)&&(y%2==1))||((x%2==1)&&(y%2==0)))g.grid[y*25+x]=0;
 }
 for(int y=1;y<14;++y)for(int x=1;x<24;++x)if(path({x,y})&&x+y>6&&!(x==23&&y==13))open.push_back({x,y});
 for(int i=0;i<5;++i){int n=random(int(open.size()));auto q=open[n];open.erase(open.begin()+n);if(i<3)g.chips.push_back(q);else g.ents.push_back({float(q.x),float(q.y),0,0,0});}
}
void food(){do{g.food={random(25),random(15)};}while(std::find(g.snake.begin(),g.snake.end(),g.food)!=g.snake.end());}
void lights(int n){
 int x=n%5,y=n/5;g.cells[n]^=1;
 for(auto v:dirs){auto p=add({x,y},v);if(p.x>=0&&p.x<5&&p.y>=0&&p.y<5)g.cells[p.y*5+p.x]^=1;}
}
void slide(int n){if(n<0||n>8||abs(n%3-g.blank%3)+abs(n/3-g.blank/3)!=1)return;std::swap(g.cells[g.blank],g.cells[n]);g.blank=n;++g.steps;}
void crystal(){
 do{g.cx=32+random(736);g.cy=35+random(405);}while(hypotf(g.cx-g.px,g.cy-g.py)<95);
}
void start(int m){
 if(m<0||m>=N)return;
 auto s=arcade_rng(&seed);g=State{};g.mode=g.choice=m;g.rng=s;g.delay=.22f;
 switch(m){
 case 0:maze();break;
 case 1:g.snake={{8,7},{7,7},{6,7},{5,7}};food();break;
 case 2:g.px=g.py=240;g.bvx=265;g.bvy=137;break;
 case 3:g.bx=400;g.by=373;g.bvx=205;g.bvy=-305;g.cells.fill(1);break;
 case 4:g.px=400;g.py=441;break;
 case 5:g.px=400;g.py=370;break;
 case 6:g.px=400;g.py=250;crystal();g.ents={{10,35,139,118},{702,82,-171,104}};break;
 case 7:g.round=2;g.delay=1.15f;for(int& k:g.seq)k=random(4);break;
 case 8:g.delay=.9f+random(190)/100.f;break;
 case 9:for(int i=0;i<12;++i)lights(random(25));if(std::count(g.cells.begin(),g.cells.end(),1)==0)lights(12);break;
 case 10:for(int i=0;i<8;++i)g.cells[i]=i+1;
  for(int i=0;i<60;++i){std::vector<int>a;for(int j=0;j<9;++j)if(abs(g.blank%3-j%3)+abs(g.blank/3-j/3)==1)a.push_back(j);slide(a[random(int(a.size()))]);}
  if(g.blank==8&&std::is_sorted(g.cells.begin(),g.cells.begin()+8))slide(7);g.steps=0;break;
 case 11:g.px=124;g.py=395;g.spawn=1.12f;break;
 }
}
void reviewPuzzle(){
 if(g.mode==9){if(std::count(g.cells.begin(),g.cells.end(),1)==0){g.score=max(10,250-g.steps*3);finish(1);}}
 if(g.mode==10&&g.blank==8&&std::is_sorted(g.cells.begin(),g.cells.begin()+8)){g.score=max(10,250-g.steps*3);finish(1);}
}
void interact(int n){
 if(g.outcome||g.pause)return;
 if(g.mode==7&&n>=0&&n<4&&g.phase==1){
  g.selected=n;g.flash=.29f;
  if(g.seq[g.progress]!=n){finish(-1);return;}
  ++g.progress;g.score+=10;
  if(g.progress==g.round){if(g.round==7){finish(1);return;}++g.round;g.progress=0;g.phase=0;g.delay=1.f;}
 }
 if(g.mode==8){
  if(g.phase!=1){g.sum+=800;g.lastHit=-1;}
  else{g.lastHit=int(g.delay*1000);g.sum+=g.lastHit;}
  ++g.round;g.score=max(1,1000-int(g.sum/g.round));
  if(g.round==5)finish(1);else{g.phase=0;g.delay=1.2f+random(220)/100.f;g.flash=.8f;}
 }
 if(g.mode==9&&n>=0&&n<25){g.selected=n;lights(n);++g.steps;reviewPuzzle();}
 if(g.mode==10&&n>=0&&n<9){slide(n);reviewPuzzle();}
 if(g.mode==11&&g.py>=394.9f){g.bvy=-560.f;g.py=394.f;}
}
[[maybe_unused]] void callback(Body& e){
 e.x+=e.vx;e.y+=e.vy;
}
void tick(float dt){
 if(g.mode<0||g.pause)return;
 for(auto& s:g.sparks){s.t-=dt;s.x+=s.vx*dt;s.y+=s.vy*dt;}
 std::erase_if(g.sparks,[](Spark s){return s.t<=0;});
 if(g.outcome)return;
 g.t+=dt;g.flash=max(0.f,g.flash-dt);g.delay-=dt;
 int m=g.mode;
 if(m==0){
  if(g.delay<=0&&(hx()||hy())){
   g.delay=.098f;P q=add(g.player,hx()?P{hx(),0}:P{0,hy()});
   if(path(q)){g.player=q;auto i=std::find(g.chips.begin(),g.chips.end(),q);
    if(i!=g.chips.end()){g.chips.erase(i);g.score+=100;++g.pulseCharges;burst(q.x*32.f+16,q.y*32.f+16,games[m].col);}
    if(q==P{23,13}&&g.chips.empty()){g.score+=max(100,900-int(g.t*10));finish(1);}
   }
  }
  g.pulse=max(0.f,g.pulse-dt);g.phase+=dt;bool step=false;if(g.pulse==0&&g.phase>.34f){g.phase=0;step=true;}
  for(auto& e:g.ents){
   P q{int(e.x),int(e.y)};
   if(step){
    P options[4];int n=0;for(auto d:dirs){auto v=add(q,d);if(path(v)&&v.x+v.y>=4)options[n++]=v;}
    if(n){auto v=options[random(n)];
     if(random(3)==0)v=*std::min_element(options,options+n,[&](P a,P b){return abs(a.x-g.player.x)+abs(a.y-g.player.y)<abs(b.x-g.player.x)+abs(b.y-g.player.y);});
     e.x=float(v.x);e.y=float(v.y);q=v;
    }
   }
   if(q==g.player&&g.flash<=0&&g.pulse==0&&g.outcome==0){--g.hp;g.flash=1.25f;burst(q.x*32.f+16,q.y*32.f+16,RGB(255,80,100));g.player={1,1};if(g.hp==0)finish(-1);}
  }
 }
 if(m==1&&g.delay<=0){
  g.delay=max(.074f,.17f-g.score*.00065f);
  P q=add(g.snake.front(),dirs[g.dir]);
  if(g.snake.size()>1&&q==g.snake[1]){q=add(g.snake.front(),dirs[(g.dir+2)%4]);g.dir=(g.dir+2)%4;}
  bool eating=q==g.food;
  if(!eating)g.snake.pop_back();
  if(q.x<0||q.y<0||q.x>=25||q.y>=15||std::find(g.snake.begin(),g.snake.end(),q)!=g.snake.end()){finish(-1);return;}
  g.snake.push_front(q);
  if(eating){g.score+=10;burst(q.x*32.f+16,q.y*32.f+16,games[m].col);if(g.score==120)finish(1);else food();}
 }
 if(m==2){
  g.py=clampf(g.py+hy()*365.f*dt,46,434);
  g.px+=clampf(g.by-g.px,-224*dt,224*dt);g.px=clampf(g.px,46,434);
  if(g.delay<=0){g.bx+=g.bvx*dt;g.by+=g.bvy*dt;
   if(g.by<11||g.by>469){g.by=clampf(g.by,11,469);g.bvy=-g.bvy;}
   if(g.bvx<0&&hit(g.bx-10,g.by-10,20,20,30,g.py-47,17,94)){g.bx=57;g.bvx=min(580.f,-g.bvx*1.09f);g.bvy=(g.by-g.py)*7.1f;burst(g.bx,g.by,games[m].col);}
   if(g.bvx>0&&hit(g.bx-10,g.by-10,20,20,753,g.px-47,17,94)){g.bx=743;g.bvx=-min(580.f,g.bvx*1.09f);g.bvy=(g.by-g.px)*6.7f;}
   if(g.bx<-18||g.bx>818){
    bool point=g.bx>0;if(point)++g.score;else ++g.other;
    if(g.score>=5)finish(1);if(g.other>=5)finish(-1);
    g.bx=400;g.by=240;g.bvx=point?-260:260;g.bvy=105+random(70);g.delay=.65f;
   }
  }
 }
 if(m==3){
  g.px=clampf(g.px+hx()*510*dt,52,748);
  if(g.delay<=0){
   g.bx+=g.bvx*dt;g.by+=g.bvy*dt;
   if(g.bx<10||g.bx>790){g.bx=clampf(g.bx,10,790);g.bvx=-g.bvx;}
   if(g.by<10){g.by=10;g.bvy=abs(g.bvy);}
   if(g.bvy>0&&hit(g.bx-9,g.by-9,18,18,g.px-52,443,104,14)){g.by=432;g.bvy=-min(450.f,g.bvy+8);g.bvx=(g.bx-g.px)*6.7f;}
   for(int i=0;i<25;++i)if(g.cells[i]&&hit(g.bx-9,g.by-9,18,18,38+(i%5)*145,31+(i/5)*40,135,28)){
    g.cells[i]=0;g.bvy=-g.bvy;g.score+=25;burst(g.bx,g.by,games[m].col);if(g.score==625)finish(1);break;
   }
   if(g.by>502){--g.hp;if(g.hp==0)finish(-1);g.bx=g.px;g.by=376;g.bvy=-305;g.bvx=190;g.delay=.75f;}
  }
 }
 if(m>=4&&m<=6){
  float sp=m==4?475.f:m==5?300.f:310.f;
  float axis=(hx()&&hy()&&m!=4)?.707107f:1.f;
  g.px=clampf(g.px+hx()*sp*axis*dt,18,782);
  if(m!=4)g.py=clampf(g.py+hy()*sp*axis*dt,18,462);
  g.spawn-=dt;g.shot-=dt;
  if(m==4&&(key(VK_SPACE)||key('J'))&&g.shot<=0){g.bullets.push_back({g.px,g.py-17,0,-635});g.shot=.16f;}
  if(m!=6&&g.spawn<=0){
   float x=22.f+random(756);
   g.ents.push_back({x,-30.f,(m==5?random(120)-60:0)*1.f,95.f+random(80)+g.t*5.f,random(3)});
   g.spawn=m==4?max(.32f,.75f-g.t*.012f):max(.155f,.53f-g.t*.015f);
  }
  for(auto& b:g.bullets){b.y+=b.vy*dt;if(b.y< -30)b.live=false;}
  for(auto& e:g.ents){
   if(!e.live)continue;
   e.x+=e.vx*dt;e.y+=e.vy*dt;
   if(e.x<14||e.x>786){e.x=clampf(e.x,14,786);e.vx=-e.vx;}
   if(m==6&&(e.y<15||e.y>465)){e.y=clampf(e.y,15,465);e.vy=-e.vy;}
   for(auto& b:g.bullets)if(b.live&&hit(e.x-16,e.y-16,32,32,b.x-4,b.y-10,8,20)){
    e.live=b.live=false;++g.score;burst(e.x,e.y,games[m].col);break;
   }
   if(!e.live)continue;
   bool collided=hit(e.x-15,e.y-15,30,30,g.px-11,g.py-11,22,22);
   bool escaped=m!=6&&e.y>515;
   if(escaped)e.live=false;
   if((collided&&g.flash==0)||(escaped&&m==4)){
    g.flash=.9f;burst(g.px,g.py,RGB(255,98,111));
    if(m==6){g.t+=3.f;e.vx=-e.vx;e.vy=-e.vy;}
    else{e.live=false;if(--g.hp<=0)finish(-1);}
   }
  }
  std::erase_if(g.ents,[](Body b){return !b.live;});std::erase_if(g.bullets,[](Body b){return !b.live;});
  if(m==4&&g.score>=24)finish(1);
  if(m==5){g.score=min(30,int(g.t));if(g.t>=30)finish(1);}
  if(m==6){
   if(hypotf(g.px-g.cx,g.py-g.cy)<29){burst(g.cx,g.cy,games[m].col);++g.score;crystal();}
   if(g.score>=12)finish(1);else if(g.t>=25)finish(-1);
  }
 }
 if(m==7&&g.phase==0&&g.delay<=-.61f*g.round){g.phase=1;g.progress=0;}
 if(m==8){if(g.phase==0&&g.delay<=0){g.phase=1;g.delay=0;}else if(g.phase==1)g.delay+=2*dt;}
 if(m==11){
  g.bvy+=1260*dt;g.py+=g.bvy*dt;if(g.py>=395){g.py=395;g.bvy=0;}
  if((key(VK_SPACE)||key(VK_UP))&&g.py>=395)interact(0);
  g.spawn-=dt;float v=255+g.t*7;
  if(g.spawn<=0){g.ents.push_back({817,395.f,0,0,random(3)});g.spawn=1.2f+random(85)/100.f;}
  for(auto& e:g.ents){e.x-=v*dt;int h=34+e.kind*12;
   if(hit(g.px-13,g.py-31,26,30,e.x-12,395-h,36,h)&&g.flash==0){g.flash=1.2f;burst(g.px,g.py-20,games[m].col);if(--g.hp<=0)finish(-1);}
  }
  std::erase_if(g.ents,[](Body b){return b.x< -45;});g.score=min(24,int(g.t));if(g.t>=24)finish(1);
 }
}


void rect(int x,int y,int w,int h,COLORREF c){
 RECT r{x,y,x+w,y+h};SetDCBrushColor(frame,c);FillRect(frame,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
void line(int x,int y,int w,COLORREF c){rect(x,y,w,1,c);}
void txt(int x,int y,const std::wstring& s,COLORREF c=ink,int f=1){
 SelectObject(frame,fonts[f]);SetTextColor(frame,c);TextOutW(frame,x,y,s.c_str(),int(s.size()));
}
void at(float x,float y,wchar_t c,COLORREF col,int f=3){
 SelectObject(frame,fonts[f]);SetTextColor(frame,col);SIZE z{};
 GetTextExtentPoint32W(frame,&c,1,&z);
 TextOutW(frame,X+int(x)-z.cx/2,Y+int(y)-z.cy/2,&c,1);
}
void center(int x,int y,const std::wstring& s,COLORREF color,int f){
 SelectObject(frame,fonts[f]);SIZE z{};GetTextExtentPoint32W(frame,s.c_str(),int(s.size()),&z);txt(x-z.cx/2,y,s,color,f);
}
std::wstring num(int n){return std::to_wstring(n);}
void lattice(int sx=32,int sy=32){
 for(int y=sy/2;y<AH;y+=sy)for(int x=sx/2;x<AW;x+=sx)at(float(x),float(y),L'·',RGB(32,54,75),0);
}
void figure(float x,float y,int kind,COLORREF color,float t){
 bool a=int(t*9)%2==0;
 if(kind==0){
  at(x,y-9,L'☺',RGB(255,235,184),1);
  at(x-8,y+1,a?L'╲':L'╱',color,0);at(x,y+1,L'■',color,0);at(x+8,y+1,a?L'╱':L'╲',color,0);
  at(x-4,y+10,a?L'╱':L'│',RGB(193,223,251),0);at(x+4,y+10,a?L'│':L'╲',RGB(193,223,251),0);
 }else{
  at(x-8,y-7,L'◥',color,0);at(x+8,y-7,L'◤',color,0);
  at(x-4,y-2,L'•',RGB(255,237,202),0);at(x+4,y-2,L'•',RGB(255,237,202),0);at(x,y+4,L'▾',color,0);at(x-7,y+9,a?L'╱':L'▼',color,0);at(x+7,y+9,a?L'▼':L'╲',color,0);
 }
}
void splash(){
 auto c=RGB(109,233,251);
 txt(58,31,L"BOOT  /  RYUMA SYMBOL ARCADE",dim,0);
 for(int j=0;j<14;++j)for(int i=0;i<31;++i){float p=.18f+.28f*sinf(i*.32f+j*.47f-introTime*4);
  at(7+i*26.f,10+j*35.f,L'·',mix(field,c,max(0.f,p)),1);
 }
 std::wstring brand=L"MC1271 STUDIO";
 int letters=min(int(brand.size()),max(0,int(introTime*14)));
 center(480,204,L"[  "+brand.substr(0,letters)+L"  ]",c,4);
 center(480,293,L"龙 马   /   符 号 街 机",ink,3);
 std::wstring progress;
 for(int i=0;i<20;++i)progress+=introTime*10>i?L'■':L'·';
 center(480,376,progress,c,2);
 center(480,426,L"ENTER / SPACE  跳过",dim,1);
}
void menu(){
 txt(61,28,L"M C 1 2 7 1     /     S Y M B O L   A R C A D E",RGB(105,231,244),2);
 txt(58,65,L"龙马 · 符号街机",ink,4);
 txt(61,122,L"12 个独立规则  ·  全部由点、字母和符号绘制",dim,1);
 for(int i=0;i<N;++i){
  int x=60+(i%3)*282,y=172+(i/3)*96;
  bool on=i==g.choice;COLORREF c=games[i].col;
  rect(x,y,260,79,on?mix(panel,c,.115f):panel);
  line(x,y,260,on?c:RGB(40,62,90));
  txt(x+14,y+10,on?L">":L".",c,2);
  txt(x+40,y+9,games[i].name,on?ink:mix(dim,ink,.6f),2);
  txt(x+40,y+48,(i+1<10?L"0"+num(i+1):num(i+1))+L"   "+games[i].tag,c,0); if(best[i])txt(x+175,y+48,L"BEST "+num(best[i]),dim,0);
 }
 txt(62,570,games[g.choice].rule,ink,1);
 txt(62,603,L"方向键选择 / Enter 开始 / 点击卡片     F11 全屏     Esc 退出",dim,0);
}
std::wstring stat(){
 switch(g.mode){
 case 0:return L"芯片 "+num(3-int(g.chips.size()))+L"/3   生命 "+num(g.hp)+L"   脉冲 "+num(g.pulseCharges);
 case 1:return L"果实 "+num(g.score/10)+L"/12";
 case 2:return L"你 "+num(g.score)+L" : "+num(g.other)+L" 电脑";
 case 3:return L"砖块 "+num(g.score/25)+L"/25   生命 "+num(g.hp);
 case 4:return L"击落 "+num(g.score)+L"/24   生命 "+num(g.hp);
 case 5:return L"时间 "+num(g.score)+L"/30 s   生命 "+num(g.hp);
 case 6:return L"晶体 "+num(g.score)+L"/12   剩余 "+num(max(0,int(ceilf(25-g.t))))+L" s";
 case 7:return L"轮次 "+num(g.round-1)+L"/6   进度 "+num(g.progress)+L"/"+num(g.round);
 case 8:return L"完成 "+num(g.round)+L"/5"+(g.round?L"   平均 "+num(int(g.sum/g.round))+L" ms":L"");
 case 9:return L"步数 "+num(g.steps)+L"   亮灯 "+num(int(std::count(g.cells.begin(),g.cells.end(),1)));
 case 10:return L"步数 "+num(g.steps);
 default:return L"时间 "+num(g.score)+L"/24 s   生命 "+num(g.hp);
 }
}
constexpr COLORREF red=RGB(255,104,139), white=RGB(255,244,206), green=RGB(86,249,162);

void bridge(float x,float y,int n,wchar_t c,COLORREF col,int stride=17,int font=2){
 for(int i=0;i<n;++i)at(x+(i-(n-1)*.5f)*stride,y,c,col,font);
}
void game(){
 const auto& in=games[g.mode];auto c=in.col;int m=g.mode;
 txt(60,13,L"MC1271  /  "+std::wstring(in.tag),c,0);
 txt(59,35,in.name,ink,3);
 txt(276,47,in.rule,dim,1);
 txt(80,76,stat(),c,1);
 rect(X-1,Y-1,AW+2,AH+2,RGB(39,64,91));rect(X,Y,AW,AH,field);
 if(m>1)lattice();
 if(m==0){
  for(int j=0;j<15;++j)for(int i=0;i<25;++i){
   if(g.grid[j*25+i])at(i*32.f+16,j*32.f+16,L'#',mix(RGB(40,70,99),c,.28f),2);
   else at(i*32.f+16,j*32.f+16,L'·',RGB(37,65,87),0);
  }
  for(auto q:g.chips)at(q.x*32.f+16,q.y*32.f+16,L'*',white,3);
  at(752,432,L'>',g.chips.empty()?green:dim,3);
  for(auto e:g.ents)figure(e.x*32+16,e.y*32+16,1,g.pulse>0?c:red,g.pulse>0?0:g.t);
  figure(g.player.x*32.f+16,g.player.y*32.f+16,0,g.flash>0?white:c,g.t);
 }
 if(m==1){
  lattice();
  for(size_t i=0;i<g.snake.size();++i){auto p=g.snake[i];at(p.x*32.f+16,p.y*32.f+16,i?L'o':L'@',mix(c,dim,min(.55f,float(i)*.04f)),3);}
  at(g.food.x*32.f+16,g.food.y*32.f+16,L'*',white,3);
 }
 if(m==2){
  for(int j=0;j<15;++j)at(400,j*32.f+16,L':',RGB(59,77,116),2);
  for(int j=-2;j<=2;++j){at(38,g.py+j*17,L'|',c,2);at(762,g.px+j*17,L'|',red,2);}
  at(g.bx,g.by,L'o',white,3);
 }
 if(m==3){
  for(int i=0;i<25;++i)if(g.cells[i])bridge(105+(i%5)*145.f,45+(i/5)*40.f,7,L'+',mix(c,RGB(111,199,255),i/30.f),17,2);
  bridge(g.px,450,7,L'=',c,14,2);at(g.bx,g.by,L'o',white);
 }
 if(m>=4&&m<=6){
  if(m==4)for(int x=16;x<AW;x+=32)at(float(x),462,L'-',RGB(40,71,104),1);
  if(m==6)at(g.cx,g.cy,L'*',white);
  for(auto e:g.ents)at(e.x,e.y,m==5?L'%':L'X',red);
  for(auto b:g.bullets)at(b.x,b.y,L'!',white,2);
  if(m==4)at(g.px,g.py,L'^',g.flash>0?white:c);else figure(g.px,g.py,0,g.flash>0?white:c,g.t);
 }
 if(m==7){
  int show=-1;
  if(g.phase==0&&g.delay<=0){float t=-g.delay;int i=int(t/.61f);if(i<g.round&&fmodf(t,.61f)<.44f)show=g.seq[i];}
  if(g.phase==1&&g.flash>0)show=g.selected;
  center(480,139,g.phase==0?L"记住顺序":L"现在复现顺序",c,3);
  for(int i=0;i<4;++i){
   int xx=108+(i%2)*312,yy=96+(i/2)*132;
   COLORREF tint=show==i?white:mix(c,field,.47f);
   center(X+xx+136,Y+yy+15,L"[     "+num(i+1)+L"     ]",tint,4);
   center(X+xx+136,Y+yy+78,show==i?L"* * * * *":L". . . . .",tint,2);
  }
 }
 if(m==8){
  auto tint=g.phase==1?green:red;
  center(480,235,g.phase==1?L"[ ! ]":L"[ ... ]",tint,4);
  center(480,314,g.phase==1?L"现在按！":L"先等绿灯出现",tint,3);
  if(g.round)center(480,366,g.lastHit<0?L"抢跑：计 800 ms":L"上一次："+num(g.lastHit)+L" ms",dim,1);
 }
 if(m==9){
  for(int i=0;i<25;++i){float x=264+(i%5)*68.f,y=91+(i/5)*69.f;
   at(x,y,g.cells[i]?L'*':L'.',g.cells[i]?c:dim,4);
   if(g.selected==i){at(x-25,y,L'[',white,2);at(x+25,y,L']',white,2);}
  }
 }
 if(m==10){
  for(int i=0;i<9;++i){float x=290+(i%3)*110.f,y=122+(i/3)*109.f;int z=g.cells[i];
   at(x,y,z?wchar_t(L'0'+z):L'_',z?c:dim,4);
   at(x-37,y,L'[',dim,2);at(x+37,y,L']',dim,2);
  }
 }
 if(m==11){
  for(int x=12;x<AW;x+=25)at(float(x),410,L'=',dim,2);
  for(auto e:g.ents)for(int j=0;j<2+e.kind;++j)at(e.x,e.y-9-j*15,L'#',red,2);
  figure(g.px,g.py-16,0,g.flash>0?white:c,g.t);
 }
 for(auto s:g.sparks)if(s.x>=10&&s.y>=10&&s.x<790&&s.y<470)at(s.x,s.y,L'.',mix(field,s.c,min(1.f,s.t*3)),0);
 txt(80,598,in.key,ink,1);txt(485,599,L"P 暂停   R 重开   Esc 返回   F11 全屏",dim,1);
 if(g.pause||g.outcome){
  auto tint=g.pause?c:g.outcome>0?green:red;
  rect(250,219,460,180,RGB(18,32,50));line(250,219,460,tint);
  center(480,241,g.pause?L"[ 已暂停 ]":g.outcome>0?L"[ 挑战完成 ]":L"[ 挑战结束 ]",tint,4);
  center(480,303,g.pause?L"按 P 继续":stat(),ink,2);
  center(480,349,g.pause?L"Esc 返回菜单":L"Enter / R 再来一次    Esc 选其他游戏",dim,1);
 }
}
void render(){
 if(!frame)return;
 rect(0,0,W,H,RGB(9,17,31));SetBkMode(frame,TRANSPARENT);
 if(intro)splash();else if(g.mode<0)menu();else game();
}
RECT target(HWND h){
 RECT v{};GetClientRect(h,&v);int w=v.right,hg=v.bottom;
 if(w*H>hg*W){int x=hg*W/H;v.left=(w-x)/2;v.right=v.left+x;}
 else{int y=w*H/W;v.top=(hg-y)/2;v.bottom=v.top+y;}
 return v;
}
void mapClick(int x,int y){ if(intro){intro=false;return;}
 if(g.mode<0){
  for(int i=0;i<N;++i){int l=60+(i%3)*282,t=172+(i/3)*96;if(x>=l&&x<l+260&&y>=t&&y<t+79){start(i);return;}}
  return;
 }
 if(g.outcome||g.pause||x<X||x>=X+AW||y<Y||y>=Y+AH)return;
 x-=X;y-=Y;
 if(g.mode==7){
  for(int i=0;i<4;++i){int l=108+(i%2)*312,t=96+(i/2)*132;if(x>=l&&x<l+273&&y>=t&&y<t+112)interact(i);}
 }
 if(g.mode==8||g.mode==11)interact(0);
 if(g.mode==9||g.mode==10){
  int n=g.mode==9?25:9, side=g.mode==9?5:3;
  for(int i=0;i<n;++i){int cx=g.mode==9?264+i%side*68:290+i%side*110;int cy=g.mode==9?91+i/side*69:122+i/side*109;
   if(abs(x-cx)<(side==5?31:49)&&abs(y-cy)<(side==5?31:49))interact(i);
  }
 }
}
bool full=false;WINDOWPLACEMENT oldPlace{sizeof(WINDOWPLACEMENT)};
void fullscreen(HWND h){
 if(!full){GetWindowPlacement(h,&oldPlace);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
  SetWindowLongPtrW(h,GWL_STYLE,WS_POPUP|WS_VISIBLE);
  SetWindowPos(h,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED);
 }else{
  SetWindowLongPtrW(h,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);SetWindowPlacement(h,&oldPlace);SetWindowPos(h,nullptr,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);
 }
 full=!full;
}
void input(HWND h,int k){
 if(k==VK_F11){fullscreen(h);return;} if(intro){if(k==VK_RETURN||k==VK_SPACE||k==VK_ESCAPE)intro=false;return;}
 if(g.mode<0){
  if(k==VK_ESCAPE){DestroyWindow(h);return;}
  if(k==VK_RETURN||k==VK_SPACE){start(g.choice);return;}
  if(k==VK_LEFT||k=='A')g.choice=(g.choice+N-1)%N;
  if(k==VK_RIGHT||k=='D')g.choice=(g.choice+1)%N;
  if(k==VK_UP||k=='W')g.choice=(g.choice+N-3)%N;
  if(k==VK_DOWN||k=='S')g.choice=(g.choice+3)%N;
  return;
 }
 if(k==VK_ESCAPE){int m=g.mode;g=State{};g.choice=m;return;}
 if(k=='R'||(g.outcome&&k==VK_RETURN)){start(g.mode);return;}
 if(k=='P'&&!g.outcome){g.pause=!g.pause;return;}
 if(g.pause||g.outcome)return;
 int d=k==VK_RIGHT||k=='D'?0:k==VK_DOWN||k=='S'?1:k==VK_LEFT||k=='A'?2:k==VK_UP||k=='W'?3:-1;
 if(g.mode==0&&k==VK_SPACE&&g.pulseCharges>0&&g.pulse<=0){--g.pulseCharges;g.pulse=2.1f;burst(g.player.x*32.f+16,g.player.y*32.f+16,games[0].col);} if(g.mode==1&&d>=0&&!(add(g.snake.front(),dirs[d])==g.snake[1]))g.dir=d;
 if(g.mode==7&&k>='1'&&k<='4')interact(k-'1');
 if(g.mode==7&&k>=VK_NUMPAD1&&k<=VK_NUMPAD4)interact(k-VK_NUMPAD1);
 if(g.mode==8&&k==VK_SPACE)interact(0);
 if(g.mode==9){
  if(d>=0){P q=add({g.selected%5,g.selected/5},dirs[d]);if(q.x>=0&&q.x<5&&q.y>=0&&q.y<5)g.selected=q.y*5+q.x;}
  if(k==VK_SPACE||k==VK_RETURN)interact(g.selected);
 }
 if(g.mode==10&&d>=0){P q=add({g.blank%3,g.blank/3},dirs[d]);if(q.x>=0&&q.x<3&&q.y>=0&&q.y<3)interact(q.y*3+q.x);}
 if(g.mode==11&&(k==VK_SPACE||d==3))interact(0);
}
bool qa=false;
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_GETMINMAXINFO:{auto p=reinterpret_cast<MINMAXINFO*>(l);p->ptMinTrackSize={565,422};return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT cl{};GetClientRect(h,&cl);FillRect(dc,&cl,(HBRUSH)GetStockObject(BLACK_BRUSH));render();
  RECT v=target(h); SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
  if(frame&&v.right>v.left&&v.bottom>v.top)StretchBlt(dc,v.left,v.top,v.right-v.left,v.bottom-v.top,frame,0,0,W,H,SRCCOPY);
  EndPaint(h,&ps);return 0;}
 case WM_KEYDOWN:if(w<256){down[w]=true;if(!(l&(1LL<<30)))input(h,int(w));}return 0;
 case WM_KEYUP:if(w<256)down[w]=false;return 0;
 case WM_LBUTTONDOWN:{auto v=target(h);int ww=v.right-v.left,hh=v.bottom-v.top;
  if(ww>0&&hh>0)mapClick((GET_X_LPARAM(l)-v.left)*W/ww,(GET_Y_LPARAM(l)-v.top)*H/hh);
  return 0;}
 case WM_KILLFOCUS:std::fill(std::begin(down),std::end(down),false);if(!qa&&g.mode>=0&&!g.outcome)g.pause=true;return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
void initGdi(HWND h){
 HDC dc=GetDC(h);frame=CreateCompatibleDC(dc);canvas=CreateCompatibleBitmap(dc,W,H);oldCanvas=SelectObject(frame,canvas);ReleaseDC(h,dc);
 const int sizes[]{13,16,22,30,47};
 for(int i=0;i<5;++i)fonts[i]=CreateFontW(-sizes[i],0,0,0,i>=2?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,i==0?L"Consolas":L"Microsoft YaHei UI");
}
void releaseGdi(){if(frame){SelectObject(frame,oldCanvas);DeleteDC(frame);DeleteObject(canvas);}for(auto f:fonts)if(f)DeleteObject(f);}
bool bmp(const wchar_t* path){
 render();BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),W,-H,1,32,BI_RGB,DWORD(W*H*4),0,0,0,0};
 std::vector<uint32_t> buf(W*H);
 SelectObject(frame,oldCanvas);auto lines=GetDIBits(frame,canvas,0,H,buf.data(),&info,DIB_RGB_COLORS);SelectObject(frame,canvas);
 if(lines!=H)return false;
 BITMAPFILEHEADER file{0x4d42,DWORD(54+W*H*4),0,0,54};
 HANDLE f=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 DWORD wr;bool ok=WriteFile(f,&file,sizeof(file),&wr,nullptr)&&WriteFile(f,&info.bmiHeader,40,&wr,nullptr)&&WriteFile(f,buf.data(),W*H*4,&wr,nullptr);
 CloseHandle(f);return ok;
}


int selftest(HWND h){
 auto check=[](bool b,int step){return b?0:step;};
 uint32_t a=1;if(arcade_rng(&a)!=270369u||a!=270369u||!arcade_overlap(0,7,5,11)||arcade_overlap(0,5,5,11))return 21;
 auto press=[h](int k){SendMessageW(h,WM_KEYDOWN,k,0);SendMessageW(h,WM_KEYUP,k,0);};
 for(int m=0;m<N;++m){
  g=State{};g.choice=m;press(VK_RETURN);if(g.mode!=m)return 30+m;
  render();if(GetPixel(frame,1,1)==CLR_INVALID)return 60+m;
  press('P');float t=g.t;tick(.04f);if(!g.pause||t!=g.t)return 80+m;
  press('P');press('R');if(g.t!=0||g.pause)return 100+m;
  press(VK_ESCAPE);if(g.mode!=-1||g.choice!=m)return 120+m;
 }
 for(int k=0;k<50;++k){
  start(0);
  std::array<bool,375> seen{};std::queue<P> q;q.push({1,1});seen[26]=true;
  while(!q.empty()){auto u=q.front();q.pop();for(auto d:dirs){auto v=add(u,d);if(path(v)&&!seen[v.y*25+v.x]){seen[v.y*25+v.x]=true;q.push(v);}}}
  if(!seen[13*25+23]||g.ents.size()!=2||g.chips.size()!=3)return 150;
  for(auto v:g.chips)if(!seen[v.y*25+v.x])return 151;
 }
 g.ents.clear();g.chips={{2,1}};g.grid[27]=0;g.delay=0;down[VK_RIGHT]=true;tick(.02f);down[VK_RIGHT]=false;
 if(g.score!=100||!g.chips.empty()||g.player.x!=2||g.pulseCharges!=1)return 152;press(VK_SPACE);if(g.pulse<=0||g.pulseCharges!=0)return 169;
 g.chips.clear();g.player={22,13};g.grid[13*25+22]=0;g.delay=0;down[VK_RIGHT]=true;tick(.02f);down[VK_RIGHT]=false;
 if(g.outcome!=1)return 153;
 start(1);g.food={9,7};g.delay=0;tick(.01f);if(g.score!=10||g.snake.size()!=5)return 154;
 start(2);g.bx=799;g.bvx=900;g.delay=0;tick(.05f);if(g.score!=1)return 155;
 start(3);g.bx=57;g.by=42;g.bvx=g.bvy=0;g.delay=0;tick(.01f);if(g.cells[0]||g.score!=25)return 156;
 start(4);g.ents={{g.px,g.py-22,0,0}};g.spawn=99;down[VK_SPACE]=true;tick(.01f);down[VK_SPACE]=false;if(g.score!=1)return 157;
 start(5);g.t=29.999f;tick(.02f);if(g.outcome!=1)return 158;
 start(6);g.cx=g.px;g.cy=g.py;tick(.01f);if(g.score!=1)return 159;
 start(7);
 for(int j=2;j<=7;++j){g.phase=1;for(int i=0;i<j;++i)press('1'+g.seq[i]);}
 if(g.outcome!=1||g.score!=270)return 160;
 start(8);for(int j=0;j<5;++j){g.phase=1;g.delay=.2f;press(VK_SPACE);}if(g.outcome!=1||g.score!=800)return 161;
 start(9);g.cells.fill(0);lights(12);interact(12);if(g.outcome!=1)return 162;
 start(10);for(int i=0;i<8;++i)g.cells[i]=i+1;g.cells[8]=0;g.blank=8;slide(7);press(VK_RIGHT);if(g.outcome!=1)return 163;
 start(11);press(VK_SPACE);tick(.04f);if(g.py>=395)return 164;
 g.t=23.99f;tick(.04f);if(g.outcome!=1)return 165;
 return check(true,166);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE,LPSTR,int show){
 int n=0;LPWSTR* args=CommandLineToArgvW(GetCommandLineW(),&n);
 std::wstring snap=n>2?args[2]:L"", mazeShot=n>3?args[3]:L"";
 qa=n>=2&&std::wstring(args[1])==L"--selftest";
 LocalFree(args);
 SetProcessDPIAware();
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=h;wc.lpszClassName=L"MC1271SymbolArcade";wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc))return 10;
 RECT r{0,0,W,H};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 window=CreateWindowW(wc.lpszClassName,L"龙马 · MC1271 STUDIO  |  符号街机",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,h,nullptr);
 if(!window)return 11;
 initGdi(window);if(!frame||!canvas)return 12;
 if(qa){
  HWND t=window;window=nullptr;
  int result=selftest(t);
  if(!result&&!snap.empty()){g=State{};if(!bmp(snap.c_str()))result=13;}
  if(!result&&!mazeShot.empty()){start(0);if(!bmp(mazeShot.c_str()))result=14;} if(!result&&n>4){intro=true;introTime=1.78f; if(!bmp(L"studio-preview.bmp"))result=15;}
  DestroyWindow(t);releaseGdi();return result;
 }
 seed=uint32_t(GetTickCount64())^0xa4b5a6d1u;if(!seed)seed=1;
 save(false);intro=true;ShowWindow(window,show);UpdateWindow(window);
 LARGE_INTEGER frequency{},prev{},now{};QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&prev);
 MSG msg{};double acc=0;
 for(;;){
  while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
   if(msg.message==WM_QUIT){releaseGdi();return int(msg.wParam);}
   TranslateMessage(&msg);DispatchMessageW(&msg);
  }
  QueryPerformanceCounter(&now);acc+=min(.075,double(now.QuadPart-prev.QuadPart)/frequency.QuadPart);prev=now;
  bool updated=false;
  while(acc>=1./60){if(intro){introTime+=1.f/60;if(introTime>=2.2f)intro=false;}else tick(1.f/60);acc-=1./60;updated=true;}
  if(updated&&!IsIconic(window)){InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);}
  MsgWaitForMultipleObjectsEx(0,nullptr,10,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
}

