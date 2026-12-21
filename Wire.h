// Shared wire layout for little-endian x64 clients and the headless simulation.
namespace localGame {
struct Pose {V p;float angle;Motion m;int area,partner,topic;float chat;};
struct Frame {
 unsigned version;
 int riding;
 float clocks[4];
 Pose people[7];
 int count;
 Prop items[200];
 int ballCount;
 Toss thrown[18];
};
static_assert(sizeof(Pose)==56 && sizeof(Prop)==24 && sizeof(Toss)==32);
static_assert(sizeof(Frame)==5800);
struct Input {
 unsigned version;int riding;float clocks[4];Pose person;
 unsigned seq;int action,type,color;V target;float pitch;
};
static_assert(sizeof(Input)==112);
bool bounded(float v,float limit){return isfinite(v)&&abs(v)<=limit;}
bool validPoint(V v){return bounded(v.x,256)&&bounded(v.z,256)&&bounded(v.y,256);}
bool areaOK(int z){return z>=0&&z<=9;}
bool valid(const Frame &f,bool poseOnly=false){
 if(f.version!=0x54414403||f.riding < -1||f.riding>3)return false;
 for(float u:f.clocks)if(!(u>=0&&u<=1))return false;
 for(int i=0;i<(poseOnly?1:7);i++){
  auto &p=f.people[i];auto &m=p.m;
  if(!validPoint(p.p)||!bounded(p.angle,100000)||!areaOK(p.area)||
     !bounded(m.wave,10)||!bounded(m.phase,100000)||!bounded(m.speed,12)||
     !bounded(m.air,2)||!bounded(m.fall,10)||!bounded(m.land,2)||
     p.partner< -1||p.partner>=7||p.topic<0||p.topic>=12||!bounded(p.chat,10))return false;
 }
 if(poseOnly)return true;
 if(f.count<0||f.count>200||f.ballCount<0||f.ballCount>18)return false;
 for(int i=0;i<f.count;i++){
  auto &o=f.items[i];
  if(!areaOK(o.zone)||!validPoint(o.p)||o.type<7||o.type>12||o.color<0||o.color>=8)return false;
 }
 for(int i=0;i<f.ballCount;i++){
  auto &o=f.thrown[i];if(!areaOK(o.zone)||!validPoint(o.p)||!validPoint(o.v))return false;
 }
 return true;
}

}
