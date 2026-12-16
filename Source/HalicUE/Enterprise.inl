// Host-owned remote stands. Each sales interval is consumed once, even on reload.
struct alignas(8) Enterprise {
 int32 Carts=0,Staff=0,Open=0,Oven=0,Paid=0,Debt=0,Investment=0;
 int32 Homemade=0,BakedSales=0,Interval=0,Units[3]{},Cost=0;
 bool Valid()const{
  if(Carts<0||Carts>3||Staff<0||Staff>Carts||Open<0||Open>7||Oven<0||Oven>1)return false;
  if(Count()>Staff||Paid<0||Paid>Staff||Debt<0||Investment<0||Investment>5000)return false;
  if(Homemade<0||Homemade>Oven||BakedSales<0||BakedSales>10000||Interval<0||Interval>12||Cost<0||Cost>1300)return false;
  for(int N:Units)if(N<0||N>24)return false;
  return true;
 }
 int Count()const{return (Open&1)+((Open>>1)&1)+((Open>>2)&1);}
 int Rent()const{return 15+10*Count()+20*Oven;}
 int Power()const{return 5+5*Count()+10*Oven;}
 int Wages()const{return Staff*35;}
 int Bills()const{return Rent()+Power()+Wages();}
 int Remote()const{return Units[0]+Units[1]+Units[2];}
 void ResetDay(){
  Paid=Investment=BakedSales=Interval=Cost=0;
  for(int& N:Units)N=0;
 }
} Firm;
void BranchTrade(){
 while(Firm.Interval<int(Elapsed/20.)){
  ++Firm.Interval;
  if(Cafe.Flags){
   // One counter sale per interval. Seating and decor attract extra orders.
   int Orders=1+((Cafe.Flags&6)==6)+(!!(Cafe.Flags&8)&&Firm.Interval%2==0);
   int Income=Orders*(Book.Price[0]+((Cafe.Flags&16)?10:0)+((Cafe.Flags&32)?25:0));
   int Cost=Orders*((Firm.Oven?6:10)+((Cafe.Flags&16)?3:0)+((Cafe.Flags&32)?12:0));
   Cafe.Net+=Income-Cost;Cash+=Income-Cost;Firm.Cost+=Cost;
   Book.Revenue+=Income;Book.Purchases+=Cost;
  }
  for(int I=0;I<3;++I)if(Firm.Open&(1<<I)){
   const int N=1+((Day+Firm.Interval+I)%3!=0);
   const int Expense=N*(Firm.Oven?6:UnitCost),Income=N*Book.Price[0];
   Firm.Units[I]+=N;Firm.Cost+=Expense;
   Book.Revenue+=Income;Book.Purchases+=Expense;Cash+=Income-Expense;
  }
 }
}
void Settle(){
 const int64 DueNow=int64(Firm.Debt)+Firm.Bills()-Firm.Paid*35;
 const int Amount=int(FMath::Min<int64>(Cash,DueNow));
 Cash-=Amount;
 Firm.Debt=int32(FMath::Min<int64>(2147483647,DueNow-Amount));
}
int Expenses()const{
 return Sold*UnitCost-4*Firm.BakedSales+ExtraTotal(true)+UpgradeSpend+Firm.Investment+Firm.Cost+Firm.Bills()+Fines;
}
void Expand(int Id){
 if(Closed||LocalSlot!=0)return;
 int Price=0;
 if(Id==70){
  if(Firm.Carts>=3)return Say(TEXT("Üç ek araban var"));
  Price=240;
 }else if(Id==71){
  if(Firm.Staff>=Firm.Carts)return Say(TEXT("Önce boş bir araba satın al"));
 }else if(Id==72){
  Price=35*(Firm.Staff-Firm.Paid);
  if(!Price)return Say(TEXT("Bugün ödenecek maaş yok"));
 }else if(Id>=73&&Id<=75){
  const int Bit=1<<(Id-73);
  if(Firm.Open&Bit)return Say(TEXT("Bu şube zaten açık"));
  if(Firm.Count()>=Firm.Staff)return Say(TEXT("Boş araba ve çalışan gerekli"));
  if(!Outlets[Id-73].IsValid())return Say(TEXT("Şube alanı kullanılamıyor"));
  Firm.Open|=Bit;SyncOutlets();
 }else if(Id==76){
  if(Firm.Oven)return Say(TEXT("Üretim fırının zaten açık"));
  Price=600;
 }else if(Id==77){
  if(!Firm.Oven)return Say(TEXT("Önce üretim fırınını aç"));
  if(Stock||Stocking||State!=Job::Idle||Paying())return Say(TEXT("Vitrini boşalt ve teslimatı tamamla"));
  Price=BaseBatch*6;
 }else if(Id==78){
  Price=FMath::Min(Cash,Firm.Debt);
  if(!Price)return Say(TEXT("Ödenecek borç veya nakit yok"));
 }else return;
 if(Cash<Price)return Say(TEXT("Kasada yeterli nakit yok"));
 Cash-=Price;
 if(Id==70||Id==76)Firm.Investment+=Price;
 switch(Id){
  case 70:++Firm.Carts;break;
  case 71:++Firm.Staff;break;
  case 72:Firm.Paid=Firm.Staff;break;
  case 76:Firm.Oven=1;break;
  case 77:
   Book.Purchases+=Price;Firm.Homemade=1;PaidBatch=BaseBatch;BeginStocking();break;
  case 78:Firm.Debt-=Price;break;
 }
 Say(Id==77?TEXT("24 simit hazır · Vitrinde E ile diz"):Id==71?TEXT("Çalışan hazır · Şube seç"):TEXT("İşlem tamamlandı"));
 Save();
}
