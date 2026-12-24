#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "data_format.h"
#include "game_lib.h"
#include "boss_stage.h"
#include "stage_controller.h"
#include "supply_spawner.h"

struct profile tank_profile;
CppCLRWinFormsProject::StageController::Obstacles obs;
struct weapon_profile wea[5];
struct magic_profile mag;

int system_counter = 0;
float dt = 0.1;

namespace CppCLRWinFormsProject {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	/// <summary>
	/// Summary for Form1
	/// </summary>
	public ref class Form1 : public System::Windows::Forms::Form
	{
	public:
		Form1(void)
		{
			InitializeComponent();
			boss = new Boss();
			stages = new StageController();
			supplies = new SupplySpawner();
			destroyBossMinion = gcnew Action<int>(this, &Form1::DestroyObstacle);
			//載入敵人圖檔
			String^ spritePath = System::IO::Path::Combine(
				Application::StartupPath, L"SoilderCatWithAntiTank.png");

			enemySprite = Image::FromFile(spritePath);
			ammoImage = Image::FromFile(System::IO::Path::Combine(
				Application::StartupPath, L"AmmoBox.png"));

			wrenchImage = Image::FromFile(System::IO::Path::Combine(
				Application::StartupPath, L"Wrench.png"));

			//滑鼠開火
			this->MouseDown += gcnew MouseEventHandler(this, &Form1::Form1_MouseDown);
			//WASD移動
			this->KeyPreview = true;
			this->KeyDown += gcnew KeyEventHandler(this, &Form1::Form1_KeyDown);
			this->KeyUp += gcnew KeyEventHandler(this, &Form1::Form1_KeyUp);
			this->Deactivate += gcnew EventHandler(this, &Form1::Form1_Deactivate);
			// 雙緩衝，避免閃爍
			this->DoubleBuffered = true;
			this->Paint += gcnew PaintEventHandler(this, &Form1::Form1_Paint);
			// 初始化商店
			itemNames = gcnew array<String^> { L"Nuke", L"Cloak", L"Thermal" };
			itemPrices = gcnew array<int> { 25, 15, 25 };
			inventory = gcnew array<int>(itemNames->Length);

			//nuke button(only for display)
			nukeButton = gcnew Button();
			nukeButton->Location = System::Drawing::Point(745, 125);
			nukeButton->Size = System::Drawing::Size(75, 23);
			this->Controls->Add(nukeButton);

			//cloak button
			cloakCounterButton = gcnew Button();
			cloakCounterButton->Location = System::Drawing::Point(
				nukeButton->Right + 6, nukeButton->Top);
			cloakCounterButton->Size = nukeButton->Size;
			cloakCounterButton->TabStop = false;
			cloakCounterButton->Enabled = gameStarted && inventory[CloakItem] > 0;
			this->Controls->Add(cloakCounterButton);

			//Thermal counter
			thermalCounterButton = gcnew Button();
			thermalCounterButton->Location = System::Drawing::Point(
				cloakCounterButton->Right + 6, cloakCounterButton->Top);
			thermalCounterButton->Size = System::Drawing::Size(76, 34);
			thermalCounterButton->TabStop = false;
			thermalCounterButton->Enabled = false;
			this->Controls->Add(thermalCounterButton);
			highScores = gcnew array<StageRecord>(HighScoreCount);
			lastTankName = L"Unknown Tank";
			CreateMainMenu();
		}


	protected:
		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~Form1()
		{
			delete supplies;
			delete stages;
			delete boss;
			boss = nullptr;
			if (components)
			{
				delete components;
			}
			// 釋放敵人圖檔資源
			delete enemySprite;
			// 釋放補給品圖檔資源
			delete ammoImage;
			delete wrenchImage;
		}
	private: System::Windows::Forms::Timer^ timer1;
	private: System::Windows::Forms::Panel^ panel1;
	private: System::Windows::Forms::Label^ label3;
	private: System::Windows::Forms::Label^ label2;
	private: System::Windows::Forms::Label^ label1;
	private: System::Windows::Forms::ProgressBar^ progressBar2;
	private: System::Windows::Forms::ProgressBar^ progressBar1;
	private: System::Windows::Forms::Button^ button7;


	protected:
	private: System::ComponentModel::IContainer^ components;

	private:
		/// <summary>
		/// Required designer variable.
		/// </summary>


#pragma region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			this->timer1 = (gcnew System::Windows::Forms::Timer(this->components));
			this->panel1 = (gcnew System::Windows::Forms::Panel());
			this->label1 = (gcnew System::Windows::Forms::Label());
			this->progressBar2 = (gcnew System::Windows::Forms::ProgressBar());
			this->progressBar1 = (gcnew System::Windows::Forms::ProgressBar());
			this->label3 = (gcnew System::Windows::Forms::Label());
			this->label2 = (gcnew System::Windows::Forms::Label());
			this->button7 = (gcnew System::Windows::Forms::Button());
			this->panel1->SuspendLayout();
			this->SuspendLayout();
			// 
			// timer1
			// 
			this->timer1->Tick += gcnew System::EventHandler(this, &Form1::timer1_Tick);
			// 
			// panel1
			// 
			this->panel1->Controls->Add(this->label1);
			this->panel1->Controls->Add(this->progressBar2);
			this->panel1->Controls->Add(this->progressBar1);
			this->panel1->Controls->Add(this->label3);
			this->panel1->Controls->Add(this->label2);
			this->panel1->Location = System::Drawing::Point(772, 230);
			this->panel1->Name = L"panel1";
			this->panel1->Size = System::Drawing::Size(200, 167);
			this->panel1->TabIndex = 5;
			// 
			// label1
			// 
			this->label1->AutoSize = true;
			this->label1->Font = (gcnew System::Drawing::Font(L"Microsoft Sans Serif", 12));
			this->label1->Location = System::Drawing::Point(3, 24);
			this->label1->Name = L"label1";
			this->label1->Size = System::Drawing::Size(0, 20);
			this->label1->TabIndex = 0;
			// 
			// progressBar2
			// 
			this->progressBar2->Location = System::Drawing::Point(3, 71);
			this->progressBar2->Name = L"progressBar2";
			this->progressBar2->Size = System::Drawing::Size(100, 21);
			this->progressBar2->TabIndex = 5;
			// 
			// progressBar1
			// 
			this->progressBar1->Location = System::Drawing::Point(3, 44);
			this->progressBar1->Name = L"progressBar1";
			this->progressBar1->Size = System::Drawing::Size(100, 21);
			this->progressBar1->TabIndex = 4;
			// 
			// label3
			// 
			this->label3->AutoSize = true;
			this->label3->Font = (gcnew System::Drawing::Font(L"Microsoft Sans Serif", 12));
			this->label3->Location = System::Drawing::Point(109, 74);
			this->label3->Name = L"label3";
			this->label3->Size = System::Drawing::Size(51, 20);
			this->label3->TabIndex = 2;
			this->label3->Text = L"label3";
			// 
			// label2
			// 
			this->label2->AutoSize = true;
			this->label2->Font = (gcnew System::Drawing::Font(L"Microsoft Sans Serif", 12));
			this->label2->Location = System::Drawing::Point(109, 47);
			this->label2->Name = L"label2";
			this->label2->Size = System::Drawing::Size(51, 20);
			this->label2->TabIndex = 1;
			this->label2->Text = L"label2";
			// 
			// button7
			// 
			this->button7->Location = System::Drawing::Point(908, 38);
			this->button7->Name = L"button7";
			this->button7->Size = System::Drawing::Size(75, 21);
			this->button7->TabIndex = 7;
			this->button7->Text = L"Suicide";
			this->button7->UseVisualStyleBackColor = true;
			this->button7->Click += gcnew System::EventHandler(this, &Form1::button7_Click);
			// 
			// Form1
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 12);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(984, 887);
			this->Controls->Add(this->button7);
			this->Controls->Add(this->panel1);
			this->Name = L"Form1";
			this->Text = L"Form1";
			this->Load += gcnew System::EventHandler(this, &Form1::Form1_Load);
			this->panel1->ResumeLayout(false);
			this->panel1->PerformLayout();
			this->ResumeLayout(false);

		}
