use general_architecture::{blueprint, Blueprint};

pub fn run() -> Blueprint {
    blueprint! {
        values {
            ResourceId: Int(0,255);
            Seconds: Real(0.0,3.403e38);
        }
        records {
            Currency { kind:ResourceId }
            Amount { kind:ResourceId, amount:I32 }
            Portfolio { entries:List(Amount,2147483647) }
            Balance { amount:I32 }
            Receipt { accepted:Bool }
            WaveState { index:I32, remaining:Seconds }
            WaveNumber { index:I32 }
            Duration { seconds:Seconds }
        }
        events { GoldChanged(Balance); }
        external_resources { UnrealHud; }
        ports { BroadcastGold(Balance)->Receipt [Write UnrealHud]; }
        engines {
            Treasury [owns Portfolio] {
                ReadBalance(Currency)->Balance [Read];
                Replace(Portfolio)->Receipt [Write];
                SetBalance(Amount)->Balance [Write];
                Credit(Amount)->Balance [Write];
                CanPay(Portfolio)->Receipt [Read];
                Debit(Portfolio)->Receipt [Write];
                Reward(Portfolio)->Receipt [Write];
                CompareGold(Balance)->Balance [Read] emits [GoldChanged];
            }
            Notifications {
                UpdateDisplay(Balance)->Receipt uses [BroadcastGold];
            }
            WaveClock [owns WaveState] {
                Now()->WaveState [Read];
                SetIndex(WaveNumber)->WaveState [Write];
                Increment()->WaveState [Write];
                Schedule(Duration)->WaveState [Write];
                Elapse(Duration)->WaveState [Write];
            }
        }
        requirements {
            Stock [User ReadOnly] via ReadBalance;
            LoadInventory [Lifecycle MayWrite] via Replace;
            Assign [Lifecycle MayWrite] via SetBalance;
            Deposit [Lifecycle MayWrite] via Credit;
            Quote [User ReadOnly] via CanPay;
            Pay [User MayWrite] via Debit;
            Grant [Lifecycle MayWrite] via Reward;
            SettleGold [Lifecycle MayWrite] via CompareGold;
            RefreshGold [Event(GoldChanged) MayWrite] via UpdateDisplay;
            Clock [User ReadOnly] via Now;
            LoadWave [Lifecycle MayWrite] via SetIndex;
            NextWave [Tick MayWrite] via Increment;
            PlanWave [Lifecycle MayWrite] via Schedule;
            Countdown [Tick MayWrite] via Elapse;
        }
        groups {
            Economy [Stock, LoadInventory, Assign, Deposit, Quote, Pay, Grant, SettleGold, RefreshGold];
            Invasion [Clock, LoadWave, NextWave, PlanWave, Countdown];
        }
    }
}
