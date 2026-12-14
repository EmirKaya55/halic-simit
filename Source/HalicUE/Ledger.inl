// Append-only extension of the version 8 save. Money is in whole TL.
struct Ledger {
 int32 Price[6]={15,20,15,10,20,25};
 int32 QuotePrice[6]={15,20,15,10,20,25};
 int32 Bank=0,Revenue=0,Purchases=0,Customers=0,Claimed=0;
 int32 Profits[6]{},Days=0;
 int32 Stars=0,Reviews=0,Recent[5]{};
 int32 Legacy=0;
};
Ledger Book;
static int MinPrice(int I){return I==0?15:I==3?5:10;}
static int MaxPrice(int I){return I==0?20:35;}
static bool ValidLedger(const Ledger& B){
 for(int I=0;I<6;I++){
  for(int N:{B.Price[I],B.QuotePrice[I]})if(N<MinPrice(I)||N>MaxPrice(I)||N%5)return false;
  if(B.Profits[I]<-10000000||B.Profits[I]>10000000)return false;
 }
 for(int N:B.Recent)if(N<0||N>5)return false;
 return B.Bank>=0&&B.Bank<=100000000&&B.Revenue>=0&&B.Revenue<10000000&&B.Purchases>=0&&B.Purchases<10000000&&
  B.Customers>=0&&B.Customers<=10000&&B.Claimed>=0&&B.Claimed<8&&B.Days>=0&&B.Days<=6&&
  B.Reviews>=0&&B.Reviews<=100000000&&B.Stars>=B.Reviews&&B.Stars<=5*B.Reviews;
}
void Feedback(int Rating){
 for(int I=4;I>0;--I)Book.Recent[I]=Book.Recent[I-1];
 Book.Recent[0]=Rating;
 Book.Stars+=Rating;++Book.Reviews;
}
void ArchiveDay(){
 for(int I=5;I>0;--I)Book.Profits[I]=Book.Profits[I-1];
 Book.Profits[0]=DailyProfit();Book.Days=FMath::Min(6,Book.Days+1);
 Book.Revenue=Book.Purchases=Book.Customers=Book.Claimed=Book.Legacy=0;
}
int Goal(int I)const{return I==0?8:I==1?5:15;}
int ProgressFor(int I)const{return I==0?Sold:I==1?Book.Customers:TipTotal;}
int Weather(int Hour)const{return ((Day-1)*7+Hour/4+2)%3;}
int Degrees(int Hour)const{return 16+Day%5+FMath::RoundToInt(6.*FMath::Sin((Hour-7)*UE_DOUBLE_PI/13.))-2*Weather(Hour);}
const TCHAR* Forecast(int Hour)const{
 switch(Weather(Hour)){case 0:return TEXT("Güneşli");case 1:return TEXT("Parçalı bulutlu");default:return TEXT("Kapalı");}
}
void Manage(int Id){
 if(Id==30||Id==31){
  const int Amount=Id==30?50:-50;
  if(Amount>Cash||Book.Bank+Amount<0)return Say(TEXT("Yetersiz bakiye"));
  Cash-=Amount;Book.Bank+=Amount;
  Say(Amount>0?TEXT("50 TL bankaya yatırıldı"):TEXT("50 TL kasaya aktarıldı"));
 }else if(Id>=40&&Id<=42){
  int I=Id-40;
  if((Book.Claimed&(1<<I))||ProgressFor(I)<Goal(I))return;
  Book.Claimed|=1<<I;++Goods.Points;Say(TEXT("Görev ödülü   +1 seviye puanı"));
 }else if(Id>=50&&Id<62){
  int I=(Id-50)/2;
  if(I&&!Has(I))return Say(TEXT("Önce ürünü aç"));
  int Next=Book.Price[I]+(Id%2?5:-5);
  if(Next<MinPrice(I)||Next>MaxPrice(I))return Say(TEXT("Fiyat sınırına ulaştın"));
  Book.Price[I]=Next;
  Say(TEXT("Yeni fiyat sonraki siparişte geçerli"));
 }else return;
 Save();
}