#pragma endregion
	private:
		bool wHeld;
		bool aHeld;
		bool sHeld;
		bool dHeld;
		bool nHeld;
		bool cHeld;
		bool tHeld;


		System::Int64 money;
		literal int NukeItem = 0;
		literal int CloakItem = 1;
		literal int ThermalItem = 2;

		array<int>^ inventory;
		array<String^>^ itemNames;
		array<int>^ itemPrices;

		Button^ nukeButton;
		Button^ cloakCounterButton;
		Button^ thermalCounterButton;
		Label^ menuBalanceLabel;

		literal int HighScoreCount = 3;
		literal int TankNameMaxLength = 28;

		value struct StageRecord
		{
			String^ name;
			System::Int64 stage;
		};

		array<StageRecord>^ highScores;
		String^ lastTankName;
		TextBox^ tankNameInput;
		ListView^ highScoreView;

		static String^ NormalizeTankName(String^ name)
		{
			String^ trimmed = name->Trim();
			System::Text::StringBuilder^ clean = gcnew System::Text::StringBuilder();
			for each (Char character in trimmed)
			{
				if (!Char::IsControl(character))
					clean->Append(character);
			}

			String^ result = clean->ToString()->Trim();
			return result->Length == 0 ? L"Unknown Tank" : result;
		}

		void RecordStageReached()
		{
			int rank = 0;
			while (rank < highScores->Length && highScores[rank].stage >= stages->CurrentStage())
				++rank;
			if (rank == highScores->Length)
				return;

			for (int i = highScores->Length - 1; i > rank; --i)
				highScores[i] = highScores[i - 1];

			StageRecord record;
			record.name = lastTankName;
			record.stage = stages->CurrentStage();
			highScores[rank] = record;
		}

		void RefreshHighScoreView()
		{
			highScoreView->BeginUpdate();
			highScoreView->Items->Clear();

			for (int i = 0; i < highScores->Length; ++i)
			{
				StageRecord record = highScores[i];
				const bool hasRecord = record.stage > 0;
				ListViewItem^ row = gcnew ListViewItem((i + 1).ToString());
				row->ToolTipText = hasRecord ? record.name : String::Empty;
				row->SubItems->Add(hasRecord ? record.name : L"-");
				row->SubItems->Add(hasRecord ? record.stage.ToString() : L"-");
				highScoreView->Items->Add(row);
			}

			highScoreView->EndUpdate();
		}


		int weaponTier;  // 0：單發槍，1：霰彈槍 I，2：霰彈槍 II

		String^ PrimaryWeaponName()
		{
			if (weaponTier == 0)
				return L"Single Shot";
			if (weaponTier == 1)
				return L"Shotgun I";

			return L"Shotgun II";
		}

		void SetMovementKey(KeyEventArgs^ e, bool isDown)
		{
			if (!gameStarted)
				return;
			switch (e->KeyCode)
			{
			case Keys::W: wHeld = isDown; break;
			case Keys::A: aHeld = isDown; break;
			case Keys::S: sHeld = isDown; break;
			case Keys::D: dHeld = isDown; break;
			default: return;
			}

			e->Handled = true;
		}

		void Form1_KeyDown(Object^ sender, KeyEventArgs^ e)
		{
			switch (e->KeyCode)
			{
			case Keys::N:
				if (!nHeld)
				{
					nHeld = true;
					UseNuke_Click(sender, e);
				}
				e->Handled = true;
				return;
			case Keys::C:
				if (!cHeld)
				{
					cHeld = true;
					UseCloak();
				}
				e->Handled = true;
				return;
			case Keys::T:
				if (!tHeld)
				{
					tHeld = true;
					UseThermal();
				}
				e->Handled = true;
				return;
			}
			SetMovementKey(e, true);
		}

		void Form1_KeyUp(Object^ sender, KeyEventArgs^ e)
		{
			switch (e->KeyCode)
			{
			case Keys::N:
				nHeld = false;
				e->Handled = true;
				return;
			case Keys::C:
				cHeld = false;
				e->Handled = true;
				return;
			case Keys::T:
				tHeld = false;
				e->Handled = true;
				return;
			}
			SetMovementKey(e, false);
		}

		void Form1_Deactivate(Object^ sender, EventArgs^ e)
		{
			// 切到其他視窗時清掉按鍵狀態，避免切回來後坦克還在動。
			wHeld = aHeld = sHeld = dHeld = false;
			nHeld = cHeld = tHeld = false;
		}

		bool showGameFrame;
		void Form1_Paint(Object^ sender, PaintEventArgs^ e)
		{
			if (showGameFrame)
				plot_HMI(e->Graphics);
		}

		bool HitsObstacle(int index, float x, float y, float radius)
		{
			if (obs[index].enable == 0)
				return false;

			// 遊戲座標的Y向上，畫面用減的。
			const float left = obs[index].pos.X + EnemySpriteSize * 0.22f;
			const float right = obs[index].pos.X + EnemySpriteSize * 0.92f;
			const float top = obs[index].pos.Y - EnemySpriteSize * 0.08f;
			const float bottom = obs[index].pos.Y - EnemySpriteSize * 0.98f;

			// 找出碰撞箱上離圓心最近的點。
			const float nearestX = Math::Max(left, Math::Min(x, right));
			const float nearestY = Math::Max(bottom, Math::Min(y, top));

			const float dx = x - nearestX;
			const float dy = y - nearestY;
			return dx * dx + dy * dy <= radius * radius;
		}

		// 這個函式會在遊戲開始前被呼叫一次，載入敵人圖檔。
		Image^ enemySprite;
		literal int EnemySpriteSize = 40;

		//載入補給品圖檔
		Image^ ammoImage;
		Image^ wrenchImage;
		literal int NightVisionRadius = 105;
		System::Diagnostics::Stopwatch^ survivalClock;
		StageController* stages;
		SupplySpawner* supplies;
		int bossMinionCount;

		int ActiveObstacleCount()
		{
			return stages->IsBossPhase() ? bossMinionCount : stages->ObstacleCount();
		}

		array<System::Drawing::PointF>^ explosionCenters;
		array<System::Int64>^ explosionEnds;

		void DestroyObstacle(int index)
		{
			if (obs[index].enable == 0)
				return;

			// obs 的位置是圖片左上角，換算成圖片中心。
			const float halfSize = EnemySpriteSize * 0.5f;
			explosionCenters[index] = System::Drawing::PointF(
				obs[index].pos.X + halfSize,
				obs[index].pos.Y - halfSize);

			explosionEnds[index] = survivalClock->ElapsedMilliseconds + 450;
			obs[index].enable = 0;
		}

		void BeginSurvival()
		{
			explosionCenters = gcnew array<System::Drawing::PointF>(StageController::ObstacleCapacity);
			explosionEnds = gcnew array<System::Int64>(StageController::ObstacleCapacity);
			survivalClock = System::Diagnostics::Stopwatch::StartNew();
			supplies->Reset();
			stages->StartRun(0, obs);
			ResetBossForBlock();
		}

		void ResetBossForBlock()
		{
			bossMinionCount = 0;
			boss->Reset(stages->IsBlackBossBlock());
			Array::Clear(explosionEnds, 0, explosionEnds->Length);
		}

		Boss* boss;
		Action<int>^ destroyBossMinion;

		void CompleteBossBattle()
		{
			boss->BeginDefeat(survivalClock->ElapsedMilliseconds, obs,
				bossMinionCount, explosionCenters, explosionEnds);
			bossMinionCount = 0;
			money += stages->IsBlackBossBlock() ? 75 : 50;
			gameStarted = false;
			wHeld = aHeld = sHeld = dHeld = false;
			this->Invalidate();
		}

		Panel^ mainMenuPanel;
		bool gameStarted;
		void CreateMainMenu()
		{
			mainMenuPanel = gcnew Panel();
			mainMenuPanel->Dock = DockStyle::Fill;
			mainMenuPanel->BackColor = Color::FromArgb(255, 255, 255);

			// 用版面配置把標題和按鈕放在視窗中央。
			TableLayoutPanel^ layout = gcnew TableLayoutPanel();
			layout->Dock = DockStyle::Fill;
			layout->ColumnCount = 1;
			layout->RowCount = 9;
			layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 50.0f));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::AutoSize));
			layout->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 50.0f));

			Label^ title = gcnew Label();
			title->Text = L"CppTank";
			title->Font = gcnew System::Drawing::Font(L"Segoe UI", 36.0f, FontStyle::Bold);
			title->ForeColor = Color::Black;
			title->AutoSize = true;
			title->Anchor = AnchorStyles::None;

			Button^ startButton = gcnew Button();
			startButton->Text = L"Start Game";
			startButton->Font = gcnew System::Drawing::Font(L"Segoe UI", 16.0f, FontStyle::Bold);
			startButton->Size = System::Drawing::Size(180, 48);
			startButton->Anchor = AnchorStyles::None;
			startButton->Margin = System::Windows::Forms::Padding(0, 20, 0, 0);
			startButton->Click += gcnew EventHandler(this, &Form1::StartGame_Click);

			Button^ shopButton = gcnew Button();
			shopButton->Text = L"Shop";
			shopButton->Font = gcnew System::Drawing::Font(L"Segoe UI", 16.0f, FontStyle::Bold);
			shopButton->Size = System::Drawing::Size(180, 48);
			shopButton->Anchor = AnchorStyles::None;
			shopButton->Click += gcnew EventHandler(this, &Form1::OpenShop_Click);

			Label^ balanceLabel = gcnew Label();
			balanceLabel->Text = String::Format(L"Money: ${0}", money);
			balanceLabel->Font = gcnew System::Drawing::Font(L"Segoe UI", 16.0f, FontStyle::Bold);
			balanceLabel->ForeColor = Color::Black;
			balanceLabel->AutoSize = true;
			balanceLabel->Anchor = AnchorStyles::None;
			menuBalanceLabel = balanceLabel;

			FlowLayoutPanel^ nameRow = gcnew FlowLayoutPanel();
			nameRow->AutoSize = true;
			nameRow->WrapContents = false;
			nameRow->Anchor = AnchorStyles::None;

			Label^ nameLabel = gcnew Label();
			nameLabel->Text = L"Tank Name";
			nameLabel->AutoSize = true;
			nameLabel->Anchor = AnchorStyles::Left;

			tankNameInput = gcnew TextBox();
			tankNameInput->Width = 220;
			tankNameInput->MaxLength = TankNameMaxLength;
			tankNameInput->Text = lastTankName;
			nameRow->Controls->Add(nameLabel);
			nameRow->Controls->Add(tankNameInput);

			layout->Controls->Add(title, 0, 1);
			layout->Controls->Add(nameRow, 0, 2);
			layout->Controls->Add(startButton, 0, 3);
			layout->Controls->Add(shopButton, 0, 4);
			layout->Controls->Add(balanceLabel, 0, 5);

			FlowLayoutPanel^ saveLoadRow = gcnew FlowLayoutPanel();
			saveLoadRow->AutoSize = true;
			saveLoadRow->WrapContents = false;
			saveLoadRow->Anchor = AnchorStyles::None;

			Button^ saveButton = gcnew Button();
			saveButton->Text = L"Save";
			saveButton->Size = System::Drawing::Size(86, 36);
			saveButton->Click += gcnew EventHandler(this, &Form1::button8_Click);

			Button^ loadButton = gcnew Button();
			loadButton->Text = L"Load";
			loadButton->Size = System::Drawing::Size(86, 36);
			loadButton->Click += gcnew EventHandler(this, &Form1::button9_Click);

			saveLoadRow->Controls->Add(saveButton);
			saveLoadRow->Controls->Add(loadButton);
			layout->Controls->Add(saveLoadRow, 0, 6);

			FlowLayoutPanel^ highScoresPanel = gcnew FlowLayoutPanel();
			highScoresPanel->AutoSize = true;
			highScoresPanel->FlowDirection = FlowDirection::TopDown;
			highScoresPanel->WrapContents = false;
			highScoresPanel->Anchor = AnchorStyles::None;
			highScoresPanel->Margin = System::Windows::Forms::Padding(3, 16, 3, 3);

			Label^ highScoresTitle = gcnew Label();
			highScoresTitle->Text = L"TOP 3 RUNS";
			highScoresTitle->AutoSize = true;
			highScoresTitle->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			highScoresTitle->Anchor = AnchorStyles::None;

			highScoreView = gcnew ListView();
			highScoreView->Size = System::Drawing::Size(424, 102);
			highScoreView->ShowItemToolTips = true;
			highScoreView->View = View::Details;
			highScoreView->HeaderStyle = ColumnHeaderStyle::Nonclickable;
			highScoreView->TabStop = false;
			highScoreView->Columns->Add(L"Rank", 50);
			highScoreView->Columns->Add(L"Tank Name", 300);
			highScoreView->Columns->Add(L"Stage", 68, HorizontalAlignment::Right);
			RefreshHighScoreView();
			highScoresPanel->Controls->Add(highScoresTitle);
			highScoresPanel->Controls->Add(highScoreView);
			layout->Controls->Add(highScoresPanel, 0, 7);


			mainMenuPanel->Controls->Add(layout);

			// 主選單顯示時，底下的遊戲按鈕也不能用 Tab 選到。
			for each (Control ^ control in this->Controls)
			{
				control->Enabled = false;
			}

			this->Controls->Add(mainMenuPanel);
			mainMenuPanel->BringToFront();
		}

		String^ ShopSummary();
		void OpenShop_Click(Object^ sender, EventArgs^ e);
		void BuyItem_Click(Object^ sender, EventArgs^ e);
		void UpgradeWeapon_Click(Object^ sender, EventArgs^ e);
		void RefreshWeaponUpgradeButton(Button^ upgrade);

		void StartGame_Click(Object^ sender, EventArgs^ e)
		{
			lastTankName = NormalizeTankName(tankNameInput->Text);
			this->Controls->Remove(mainMenuPanel);
			delete mainMenuPanel;
			mainMenuPanel = nullptr;
			tankNameInput = nullptr;
			highScoreView = nullptr;

			for each (Control ^ control in this->Controls)
			{
				control->Enabled = true;
			}

			wHeld = aHeld = sHeld = dHeld = false;
			nHeld = cHeld = tHeld = false;
			system_counter = 0;

			tank_profile = {};
			mag = {};

			for (int i = 0; i < 5; ++i)
				wea[i] = {};

			gameStarted = true;
			RefreshInventoryButtons();
			timer1->Start();
		}

		void EndGame()
		{
			timer1->Stop();
			gameStarted = false;
			wHeld = aHeld = sHeld = dHeld = false;
			survivalClock->Stop();
			RecordStageReached();

			Form^ resultDialog = gcnew Form();
			resultDialog->Text = L"Game Result";
			resultDialog->ClientSize = System::Drawing::Size(340, 155);
			resultDialog->StartPosition = FormStartPosition::CenterParent;
			resultDialog->FormBorderStyle =
				System::Windows::Forms::FormBorderStyle::FixedDialog;
			resultDialog->ControlBox = false;
			resultDialog->ShowInTaskbar = false;

			Label^ resultLabel = gcnew Label();
			resultLabel->Text = String::Format(
				L"Your tank has been destroyed!\r\nStage reached: {0}", stages->CurrentStage());
			resultLabel->Bounds = System::Drawing::Rectangle(15, 25, 310, 35);
			resultLabel->TextAlign = ContentAlignment::MiddleCenter;

			Button^ menuButton = gcnew Button();
			menuButton->Text = L"Main Menu";
			menuButton->Bounds = System::Drawing::Rectangle(95, 85, 150, 36);
			menuButton->DialogResult = System::Windows::Forms::DialogResult::OK;

			resultDialog->Controls->Add(resultLabel);
			resultDialog->Controls->Add(menuButton);
			resultDialog->AcceptButton = menuButton;

			// 停在這裡，等玩家按下「返回主選單」。
			this->Update();
			resultDialog->ShowDialog(this);
			delete resultDialog;

			showGameFrame = false;
			CreateMainMenu();
			this->Invalidate();
		}

		void RefreshInventoryButtons()
		{
			nukeButton->Text =
				String::Format(L"Nuke x{0} [N]", inventory[NukeItem]);
			cloakCounterButton->Text =
				String::Format(L"Cloak x{0} [C]", inventory[CloakItem]);
			thermalCounterButton->Text =
				String::Format(L"Thermal\r\nx{0} [T]", inventory[ThermalItem]);

			nukeButton->Enabled = gameStarted && inventory[NukeItem] > 0;
			cloakCounterButton->Enabled = gameStarted && inventory[CloakItem] > 0;
			thermalCounterButton->Enabled = gameStarted && inventory[ThermalItem] > 0 &&
				stages->CanUseThermal();
		}

		void UseNuke_Click(Object^ sender, EventArgs^ e)
		{
			if (!gameStarted || system_counter == 0 || inventory[NukeItem] == 0)
				return;

			bool destroyedAny = false;

			for (int i = 0; i < ActiveObstacleCount(); ++i)
			{
				if (obs[i].enable == 0)
					continue;

				DestroyObstacle(i);
				destroyedAny = true;
			}

			if (destroyedAny)
			{
				--inventory[NukeItem];
				RefreshInventoryButtons();
				this->Invalidate();
			}
		}

		void UseCloak()
		{
			if (!gameStarted || system_counter == 0 ||
				inventory[CloakItem] == 0 || tank_profile.shield_counter > 0)
			{
				return;
			}

			--inventory[CloakItem];
			tank_profile.shield_counter = 50;
			RefreshInventoryButtons();
			this->Invalidate();
		}

		void UseThermal()
		{
			if (!gameStarted || system_counter == 0 || inventory[ThermalItem] == 0 ||
				!stages->ApplyThermal())
				return;

			--inventory[ThermalItem];
			RefreshInventoryButtons();
			this->Invalidate();
		}

	private: System::Void timer1_Tick(System::Object^ sender, System::EventArgs^ e) {
		if (boss->IsDefeating())
		{
			const System::Int64 now = survivalClock->ElapsedMilliseconds;
			if (boss->FinishDefeat(now))
			{
				stages->AdvanceAfterBoss(now, obs);
				ResetBossForBlock();
				gameStarted = true;
				RefreshInventoryButtons();
			}

			this->Invalidate();
			return;
		}

		if (system_counter == 0)
		{
			Load_profile();
			initialize();
			BeginSurvival();
			RefreshInventoryButtons();
			showGameFrame = true;
		}
		//WASD速度更新
		tank_profile.vel.V = 50.0f * (int(wHeld) - int(sHeld));
		tank_profile.vel.W = 1.74f * (int(aHeld) - int(dHeld));

		Motion_model();
		if (boss->IsActive())
			bossMinionCount = boss->UpdateCombat(survivalClock->ElapsedMilliseconds,
				tank_profile, obs, bossMinionCount, EnemySpriteSize, destroyBossMinion);
		collsion_detection();

		if (tank_profile.point.HP <= 0)
		{
			this->Invalidate();      // 先畫出這一幀，再凍結並顯示通知。
			EndGame();
			return;
		}

		// 碰撞處理後，才記錄這一輪被消滅的障礙物。
		const System::Int64 now = survivalClock->ElapsedMilliseconds;
		if (stages->Update(now, obs))
		{
			boss->BeginEntry(now);
			RefreshInventoryButtons();
		}

		supplies->Update(now, tank_profile.pos);
		boss->UpdateEntry(now, tank_profile);

		this->Invalidate();
		text_displayer();

		if (boss->IsDefeated())
		{
			CompleteBossBattle();
			return;
		}

		for (int i = 0; i < ActiveObstacleCount(); i++) {
			if (obs[i].hp_counter > 0)
			{
				obs[i].hp_counter--;
			}
		}


		system_counter++;
	}
		   void Motion_model(void)
		   {
			   // 依照目前朝向移動，再更新朝向。
			   tank_profile.pos.X +=
				   tank_profile.vel.V * cos(tank_profile.pos.Theta) * dt * tank_profile.level;
			   tank_profile.pos.Y +=
				   tank_profile.vel.V * sin(tank_profile.pos.Theta) * dt * tank_profile.level;
			   tank_profile.pos.Theta += tank_profile.vel.W * dt;

			   // 分別限制 X 和 Y，讓坦克圓形車身留在地圖內。
			   if (tank_profile.pos.X < -90.0f)
				   tank_profile.pos.X = -90.0f;
			   if (tank_profile.pos.X > 490.0f)
				   tank_profile.pos.X = 490.0f;

			   if (tank_profile.pos.Y < -290.0f)
				   tank_profile.pos.Y = -290.0f;
			   if (tank_profile.pos.Y > 290.0f)
				   tank_profile.pos.Y = 290.0f;

			   if (!stages->IsBossPhase()) {
				   for (int i = 0; i < ActiveObstacleCount(); ++i)
				   {
					   if (obs[i].enable == 0)
						   continue;

					   obs[i].pos.X += obs[i].V.Vx * dt;
					   obs[i].pos.Y += obs[i].V.Vy * dt;

					   if (obs[i].pos.X < -100.0f)
					   {
						   obs[i].pos.X = -100.0f;
						   obs[i].V.Vx = fabs(obs[i].V.Vx);
					   }
					   else if (obs[i].pos.X > 460.0f)
					   {
						   obs[i].pos.X = 460.0f;
						   obs[i].V.Vx = -fabs(obs[i].V.Vx);
					   }

					   if (obs[i].pos.Y < -260.0f)
					   {
						   obs[i].pos.Y = -260.0f;
						   obs[i].V.Vy = fabs(obs[i].V.Vy);
					   }
					   else if (obs[i].pos.Y > 300.0f)
					   {
						   obs[i].pos.Y = 300.0f;
						   obs[i].V.Vy = -fabs(obs[i].V.Vy);
					   }
				   }
			   }

			   //weapon motion
			   for (int i = 0; i < 5; ++i)
			   {
				   if (wea[i].enable == 0)
					   continue;

				   if (wea[i].counter > 0)
				   {
					   wea[i].pos.X += wea[i].V.Vx;
					   wea[i].pos.Y += wea[i].V.Vy;
					   --wea[i].counter;
				   }

				   if (wea[i].counter <= 0)
					   wea[i].enable = 0;
			   }

			   // magic motion
			   if (mag.enable == 1 && mag.counter > 0)
			   {
				   mag.counter--;
			   }
			   else
			   {
				   mag.enable = 0;
			   }

			   //shield motion
			   if (tank_profile.shield_counter > 0)
			   {
				   --tank_profile.shield_counter;
			   }


		   };
		   void plot_HMI(Graphics^ e1)
		   {
			   e1->Clear(Color::WhiteSmoke);
			   Pen^ pen_B = gcnew Pen(Color::Blue, 2);
			   Pen^ pen_R = gcnew Pen(Color::Red, 2);
			   Pen^ pen_k = gcnew Pen(Color::Black, 1);
			   Pen^ pen_Cloak = gcnew Pen(Color::FromArgb(200, 230, 255), 2);
			   int R_size = 20;
			   int grid_width = 400;
			   int grid_height = 400;
			   int grid_resolution = 1;
			   int shift_x = (grid_width / 2); //
			   int shift_y = (grid_height)+0;
			   int Y_shift = 0;
			   int x1;
			   int y1;

			   //draw background
			   e1->DrawRectangle(pen_k, 100, 100, 600, 600);
			   // plot tank position
			   if (tank_profile.shield_counter > 0) {
				   x1 = (tank_profile.pos.X) / grid_resolution;
				   y1 = (tank_profile.pos.Y + Y_shift) / grid_resolution;
				   e1->DrawEllipse(pen_Cloak, shift_x + x1 - R_size / 2, shift_y - y1 - R_size / 2, R_size, R_size);int dir_x = 15 * cos(tank_profile.pos.Theta);
				   int dir_y = 15 * sin(tank_profile.pos.Theta);
				   e1->DrawLine(pen_Cloak, shift_x + 0 + x1, shift_y - y1, shift_x + x1 + 0 + dir_x, shift_y - y1 - dir_y);
			   }
			   else {
				   x1 = (tank_profile.pos.X) / grid_resolution;
				   y1 = (tank_profile.pos.Y + Y_shift) / grid_resolution;
				   e1->DrawEllipse(pen_B, shift_x + x1 - R_size / 2, shift_y - y1 - R_size / 2, R_size, R_size);int dir_x = 15 * cos(tank_profile.pos.Theta);
				   int dir_y = 15 * sin(tank_profile.pos.Theta);
				   e1->DrawLine(pen_B, shift_x + 0 + x1, shift_y - y1, shift_x + x1 + 0 + dir_x, shift_y - y1 -
					   dir_y);
			   }

			   // plot obstacle position
			   for (int i = 0; i < ActiveObstacleCount(); i++)
			   {
				   if (obs[i].enable == 1)
				   {
					   x1 = (obs[i].pos.X) / grid_resolution;
					   y1 = (obs[i].pos.Y + Y_shift) / grid_resolution;
					   const int spriteLeft = shift_x + x1;
					   const int spriteTop = shift_y - y1;
					   const int spriteSize = EnemySpriteSize / grid_resolution;

					   e1->DrawImage(enemySprite, spriteLeft, spriteTop, spriteSize, spriteSize);

					   // obs HP bar
					   if (obs[i].hp_counter > 0)
					   {
						   int bar_width = 50;
						   int bar_height = 6;

						   // Enemy screen position
						   int bar_x = spriteLeft + (spriteSize - bar_width) / 2;
						   int bar_y = spriteTop - bar_height - 4;

						   // HP percentage
						   float hp_ratio = obs[i].point.HP / 50.0f;

						   if (hp_ratio < 0) hp_ratio = 0;
						   if (hp_ratio > 1) hp_ratio = 1;

						   // Background
						   e1->FillRectangle(
							   Brushes::Gray,
							   bar_x,
							   bar_y,
							   bar_width,
							   bar_height
						   );

						   // Current HP
						   e1->FillRectangle(
							   Brushes::LimeGreen,
							   bar_x,
							   bar_y,
							   (int)(bar_width * hp_ratio),
							   bar_height
						   );

						   // Border
						   e1->DrawRectangle(
							   Pens::Black,
							   bar_x,
							   bar_y,
							   bar_width,
							   bar_height
						   );
					   }
				   }
			   }

			   Pen^ pen_B5 = gcnew Pen(Color::Blue, 10);
			   // weapon
			   for (int i = 0; i < 5; i++)
			   {
				   if (wea[i].enable == 1 && wea[i].counter > 0)
				   {
					   R_size = wea[i].diameter;
					   x1 = (wea[i].pos.X) / grid_resolution;
					   y1 = (wea[i].pos.Y + Y_shift) / grid_resolution;
					   e1->FillEllipse(
						   Brushes::Blue,
						   shift_x + x1 - R_size / 2,
						   shift_y - y1 - R_size / 2,
						   R_size,
						   R_size
					   );
				   }
			   }

			   boss->Draw(e1, pen_R, shift_x, shift_y, grid_resolution, Y_shift);

			   // Draw supplies
			   for (int i = 0; i < SupplySpawner::SlotCount; ++i)
			   {
				   const item_profile& supply = supplies->Get(i);
				   if (!supply.enable)
					   continue;

				   Image^ sprite = SupplySpawner::IsAmmoSlot(i) ? ammoImage : wrenchImage;
				   const float size = supply.diameter / grid_resolution;
				   const float centerX = shift_x + supply.pos.X / grid_resolution;
				   const float centerY = shift_y - (supply.pos.Y + Y_shift) / grid_resolution;
				   const float scale = size / Math::Max(sprite->Width, sprite->Height);
				   const float width = sprite->Width * scale;
				   const float height = sprite->Height * scale;
				   e1->DrawImage(sprite, centerX - width / 2.0f,
					   centerY - height / 2.0f, width, height);
			   }
			   Pen^ pen_r = gcnew Pen(Color::Red, 3);
			   // magic
			   if (mag.enable == 1)
			   {
				   for (int i = 0; i < 5; i++)
				   {
					   for (int j = 0; j < 5; j++)
					   {
						   R_size = mag.diameter;
						   x1 = (mag.pos[i][j].X) / grid_resolution;
						   y1 = (mag.pos[i][j].Y + Y_shift) / grid_resolution;
						   e1->DrawEllipse(pen_r, shift_x + x1 - R_size / 2, shift_y - y1 -
							   R_size / 2, R_size, R_size);
					   }
				   }
			   }
			   const System::Int64 now = survivalClock->ElapsedMilliseconds;
			   SolidBrush^ explosionBrush = gcnew SolidBrush(Color::Orange);

			   const int explosionDurationMs = boss->IsDefeating() ? Boss::ExplosionDurationMs : 450;
			   // Draw explosions
			   for (int i = 0; i < explosionEnds->Length; ++i)
			   {
				   const System::Int64 remaining = explosionEnds[i] - now;

				   if (remaining <= 0 || remaining > explosionDurationMs)
					   continue;

				   const float progress = 1.0f -
					   static_cast<float>(remaining) / explosionDurationMs;

				   const float radius = 5.0f + 25.0f * progress;
				   const int alpha = static_cast<int>(255.0f * (1.0f - progress));
				   explosionBrush->Color = Color::FromArgb(alpha, Color::Orange);

				   System::Drawing::PointF center = explosionCenters[i];
				   const float screenX = shift_x + center.X / grid_resolution;
				   const float screenY = shift_y - (center.Y + Y_shift) / grid_resolution;

				   e1->FillEllipse(explosionBrush,
					   screenX - radius, screenY - radius,
					   radius * 2.0f, radius * 2.0f);
			   }

			   delete explosionBrush;

			   const bool dark = stages->IsDark();
			   if (dark)
			   {
				   const float centerX = shift_x + tank_profile.pos.X / grid_resolution;
				   const float centerY = shift_y - (tank_profile.pos.Y + Y_shift) / grid_resolution;
				   System::Drawing::Drawing2D::GraphicsPath^ light =
					   gcnew System::Drawing::Drawing2D::GraphicsPath();
				   light->AddEllipse(centerX - NightVisionRadius, centerY - NightVisionRadius,
					   2.0f * NightVisionRadius, 2.0f * NightVisionRadius);
				   System::Drawing::Region^ darkness = gcnew System::Drawing::Region(ClientRectangle);
				   darkness->Exclude(light);
				   e1->FillRegion(Brushes::Black, darkness);
				   delete darkness;
				   delete light;
			   }

			   String^ bossName = stages->IsBlackBossBlock() ? L"BLACK TANK BOSS" : L"RED TANK BOSS";
			   String^ phaseText;
			   if (boss->IsDefeating())
				   phaseText = bossName + L" DEFEATED";
			   else if (stages->IsBossPhase())
				   phaseText = boss->IsActive() ? bossName : bossName + L" INCOMING";
			   else
				   phaseText = String::Format(L"Stage {0}{1}", stages->CurrentStage(),
					   dark ? L" / NIGHT" : (stages->IsNightSuppressed() ? L" / THERMAL" : L""));

			   String^ statusText = String::Format(L"Time: {0} s     {1}     Money: ${2}",
				   survivalClock->ElapsedMilliseconds / 1000, phaseText, money);
			   System::Drawing::Font^ statusFont = gcnew System::Drawing::Font(
				   L"Segoe UI", 14.0f, System::Drawing::FontStyle::Bold);
			   System::Drawing::SizeF textSize = e1->MeasureString(statusText, statusFont);
			   e1->DrawString(statusText, statusFont, dark ? Brushes::White : Brushes::Black,
				   400.0f - textSize.Width / 2.0f, 58.0f);
			   if (stages->HasQueuedThermal())
				   e1->DrawString(L"THERMAL READY FOR NEXT NIGHT", this->Font,
					   Brushes::DarkGreen, 302.0f, 81.0f);
			   delete statusFont;

			   delete pen_B;
			   delete pen_R;
			   delete pen_k;
			   delete pen_Cloak;
			   delete pen_B5;
			   delete pen_r;
		   };
		   void Load_profile(void)
		   {
			   FILE* pFile;
			   pFile = fopen("profile.dat", "r");
			   fscanf(pFile, "%s", tank_profile.name);
			   fscanf(pFile, "%f", &tank_profile.pos.X);
			   fscanf(pFile, "%f", &tank_profile.pos.Y);
			   fscanf(pFile, "%f",
				   &tank_profile.pos.Theta);
			   fscanf(pFile, "%d", &tank_profile.t);
			   fscanf(pFile, "%f",
				   &tank_profile.point.HP);
			   fscanf(pFile, "%f",
				   &tank_profile.point.SP);
			   fscanf(pFile, "%f",
				   &tank_profile.point.MP);
			   fclose(pFile);
		   };

		   void text_displayer(void)
		   {
			   this->label1->Text = lastTankName;
			   this->progressBar1->Value = tank_profile.point.HP;
			   this->label2->Text = ("HP:" + Convert::ToString(tank_profile.point.HP) + "/100");
			   this->progressBar2->Value = tank_profile.point.SP;
			   this->label3->Text = ("SP:" + Convert::ToString(tank_profile.point.SP) + "/100");
		   };

		   void initialize(void)
		   {
			   srand((unsigned int)time(NULL));

			   //tank
			   tank_profile.pos.X = 200;
			   tank_profile.pos.Y = 0;
			   tank_profile.pos.Theta = 1.57;
			   tank_profile.weapon_type = 's';
			   tank_profile.exp = 0;
			   tank_profile.level = 1;

			   //weapon
			   for (int i = 0; i < 5; i++)
			   {
				   wea[i].pos.X = 0;
				   wea[i].pos.Y = 0;
				   wea[i].point.HP = 10;
				   wea[i].point.SP = 5;
				   wea[i].range = 100;
				   wea[i].Velocity = 50;
				   wea[i].enable = 0;
			   }

		   }
		   void collsion_detection(void)
		   {
			   // collsion between tank and obstacles
			   if (tank_profile.shield_counter > 0) {

			   }
			   else {
				   for (int i = 0; i < ActiveObstacleCount(); i++)
				   {
					   // 坦克撞到障礙物，坦克車身直徑是 20。
					   if (HitsObstacle(i, tank_profile.pos.X, tank_profile.pos.Y, 10.0f))
					   {
						   tank_profile.point.HP = tank_profile.point.HP - obs[i].point.HP;
						   DestroyObstacle(i);
						   tank_profile.exp += 10; // increase experience points
					   }
				   }
			   }

			   // collsion between weapon and obstacles
			   for (int i = 0; i < ActiveObstacleCount(); i++)
			   {
				   for (int j = 0; j < 5; j++)
				   {
					   // 普通子彈撞到障礙物。
					   if (wea[j].enable == 1 &&
						   HitsObstacle(i, wea[j].pos.X, wea[j].pos.Y, wea[j].diameter * 0.5f))
					   {
						   obs[i].point.HP = obs[i].point.HP - wea[j].point.HP;
						   wea[j].enable = 0; // weapon disappear
						   obs[i].hp_counter = 30;
						   if (obs[i].point.HP <= 0)
						   {
							   money += 1;
							   DestroyObstacle(i); // obstacle disappear
							   tank_profile.exp += 10; // increase experience points
						   }
					   }
				   }
			   }

			   for (int j = 0; j < 5; ++j)
			   {
				   if (boss->HitBy(wea[j]))
					   tank_profile.exp += 10;
			   }

			   supplies->Collect(tank_profile);

			   // collsion between magic and obstacles
			   if (mag.enable == 1)
			   {
				   for (int i = 0; i < 5; i++)
				   {
					   for (int j = 0; j < 5; j++)
					   {
						   for (int n = 0; n < ActiveObstacleCount(); n++)
						   {
							   // 魔法格撞到障礙物，以畫出來的圓形大小判定。
							   if (HitsObstacle(n, mag.pos[i][j].X, mag.pos[i][j].Y,
								   mag.diameter * 0.5f))
							   {
								   obs[n].point.HP = obs[n].point.HP - mag.point.HP;
								   if (obs[n].point.HP <= 0)
								   {
									   DestroyObstacle(n); // obstacle disapear
								   }
							   }
						   }
					   }
				   }
			   }
		   }

		   String^ ProgressPath()
		   {
			   String^ appData = Environment::GetFolderPath(
				   Environment::SpecialFolder::LocalApplicationData);

			   return System::IO::Path::Combine(appData, L"CppTank", L"Progress.dat");
		   }

		   void save_data()
		   {
			   String^ path = ProgressPath();
			   String^ tempPath = path + L".tmp";

			   try
			   {
				   System::IO::Directory::CreateDirectory(
					   System::IO::Path::GetDirectoryName(path));

				   const int inventoryStart = 5 + 2 * HighScoreCount;
				   array<String^>^ lines = gcnew array<String^>(inventoryStart + inventory->Length);
				   lines[0] = L"CppTankProgressV3";
				   lines[1] = money.ToString();
				   lines[2] = weaponTier.ToString();
				   lines[3] = stages->HasQueuedThermal() ? L"1" : L"0";
				   lines[4] = lastTankName;

				   for (int i = 0; i < highScores->Length; ++i)
				   {
					   StageRecord record = highScores[i];
					   lines[5 + 2 * i] = record.stage.ToString();
					   lines[6 + 2 * i] = record.name == nullptr ? String::Empty : record.name;
				   }

				   for (int i = 0; i < inventory->Length; ++i)
					   lines[inventoryStart + i] = inventory[i].ToString();

				   System::IO::File::WriteAllLines(tempPath, lines);

				   if (System::IO::File::Exists(path))
					   System::IO::File::Replace(tempPath, path, nullptr);
				   else
					   System::IO::File::Move(tempPath, path);

				   MessageBox::Show(this, L"Progress saved.", L"CppTank");
			   }
			   catch (System::Exception^ ex)
			   {
				   MessageBox::Show(this, L"Save failed.\r\n" + ex->Message, L"CppTank");
			   }
		   }

		   void load_data()
		   {
			   try
			   {
				   String^ path = ProgressPath();

				   if (!System::IO::File::Exists(path))
				   {
					   MessageBox::Show(this, L"No saved progress yet.", L"CppTank");
					   return;
				   }

				   array<String^>^ lines = System::IO::File::ReadAllLines(path);
				   System::Int64 savedMoney = 0;
				   int savedWeaponTier = 0;
				   const bool isV3 = lines->Length > 0 && lines[0] == L"CppTankProgressV3";
				   const bool hasThermalFlag = isV3 || (lines->Length > 0 && lines[0] == L"CppTankProgressV2");
				   const int inventoryStart = isV3 ? 5 + 2 * HighScoreCount : (hasThermalFlag ? 4 : 3);

				   if (lines->Length < inventoryStart ||
					   lines->Length > inventoryStart + inventory->Length ||
					   (!hasThermalFlag && lines[0] != L"CppTankProgressV1") ||
					   (hasThermalFlag && lines[3] != L"0" && lines[3] != L"1") ||
					   !System::Int64::TryParse(lines[1], savedMoney) ||
					   savedMoney < 0 ||
					   !Int32::TryParse(lines[2], savedWeaponTier) ||
					   savedWeaponTier < 0 || savedWeaponTier > 2)
				   {
					   MessageBox::Show(this, L"Invalid progress file.", L"CppTank");
					   return;
				   }

				   // 等整份檔案都通過檢查，再更新目前的遊戲進度。
				   array<int>^ savedInventory = gcnew array<int>(inventory->Length);

				   for (int i = 0; i < lines->Length - inventoryStart; ++i)
				   {
					   int quantity = 0;

					   if (!Int32::TryParse(lines[inventoryStart + i], quantity) || quantity < 0)
					   {
						   MessageBox::Show(this, L"Invalid inventory in save file.", L"CppTank");
						   return;
					   }

					   savedInventory[i] = quantity;
				   }

				   array<StageRecord>^ savedHighScores = gcnew array<StageRecord>(HighScoreCount);
				   String^ savedTankName = L"Unknown Tank";
				   if (isV3)
				   {
					   savedTankName = NormalizeTankName(lines[4]);
					   if (savedTankName->Length > TankNameMaxLength)
					   {
						   MessageBox::Show(this, L"Invalid tank name in save file.", L"CppTank");
						   return;
					   }

					   for (int i = 0; i < savedHighScores->Length; ++i)
					   {
						   StageRecord record;
						   record.name = lines[6 + 2 * i];
						   if (!System::Int64::TryParse(lines[5 + 2 * i], record.stage) ||
							   record.stage < 0 ||
							   (i > 0 && record.stage > savedHighScores[i - 1].stage) ||
							   record.name->Length > TankNameMaxLength ||
							   (record.stage > 0 && String::IsNullOrWhiteSpace(record.name)))
						   {
							   MessageBox::Show(this, L"Invalid high score in save file.", L"CppTank");
							   return;
						   }
						   savedHighScores[i] = record;
					   }
				   }

				   money = savedMoney;
				   weaponTier = savedWeaponTier;
				   inventory = savedInventory;
				   stages->RestoreThermalQueue(hasThermalFlag && lines[3] == L"1");
				   lastTankName = savedTankName;
				   highScores = savedHighScores;
				   if (tankNameInput != nullptr)
					   tankNameInput->Text = lastTankName;
				   if (highScoreView != nullptr)
					   RefreshHighScoreView();

				   if (menuBalanceLabel != nullptr)
					   menuBalanceLabel->Text = String::Format(L"Money: ${0}", money);

				   MessageBox::Show(this, L"Progress loaded.", L"CppTank");
			   }
			   catch (System::Exception^ ex)
			   {
				   MessageBox::Show(this, L"Load failed.\r\n" + ex->Message, L"CppTank");
			   }
		   }

	private: void FireWeapon()
	{
		if (!gameStarted || system_counter == 0)
			return;

		// 上一輪還有任何一顆子彈在場上，就不能開火。
		for (int i = 0; i < 5; ++i)
		{
			if (wea[i].enable == 1 && wea[i].counter > 0)
				return;
		}

		const float cost = wea[2].point.SP;
		if (tank_profile.point.SP < cost)
			return;

		const int bulletCount = 1 + 2 * weaponTier;
		const float angleSpacing = 0.15f;

		tank_profile.point.SP -= cost;

		for (int i = 0; i < bulletCount; ++i)
		{
			const float offset = (i - (bulletCount - 1) / 2.0f) * angleSpacing;
			const float angle = tank_profile.pos.Theta + offset;

			wea[i].pos.X = tank_profile.pos.X;
			wea[i].pos.Y = tank_profile.pos.Y;
			wea[i].V.Vx = wea[i].Velocity * cos(angle) * dt;
			wea[i].V.Vy = wea[i].Velocity * sin(angle) * dt;
			wea[i].counter = static_cast<int>(
				wea[i].range / (wea[i].Velocity * dt));
			wea[i].enable = 1;
		}
	}
	private: void Form1_MouseDown(Object^ sender, MouseEventArgs^ e)
	{
		if (!gameStarted)
			return;
		if (e->Button == System::Windows::Forms::MouseButtons::Left)
		{
			FireWeapon();
		}
	}
	private: System::Void Form1_Load(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void button7_Click(System::Object^ sender, System::EventArgs^ e)
	{
		if (!gameStarted || system_counter == 0)
			return;

		tank_profile.point.HP = 0.0f;
		text_displayer();
		this->Invalidate();
		EndGame();
	}
	private: System::Void button8_Click(System::Object^ sender, System::EventArgs^ e) {
		save_data();
	}
	private: System::Void button9_Click(System::Object^ sender, System::EventArgs^ e) {
		load_data();
	}

	};
}
#include "shop.h"