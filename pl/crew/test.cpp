#include "crew.hpp"
#include <cassert>
#include <iostream>
using namespace pl;
int main(int argc,char**argv){
 Crew c;
 assert(!c.assign(1,Plunder)&&!c.assign(0,Wren)&&!c.recruit(-1));
 assert(c.recruit(Wren)&&!c.recruit(Wren)&&c.recruit(Bramble)&&c.recruit(Oddny));
 assert(c.at(2)==Bramble&&c.at(0)==Plunder);
 assert(c.command(Wren,Defend,true)&&!c.command(Wren,4,false));
 assert(c.assign(1,Oddny)&&c.assign(2,Wren)&&c.status(Wren)->items);
 Situation s{12,4,9,true,true};
 assert(c.decide(2,s).requestSupply&&!c.decide(0,s).requestSupply);
 s.hasSupply=false;
 for(int i=0;i<4;i++){
  assert(c.command(Wren,i,true));
  assert(c.decide(2,s).target==(std::array<int,4>{12,4,9,-1})[i]);
 }
 assert(c.assign(0,Wren)&&c.at(2)==Plunder);
 auto good=c.save();
 for(auto bad:{"","PLC2","PLC1 0 0 0","PLC1 0 1 2 1 1 0 0 1 0 1 1 0 1 1 0"})
  assert(!c.load(bad)&&c.save()==good);
 assert(!c.load(good+" garbage"));
 int count=0;
 for(int a=0;a<4;a++)for(int b=0;b<4;b++)for(int d=0;d<4;d++){
  if(a==b||a==d||b==d) continue;
  assert(c.assign(0,a)&&c.assign(1,b)&&c.assign(2,d));
  assert(c.at(0)==a&&c.at(1)==b&&c.at(2)==d);
  Crew copy; assert(copy.load(c.save())&&copy.save()==c.save()); ++count;
 }
 assert(count==24);
 std::cout<<"PASS: recruitment, swaps, commands, intent, invalid saves, 24 formations\n";
 if(argc>1&&std::string(argv[1])=="--stdin"){std::string line;std::getline(std::cin,line);assert(c.load(line));std::cout<<c.save()<<'\n';}
}
