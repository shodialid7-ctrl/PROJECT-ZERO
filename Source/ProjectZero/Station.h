#pragma once
#include <cmath>
#include <string>
#include <array>
#include <algorithm>

namespace zero {
constexpr int W=17,H=13,N=W*H;
struct Vec {
 double x=0,y=0;
 Vec operator+(Vec b)const{return{x+b.x,y+b.y};}
 Vec operator-(Vec b)const{return{x-b.x,y-b.y};}
 Vec operator*(double s)const{return{x*s,y*s};}
 double len()const{return std::sqrt(x*x+y*y);}
};
inline int cell(Vec p){return int(p.x)+W*int(p.y);}
inline Vec center(int i){return {i%W+.5,i/W+.5};}
enum class Screen {Title,Play,Pause,Journal,Panel,Choice,Lost,Sealed,Sent};
struct Station {
 std::array<char,N> map{};
 int chapter=0,step=0,notes=0,spares=1,entry=0;
 bool lamp=true,hidden=false,quiet=false,run=false,alert=false;
 double charge=100,yaw=0,breath=100,grace=0,search=0,clock=0;
 Vec p,enemy;
 int goal=0,waypoint=0;
 Screen screen=Screen::Title;
 std::string msg;
 double timeout=0;
 void say(std::string s){msg=s;timeout=4;}
 int find(char c)const{for(int i=0;i<N;i++)if(map[i]==c)return i;return 0;}
 bool solid(int i)const{return i<0||i>=N||map[i]=='#'||map[i]=='D';}
 void start(int level=0,int stage=0,int pages=0){
  *this=Station{};chapter=level;step=stage;notes=pages;screen=Screen::Play;
  const char* rows[H]={
   "#################",
   "#S..#....#.....X#",
   "#...#..B.#.###..#",
   "##.##.##.D...#..#",
   "#.....#..#.#.#.##",
   "#.###.#..#.#....#",
   "#..K#...G#.#.##.#",
   "#...###..#.#..C.#",
   "##.##....#...##.#",
   "#....N.#.#.#....#",
   "#.##...#.#.###..#",
   "#..H...#...M..H.#",
   "#################"};
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)
   map[(level&1?W-1-x:x)+W*(level&2?H-1-y:y)]=rows[y][x];
  if(level==1||level==3)std::swap(map[find('K')],map[find('B')]);
  if(level>=2)std::swap(map[find('C')],map[find('H')]);
  if(level==4){std::swap(map[find('K')],map[find('N')]);std::swap(map[find('G')],map[find('B')]);}
  p=center(find(stage==0?'S':stage==1?'K':stage==2?'G':'C'));
  yaw=level&1?3.14159265:0;
  enemy=center(find('M'));goal=find('X');grace=7;
  if(stage>=1)map[find('K')]='.';
  if(stage>=2)distort();
  if(stage>=3)map[find('C')]='.';
  say("Сектор "+std::to_string(level+1)+"  /  2041");
 }
 void distort(){
  map[find('D')]='.';
  // The second passage changes the return route after power comes on.
  map[9*W+9]='.';map[3*W+7]='.';
 }
 bool visible(Vec a,Vec b)const{
  int n=int((b-a).len()*12)+1;
  for(int j=1;j<=n;j++)if(solid(cell(a+(b-a)*(double(j)/n))))return false;
  return true;
 }
 int next(int from,int to)const{
  std::array<int,N> parent{},q{};int head=0,tail=0;
  q[tail++]=to;parent[to]=to;
  while(head<tail){
   int i=q[head++];if(i==from)return parent[i];
   for(int k:{i+1,i-1,i+W,i-W})if(!solid(k)&&!parent[k]){parent[k]=i;q[tail++]=k;}
  }
  return from;
 }
 int nearItem()const{
  int best=0;double d=1.24;
  for(int i=0;i<N;i++){
   char c=map[i];if(c!='K'&&c!='G'&&c!='B'&&c!='N'&&c!='X'&&c!='H'&&c!='C')continue;
   double r=(center(i)-p).len();if(r<d&&visible(p,center(i))){d=r;best=i;}
  }return best;
 }
 int code()const{return 100+((chapter*173+214)%900);}
 char target()const{return "KGCX"[step];}
 void use(){
  if(screen!=Screen::Play)return;
  if(hidden){hidden=false;say("Вы вышли из укрытия");return;}
  int i=nearItem();char c=map[i];
  if(c=='N'){notes|=1<<chapter;screen=Screen::Journal;return;}
  if(c=='B'){if(spares<3){spares++;map[i]='.';say("Батарея +1");}return;}
  if(c=='H'){if(alert){say("Сначала скройтесь из виду");return;}hidden=true;lamp=false;return;}
  if(c!=target()){say("Сначала выполните текущую задачу");return;}
  if(c=='K'){step=1;map[i]='.';say("Карта доступа получена");}
  if(c=='G'){entry=0;screen=Screen::Panel;}
  if(c=='C'){step=3;map[i]='.';say("Запись извлечена. К шлюзу!");}
  if(c=='X'){if(chapter==4)screen=Screen::Choice;else start(chapter+1,0,notes);}
 }
 void digit(int d){
  if(screen!=Screen::Panel||d<0||d>9)return;
  entry=entry*10+d;
  if(entry==code()){step=2;distort();screen=Screen::Play;grace=7;say("Питание включено. Слышите шаги?");}
  else if(entry>=100){entry=0;say("Неверный код");}
 }
 void finish(bool transmit){
  if(screen==Screen::Choice)screen=transmit?Screen::Sent:Screen::Sealed;
 }
 std::string checkpoint()const{
  return std::to_string(chapter)+"|"+std::to_string(step)+"|"+std::to_string(notes);
 }
 bool restore(const std::string& data){
  if(data.size()<5||data.size()>6||data[1]!='|'||data[3]!='|')return false;
  if(data[0]<'0'||data[0]>'4'||data[2]<'0'||data[2]>'3')return false;
  int flags=0;
  for(size_t i=4;i<data.size();++i){
   if(data[i]<'0'||data[i]>'9')return false;
   flags=10*flags+data[i]-'0';
  }
  if(flags>31)return false;
  start(data[0]-'0',data[2]-'0',flags);
  return true;
 }
 void reload(){if(spares&&charge<99){--spares;charge=100;lamp=true;}}
 void tick(double dt,double f,double side,bool sneak,bool sprint){
  if(screen!=Screen::Play)return;
  clock+=dt;timeout-=dt;grace-=dt;
  quiet=sneak;run=sprint&&!quiet&&breath>1&&!hidden&&(f||side);
  breath=std::clamp(breath+dt*(run?-20:12),0.,100.);
  if(lamp){charge=std::max(0.,charge-dt*.72);if(charge<=0)lamp=false;}
  if(!hidden){
   Vec v{std::cos(yaw)*f-std::sin(yaw)*side,std::sin(yaw)*f+std::cos(yaw)*side};
   v=v*(dt*(run?2.35:quiet?.65:1.4)/std::max(1.,v.len()));
   auto freeAt=[&](Vec a){for(double x:{-.14,.14})for(double y:{-.14,.14})if(solid(cell(a+Vec{x,y})))return false;return true;};
   if(freeAt({p.x+v.x,p.y}))p.x+=v.x;
   if(freeAt({p.x,p.y+v.y}))p.y+=v.y;
  }
  if(step<2||grace>0)return;
  double dist=(p-enemy).len();
  alert=!hidden&&visible(enemy,p)&&dist<(lamp?6.:quiet?1.6:3.6);
  if(alert||(!hidden&&run&&dist<4)){goal=cell(p);search=3;}
  else search-=dt;
  if(!hidden&&dist<.39&&visible(enemy,p)){screen=Screen::Lost;return;}
  if(search<=0&&cell(enemy)==goal){waypoint=(waypoint+1)%3;goal=find("XMG"[waypoint]);}
  Vec dest=center(next(cell(enemy),goal));
  if(!visible(enemy,dest))dest=center(cell(enemy));
  Vec diff=dest-enemy;
  if(cell(enemy)==goal&&alert)diff=p-enemy;
  if(diff.len()>.001)enemy=enemy+diff*std::min(1.,dt*(search>0?1.13+chapter*.05:.54)/diff.len());
 }
};
}
