#include "../Source/ProjectZero/Station.h"
#include <cassert>
#include <iostream>
using namespace zero;
void walk(Station& s,char key){
 int target=s.find(key);assert(target);
 for(int n=0;n<5000;n++){
  if(s.nearItem()==target){s.use();return;}
  int pos=cell(s.p);
  Vec delta=center((center(pos)-s.p).len()>.04?pos:s.next(pos,target))-s.p;
  if(pos!=target && (center(pos)-s.p).len()>.04){
    int ahead=s.next(pos,target);
    if(s.visible(s.p,center(ahead)))delta=center(ahead)-s.p;
  }
  s.yaw=atan2(delta.y,delta.x);s.tick(.02,1,0,false,true);
  assert(s.screen==Screen::Play);
 }assert(false);
}
int main(){
 Station s;s.start();
 for(int i=0;i<5;i++){
  assert(s.chapter==i);walk(s,'N');assert(s.screen==Screen::Journal);s.screen=Screen::Play;
  walk(s,'K');walk(s,'G');assert(s.screen==Screen::Panel);
  s.digit(9);s.digit(9);s.digit(9);assert(s.step==1);
  for(char c:std::to_string(s.code()))s.digit(c-'0');
  assert(s.step==2);walk(s,'C');walk(s,'X');
  std::cout<<"Sector "<<i+1<<" OK\n";
 }
 assert(s.screen==Screen::Choice&&s.notes==31);
 Station other=s;s.finish(true);other.finish(false);
 assert(s.screen==Screen::Sent&&other.screen==Screen::Sealed);
 for(auto invalid:{"","-1|1|3","9|0|0","3|4|0","4|3|32","4|1|q","4|1|1abc"})assert(!s.restore(invalid));
 for(int i=0;i<5;i++)for(int j=0;j<4;j++){
  s.start(i,j,31);Station copy;
  assert(copy.restore(s.checkpoint())&&copy.map==s.map&&copy.checkpoint()==s.checkpoint());
  assert(cell(copy.p)==cell(s.p));
  int a=cell(s.p);assert(s.next(a,s.find(s.target()))!=a);
 }
 s.start();s.charge=.001;s.tick(.1,0,0,false,false);assert(!s.lamp);
 s.reload();assert(s.lamp&&s.charge==100&&s.spares==0);
 s.p=center(s.find('H'));s.use();assert(s.hidden);s.use();assert(!s.hidden);
 s.screen=Screen::Pause;auto time=s.clock;s.tick(.1,1,1,false,true);assert(time==s.clock);
 std::cout<<"20 checkpoint round trips, invalid saves, both endings, light, shelter, pause OK\n";
 s.start(0,2);s.enemy=s.p;s.grace=0;s.tick(.01,0,0,false,false);assert(s.screen==Screen::Lost);
}
