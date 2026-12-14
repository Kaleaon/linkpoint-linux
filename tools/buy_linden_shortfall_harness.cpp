#include "linkpoint_linux/BuyLindenShortfall.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
 ck(n,got==want?1:0,1);}
int main(){
 using namespace linkpoint::buylinden;
 const std::string url="https://secondlife.com/my/lindex/buy.php";
 ck("pr",697,697); ck("cycle",587,587);
 ck("min height",kMinButtonHeightPx,48);
 cks("object name",kObjectBuyButtonName,"object_buy_buy_l_button");
 cks("entry name",kPaymentEntryButtonName,"payment_entry_buy_l_button");
 cks("confirm name",kPaymentConfirmButtonName,"payment_confirm_buy_l_button");
 cks("label key",kLabelStringKey,"commerce_linden_payment_modal_buy_l");
 /* D-C587-1 validated URL */
 cks("valid url",validatedBuyCurrencyUrl(url),url);
 cks("http rejected",validatedBuyCurrencyUrl("http://secondlife.com/buy"),"");
 cks("blank rejected",validatedBuyCurrencyUrl("   "),"");
 cks("empty rejected",validatedBuyCurrencyUrl(""),"");
 cks("js rejected",validatedBuyCurrencyUrl("javascript:alert(1)"),"");
 cks("userinfo rejected",validatedBuyCurrencyUrl("https://user@evil.example/"),"");
 cks("no host rejected",validatedBuyCurrencyUrl("https:///buy"),"");
 cks("bad port rejected",validatedBuyCurrencyUrl("https://example.com:99999/"),"");
 ck("has valid",hasValidatedUrl(url),1);
 ck("has http no",hasValidatedUrl("http://example.com"),0);
 /* grid cache invalidation */
 {GridUrlCache c; ck("cache unresolved",c.offerable(),0);
  c.resolve("agni",1,url); ck("cache offerable",c.offerable(),1);
  cks("cache url",c.url,url);
  c.invalidate("agni",1); ck("same grid keeps",c.offerable(),1);
  c.invalidate("beta",1); ck("grid change drops",c.offerable(),0);
  c.resolve("beta",1,std::nullopt); ck("unknown grid none",c.offerable(),0);
  c.resolve("beta",2,"http://insecure.example/buy");
  ck("custom http none",c.offerable(),0);
  c.resolve("beta",3,url); ck("custom https ok",c.offerable(),1);
  c.invalidate("beta",4); ck("custom gen drops",c.offerable(),0);}
 /* D-C587-2 object buy predicate (Android vectors) */
 ck("obj unaffordable",objectBuyShouldOffer(true,false,url),1);
 ck("obj late error",objectBuyShouldOffer(false,true,url),1);
 ck("obj both",objectBuyShouldOffer(true,true,url),1);
 ck("obj neither",objectBuyShouldOffer(false,false,url),0);
 ck("obj null-ish url",objectBuyShouldOffer(true,true,""),0);
 ck("obj blank url",objectBuyShouldOffer(true,true,"   "),0);
 ck("obj http url defect",objectBuyShouldOffer(true,true,"http://x.example"),0);
 /* object state + placement */
 {ObjectBuyState s; s.balance=100; s.price=250;
  ck("unaffordable",s.unaffordable(),1);
  ck("confirm disabled",s.confirmEnabled(false),0);
  ck("placement card",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::ShortfallCard);
  s.onBalanceOrPrice(500,250);
  ck("affordable now",s.unaffordable(),0);
  ck("confirm enabled",s.confirmEnabled(false),1);
  ck("placement none",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::None);
  s.onLateInsufficientBalance();
  ck("late placement below",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::BelowFeedback);
  s.onBalanceOrPrice(400,250);
  ck("late clears when affordable",s.lateInsufficientError,0);
  s.onLateInsufficientBalance(); s.onSubmitStart();
  ck("submit clears late",s.lateInsufficientError,0);
  s.balance=std::nullopt; s.price=250;
  ck("unknown balance not unaffordable",s.unaffordable(),0);
  ck("unknown no offer",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::None);
  s.onLateInsufficientBalance();
  ck("unknown late offers",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::BelowFeedback);
  s.onBalanceOrPrice(std::nullopt,250);
  ck("unknown keeps late",s.lateInsufficientError,1);
  s.onBalanceOrPrice(250,250);
  ck("exact balance clears",s.lateInsufficientError,0);
  ck("exact affordable",s.unaffordable(),0);
  s.onBalanceOrPrice(0,0);
  ck("free never unaffordable",s.unaffordable(),0);
  ck("free no offer",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::None);
  s.onBalanceOrPrice(10,250); s.onLateInsufficientBalance();
  ck("still short card",(long long)s.placement(url),
     (long long)ObjectBuyPlacement::ShortfallCard);
  s.onBalanceOrPrice(20,250);
  ck("balance change still short keeps late",
     s.lateInsufficientError,1);
  ck("no url no placement",(long long)s.placement(""),
     (long long)ObjectBuyPlacement::None);}
 /* D-C587-3 payment predicate (Android vectors) */
 using PV=PaymentValidation;
 ck("pay shortfall",paymentShouldOffer(PV::InsufficientBalance,url),1);
 ck("pay shortfall no url",paymentShouldOffer(PV::InsufficientBalance,""),0);
 ck("pay shortfall blank",paymentShouldOffer(PV::InsufficientBalance,"  "),0);
 ck("pay shortfall http defect",
    paymentShouldOffer(PV::InsufficientBalance,"http://x.example"),0);
 const PV others[]={PV::Valid,PV::EmptyAmount,PV::InvalidAmount,
  PV::BalanceUnavailable,PV::SelfTransferNotAllowed,
  PV::CustomAmountHidden,PV::ObjectNotPayable,PV::None};
 for(PV v:others) ck("pay other no offer",paymentShouldOffer(v,url),0);
 /* payment state */
 {PaymentState p; p.validation=PV::InsufficientBalance;
  ck("entry offer",p.entryOffer(url),1);
  ck("confirm offer",p.confirmOffer(url),1);
  p.validation=PV::Valid;
  ck("entry valid none",p.entryOffer(url),0);
  ck("confirm valid none",p.confirmOffer(url),0);
  p.onLateRejected(PV::InsufficientBalance);
  ck("late confirm offer",p.confirmOffer(url),1);
  ck("late not entry",p.entryOffer(url),0);
  p.onBalanceRefresh(PV::InsufficientBalance);
  ck("refresh still short keeps late",p.confirmOffer(url),1);
  p.onBalanceRefresh(PV::Valid);
  ck("refresh resolved clears",p.confirmOffer(url),0);
  p.onLateRejected(PV::InsufficientBalance);
  p.onPresetOrCustomEdit();
  ck("edit clears late",p.confirmOffer(url),0);
  p.onLateRejected(PV::InsufficientBalance);
  p.onReviewAdvance();
  ck("review clears late",p.confirmOffer(url),0);
  p.onLateRejected(PV::BalanceUnavailable);
  ck("late other no offer",p.confirmOffer(url),0);
  ck("no url confirm none",p.confirmOffer(""),0);}
 /* D-C587-5 launch */
 {auto p=planLaunch(url);
  ck("launch ok",p.launch,1); cks("launch url",p.url,url);
  ck("keep dialog",p.keepDialogOpen,1);
  ck("external",p.externalBrowser,1);
  ck("launch http no",planLaunch("http://x.example").launch,0);
  ck("launch blank no",planLaunch("").launch,0);
  ck("launch js no",planLaunch("javascript:x").launch,0);}
 /* ABI */
 {int64_t v=0; const char*s=nullptr; int32_t d=0;
  ck("abi const pr",lp_c587_buylinden_constant(0,&v)==LP_OK&&v==697,1);
  ck("abi const cycle",lp_c587_buylinden_constant(1,&v)==LP_OK&&v==587,1);
  ck("abi const height",lp_c587_buylinden_constant(2,&v)==LP_OK&&v==48,1);
  ck("abi const bad",lp_c587_buylinden_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c587_buylinden_constant(0,nullptr)!=LP_OK,1);
  ck("abi string 0",lp_c587_buylinden_string(0,&s)==LP_OK&&
     std::string(s)=="include/linkpoint_linux/BuyLindenShortfall.h",1);
  ck("abi string 1",lp_c587_buylinden_string(1,&s)==LP_OK&&
     std::string(s)=="buy_linden_shortfall_harness",1);
  ck("abi string 3",lp_c587_buylinden_string(3,&s)==LP_OK&&
     std::string(s)=="object_buy_buy_l_button",1);
  ck("abi string bad",lp_c587_buylinden_string(9,&s)!=LP_OK,1);
  for(int k=0;k<4;++k)
   ck("abi decision",lp_c587_buylinden_decision(k,&d)==LP_OK&&d==1,1);
  ck("abi decision bad",lp_c587_buylinden_decision(9,&d)!=LP_OK,1);
  ck("abi plan all",lp_c587_buylinden_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("abi plan one off",lp_c587_buylinden_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);}
 ck("defects",defectsNotCopied(),1);
 std::printf("%d [ok] %d fail\n",ok,bad);
 return bad?1:0;
}
