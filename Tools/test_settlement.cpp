#include "EW/Run/EWSettlement.h"
#include <cassert>

int main()
{
	using namespace EW::Run;
	FEWBattleSettlement Battle;
	int Losses = 0, Rewards = 0;
	auto Apply = [&] { ++Losses; };
	auto Grant = [&] { ++Rewards; };
	Battle.Apply(true, false, Apply, Grant);
	assert(Losses == 1 && Rewards == 0);
	Battle.Apply(true, true, Apply, Grant);
	Battle.Apply(true, true, Apply, Grant);
	assert(Losses == 1 && Rewards == 1);
	Battle = {};
	Battle.Apply(false, true, Apply, [&] {
		++Rewards;
		Battle.Apply(false, true, Apply, Grant);
	});
	assert(Losses == 1 && Rewards == 2);

	FEWPurchaseTransaction Purchase;
	int Balance = 10, Deliveries = 0, Notifications = 0;
	auto Debit = [&] {
		if (Balance < 6) return false;
		Balance -= 6;
		return true;
	};
	auto Refund = [&] { Balance += 6; };
	auto Notify = [&] { ++Notifications; };
	auto Give = [&] { ++Deliveries; return true; };
	assert(!Purchase.Commit(Debit, [] { return false; }, Refund, Notify));
	assert(Balance == 10 && Notifications == 0);
	assert(Purchase.Commit(Debit, [&] {
		assert(!Purchase.Commit([] { return true; }, Give, Refund, Notify));
		return Give();
	}, Refund, Notify));
	assert(!Purchase.Commit(Debit, Give, Refund, Notify));
	assert(Balance == 4 && Deliveries == 1 && Notifications == 1);
}
