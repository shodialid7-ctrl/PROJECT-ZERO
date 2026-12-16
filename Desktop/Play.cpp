#define NOMINMAX
#include <windows.h>
#include <fstream>
#include <vector>
#include "../Source/ProjectZero/Station.h"
using namespace zero;
Station s;
constexpr int X=960,Y=540;
unsigned int image[Y][X];
double depth[X];
std::string save;
bool down(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
void checkpoint(){
 save=s.checkpoint();
 std::ofstream out("ProjectZero.sav");
 if(!(out<<save))s.say("Сохранение доступно только в памяти");
}
void key(int k){
 auto prev=s.screen;
 if(prev==Screen::Title){
  if(k==VK_RETURN){s.start();checkpoint();}
  if(k=='C'&&!s.restore(save))s.say("Нет сохранения");
 }else if(prev==Screen::Play){
  if(k=='E')s.use();
  if(k=='F'&&!s.hidden&&s.charge>0)s.lamp=!s.lamp;
  if(k=='R'&&!s.hidden)s.reload();
  if(k=='J')s.screen=Screen::Journal;
  if(k==VK_ESCAPE||k=='P')s.screen=Screen::Pause;
 }else if(prev==Screen::Panel){
  if(k>='0'&&k<='9')s.digit(k-'0');
  if(k==VK_BACK)s.entry/=10;
  if(k==VK_ESCAPE||k=='E')s.screen=Screen::Play;
 }else if(prev==Screen::Pause||prev==Screen::Journal){
  if(k=='M')s.screen=Screen::Title;
  else if(k=='E'||k=='P'||k=='J'||k==VK_ESCAPE)s.screen=Screen::Play;
 }else if(prev==Screen::Lost){if(k==VK_RETURN)s.restore(save);}
 else if(prev==Screen::Choice){if(k=='1'||k=='2')s.finish(k=='2');}
 else if(k==VK_RETURN)s.screen=Screen::Title;
 if((prev==Screen::Play||prev==Screen::Panel)&&save!=s.checkpoint())checkpoint();
}
unsigned tint(unsigned col,double v){
 v=std::clamp(v,0.,1.);
 return (unsigned((col>>16)*v)<<16)|(unsigned(((col>>8)&255)*v)<<8)|unsigned((col&255)*v);
}
void render(){
 Vec front{cos(s.yaw),sin(s.yaw)},right{-front.y,front.x};
 for(int x=0;x<X;x++){
  double u=(x-480)/540.;
  Vec ray=front+right*u;
  double t=.01;int i=0;
  for(;t<25;t+=.013){i=cell(s.p+ray*t);if(s.solid(i))break;}
  depth[x]=t;
  Vec end=s.p+ray*t;
  double a=fabs(end.x-round(end.x))<.014?end.y:end.x;
  a-=floor(a);
  int half=int(335/t);
  for(int y=0;y<Y;y++){
   int h=y-270;
   double f=std::min(t,335./(abs(h)+1));
   double light=(.44+(s.lamp?1.65*exp(-4*u*u-h*h/58000.):0))/(1+.16*f*f);
   unsigned c;
   if(abs(h)<half){
    double v=(h/double(half)+1)/2;
    c=s.map[i]=='D'?0xbe5828:0x74898d;
    if(v>.56&&v<.65)c=s.step>=2?0xb23921:0x176676;
    if(a<.024||a>.976||v>.9||v<.1)c=0x203139;
    if(a>.08&&a<.92&&v>.16&&v<.175)c=0xb3d7cf;
    if(a<.06||a>.94)light*=.75;
   }else{
    Vec q=s.p+ray*f;
    c=h<0?0x22333a:0x3e5053;
    if(fabs(q.x-round(q.x))<.012||fabs(q.y-round(q.y))<.012)c=0x10181d;
    if(h<0&&fabs(q.x-floor(q.x)-.5)<.22&&fabs(q.y-floor(q.y)-.5)<.065){c=s.step>=2?0xff8352:0xc3ffff;light=.92;}
   }
   image[y][x]=s.hidden?0x050909:tint(c,light);
  }
 }
 struct Item{double z,b;char c;};
 std::vector<Item> items;
 for(int i=0;i<=N;i++){
  char c=i==N?'!':s.map[i];
  if(i==N&&s.step<2)continue;
  if(std::string("KGCXHBN!").find(c)==std::string::npos)continue;
  Vec d=(i==N?s.enemy:center(i))-s.p;
  double z=front.x*d.x+front.y*d.y;
  if(z>.12&&!s.hidden)items.push_back({z,d.x*right.x+d.y*right.y,c});
 }
 std::sort(items.begin(),items.end(),[](Item a,Item b){return a.z>b.z;});
 for(auto item:items){
  auto [z,b,c]=item;int cx=int(480+540*b/z),w=int(83/z),bottom=int(270+335/z);
  int height=int((c=='!'?585:c=='H'||c=='X'?495:265)/z);
  for(int x=std::max(0,cx-w);x<std::min(X,cx+w);x++)if(depth[x]>z)
   for(int y=std::max(0,bottom-height);y<std::min(Y,bottom);y++){
    double u=abs(x-cx)/double(w),v=(bottom-y)/double(height);
    if(c=='!'){
     if((v>.8&&u>.47)||(v<.38&&u<.24))continue;
     image[y][x]=(v>.892&&v<.91&&u>.14&&u<.35)?0xff351c:0x050509;
    }else{
     unsigned accent=c=='H'?0x368fff:c=='X'?0x33e5a0:c=='N'?0xf1ffff:0xffb630;
     image[y][x]=v>.82||u>.94?accent:0x122227;
    }
   }
 }
}
const wchar_t* logs[]={L"01  Через минуту из пустой шахты позвонил я сам.",L"02  Копия не видит в темноте. Иди тихо.",L"03  Синий шкаф глушит сигнал.",L"04  На всех записях слышен твой пульс.",L"05  Передатчик отправит наверх и твой второй голос."};
std::wstring wide(const std::string& t){
 std::wstring r(t.size(),0);r.resize(MultiByteToWideChar(CP_UTF8,0,t.data(),int(t.size()),r.data(),int(r.size())));return r;
}
void draw(HDC dc){
 auto label=[&](int y,std::wstring t,int size=20,COLORREF color=RGB(219,242,240)){
  HFONT font=CreateFontW(-size,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
  auto old=SelectObject(dc,font);SetTextColor(dc,color);SetBkColor(dc,RGB(6,14,17));SetTextAlign(dc,TA_CENTER);
  TextOutW(dc,480,y,t.c_str(),int(t.size()));SelectObject(dc,old);DeleteObject(font);
 };
 auto gold=RGB(255,180,64);
 if(s.screen==Screen::Play){
  render();BITMAPINFO bi{};auto& b=bi.bmiHeader;b.biSize=sizeof(b);b.biWidth=X;b.biHeight=-Y;b.biPlanes=1;b.biBitCount=32;
  SetDIBitsToDevice(dc,0,0,X,Y,0,0,0,Y,image,&bi,DIB_RGB_COLORS);
  int i=cell(s.p);Vec d=center(s.next(i,s.find(s.target())))-s.p;
  double angle=atan2(d.y,d.x)-s.yaw;
  const wchar_t* goal[]={L"Карта",L"Генератор",L"Запись",L"Шлюз"};
  label(14,L"Сектор 0"+std::to_wstring(s.chapter+1)+L"    /    "+goal[s.step]+L"    •    Свет "+std::to_wstring(int(s.charge))+L"%    •    Батареи "+std::to_wstring(s.spares));
  label(50,cos(angle)>.92?L"↑":cos(angle)<-.92?L"↓":sin(angle)>0?L"→":L"←",32,gold);
  label(260,L"+",15);
  if(s.alert)label(100,L"ЭХО ВИДИТ ВАС",22,RGB(255,85,60));
  int j=s.nearItem();
  if(s.hidden)label(350,L"E   Выйти из укрытия");
  else if(j){
   const wchar_t* names[]={L"Карта",L"Генератор",L"Запись",L"Шлюз",L"Укрытие",L"Батарея",L"Журнал"};
   label(350,std::wstring(L"E   ")+names[std::string("KGCXHBN").find(s.map[j])],22,gold);
  }
  if(s.timeout>0)label(426,wide(s.msg));
  label(505,L"E действие   F свет   R батарея   Ctrl тихо   Shift бег   J журнал   Esc пауза",17);
  return;
 }
 RECT area{0,0,X,Y};FillRect(dc,&area,(HBRUSH)GetStockObject(BLACK_BRUSH));
 label(68,L"Z E R O     /     2 0 4 1",18,gold);
 switch(s.screen){
 case Screen::Title:
  label(145,L"PROJECT ZERO",62);label(250,L"Из шахты пришёл сигнал бедствия. Вы узнали свой голос.");
  label(303,L"WASD — движение     ← → — поворот     E — действие");
  label(350,L"Следуйте за стрелкой. Синие шкафы скрывают вас от Эха.");
  label(422,save.empty()?L"ENTER   Войти в комплекс":L"ENTER   Новая игра           C   Продолжить",24,gold);break;
 case Screen::Panel:
  label(150,L"ПЕРЕЗАПУСК",38);
  label(239,L"Введите цифры в обратном порядке    "+std::to_wstring(s.code()%10)+L"   "+std::to_wstring(s.code()/10%10)+L"   "+std::to_wstring(s.code()/100));
  label(292,std::to_wstring(s.entry),34,gold);label(400,L"0–9   Ввод      Backspace   Стереть      E   Отойти");break;
 case Screen::Lost:label(200,L"СВЯЗЬ ПОТЕРЯНА",40);label(325,L"ENTER   Вернуться к контрольной точке");break;
 case Screen::Pause:label(200,L"ПАУЗА",40);label(325,L"Esc   Продолжить       M   Меню");break;
 case Screen::Journal:for(int i=0;i<5;i++)label(140+i*47,s.notes&(1<<i)?logs[i]:L"—");label(430,L"J   Закрыть");break;
 case Screen::Choice:label(190,L"«Выпусти меня», — говорит ваш голос.",30);label(325,L"1   Запечатать шахту       2   Передать записи",23,gold);break;
 case Screen::Sent:case Screen::Sealed:
  label(180,s.screen==Screen::Sent?L"РЕТРАНСЛЯЦИЯ":L"ТИШИНА",40);
  label(263,s.screen==Screen::Sent?L"Телефоны по всему городу звонят вашим голосом.":L"Связь оборвалась. Впервые за пять смен голос замолчал.");
  label(380,L"ENTER   Меню");break;
 default:break;
 }
}
LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
 if(msg==WM_KEYDOWN){if(!(l&(1L<<30)))key(int(w));return 0;}
 if(msg==WM_KILLFOCUS&&s.screen==Screen::Play)s.screen=Screen::Pause;
 return DefWindowProcW(hwnd,msg,w,l);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE,LPSTR,int){
 std::ifstream in("ProjectZero.sav");in>>save;Station test;if(!test.restore(save))save.clear();in.close();
 WNDCLASSW wc{};wc.hInstance=h;wc.lpszClassName=L"ProjectZeroDesktop";wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
 if(!RegisterClassW(&wc))return 1;
 HWND win=CreateWindowW(wc.lpszClassName,L"PROJECT ZERO  |  Five Sectors • Desktop",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,1000,610,nullptr,nullptr,h,nullptr);
 if(!win)return 2;
 HDC dc=GetDC(win),mem=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,X,Y);SelectObject(mem,bmp);
 DWORD last=GetTickCount();
 for(;;){
  MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)return 0;DispatchMessageW(&msg);}
  DWORD now=GetTickCount();double dt=std::min(.055,(now-last)*.001);last=now;
  if(GetForegroundWindow()==win&&s.screen==Screen::Play){
   s.yaw+=(down(VK_RIGHT)-down(VK_LEFT))*dt*2.1;
   s.tick(dt,down('W')-down('S'),down('D')-down('A'),down(VK_CONTROL),down(VK_SHIFT));
  }
  if(!IsIconic(win)){draw(mem);RECT r;GetClientRect(win,&r);StretchBlt(dc,0,0,r.right,r.bottom,mem,0,0,X,Y,SRCCOPY);}
  Sleep(12);
 }
}
