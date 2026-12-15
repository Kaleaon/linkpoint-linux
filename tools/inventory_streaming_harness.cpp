/* Mirror cycle 461: PR #117A core streaming/CRC/buy.
 * Vectors from InventoryStreamingAndShoppingTest.kt.
 * Qt-free; 117B UI excluded. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/InventoryStreaming.h"
using namespace linkpoint::invstream;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static std::string readf(const char*p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 Uuid agent=uuidFromHex("11111111-2222-3333-4444-555555555555");
 Uuid session=uuidFromHex("66666666-7777-8888-9999-aaaaaaaaaaaa");
 Uuid itemId=uuidFromHex("aaaaaaaa-1111-4111-8111-111111111111");
 Uuid objects=uuidFromHex("00000000-0000-4000-8000-000000000006");
 Uuid received=uuidFromHex("00000000-0000-4000-8000-000000000050");
 Uuid root=uuidFromHex("00000000-0000-4000-8000-000000000001");
 Uuid creator=uuidFromHex("bbbbbbbb-2222-4222-8222-222222222222");
 Uuid group=uuidFromHex("cccccccc-3333-4333-8333-333333333333");
 Uuid asset=uuidFromHex("dddddddd-4444-4444-8444-444444444444");
 ck("const objectbuy 102",kMsgObjectBuy==102);
 ck("const updatecreate 267",kMsgUpdateCreateInventoryItem==267);
 ck("const bulk 281",kMsgBulkUpdateInventory==281);
 ck("const buffer 64 drop-oldest",kDeliveryBufferCapacity==64);
 ck("const received 50",kFolderReceivedItems==50);
 ck("const objects 6",kFolderObjects==6);
 ck("const default mask",kDefaultMask==0x7FFFFFFFu);
 ck("const sale multiplier",kSaleTypeCrcMultiplier==0x07073096u);
 ck("uuid null",Uuid{}.isNull()&&!agent.isNull());
 ck("uuid crc null zero",uuidCrc32(Uuid{})==0);
 /* CRC + RezObject (Android rez test vector) */
 InventoryItem item; item.id=itemId;item.parentId=objects;item.name="Cyberpunk Box";
 item.assetType=6;item.invType=6;item.description="Unpack me";item.assetId=asset;
 item.flags=0x10;item.creatorId=creator;item.ownerId=agent;item.groupId=group;
 item.baseMask=0x8C000;item.ownerMask=0x8C000;item.groupMask=0x8000;
 item.everyoneMask=0;item.nextOwnerMask=0x8000;item.saleType=2;item.salePrice=250;
 item.creationDate=1710000000;
 ck("crc exact vector",item.computeCrc32()==0x7aad497au);
 ck("crc nonzero",item.effectiveCrc32()!=0);
 {InventoryItem z=item;z.crc32=0x12345678;ck("effective crc stored wins",z.effectiveCrc32()==0x12345678u);}
 {InventoryItem d;ck("item defaults masks",d.baseMask==kDefaultMask&&d.ownerMask==kDefaultMask&&d.nextOwnerMask==kDefaultMask&&d.groupMask==0&&d.everyoneMask==0);
  ck("item defaults sale/crc",d.saleType==0&&d.salePrice==0&&d.creationDate==0&&d.crc32==0&&!d.groupOwned);
  ck("isLink 24/25",InventoryItem{}.isLink()==false);
  InventoryItem l;l.assetType=24;ck("isLink 24",l.isLink());l.assetType=25;ck("isLink 25",l.isLink());}
 auto rez=packRezObject(agent,session,item,asset,{128,128,25.5f},{130,128,25});
 {Reader r{rez.data(),rez.size()};
  ck("rez agent",r.uuid()==agent);ck("rez session",r.uuid()==session);ck("rez group",r.uuid()==group);
  ck("rez fromtask null",r.uuid().isNull());ck("rez bypass 1",r.u8()==1);
  r.f32();r.f32();r.f32();r.f32();r.f32();r.f32();
  ck("rez raytarget null",r.uuid().isNull());ck("rez rayend 0",r.u8()==0);
  ck("rez selected 1",r.u8()==1);ck("rez remove 0",r.u8()==0);
  ck("rez itemflags",r.u32()==0x10);ck("rez groupmask",r.u32()==0x8000);
  ck("rez everyonemask",r.u32()==0);ck("rez nextmask",r.u32()==0x8000);
  ck("rez itemid",r.uuid()==itemId);ck("rez folderid",r.uuid()==objects);
  ck("rez creator",r.uuid()==creator);ck("rez owner",r.uuid()==agent);ck("rez inv group",r.uuid()==group);
  ck("rez basemask",r.u32()==0x8C000);ck("rez ownermask",r.u32()==0x8C000);
  ck("rez inv groupmask",r.u32()==0x8000);ck("rez inv everyone",r.u32()==0);
  ck("rez inv next",r.u32()==0x8000);ck("rez groupowned false",!r.boolean());
  ck("rez asset tx",r.uuid()==asset);ck("rez type 6",r.u8()==6);ck("rez invtype 6",r.u8()==6);
  ck("rez flags",r.u32()==0x10);ck("rez saletype 2",r.u8()==2);ck("rez price 250",r.s32()==250);
  ck("rez name",r.str1()=="Cyberpunk Box");ck("rez desc",r.str1()=="Unpack me");
  ck("rez creation",r.s32()==1710000000);ck("rez crc",r.u32()==0x7aad497au);
  ck("rez exact length",r.remaining()==0&&r.ok);}
 {InventoryItem n=item;n.creatorId=Uuid{};n.ownerId=Uuid{};n.crc32=0;
  auto b=packRezObject(agent,session,n,asset,{0,0,0},{0,0,0});
  Reader r{b.data(),b.size()};r.uuid();r.uuid();r.uuid();r.uuid();r.u8();
  for(int i=0;i<6;i++){r.f32();}r.uuid();r.u8();r.u8();r.u8();r.u32();r.u32();r.u32();r.u32();
  r.uuid();r.uuid();
  ck("rez creator fallback agent",r.uuid()==agent);ck("rez owner fallback agent",r.uuid()==agent);}
 {InventoryItem n=item;n.name=std::string(300,'x');
  auto b=packRezObject(agent,session,n,asset,{0,0,0},{0,0,0});
  ck("rez name truncated 254",has(std::string(b.begin(),b.end()),std::string(254,'x'))&&!has(std::string(b.begin(),b.end()),std::string(255,'x')));}
 /* UpdateCreate parse (Android vector) */
 Writer uw;uw.uuid(agent).boolean(true).uuid(uuidFromHex("99999999-8888-4777-8666-555555555555")).u8(1)
  .uuid(itemId).uuid(objects).u32(42).uuid(creator).uuid(agent).uuid(Uuid{})
  .u32(0x7FFFFFFF).u32(0x8C000).u32(0).u32(0).u32(0x8000).boolean(false).uuid(asset)
  .u8(6).u8(6).u32(3).u8(2).s32(150).str1("Jacket [M]").str1("Mesh jacket")
  .s32(1700001234).u32(0x12345678);
 auto uci=parseUpdateCreate(uw.b.data(),uw.b.size());
 ck("uci parses",uci.has_value());ck("uci agent",uci&&uci->agentId==agent);
 ck("uci simApproved",uci&&uci->simApproved);ck("uci count 1",uci&&uci->items.size()==1);
 if(uci&&uci->items.size()==1){auto&i=uci->items[0];
  ck("uci item id",i.id==itemId);ck("uci parent",i.parentId==objects);
  ck("uci creator",i.creatorId==creator);ck("uci nextmask",i.nextOwnerMask==0x8000);
  ck("uci saletype",i.saleType==2);ck("uci price",i.salePrice==150);
  ck("uci name",i.name=="Jacket [M]");ck("uci creation",i.creationDate==1700001234);
  ck("uci crc stored",i.crc32==0x12345678u);ck("uci flags 3",i.flags==3);
  ck("uci asset",i.assetId&&*i.assetId==asset);}
 ck("uci truncated rejected",!parseUpdateCreate(uw.b.data(),10).has_value());
 /* Bulk parse: callback BEFORE folder, S8 -1 folder type */
 Uuid bulkFolder=uuidFromHex("eeeeeeee-5555-4555-8555-555555555555");
 Uuid bulkItem=uuidFromHex("ffffffff-6666-4666-8666-666666666666");
 Writer bw;bw.uuid(agent).uuid(uuidFromHex("99999999-8888-4777-8666-555555555555")).u8(1)
  .uuid(bulkFolder).uuid(received).u8(0xFF).str1("Cyberpunk Jacket Vendor").u8(1)
  .uuid(bulkItem).u32(99).uuid(bulkFolder).uuid(creator).uuid(agent).uuid(Uuid{})
  .u32(0x7FFFFFFF).u32(0x8C000).u32(0).u32(0).u32(0xC000).boolean(false).uuid(asset)
  .u8(7).u8(7).u32(0).u8(0).s32(0).str1("Styling Guide").str1("Tips")
  .s32(1700005678).u32(0x87654321);
 auto bulk=parseBulkUpdate(bw.b.data(),bw.b.size());
 ck("bulk parses",bulk.has_value());ck("bulk folders 1",bulk&&bulk->folders.size()==1);
 if(bulk&&bulk->folders.size()==1){auto&f=bulk->folders[0];
  ck("bulk folder id",f.id==bulkFolder);ck("bulk folder parent received",f.parentId&&*f.parentId==received);
  ck("bulk folder type -1 s8",f.typeDefault==-1);ck("bulk folder name",f.name=="Cyberpunk Jacket Vendor");
  ck("bulk folder version 0",f.version==0);}
 ck("bulk items 1",bulk&&bulk->items.size()==1);
 if(bulk&&bulk->items.size()==1){auto&i=bulk->items[0];
  ck("bulk item id",i.id==bulkItem);ck("bulk item parent (callback order)",i.parentId==bulkFolder);
  ck("bulk assettype 7",i.assetType==7);ck("bulk name",i.name=="Styling Guide");
  ck("bulk nextmask",i.nextOwnerMask==0xC000);ck("bulk crc",i.crc32==0x87654321u);}
 ck("bulk truncated rejected",!parseBulkUpdate(bw.b.data(),20).has_value());
 /* merge */
 InventoryState st;st.rootId=root;
 st.folders[root]={root,std::nullopt,"My Inventory",8,1};
 st.folders[objects]={objects,root,"Objects",6,1};
 st.folders[received]={received,root,"Received Items",50,1};
 ck("received folder preferred",receivedItemsOrObjectsFolderId(st)==received);
 {InventoryState s2=st;s2.folders.erase(received);ck("objects fallback",receivedItemsOrObjectsFolderId(s2)==objects);
  s2.folders.erase(objects);ck("root fallback",receivedItemsOrObjectsFolderId(s2)==root);
  s2.rootId.reset();ck("null fallback",receivedItemsOrObjectsFolderId(s2).isNull());}
 ck("merge empty no event",!mergeLiveInventoryUpdate(st,{},{}) .has_value());
 InventoryItem live;live.id=bulkItem;live.parentId=received;live.name="Live Delivered Jacket";
 live.assetType=6;live.invType=6;live.crc32=0xCAFEBABE;
 auto ev=mergeLiveInventoryUpdate(st,{}, {live});
 ck("merge event",ev.has_value());ck("merge touched received",ev&&ev->folderIds.count(received)==1);
 ck("merge item stored",st.items[received].size()==1&&st.items[received][0].name=="Live Delivered Jacket");
 ck("merge crc kept",st.items[received][0].crc32==0xCAFEBABEu);
 {InventoryItem moved=live;moved.parentId=objects;moved.name="aaa moved";moved.crc32=0;
  mergeLiveInventoryUpdate(st,{},{moved});
  ck("merge move removes old folder",st.items[received].empty());
  ck("merge crc computed when 0",st.items[objects][0].crc32==moved.computeCrc32()&&st.items[objects][0].crc32!=0);
  InventoryItem b2; b2.id=itemId;b2.parentId=objects;b2.name="ZZZ";
  mergeLiveInventoryUpdate(st,{},{b2});
  ck("merge sorted lowercase",st.items[objects][0].name=="aaa moved"&&st.items[objects][1].name=="ZZZ");
  InventoryItem bad;bad.parentId=objects;mergeLiveInventoryUpdate(st,{},{bad});
  ck("merge null item skipped",st.items[objects].size()==2);
  InventoryFolder nf;nf.id=bulkFolder;nf.parentId=received;nf.name="Vendor";nf.typeDefault=-1;
  auto e2=mergeLiveInventoryUpdate(st,{nf},{});
  ck("merge folder added",st.folders.count(bulkFolder)==1);
  ck("merge folder touched+parent",e2&&e2->folderIds.count(bulkFolder)&&e2->folderIds.count(received));
  InventoryFolder upd=st.folders[objects];upd.name="";upd.typeDefault=-1;upd.version=0;upd.parentId.reset();
  mergeLiveInventoryUpdate(st,{upd},{});
  ck("merge folder prior name kept",st.folders[objects].name=="Objects");
  ck("merge folder prior type kept",st.folders[objects].typeDefault==6);
  ck("merge folder prior parent kept",st.folders[objects].parentId&&*st.folders[objects].parentId==root);
  ck("merge folder prior version kept",st.folders[objects].version==1);}
 /* buy core */
 ck("buy disconnected",decideBuy(false,st,2,10,100,true).kind==BuyKind::Disconnected);
 ck("buy invalid type 0",decideBuy(true,st,0,10,100,true).kind==BuyKind::InvalidSale);
 ck("buy invalid type 4",decideBuy(true,st,4,10,100,true).kind==BuyKind::InvalidSale);
 ck("buy invalid negative price",decideBuy(true,st,2,-1,100,true).kind==BuyKind::InvalidSale);
 ck("buy invalid reason",decideBuy(true,st,0,10,100,true).invalidReason=="Object is not validly listed for sale.");
 {auto d=decideBuy(true,st,2,250,100,true);
  ck("buy insufficient",d.kind==BuyKind::InsufficientBalance&&d.balance==100&&d.price==250);
  ck("buy insufficient no send",!d.sendObjectBuy);
  ck("buy insufficient notice text",d.errorNotice=="Insufficient L$ balance (need L$250, have L$100).");}
 ck("buy unknown balance allowed",decideBuy(true,st,2,250,std::nullopt,true).kind==BuyKind::Sent);
 ck("buy free allowed zero balance",decideBuy(true,st,2,0,0,true).kind==BuyKind::Sent);
 {auto d=decideBuy(true,st,2,80,100,true);
  ck("buy copy sent",d.kind==BuyKind::Sent&&d.sendObjectBuy&&d.sendMoneyBalanceRequest);
  ck("buy copy dest objects",d.destinationFolderId==objects);
  ck("buy notice amount",d.hasNotice&&d.noticeAmount==80);
  ck("buy notice desc copy",d.noticeDescription=="Object purchase (Copy)");}
 {auto d=decideBuy(true,st,3,80,100,true);
  ck("buy contents async creates folder",d.createNamedFolder&&d.destinationFolderId==received);
  ck("buy contents desc",d.noticeDescription=="Object purchase (Contents)");}
 {auto d=decideBuy(true,st,3,80,100,false);
  ck("buy contents sync deferred",d.deferredAsync&&d.destinationFolderId==received&&!d.hasNotice&&!d.sendObjectBuy);}
 {auto d=decideBuy(true,st,1,0,100,true);
  ck("buy original free no notice",d.kind==BuyKind::Sent&&!d.hasNotice);
  ck("sale labels",saleLabel(1)=="Original"&&saleLabel(2)=="Copy"&&saleLabel(3)=="Contents"&&saleLabel(9)=="Sale");}
 {auto b=packObjectBuy(agent,session,Uuid{},bulkFolder,501,3,80);
  Reader r{b.data(),b.size()};r.uuid();r.uuid();r.uuid();
  ck("objectbuy category",r.uuid()==bulkFolder);ck("objectbuy count 1",r.u8()==1);
  ck("objectbuy localid 501",r.u32()==501);ck("objectbuy saletype 3",r.u8()==3);
  ck("objectbuy price 80",r.s32()==80);ck("objectbuy exact",r.remaining()==0);}
 /* fetch metadata helpers */
 ck("saletype copy str",parseSaleTypeString("copy")==2);
 ck("saletype orig",parseSaleTypeString("orig")==1&&parseSaleTypeString("original")==1);
 ck("saletype cntn",parseSaleTypeString("cntn")==3&&parseSaleTypeString("contents")==3);
 ck("saletype not/none",parseSaleTypeString("not")==0&&parseSaleTypeString("none")==0);
 ck("saletype numeric str",parseSaleTypeString(" 2 ")==2&&parseSaleTypeString("junk")==0);
 ck("saletype number",parseSaleTypeNumber(3)==3);
 /* C610 adversarial: invalid saleType never for-sale. */
 ck("saletype number invalid",parseSaleTypeNumber(4)==0&&parseSaleTypeNumber(-1)==0&&parseSaleTypeNumber(255)==0);
 ck("saletype string invalid",parseSaleTypeString("4")==0&&parseSaleTypeString("-1")==0);
 ck("saletype string partial",parseSaleTypeString("2junk")==0);
 ck("creation number",parseCreationDateNumber(1712345678)==1712345678);
 ck("creation numeric str",parseCreationDateString("1712345678")==1712345678);
 ck("creation iso",parseCreationDateString("2024-04-05T19:34:38Z")==1712345678);
 ck("creation junk 0",parseCreationDateString("junk")==0);
 {auto s=applyObjectPropertiesSale({},1,50);
  ck("props sale set",s.saleType==1&&s.salePrice==50&&s.isForSale());
  s=applyObjectPropertiesSale(s,0,0);
  ck("props sale reset no latch",s.saleType==0&&s.salePrice==0&&!s.isForSale());}
 {auto s=applyObjectPropertiesSale({},4,50);
  ck("props sale invalid 4 not forsale",!s.isForSale());
  s=applyObjectPropertiesSale(s,-1,50);
  ck("props sale invalid -1 not forsale",!s.isForSale());
  s=applyObjectPropertiesSale(s,3,50);
  ck("props sale contents forsale",s.isForSale());}
 /* C ABI */
 {int64_t c=0;ck("cabi const 267",lp_c461_invstream_constant(0,&c)==LP_OK&&c==267);
  ck("cabi const 281",lp_c461_invstream_constant(1,&c)==LP_OK&&c==281);
  ck("cabi const oob",lp_c461_invstream_constant(99,&c)==LP_INVALID_ARGUMENT);
  const char*s=nullptr;ck("cabi string header",lp_c461_invstream_string(0,&s)==LP_OK&&std::string(s)=="include/linkpoint_linux/InventoryStreaming.h");
  int32_t plan=-1;ck("cabi plan",lp_c461_invstream_plan(1,1,1,1,1,1,1,1,&plan)==LP_OK&&plan==1);
  ck("cabi plan rejects",lp_c461_invstream_plan(1,1,1,1,1,1,0,1,&plan)==LP_OK&&plan==0);
  int32_t kind=-1;ck("cabi buy insufficient",lp_c461_buy_validate(1,2,250,1,100,&kind)==LP_OK&&kind==1);
  ck("cabi buy sent",lp_c461_buy_validate(1,2,80,1,100,&kind)==LP_OK&&kind==0);
  ck("cabi saletype",lp_c461_parse_sale_type("contents",&kind)==LP_OK&&kind==3);}
 {std::string stub=readf("tools/linkpoint_base_stub.cpp");
  ck("stub includes header",has(stub,"linkpoint_linux/InventoryStreaming.h"));
  std::string cm=readf("CMakeLists.txt");
  ck("cmake harness",has(cm,"inventory_streaming_harness"));
  ck("cmake header app source",has(cm,"include/linkpoint_linux/InventoryStreaming.h"));
  std::string doc=readf("docs/C461-INVENTORY-STREAMING-PARAMETERS.md");
  ck("doc D-C461-1",has(doc,"D-C461-1"));ck("doc qt pending",has(doc,"Qt build pending"));
  ck("doc 117B excluded",has(doc,"117B"));}
 printf("inventory_streaming_harness: %d [ok], %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
