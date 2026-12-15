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
 static constexpr double WrapSeconds=.65;
 // Previous rings remain in the same bag as the current ring is picked.
 int Previous=0;
 bool Bagging=false,Drink=false;
 double PickedAt=0;
 int Buyer=-1;
 double ReadyAt=0,Deadline=0;

 bool Active()const{return Buyer>=0;}
 bool Ready(double Now)const{return Bagging&&Now>=ReadyAt;}
 int Packed(double Now)const{return Previous+int(Ready(Now));}
 int Reserved()const{return Active()?Previous+1:0;}
 void Start(int Index,double Now,double Until){
  Previous=Packed(Now);
  Bagging=false;
  Buyer=Index;PickedAt=Now;Deadline=Until;
 }
};
}
