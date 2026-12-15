#pragma once
#include <array>
#include <algorithm>
#include <sstream>
#include <string>

namespace pl {
enum Member { Plunder, Wren, Bramble, Oddny, Count };
enum Order { Focus, Free, Defend, Hold };
struct Profile { const char *id,*name,*skill,*line; };
inline constexpr Profile roster[Count] = {
 {"plunder","Plunder","Grapple","Storm tools"},
 {"wren","Wren Saltmarsh","Read currents","Tide blades"},
 {"bramble","Bramble","Leap gaps","Diving claws"},
 {"oddny","Oddny Thrane","Clear rubble","Deck guns"}
};
struct Status { bool joined=false; int order=Free; bool items=false; };
struct Situation {
 int marked=-1, nearest=-1, threat=-1;
 bool critical=false, hasSupply=false;
};
struct Intent { int target=-1; bool requestSupply=false; };
class Crew {
 // Slot 0 receives input. Lightning is an independent follower.
 std::array<int,3> field{Plunder,-1,-1};
 std::array<Status,Count> states{};
 static bool known(int id){return id>=0 && id<Count;}
public:
 Crew(){ states[Plunder].joined=true; }
 int at(int slot) const {return slot>=0 && slot<3 ? field[slot] : -1;}
 const Status* status(int id) const {return known(id)? &states[id]:nullptr;}
 bool recruit(int id){
  if(!known(id)||states[id].joined) return false;
  states[id].joined=true;
  auto empty=std::find(field.begin(),field.end(),-1);
  if(empty!=field.end()) *empty=id;
  return true;
 }
 bool assign(int slot,int id){
  if(slot<0||slot>=3||!known(id)||!states[id].joined) return false;
  auto old=std::find(field.begin(),field.end(),id);
  if(old==field.end()) field[slot]=id;
  else if(old==field.begin() && field[slot]==-1) return false;
  else std::iter_swap(old,field.begin()+slot);
  return true;
 }
 bool command(int id,int order,bool items){
  if(!known(id)||!states[id].joined||order<Focus||order>Hold) return false;
  states[id]={true,order,items}; return true;
 }
 Intent decide(int slot,const Situation& s) const {
  int id=at(slot);
  if(slot<=0||id<0) return {};
  auto a=states[id];
  if(a.order==Hold) return {};
  if(a.items && s.critical && s.hasSupply) return {-1,true};
  if(a.order==Focus) return {s.marked,false};
  if(a.order==Defend) return {s.threat,false};
  return {s.nearest,false};
 }
 std::string save() const {
  std::ostringstream out; out<<"PLC1";
  for(int id:field) out<<' '<<id;
  for(auto a:states) out<<' '<<int(a.joined)<<' '<<a.order<<' '<<int(a.items);
  return out.str();
 }
 bool load(const std::string& bytes){
  Crew next; std::istringstream in(bytes); std::string tag;
  if(!(in>>tag)||tag!="PLC1") return false;
  for(auto& id:next.field) if(!(in>>id)) return false;
  for(auto& a:next.states){
   int joined,items;
   if(!(in>>joined>>a.order>>items)||joined<0||joined>1||items<0||items>1||
      a.order<Focus||a.order>Hold) return false;
   a.joined=joined; a.items=items;
  }
  if((in>>tag)||!next.states[Plunder].joined||next.at(0)<0) return false;
  std::array<bool,Count> seen{};
  for(int id:next.field){
   if(id==-1) continue;
   if(!known(id)||seen[id]||!next.states[id].joined) return false;
   seen[id]=true;
  }
  *this=next; return true;
 }
};
}
