#include "Crossing.h"
#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"

using namespace CrossingData;
FString UDemoJourney::TalkTitle() const
{
    return Talk==Study?TEXT("The second spell"):FString(Places[Talk].Title);
}
FString UDemoJourney::Words() const
{
    switch(Talk)
    {
        case Resident:
            if(State.Road.Cart==5)return TEXT("That torn harness is ours. We can send the carters now. This amber was my father's. Take it.");
            if(State.Road.Cart==6)return TEXT("The wagons can roll again. If you follow the north road, watch for tracks by the river.");
            return TEXT("Our rye is overdue. The last cart took the north fork by the fallen fence. Will you look for it?");
        case Inn:return TEXT("Come warm yourself. I heard something snapping at the horses, north of the old watch.");
        case Shop:return FString::Printf(TEXT("%d gold   •   %d draughts   •   %d phials   •   Limit %d each"),State.Gold,State.Tonics,State.Phials,Capacity);
        case Smith:return TEXT("Your burial conduit lends Soul Strike while worn. A spell you learn yourself stays with you.");
        case Shelter:return TEXT("Set your pack here. When the road turns against you, remember this place.");
        case Board:return TEXT("North  •  lost cart. East  •  camp in trouble. South  •  a tainted shrine. Watch for beasts by the river.");
        case Porter:return TEXT("Keep north past the arch. Look for spilled grain. West of the watch there's a supply cache.");
        case Fork:return TEXT("A splinter of blue paint on the fence. Deep wheel tracks turn towards the old watch.");
        case Sacks:return TEXT("Rye, still dry beneath the torn cloth. The drag marks lead deeper into the wood.");
        case Wreck:return TEXT("The traces have been cut. A low growl comes from behind the fallen tree.");
        case Cache:return TEXT("A few coins lie under a cooper's mark.");
        case Ruins:return TEXT("A weathered relief of carriers passing grain from hand to hand.");
        case Camp:return TEXT("Bedrolls still warm. Clear the beasts so the travellers can return.");
        case Shrine:return TEXT("Claw marks circle the shrine. Draw out the creature watching it.");
        case CrossingData::Pack:return TEXT("Fresh tracks cross the road in pairs. Hunt the pack or leave the trail.");
        default:
            if(!State.Road.Known.IsEmpty())return TEXT("Your second spell is permanent. Mastery records successful hits, even when you change equipment.");
            return FString::Printf(TEXT("Level %d   •   %d skill points. Choose once. Learning costs one point and survives equipment changes."),1+State.XP/100,Points());
    }
}
TArray<FString> UDemoJourney::Choices() const
{
    const auto& T=State.Road;
    switch(Talk)
    {
        case Resident:return {T.Cart==0?TEXT("Accept   /   The Missing Cart"):T.Cart==5?TEXT("Report back and take the amber ring"):TEXT("Review the road ahead")};
        case Inn:case Shelter:return {TEXT("Rest and save   •   No charge")};
        case Shop:return {
            FString::Printf(TEXT("Buy health draught    %d gold    •    %d left"),Price,Stock-T.HealthBought),
            FString::Printf(TEXT("Buy mana draught    %d gold    •    %d left"),Price,Stock-T.ManaBought),
            FString::Printf(TEXT("Sell health draught    +%d gold"),FMath::Max(1,Price/2)),
            FString::Printf(TEXT("Sell mana draught    +%d gold"),FMath::Max(1,Price/2))};
        case Smith:
            if(T.Ring==1)return {TEXT("Appraise amber ring"),TEXT("Sell unworn ring   •   10 gold")};
            return {TEXT("Appraise my equipment")};
        case Board:case Porter:return {TEXT("Take note")};
        case Fork:return {TEXT("Follow the tracks")};
        case Sacks:return {TEXT("Trace the scattered rye")};
        case Wreck:return {TEXT("Take the harness and defend yourself")};
        case Cache:case Ruins:return {TEXT("Investigate")};
        case Study:
            if(!T.Known.IsEmpty())return {FString::Printf(TEXT("Learned   •   %s    /    %d mastery"),*C->Library[LearnedSoul()?Starter::Soul:NativeSpell()].Label,T.Known==TEXT("SoulStrike")?State.SoulMastery:T.Practice)};
            if(1+State.XP/100<NextLevel || Points()<=0)return {FString::Printf(TEXT("Requires level %d and one skill point"),NextLevel)};
            return {FString::Printf(TEXT("%s   /   %.0f mana   •   %s"),*C->Library[NativeSpell()].Label,C->Library[NativeSpell()].Cost,Crimson()?TEXT("aimed shot"):TEXT("close burst")),
                FString::Printf(TEXT("Soul Strike   /   %.0f mana   •   single target"),C->Library[Starter::Soul].Cost)};
        default:return {TEXT("Engage   /   optional encounter")};
    }
}
void UDemoJourney::ShowTalk(int Index)
{
    if(State.Stage!=EJourney::Settlement || Dead || Combat() || Travelling || FailedSave ||
        (Index!=Study && (Index<0 || Index!=Nearby())))return;
    Talk=Index;Row=0;ConfirmSale=false;Pack=Journal=false;HintTime=0;
    C->Interrupt();W->StopRoute();
}
bool UDemoJourney::TalkKey(FKey Key)
{
    if(Key==EKeys::Escape || Key==EKeys::E || Key==EKeys::BackSpace){Talk=-1;return true;}
    int Count=Choices().Num();
    if(Key==EKeys::Down || Key==EKeys::Up){Row=(Row+Count+(Key==EKeys::Down?1:-1))%Count;ConfirmSale=false;}
    if(Key==EKeys::Enter)Choose(Row);
    for(int I=0;I<Count;++I)if(Key==TArray<FKey>{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four}[I]){if(Row!=I)ConfirmSale=false;Row=I;Choose(I);break;}
    return true;
}
bool UDemoJourney::CommitRoad(const FJourneyRecord& Before,const FString& Message)
{
    if(!Save(EJourney::Settlement)){State=Before;return false;}
    Feedback=Message;FeedbackTime=3.8f;PathDelay=0;
    Notify(Message);return true;
}
void UDemoJourney::Choose(int I)
{
    if(Talk<0 || !W->HasAuthority() || State.Stage!=EJourney::Settlement || Combat() || Dead || FailedSave ||
        Travelling || !Choices().IsValidIndex(I) || (Talk!=Study && Nearby()!=Talk))return;
    auto Before=State;
    auto& T=State.Road;
    FString Result;
    int Site=Talk;
    if((Site==Shop && I>=2) || (Site==Smith && I==1) || (Site==Study && T.Known.IsEmpty() && 1+State.XP/100>=NextLevel))
    {
        if(!ConfirmSale){ConfirmSale=true;Notify(TEXT("Choose the same action again to confirm."));return;}
    }
    ConfirmSale=false;
    if(Site==Study)
    {
        if(!T.Known.IsEmpty() || Points()<1 || 1+State.XP/100<NextLevel){Talk=-1;return;}
        T.Known=I==0?NativeKey():TEXT("SoulStrike");
        int Id=I==0?NativeSpell():Starter::Soul;
        C->Available.AddUnique(Id);
        int Free=C->Slots.Find(-1);
        if(!C->Slots.Contains(Id) && Free>=0)C->Equip(Free,Id);
        Result=TEXT("Learned   /   ")+C->Library[Id].Label;
    }
    else if(Site==Resident)
    {
        if(T.Cart==0){T.Cart=1;Result=TEXT("The Missing Cart   •   Take the north road");}
        else if(T.Cart==5)
        {
            T.Cart=6;T.Ring=1;State.XP+=CartXP;State.Gold+=CartPay;
            Result=FString::Printf(TEXT("+%d XP   +%d gold   Amber ring   •   I to equip and learn"),CartXP,CartPay);
        }
        else {Talk=-1;Notify(RoadHint());return;}
    }
    else if(Site==Inn || Site==Shelter)
    {
        C->Life=C->MaxLife;C->Mana=C->MaxMana;
        Result=TEXT("Rested   /   Safe checkpoint recorded");
    }
    else if(Site==Shop)
    {
        auto& Count=(I%2)?State.Phials:State.Tonics;
        auto& Paid=(I%2)?T.ManaBought:T.HealthBought;
        auto& Sold=(I%2)?T.ManaSold:T.HealthSold;
        if(I<2)
        {
            if(Count>=Capacity || Paid>=Stock || State.Gold<Price){Notify(Count>=Capacity?TEXT("Pouch full"):Paid>=Stock?TEXT("Sold out"):TEXT("Insufficient gold"));return;}
            State.Gold-=Price;++Paid;++Count;Result=TEXT("Draught purchased");
        }
        else
        {
            if(!Count){Notify(TEXT("None to sell."));return;}
            --Count;++Sold;State.Gold+=FMath::Max(1,Price/2);Result=TEXT("Draught sold");
        }
    }
    else if(Site==Smith && I==1 && T.Ring==1)
    {T.Ring=3;State.Gold+=10;Result=TEXT("Ring sold   /   +10 gold");}
    else if(Site==Smith)
    {
        Talk=-1;Notify(T.Ring==1 || T.Ring==2?FString::Printf(TEXT("Amber   •   +%.0f%% spell power. Stow before selling."),(AccessoryPower-1)*100):
            TEXT("The robe bears no armour bonus. Keep the conduit for its rune."));return;
    }
    else if(Site>=Fork && Site<=Wreck && T.Cart==Site-Fork+1){++T.Cart;Result=RoadHint();}
    else if(Site==Cache || Site==Ruins)
    {
        T.Finds|=(Site==Cache?1:2);State.XP+=15;
        if(Site==Cache)State.Gold+=5;
        Result=Site==Cache?TEXT("Cooper's cache   +15 XP   +5 gold"):TEXT("Carriers' stone   +15 XP");
    }
    else if(Site>=Camp && Site<Study){Talk=-1;StartPack(Site);return;}
    else {Talk=-1;Notify(RoadHint());return;}
    if(CommitRoad(Before,Result))
    {
        if(Site!=Shop)Talk=-1;
        if(Site==Wreck)StartPack(Wreck);
    }
    else {Talk=-1;RefreshAccess();C->Life=Before.HP;C->Mana=Before.MP;}
}
