using System;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Runtime.Serialization;
using System.Web.Script.Serialization;
using Devcat.Core.Net.Message;
using ServiceCore.EndPointNetwork;
class GoddessProtectionWireOracle {
 static int[] Body(Packet p) { return p.Array.Skip(p.Offset+p.BodyOffset).Take(p.Length).Select(b=>(int)b).ToArray(); }
 static object Capture(object v) {
  if(v==null)return null;
  if(v.GetType().IsEnum)return Convert.ToInt32(v);
  if(v is string || v.GetType().IsPrimitive)return v;
  if(v is IDictionary)return ((IDictionary)v).Keys.Cast<object>().Select(k=>new{key=Capture(k),value=Capture(((IDictionary)v)[k])}).ToArray();
  if(v is IEnumerable)return ((IEnumerable)v).Cast<object>().Select(Capture).ToArray();
  return v.GetType().GetProperties().Where(p=>p.CanRead).ToDictionary(p=>p.Name,p=>Capture(p.GetValue(v,null)));
 }
 static T Obj<T>(params object[] fields) where T:class {
  var obj=(T)FormatterServices.GetUninitializedObject(typeof(T));
  for(int i=0;i<fields.Length;i+=2)typeof(T).GetProperty((string)fields[i]).SetValue(obj,fields[i+1],null);
  return obj;
 }
 // Category 0 types are only sent unregistered (the TypeConverter GUID envelope).
 static void AddCases<T>(string kind,int category,Guid expectedGuid,IEnumerable<T> values,List<object> cases) where T:class {
  if(typeof(T).GUID!=expectedGuid)throw new InvalidOperationException("GUID mismatch for "+typeof(T).FullName);
  var items=values.ToArray();
  var generic=items.Select(v=>SerializeWriter.ToBinary<T>(v)).ToArray();
  if(category!=0)ClassInfo<T>.CategoryId=category;
  for(int n=0;n<items.Length;n++){
   var typed=SerializeWriter.ToBinary<T>(items[n]);
   var modes=category==0?new[]{"unregistered-generic"}:new[]{"unregistered-generic","registered-object","registered-typed"};
   foreach(string mode in modes){
    var packet=mode=="unregistered-generic"?generic[n]:mode=="registered-object"?SerializeWriter.ToBinary((object)items[n]):typed;
    T decoded;
    SerializeReader.FromBinary<T>(packet,out decoded);
    var reencoded=SerializeWriter.ToBinary<T>(decoded);
    if(!Body(reencoded).SequenceEqual(Body(typed)))throw new InvalidOperationException("Roundtrip mismatch for "+kind+" case "+n);
    var analyzer=new MessageAnalyzer();
    var raw=packet.Bytes;
    var copy=new byte[raw.Count];
    Buffer.BlockCopy(raw.Array,raw.Offset,copy,0,raw.Count);
    analyzer.Add(new ArraySegment<byte>(copy));
    var analyzed=analyzer.ToArray();
    if(analyzed.Length!=1)throw new InvalidOperationException("MessageAnalyzer count mismatch");
    var framed=new Packet(analyzed[0]);
    if(framed.CategoryId!=packet.CategoryId||!Body(framed).SequenceEqual(Body(packet)))throw new InvalidOperationException("MessageAnalyzer payload mismatch");
    cases.Add(new{kind,mode,category=packet.CategoryId,body=Body(packet),typed_body=Body(typed),is_null=decoded==null,fields=Capture(decoded)});
   }
  }
 }
 static void Main(){
  Console.OutputEncoding=new System.Text.UTF8Encoding(false);
  var cases=new List<object>();
  AddCases("request_goddess_protection",251,new Guid("7d0484cf-10a6-30ab-b281-4572db100ec0"),new[]{null,
   Obj<RequestGoddessProtectionMessage>("ItemClass",null),
   Obj<RequestGoddessProtectionMessage>("ItemClass",""),
   Obj<RequestGoddessProtectionMessage>("ItemClass","cash_revive_solo"),
   Obj<RequestGoddessProtectionMessage>("ItemClass","goddess_\u00e9_\u5024")},cases);
  AddCases("direct_purchase_cash_shop_item",252,new Guid("d4508712-4d42-395d-9e83-7b168b79f55d"),new[]{null,
   Obj<DirectPurchaseCashShopItemMessage>("ProductNo",0,"cashType",0),
   Obj<DirectPurchaseCashShopItemMessage>("ProductNo",4321,"cashType",1),
   Obj<DirectPurchaseCashShopItemMessage>("ProductNo",int.MaxValue,"cashType",2),
   Obj<DirectPurchaseCashShopItemMessage>("ProductNo",int.MinValue,"cashType",-1)},cases);
  AddCases("direct_purchase_cash_shop_item_result",253,new Guid("0460ce89-d423-379f-9dbb-970bda070dd0"),new[]{null,
   Obj<DirectPurchaseCashShopItemResultMessage>("Result",true,"Reason",DirectPurchaseCashShopItemResultMessage.DirectPurchaseItemFailReason.Empty),
   Obj<DirectPurchaseCashShopItemResultMessage>("Result",false,"Reason",DirectPurchaseCashShopItemResultMessage.DirectPurchaseItemFailReason.BeginPurchaseItemFail),
   Obj<DirectPurchaseCashShopItemResultMessage>("Result",false,"Reason",DirectPurchaseCashShopItemResultMessage.DirectPurchaseItemFailReason.GiveItemFail),
   Obj<DirectPurchaseCashShopItemResultMessage>("Result",false,"Reason",DirectPurchaseCashShopItemResultMessage.DirectPurchaseItemFailReason.UseInventoryItemInQuestFail),
   Obj<DirectPurchaseCashShopItemResultMessage>("Result",false,"Reason",DirectPurchaseCashShopItemResultMessage.DirectPurchaseItemFailReason.Unknown)},cases);
  Console.WriteLine(new JavaScriptSerializer{MaxJsonLength=8*1024*1024}.Serialize(new{architecture=IntPtr.Size==4?"x86":"x64",wire_cases=cases}));
 }
}
namespace Devcat.Core.Memory {public static class ChunkSegment<T>{public static ArraySegment<T> Get(int count){return new ArraySegment<T>(new T[count]);}}}
