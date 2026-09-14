#include "stdafx.h"
#include "XuiTrialUpsellDialog.h"

HRESULT TrialUpsellDialog::OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled)
{
	LPCWSTR id;
	HRESULT hr = XuiElementGetId(hObj, &id);
	if (hr == S_OK)
	{
		if (wstrcmp(id, L"BuyNowButton") == 0)
		{
			LicenseManager.ShowMarketplacePurchaseUI(msg->UserIndex);
		}
		else if (wstrcmp(id, L"ReturnToArcadeButton") == 0)
		{
			Global.Shutdown();
		}
	}
	return S_OK;
}
