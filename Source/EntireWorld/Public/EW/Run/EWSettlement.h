#pragma once

namespace EW::Run
{
	class FEWBattleSettlement
	{
	public:
		template<class Army, class Rewards>
		void Apply(bool WithArmy, bool WithRewards, Army ApplyLosses, Rewards Grant)
		{
			if (WithArmy && !ArmyApplied)
			{
				ArmyApplied = true;
				ApplyLosses();
			}
			if (WithRewards && !RewardsApplied)
			{
				RewardsApplied = true;
				Grant();
			}
		}

	private:
		bool ArmyApplied = false;
		bool RewardsApplied = false;
	};

	class FEWPurchaseTransaction
	{
	public:
		template<class Debit, class Deliver, class Refund, class Publish>
		bool Commit(Debit Charge, Deliver Fulfill, Refund RollBack, Publish Notify)
		{
			if (Busy) return false;
			Busy = true;
			const bool Paid = Charge();
			const bool Delivered = Paid && Fulfill();
			if (Paid && !Delivered) RollBack();
			if (Delivered) Notify();
			Busy = false;
			return Delivered;
		}

	private:
		bool Busy = false;
	};
}
