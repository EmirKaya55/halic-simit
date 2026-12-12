#pragma once
namespace Halic
{
constexpr double RequestRange=250.;
constexpr double ServeRange=200.;
constexpr int TipValue=5;

// Only the selected customer can reserve a simit. The ring stays in stock
// until sale, so releasing the reservation never needs a refund.
struct TipOrder
{
 static constexpr double WrapSeconds=.4;
 int Buyer=-1;
 double ReadyAt=0,Deadline=0;
 bool PassedCounter=false;

 bool Active()const{return Buyer>=0;}
 bool Ready(double Now)const{return Now>=ReadyAt;}
 bool CanDeliver(double Now,double Distance)const{
  return Active()&&Ready(Now)&&Now<Deadline&&Distance<=ServeRange;
 }
 int AvailableFor(int Index,int Count)const{
  return Count-(Active()&&Buyer!=Index?1:0);
 }
 void Start(int Index,double Now,double Until){
  Buyer=Index;ReadyAt=Now+WrapSeconds;Deadline=Until;PassedCounter=false;
 }
};
}
