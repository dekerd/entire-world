#include "EW/Run/EWRunStateSubsystem.h"
#include "EWRunContracts.h"

namespace EW::Run
{
using namespace core_architecture_Run;

static ResourceId Id(EEWResourceType Type)
{
	return ResourceId::parse(static_cast<uint8>(Type));
}

static Amount Entry(EEWResourceType Type, int32 Value)
{
	return Amount(Amount::Arg_kind{Id(Type)},Amount::Arg_amount{Value});
}

template<class Row>
static Portfolio Pack(const TArray<Row>& Rows)
{
	std::vector<Amount> Items;
	Items.reserve(Rows.Num());
	for (const auto& R : Rows) Items.push_back(Entry(R.ResourceType,R.Amount));
	return Portfolio(Portfolio::Arg_entries{decltype(Portfolio::entries){std::move(Items)}});
}

template<class Row>
static TArray<Row> Unpack(const Portfolio& Input)
{
	TArray<Row> Rows;
	Rows.Reserve(static_cast<int32>(Input.entries.items().size()));
	for (const auto& Item : Input.entries.items())
	{
		auto& R = Rows.AddDefaulted_GetRef();
		R.ResourceType = static_cast<EEWResourceType>(Item.kind.value());
		R.Amount = Item.amount;
	}
	return Rows;
}

Balance FTreasury::ReadBalance(const Currency& Input) const
{
	return Balance(Balance::Arg_amount{Inventory.GetAmount(static_cast<EEWResourceType>(Input.kind.value()))});
}

Receipt FTreasury::Replace(const Portfolio& Input)
{
	Inventory.Resources = Unpack<FEWResourceAmount>(Input);
	Inventory.Compact();
	return Receipt(Receipt::Arg_accepted{true});
}

Balance FTreasury::SetBalance(const Amount& Input)
{
	Inventory.SetAmount(static_cast<EEWResourceType>(Input.kind.value()),Input.amount);
	return ReadBalance(Currency(Currency::Arg_kind{Input.kind}));
}

Balance FTreasury::Credit(const Amount& Input)
{
	Inventory.AddResource(static_cast<EEWResourceType>(Input.kind.value()),Input.amount);
	return ReadBalance(Currency(Currency::Arg_kind{Input.kind}));
}

Receipt FTreasury::CanPay(const Portfolio& Input) const
{
	return Receipt(Receipt::Arg_accepted{Inventory.CanAfford(Unpack<FEWResourceCost>(Input))});
}

Receipt FTreasury::Debit(const Portfolio& Input)
{
	return Receipt(Receipt::Arg_accepted{Inventory.TrySpend(Unpack<FEWResourceCost>(Input))});
}

Publication_CompareGold FTreasury::CompareGold(const Balance& Previous) const
{
	const auto Current = ReadBalance(Currency(Currency::Arg_kind{Id(EEWResourceType::Gold)}));
	Publication_CompareGold Change{Current,{}};
	if (Current.amount != Previous.amount) Change.events.emplace_back(Event_GoldChanged{Current});
	return Change;
}

class FNotifications final : public Engine_Notifications
{
public:
	Receipt UpdateDisplay(const Balance& Value, const Deps_UpdateDisplay& Deps) const override
	{
		return Deps.BroadcastGold(Value);
	}
};

class FGoldAdapter final : public Adapter_BroadcastGold
{
	FEWGoldChanged& Listener;
public:
	explicit FGoldAdapter(FEWGoldChanged& InListener) : Listener(InListener) {}
	Receipt run(const Balance& Value) override
	{
		Listener.Broadcast(Value.amount);
		return Receipt(Receipt::Arg_accepted{true});
	}
};

Receipt FTreasury::Reward(const Portfolio& Input)
{
	Inventory.AddResources(Unpack<FEWResourceAmount>(Input));
	return Receipt(Receipt::Arg_accepted{true});
}
}

