#pragma once

#include "Components/Widget.h"

namespace EW::UI
{
	// EW: DP-HUD
	inline void SetCollapsed(UWidget* Widget, bool bCollapsed)
	{
		if (Widget)
		{
			Widget->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
		}
	}
}
