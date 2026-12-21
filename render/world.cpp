// Headless TADC Sandbox world. Fixed 10 ms physics steps.
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <cstdint>
using namespace std;
constexpr float PI=3.14159265f,T=2*PI;
using C=unsigned;
struct V{
 float x=0,y=0,z=0;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(float k)const{return{x*k,y*k,z*k};}
 float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
 float len()const{return sqrtf(dot(*this));}
 V unit()const{return *this*(1/max(.0001f,len()));}
 V flat()const{return{x,0,z};}
};
V up{0,1,0};
V dir(float a){return{sinf(a),0,cosf(a)};}
V side(float a){return{cosf(a),0,-sinf(a)};}
float t=0;
V player{0,0,-9};
int costume(int i){return i;}
struct Motion{
 float wave=0,phase=0,speed=0,air=0,fall=0,land=0;
 void update(float distance,float dt,bool grounded,float vertical,int id){
  float actual=min(10.f,distance/dt);
  speed+=(actual-speed)*(1-expf(-dt*20));
  if(speed<.03f)speed=0;
  if(grounded&&air>.35f)land=air;
  land*=expf(-dt*13);
  air+=((grounded?0.f:1.f)-air)*(1-expf(-dt*17));
  fall+=(clamp(-vertical*.13f,-1.f,1.f)-fall)*(1-expf(-dt*12));
  // Each phase represents a full left/right cycle. Stop advancing against walls.
  float cycle=(id==0?3.9f:id==-1?2.69f:3.16f)+.31f*max(0.f,speed-5.8f);
  if(grounded)phase=fmodf(phase+distance/cycle,1.f);
 }
};
float turn(float from,float to,float dt){
 return from+remainderf(to-from,T)*(1-expf(-dt*19));
}
int zone=0;
// Each performer owns a clock and a route, even while the player is elsewhere.
enum class Task { Park, Roam, ToHall, ToRoom, Home, ToCorridor, Return };
struct Routine{
 int trip=-1,slot=0,stage=-1;bool aboard=false;
 Task task=Task::Roam;
 V goal{},via{};
 float homeIn=0,wait=0,pause=0,chat=0,cooldown=0,repath=0,stuck=0;
 int partner=-1,topic=0,visits=0,rounds=0,last=-1;
 unsigned seed=0;
 bool ready=false;
 int pick(int n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
 void aim(V q){goal=q.flat();repath=stuck=wait=0;}
};
struct Actor{V p;float a=PI;bool follow=false;Motion walk;int zone=0;Routine mind;};
Actor cast[7];
void troupe(){
 V homes[]={{-3,0,-5},{3,0,-5},{-6,0,2},{6,0,3},{-4,0,7},{1.9f,0,1},{4,0,-1}};
 for(int i=0;i<7;i++)cast[i]={homes[i],atan2f(-homes[i].x,-9-homes[i].z)};
}
const C palette[]={0xfc3033,0xffbd0c,0x1bb547,0x1869ff,0xb337e9,0xff6597,0x18ddd9,0xfff9e0};
struct Prop{int type,color;V p;int zone=0;};
vector<Prop> props;
struct Toss{V p,v;C c;int zone=0;};
vector<Toss> balls;
float heightOf(int type){return type==8?.34f:type==9?.23f:type==12?4.f:1.5f;}
float radiusOf(int type){return type==8?1.55f:type==12?.24f:.75f;}
constexpr float tentRadius=32.f, extra=tentRadius-20.f, lawnRadius=115.f;
constexpr float balcony=tentRadius-4.f;
const V podiums[]={{17,2.85f,-9},{21,5.56f,-7},{25,8,-5},{-17,2.85f,-9},{-21,5.56f,-7},{-25,8,-5}};
const float podiumRadius=1.83f;
const float hallW=4.8f,hallL=17.f,roomW=6.4f,roomL=6.5f;
float limitX(){return zone==1?hallW:roomW;}
float limitZ(){return zone==1?hallL:roomL;}
V doorPos(int n){return {(n%2?1.f:-1.f)*(hallW-.2f),0,-10.5f+7*(n/2)};}
struct Furniture{float x,z,w,d,h;};
const Furniture fittings[]={{-3.83f,2.64f,2.86f,4.32f,.91f},{4.38f,3.3f,2.5f,1.55f,1.19f},{5.84f,-1.51f,.94f,3.f,3.68f}};
bool over(V p,Furniture f){return abs(p.x-f.x)<f.w*.5f&&abs(p.z-f.z)<f.d*.5f;}
void keepInside(V& p,float margin){
 p.x=clamp(p.x,-limitX()+margin,limitX()-margin);
 p.z=clamp(p.z,-limitZ()+margin,limitZ()-margin);
}
constexpr V lake{-45,0,-56},wheel{32,0,-70},roundabout{51,0,-43},rail{65,0,-72};
constexpr float lakeRadius=18;
const V stations[]={{-26,0,-56},{32,0,-65},{51,0,-35},{65,0,-55}};
const float tripTimes[]={23,22,15,17};
// Two visitor seats plus two player positions on each attraction.
constexpr int lan=1;
float cycles[4]{},outingDelay=6;
int nextRide=0,nextPair=1;
void resetPark(){
 fill_n(cycles,4,0.f);outingDelay=6;nextRide=0;nextPair=1;
}
bool wet(V p){return (p.flat()-lake).len()<lakeRadius&&!(p.x>-32&&abs(p.z+56)<1.81f);}
float phaseOf(int i){
 float u=cycles[i];
 if(i==3)return T*(u-.78f*sinf(T*u)/T);
 return T*(i==2?2:1)*(u-sinf(T*u)/T);
}
V track(float a){
 float h=1.18f+5.4f*(1-cosf(a))+3.35f*(1-cosf(3*a))+.84f*(1-cosf(5*a));
 return rail+V{16*sinf(a),h,13*cosf(a)};
}
V seat(int i,float a){
 if(i==0)return lake+V{13.5f*cosf(a),.59f+.061f*sinf(t*3),11.8f*sinf(a)};
 if(i==1)return wheel+V{10.5f*sinf(a),11.46f-10.5f*cosf(a),1.62f};
 if(i==2)return roundabout+dir(a)*4.58f+up*(.81f+.329f*(1-cosf(3*a)));
 return track(a)+up*.46f;
}
float facing(int i,float a){
 if(i==1)return 0;
 V d=seat(i,a+.018f)-seat(i,a-.018f);
 return atan2f(d.x,d.z);
}
V passenger(int r,float a,int slot,float &angle){
 if(r==2)a+=slot*T/8;
 if(r==3)a-=.173f*(slot/2);
 angle=facing(r,a);
 V p=seat(r,a);
 if(r==2)return p;
 if(r==3)return p+side(angle)*((slot%2?.44f:-.44f));
 return p+side(angle)*(slot%2?.51f:-.51f)+dir(angle)*(slot<2?.45f:-.54f);
}
void boardParty(int r,V origin){
 for(int i=lan?1:0;i<7;i++){
  auto &n=cast[i];auto &s=n.mind;
  if(n.zone||!n.follow||(n.p-origin).len()>10)continue;
  for(int slot=2;slot<=3;slot++){
   bool used=false;
   for(auto &v:cast)if(v.mind.trip==r&&v.mind.slot==slot)used=true;
   if(!used){s.trip=r;s.slot=slot;s.stage=4;break;}
  }
 }
}
bool footprint(V p,V q,float r){return abs(p.x-q.x)<r&&abs(p.z-q.z)<r;}
float surface(V p,float ceiling){
 float h=0,r=p.flat().len();
 if(zone>=2)for(auto f:fittings)if(over(p,f)&&ceiling>=f.h)h=max(h,f.h);
 if(!zone)for(V q:podiums)if(ceiling>=q.y&&(p-q).flat().len()<=podiumRadius)h=max(h,q.y);
 if(!zone&&ceiling>=8&&r<tentRadius&&(r>=balcony-.06f||r<2.6f||abs(abs(p.x)-5)<.73f||abs(abs(p.z)-5)<.73f))h=8;
 if(!zone)for(float k:{-1.f,1.f})for(int i=0;i<3;i++){
  V d{k*(i==1?12.f:10.f),0,-3+i*3.f};
  float y=1.4f*(i+1)+(i==2?2:0);
  if(ceiling>=y&&footprint(p,d,1.5f))h=max(h,y);
 }
 for(auto o:props)if(o.zone==zone){
  float y=o.p.y+heightOf(o.type);
  if(y<=ceiling&&footprint(p,o.p,radiusOf(o.type)))h=max(h,y);
 }
 return h;
}
bool walkable(V p,int area){
 if(area==0){
  float r=p.len();
  if(r<.9f||r>lawnRadius-1||wet(p))return false;
  for(V q:podiums)if((p-q).flat().len()<podiumRadius+.4f)return false;
  if(r>balcony-.05f&&r<tentRadius+.6f&&!(abs(p.x)<1.65f&&abs(p.z)>balcony-1))return false;
  for(float k:{-1.f,1.f}){
   for(int i=0;i<3;i++)if(footprint(p,{k*(i==1?12.f:10.f),0,-3+i*3.f},1.93f))return false;
   for(float j:{-1.f,1.f})if(footprint(p,{k*16.7f+j*2.52f,0,13.44f},1.72f))return false;
  }
 }else if(area==1){
  if(abs(p.x)>3.76f||abs(p.z)>15.7f)return false;
 }else{
  if(abs(p.x)>5.69f||abs(p.z)>5.53f||(p.z>4.35f&&abs(p.x)<3))return false;
  for(auto f:fittings)if(abs(p.x-f.x)<f.w*.5f+.4f&&abs(p.z-f.z)<f.d*.5f+.4f)return false;
 }
 for(auto &o:props)if(o.zone==area&&o.p.y<2.42f&&footprint(p,o.p,radiusOf(o.type)+.37f))return false;
 return true;
}
bool passage(V a,V b,int area){
 V v=b-a;int steps=max(1,int(ceilf(v.len()*16)));
 for(int j=1;j<=steps;j++)if(!walkable(a+v*(float(j)/steps),area))return false;
 return true;
}
V waypoint(V a,V b,int area){
 if(passage(a,b,area))return b;
 // Half-unit grid, used only for detours. Keep the closest reachable tile
 // when a player has built over an intended destination.
 constexpr int N=137,mid=N/2;
 auto cell=[](float x){return clamp(int(roundf(x*2))+mid,0,N-1);};
 auto pos=[](int i){return V{(i%N-mid)*.5f,0,(i/N-mid)*.5f};};
 int start=cell(a.z)*N+cell(a.x);
 int prev[N*N],queue[N*N];fill_n(prev,N*N,-1);
 prev[start]=start;queue[0]=start;
 int first=0,count=1,best=start;float dist=(a-b).len();
 while(first<count){
  int k=queue[first++];
  float d=(pos(k)-b).len();
  if(d<dist){dist=d;best=k;if(d<.36f)break;}
  for(int step:{1,-1,N,-N}){
   int j=k+step;
   if(j<0||j>=N*N||abs(k%N-j%N)>1||prev[j]!=-1)continue;
   prev[j]=-2;
   if(walkable(pos(j),area)){prev[j]=k;queue[count++]=j;}
  }
 }
 while(best!=start){
  if(passage(a,pos(best),area)||prev[best]==start)return pos(best);
  best=prev[best];
 }
 return a;
}
const V stops[]={{-1.24f,0,-4.73f},{1.24f,0,-4.73f},{-4,0,-1},{4,0,1},{-4,0,7},{3,0,10},
 {-6,0,-7},{-2,0,-11},{6,0,-9},{8,0,5},{-6,0,12},{0,0,14},{-9,0,6},{6,0,-1},{21,0,4},{-21,0,4},{7,0,21},{-7,0,21},{-10,0,-19},{10,0,-19}};
const V homeSpots[]={{-1.26f,0,1.48f},{2.55f,0,2.26f},{0,0,3.54f},{3.87f,0,-1.3f},{-.62f,0,-.84f}};
V entry(int i){V q=doorPos(costume(i)+1);q.x=copysignf(3.49f,q.x);return q;}
void leaveChat(int i){
 auto &m=cast[i].mind;
 if(m.partner>=0){
  auto &other=cast[m.partner].mind;
  if(other.partner==i){other.partner=-1;other.chat=0;other.cooldown=6;}
 }
 m.partner=-1;m.chat=0;m.cooldown=6;
}
void initialize(int i){
 auto &n=cast[i];auto &s=n.mind;
 s.seed=(i+1)*94813u+unsigned(t*50);s.ready=true;
 const float departures[]={24,46,10,33,3,55,17};
 s.homeIn=departures[i];s.cooldown=i<2?0:2+i*.54f;
 s.aim(stops[i]);
 if(i==2)s.aim(stops[10]);
 if(i==4)s.aim(stops[11]);
 if(i==5)s.aim(stops[3]);
 if(i==6)s.aim(stops[8]);
 if(n.zone==1){s.task=Task::ToRoom;s.aim(entry(i));}
 if(n.zone>=2){
  s.task=n.zone==costume(i)+3?Task::Home:Task::ToCorridor;
  s.aim(s.task==Task::Home?homeSpots[0]:V{0,0,-5});
 }
}
void traverse(int i,int area,V pos,Task next,V goal){
 auto &n=cast[i];auto &s=n.mind;
 n.zone=area;n.p=pos;n.walk={};s.task=next;s.aim(goal);s.wait=.28f;
 n.a=atan2f(goal.x-pos.x,goal.z-pos.z);
}
// Reuse normal steering and the tent doorway for both legs of a park outing.
void nextStop(int i){
 auto &s=cast[i].mind;
 float lane=s.slot==2?-.73f:.73f;
 V gate{lane,0,-36},door{lane,0,-26};
 V fork=s.trip==0?V{-12,0,-46}:V{24,0,-46};
 if(s.trip==3)fork={31,0,-56};
 fork.x+=lane;
 switch(++s.stage){
  case 0:case 7:s.aim(door);break;
  case 1:case 6:s.aim(gate);break;
  case 2:case 5:s.aim(fork);break;
  case 3:s.aim(stations[s.trip]+V{lane,0,0});break;
  case 4:s.wait=60;break;
  default:s.trip=-1;s.task=Task::Roam;s.aim(stops[i]);break;
 }
}
void outings(float dt){
 bool busy=false;
 int group[4]{},waiting[4]{};
 for(auto &n:cast){
  auto &s=n.mind;
  if(s.trip<0)continue;
  if(s.task==Task::Park){
   busy=true;
   if(s.stage<=4)group[s.trip]++;
   if(s.stage==4)waiting[s.trip]++;
  }
 }
 for(int r=0;r<4;r++){
  if(waiting[r]&&waiting[r]==group[r]&&!cycles[r])cycles[r]=.00001f;
 }
 if(busy||(outingDelay-=dt)>0)return;
 int pair[2],count=0;
 for(int j=0;j<7&&count<2;j++){
  int i=(nextPair+j)%7;auto &n=cast[i];auto &s=n.mind;
  if((lan&&i==0)||n.zone||n.follow||s.task!=Task::Roam||s.pause>0||s.homeIn<2||s.partner>=0||n.p.len()>tentRadius)continue;
  pair[count++]=i;
 }
 if(count<2){outingDelay=1;return;}
 int r=nextRide;
 for(int j=0;j<2;j++){
  auto &s=cast[pair[j]].mind;s.task=Task::Park;s.trip=r;s.slot=j+2;s.stage=-1;nextStop(pair[j]);
 }
 nextPair=(pair[1]+1)%7;nextRide=(r+1)%4;outingDelay=7;
}
void stepRides(float dt){
 for(int r=0;r<4;r++){
  if(!cycles[r])continue;
  cycles[r]+=dt/tripTimes[r];
  if(cycles[r]>=1)cycles[r]=0;
 }
 for(int i=lan?1:0;i<7;i++){
  auto &n=cast[i];auto &s=n.mind;
  if(s.trip<0||s.stage!=4)continue;
  int r=s.trip;
  if(cycles[r]){
   n.p=passenger(r,phaseOf(r),s.slot,n.a);n.walk={};s.aboard=true;
  }else if(s.aboard){
   n.p=stations[r]+V{s.slot==2?-.8f:.8f,0,0};s.aboard=false;
   if(n.follow)s=Routine{};else nextStop(i);
  }
 }
}
void arrival(int i){
 auto &n=cast[i];auto &s=n.mind;
 switch(s.task){
  case Task::Park:nextStop(i);break;
  case Task::Roam:{
   constexpr int count=sizeof(stops)/sizeof(stops[0]);int j=s.pick(count);if(j==s.last)j=(j+3)%count;s.last=j;
   s.aim(stops[j]);s.wait=.85f+s.pick(25)*.1f;
   break;
  }
  case Task::ToHall:traverse(i,1,{0,0,-14.93f},Task::ToRoom,entry(i));break;
  case Task::ToRoom:
   traverse(i,costume(i)+3,{0,0,-4.84f},Task::Home,homeSpots[(i+s.visits)%4]);s.visits++;s.rounds=0;break;
  case Task::Home:
   if(++s.rounds>=3){s.task=Task::ToCorridor;s.aim({0,0,-5.1f});}
   else s.aim(homeSpots[(i+s.visits+s.rounds)%5]);
   s.wait=2.5f+s.pick(16)*.1f;
   break;
  case Task::ToCorridor:traverse(i,1,entry(i)*.99f,Task::Return,{0,0,-15.33f});break;
  case Task::Return:
   traverse(i,0,{0,0,extra+16.45f},Task::Roam,stops[s.pick(10)]);
   s.homeIn=37+s.pick(33);break;
 }
}
void meet(int i,int j){
 auto &a=cast[i].mind;auto &b=cast[j].mind;
 int topic=a.pick(4)==0?costume(i)+1:8+a.pick(4);
 if(i==0&&j==1&&!a.visits&&!a.rounds){topic=8;a.rounds++;}
 a.topic=b.topic=topic;a.partner=j;b.partner=i;
 a.chat=b.chat=5.6f;
}
float reachSpeed(int id){
 const float speeds[]={2.65f,3.08f,2.42f,2.09f,2.7f,2.53f,2.91f,3.16f};
 return speeds[id+1];
}
bool reserved(int i){
 auto &s=cast[i].mind;
 return (lan&&i==0)||(s.trip>=0&&s.stage==4);
}
void simulateCast(float dt){
 outings(dt);
 for(int i=0;i<7;i++){
  if(reserved(i))continue;
  auto &n=cast[i];auto &s=n.mind;if(!s.ready)initialize(i);
  s.cooldown-=dt;s.pause-=dt;s.chat-=dt;s.wait-=dt;s.repath-=dt;
  if(s.partner>=0&&(s.chat<=0||n.follow||cast[s.partner].zone!=n.zone))leaveChat(i);
  if(!n.follow&&s.task==Task::Roam)s.homeIn-=dt;
 }
 for(int i=0;i<7;i++){
  if(reserved(i))continue;
  auto &n=cast[i];auto &s=n.mind;V old=n.p;
  V d=(player-n.p).flat();
  bool focus=n.zone==zone&&d.len()<1.82f&&abs(n.p.y-player.y)<2.6f;
  auto look=[&](V v){if(v.flat().len()>.04f)n.a=turn(n.a,atan2f(v.x,v.z),dt);};
  if(n.follow&&n.zone==zone){
   V move=(player+dir(i*T/7)*2-n.p).flat();
   if(move.len()>.16f){n.p=n.p+move.unit()*min(move.len(),dt*7);look(move);}
   else look(d);
   if(zone)keepInside(n.p,.61f);
  }else if(s.partner>=0){
   look(cast[s.partner].p-n.p);
  }else if(s.pause>0){
   if(n.zone==zone)look(d);
  }else{
   if(s.task==Task::Roam&&s.homeIn<=0){
    s.task=Task::ToHall;s.aim({0,0,extra+17.16f});
   }
   float range=(s.goal-n.p.flat()).len();
   if(focus&&s.task==Task::Roam&&s.homeIn>0&&s.wait>0)look(d);
   else if(range<.28f){
    arrival(i);
   }else if(s.wait>0){
    if(focus)look(d);
    else if(s.task==Task::Home)look(V{0,0,5.4f}-n.p);
   }else{
    V here=n.p.flat();
    if(s.repath<=0||(s.via-here).len()<.08f){
     s.via=waypoint(here,s.goal,n.zone);s.repath=.62f;
    }
    V step=s.via-here;
    if(step.len()>.01f){
     float speed=s.task==Task::Park?4.65f:reachSpeed(costume(i));
     V delta=step.unit()*min(step.len(),speed*dt);
     V steer{};
     for(int j=0;j<7;j++)if(i!=j&&cast[j].zone==n.zone){
      V diff=here-cast[j].p.flat();
      if(diff.len()<1.14f&&diff.dot(delta)<0)
       steer=steer+side(atan2f(step.x,step.z))*(1.14f-diff.len());
     }
     V next=here+delta+steer*(dt*1.92f);
     if(!walkable(next,n.zone))next=here+delta;
     if(!walkable(next,n.zone)){
      // Slide along the open face when a diagonal grazes a corner between samples.
      V across=here+V{delta.x,0,0},along=here+V{0,0,delta.z};
      if(abs(delta.x)>.0002f&&walkable(across,n.zone))next=across;
      else if(abs(delta.z)>.0002f&&walkable(along,n.zone))next=along;
      s.repath=0;
     }
     if(walkable(next,n.zone)||!walkable(here,n.zone)){
      n.p=next+up*n.p.y;look(delta);
     }
    }
    if((n.p-old).flat().len()<dt*.22f)s.stuck+=dt;else s.stuck=0;
    if(s.stuck>1.3f){
     if(s.task==Task::Roam||s.task==Task::Home)arrival(i);
     else if(range<1.9f)arrival(i);
     else{s.repath=0;s.wait=.7f;s.stuck=0;}
    }
   }
  }
  if(n.zone==zone&&n.follow){
   float y=surface(n.p,n.p.y+2);n.p.y=max(y,n.p.y-7*dt);
  }else if(s.pause<=0)n.p.y=max(0.f,n.p.y-7*dt);
  n.walk.update(min(.08f,(old-n.p).flat().len()),dt,n.p.y<.04f,-7,costume(i));
 }
 auto freeToChat=[](int i){
  auto &n=cast[i];auto &s=n.mind;
  return !reserved(i)&&!n.follow&&s.partner<0&&s.pause<=0&&s.cooldown<=0&&
   (s.task==Task::Roam||s.task==Task::ToRoom||s.task==Task::Return);
 };
 for(int i=0;i<7;i++)if(freeToChat(i)){
  for(int j=i+1;j<7;j++)if(freeToChat(j)&&cast[i].zone==cast[j].zone){
   V x=cast[i].p.flat(),y=cast[j].p.flat();float dist=(x-y).len();
   if(dist>1.78f&&dist<3.36f&&passage(x,y,cast[i].zone)){
    meet(i,j);break;
   }
  }
 }
}
void moveBalls(float dt){
 for(auto &o:balls)if(o.zone==zone){
  V old=o.p;
  o.v.y-=18*dt;o.p=o.p+o.v*dt;
  float h=surface(o.p,old.y-.37f)+.4f;
  if(o.p.y<=h){
   o.p.y=h;o.v.y=abs(o.v.y)>.69f?abs(o.v.y)*.75f:0;o.v=o.v*(1-2.7f*dt);
  }
  if(zone){
   if(abs(o.p.x)>limitX()-.42f)o.v.x*=-.85f;
   if(abs(o.p.z)>limitZ()-.42f)o.v.z*=-.85f;
   keepInside(o.p,.42f);
  }else if(o.p.flat().len()>lawnRadius-.5f||((old.flat().len()<tentRadius)!=(o.p.flat().len()<tentRadius)&&!(o.p.z<0&&abs(o.p.x)<3.74f&&o.p.y<5.1f))){
   V n=o.p.flat().unit();o.p=old;o.v=o.v-n*(1.85f*o.v.dot(n));
  }
  for(auto n:cast)if(n.zone==zone){
   V d=o.p-n.p-up*1.28f;
   if(d.len()<.96f&&d.dot(o.v)<0){o.v=o.v-d.unit()*(1.75f*o.v.dot(d.unit()));o.v.y=5;}
  }
  V d=o.p-player-up*.53f;
  if(d.len()<.87f&&o.v.len()<5)o.v=d.flat().unit()*9+up*5;
 }
}
#include "Wire.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace localGame;
struct Slot {
 Input last{};
 bool live=false;
 void update(Input in,int slot){
  Frame check{};
  check.version=in.version;check.riding=in.riding;check.people[0]=in.person;
  if(!valid(check,true)||in.person.partner!=-1||!bounded(in.pitch,2)){
   if(!slot&&live)for(auto &n:cast)if(n.follow){n.follow=false;n.mind={};}
   live=false;last={};return;
  }
  auto &p=in.person;
  if(!slot){player=p.p;zone=p.area;}
  else{cast[0].p=p.p;cast[0].zone=p.area;}
  int r=in.riding;
  if(r>=0&&(!live||last.riding!=r)&&p.area==0){
   if(!cycles[r])cycles[r]=.00001f;
   if(!slot)boardParty(r,stations[r]);
  }
  if(!slot&&live&&(last.person.area!=p.area||(last.person.p-p.p).len()>18)&&r<0){
   for(int i=1;i<7;i++)if(cast[i].follow&&!cast[i].mind.aboard){
    cast[i].zone=p.area;cast[i].p=p.p+dir(i*T/7)*2;
   }
  }
  if(in.seq&&in.seq!=last.seq){
   V q=in.target;
   bool close=validPoint(q)&&(q-p.p).len()<14&&q.flat().len()<=lawnRadius&&q.y>=0&&q.y<=18;
   if(in.action==1&&close&&in.type>=7&&in.type<=12&&in.color>=0&&in.color<8&&props.size()<200){
    if(!p.area||(abs(q.x)<=6&&abs(q.z)<=15&&q.y+heightOf(in.type)<=6))
     props.push_back({in.type,in.color,q,p.area});
   }else if(in.action==2&&close){
    int index=-1;float top=-1;
    for(int i=0;i<int(props.size());i++)if(props[i].zone==p.area&&footprint(q,props[i].p,radiusOf(props[i].type))&&props[i].p.y>=top){
     top=props[i].p.y;index=i;
    }
    if(index>=0)props.erase(props.begin()+index);
   }else if(in.action==3){
    for(int i=int(props.size())-1;i>=0;i--)if(props[i].zone==p.area){props.erase(props.begin()+i);break;}
   }else if(in.action==4){
    if(balls.size()>=18)balls.erase(balls.begin());
    V d=dir(p.angle);
    balls.push_back({p.p+up*1.25f+d*.79f,d*15+up*(6-8*sinf(in.pitch)),palette[balls.size()%7],p.area});
   }else if(!slot&&in.action==5&&in.type>0&&in.type<7){
    auto &n=cast[in.type];
    if(n.zone==zone&&(n.p-player).len()<4&&!reserved(in.type)){
     leaveChat(in.type);n.follow=!n.follow;n.mind={};
    }
   }
  }
  live=true;last=in;
 }
};
int main(int argc,char **argv){
 const int substeps=argc==2&&string(argv[1])=="20"?2:4;
#ifdef _WIN32
 _setmode(_fileno(stdin),_O_BINARY);_setmode(_fileno(stdout),_O_BINARY);
#endif
 resetPark();troupe();Slot slots[2];Input input[2];
 while(fread(input,sizeof input,1,stdin)==1){
  for(int i=0;i<2;i++)slots[i].update(input[i],i);
  if(!slots[1].live)cast[0].zone=-1;
  if(!slots[0].live){player={0,0,-9};zone=0;}
  for(int step=0;step<substeps;step++){
   constexpr float dt=.01f;
   t+=dt;stepRides(dt);simulateCast(dt);
   int before=zone;
   for(int z=0;z<10;z++){zone=z;moveBalls(dt);}
   zone=before;
  }
  Frame f{};f.version=0x54414403;
  copy_n(cycles,4,f.clocks);
  for(int i=1;i<7;i++){
   auto &n=cast[i];auto &s=n.mind;
   f.people[i]={n.p,n.a,n.walk,n.zone,s.partner,s.topic,max(0.f,s.chat)};
  }
  f.count=int(props.size());copy(props.begin(),props.end(),f.items);
  f.ballCount=int(balls.size());copy(balls.begin(),balls.end(),f.thrown);
  for(int i=0;i<2;i++){
   auto &other=slots[1-i];
   f.people[0]=other.last.person;
   f.riding=other.live?other.last.riding:-1;
   if(!other.live)f.people[0].partner=-1;
   if(fwrite(&f,sizeof f,1,stdout)!=1)return 1;
  }
  fflush(stdout);
 }
}