UEWRunStateSubsystem::FBindings::FBindings(UEWRunStateSubsystem& Owner)
	: Api(core_architecture_Run::bind({
		std::make_shared<EW::Run::FGoldAdapter>(Owner.GoldChanged),
		std::make_shared<EW::Run::FTreasury>(Owner.ResourceInventory),
		std::make_shared<EW::Run::FNotifications>(),
		std::make_shared<EW::Run::FWaveClock>(Owner.CurrentWaveIndex,Owner.WaveTimeRemaining)},
		[this](core_architecture_Run::Published Event) {
			Api.RefreshGold(std::get<core_architecture_Run::Event_GoldChanged>(Event).payload);
		})) {}

UEWRunStateSubsystem::UEWRunStateSubsystem()
{
	Bindings = MakeShared<FBindings>(*this);
}

void UEWRunStateSubsystem::ResetBalances()
{
	Contracts().Api.LoadInventory(EW::Run::Pack(TArray<FEWResourceAmount>()));
}

void UEWRunStateSubsystem::InitializeGold(int32 InitialAmount)
{
	if (!bGoldInitialized) SetResourceAmount(EEWResourceType::Gold, InitialAmount);
}

void UEWRunStateSubsystem::PublishGold(int32 Previous)
{
	Contracts().Api.SettleGold(core_architecture_Run::Balance(core_architecture_Run::Balance::Arg_amount{Previous}));
}

void UEWRunStateSubsystem::SetResourceInventory(const FEWResourceInventory& NewResourceInventory)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	Contracts().Api.LoadInventory(EW::Run::Pack(NewResourceInventory.Resources));
	bGoldInitialized = true;
	PublishGold(OldGold);
}

void UEWRunStateSubsystem::GrantRewards(const FEWResourceInventory& Rewards)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	Contracts().Api.Grant(EW::Run::Pack(Rewards.Resources));
	bGoldInitialized |= GetResourceAmount(EEWResourceType::Gold) != OldGold;
	PublishGold(OldGold);
}

int32 UEWRunStateSubsystem::GetResourceAmount(EEWResourceType ResourceType) const
{
	return Contracts().Api.Stock(core_architecture_Run::Currency(core_architecture_Run::Currency::Arg_kind{EW::Run::Id(ResourceType)})).amount;
}

void UEWRunStateSubsystem::SetResourceAmount(EEWResourceType ResourceType, int32 Amount)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	Contracts().Api.Assign(EW::Run::Entry(ResourceType,Amount));
	bGoldInitialized |= ResourceType == EEWResourceType::Gold;
	PublishGold(OldGold);
}

void UEWRunStateSubsystem::AddResource(EEWResourceType ResourceType, int32 Amount)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	Contracts().Api.Deposit(EW::Run::Entry(ResourceType,Amount));
	bGoldInitialized |= ResourceType == EEWResourceType::Gold;
	PublishGold(OldGold);
}

bool UEWRunStateSubsystem::CanAffordResources(const TArray<FEWResourceCost>& Costs) const
{
	return Contracts().Api.Quote(EW::Run::Pack(Costs)).accepted;
}

// EW: DP-PAY
bool UEWRunStateSubsystem::TrySpendResources(const TArray<FEWResourceCost>& Costs)
{
	const int32 OldGold = GetResourceAmount(EEWResourceType::Gold);
	if (!Contracts().Api.Pay(EW::Run::Pack(Costs)).accepted) return false;
	PublishGold(OldGold);
	return true;
}

// EW: DP-PAY
bool UEWRunStateSubsystem::TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver)
{
	FEWResourceCost Cost;
	Cost.ResourceType = EEWResourceType::Gold;
	Cost.Amount = GoldCost;
	const int32 Previous = GetResourceAmount(Cost.ResourceType);
	return Purchase.Commit(
		[&] { return Contracts().Api.Pay(EW::Run::Pack(TArray<FEWResourceCost>{Cost})).accepted; },
		Deliver,
		[&] { Contracts().Api.Deposit(EW::Run::Entry(Cost.ResourceType,GoldCost)); },
		[&] { PublishGold(Previous); });
}
