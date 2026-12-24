#pragma once
namespace CppCLRWinFormsProject
{
	inline void Form1::OpenShop_Click(Object^ sender, EventArgs^ e)
	{
		Form^ shop = gcnew Form();
		shop->Text = L"CppTank Shop";
		shop->ClientSize = System::Drawing::Size(420, 285);
		shop->StartPosition = FormStartPosition::CenterParent;
		shop->ShowInTaskbar = false;

		FlowLayoutPanel^ layout = gcnew FlowLayoutPanel();
		layout->Dock = DockStyle::Fill;
		layout->FlowDirection = FlowDirection::TopDown;
		layout->WrapContents = false;
		layout->AutoScroll = true;
		layout->Padding = System::Windows::Forms::Padding(16);

		Label^ summary = gcnew Label();
		summary->Name = L"shopSummary";
		summary->AutoSize = true;
		summary->Text = ShopSummary();
		layout->Controls->Add(summary);

		for (int i = 0; i < inventory->Length; ++i)
		{
			Button^ buy = gcnew Button();
			buy->Text = String::Format(L"Buy {0} (${1})", itemNames[i], itemPrices[i]);
			buy->Tag = i;
			buy->Size = System::Drawing::Size(210, 34);
			buy->Click += gcnew EventHandler(this, &Form1::BuyItem_Click);
			layout->Controls->Add(buy);
		}

		Button^ upgrade = gcnew Button();
		upgrade->Size = System::Drawing::Size(210, 34);
		upgrade->Click += gcnew EventHandler(this, &Form1::UpgradeWeapon_Click);
		RefreshWeaponUpgradeButton(upgrade);
		layout->Controls->Add(upgrade);

		Button^ back = gcnew Button();
		back->Text = L"Back to Menu";
		back->Size = System::Drawing::Size(210, 34);
		back->DialogResult = System::Windows::Forms::DialogResult::Cancel;
		layout->Controls->Add(back);

		shop->Controls->Add(layout);
		shop->CancelButton = back;
		shop->ShowDialog(this);
		delete shop;

		menuBalanceLabel->Text = String::Format(L"Money: ${0}", money);
	}

	inline System::String^ Form1::ShopSummary()
	{
		System::String^ text = System::String::Format(L"Money: ${0}", money);

		for (int i = 0; i < inventory->Length; ++i)
		{
			text += System::String::Format(
				L"    {0} x{1}", itemNames[i], inventory[i]);
		}

		text += System::String::Format(
			L"\r\nWeapon: {0}", PrimaryWeaponName());

		return text;
	}

	inline void Form1::BuyItem_Click(Object^ sender, EventArgs^ e)
	{
		Button^ buy = safe_cast<Button^>(sender);
		const int itemIndex = safe_cast<int>(buy->Tag);
		const int price = itemPrices[itemIndex];

		Label^ summary = safe_cast<Label^>(
			buy->Parent->Controls[L"shopSummary"]);

		if (money < price)
		{
			summary->Text = ShopSummary() + L"    Insufficient Funds";
			return;
		}

		money -= price;
		++inventory[itemIndex];
		summary->Text = ShopSummary();
	}

	inline void Form1::UpgradeWeapon_Click(Object^ sender, EventArgs^ e)
	{
		if (weaponTier >= 2)
			return;

		Button^ upgrade = safe_cast<Button^>(sender);
		Label^ summary = safe_cast<Label^>(
			upgrade->Parent->Controls[L"shopSummary"]);

		const int price = weaponTier == 0 ? 40 : 70;

		if (money < price)
		{
			summary->Text = ShopSummary() + L"    Not enough money";
			return;
		}

		money -= price;
		++weaponTier;

		summary->Text = ShopSummary();
		RefreshWeaponUpgradeButton(upgrade);
	}

	inline void Form1::RefreshWeaponUpgradeButton(Button^ upgrade)
	{
		if (weaponTier == 2)
		{
			upgrade->Text = L"Weapon fully upgraded";
			upgrade->Enabled = false;
			return;
		}

		upgrade->Text = weaponTier == 0
			? L"Shotgun I ($40)"
			: L"Shotgun II ($70)";
	}
}