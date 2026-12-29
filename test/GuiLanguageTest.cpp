#include <gtest/gtest.h>

#include "GuiHelper.hpp"
#include "GuiLanguage.hpp"

class GuiLanguageTest : public testing::Test
{
   protected:
	void SetUp() override
	{
		ImGui::CreateContext();
		auto& io = ImGui::GetIO();
		io.IniFilename = nullptr;
		io.DisplaySize = ImVec2(1200, 800);
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		ASSERT_TRUE(io.Fonts->Build());
	}

	void TearDown() override
	{
		GuiLanguage::chinese = true;
		ImGui::DestroyContext();
	}
};

TEST_F(GuiLanguageTest, RetainsLegacyDockWhenSwitchingLanguages)
{
	constexpr auto ini = R"ini(
[Window][Var Viewer]
Pos=0,0
Size=420,800
Collapsed=0
DockId=0x00000001,0

[Window][###Var Viewer]
Pos=60,60
Size=100,100
Collapsed=0

[Window][Plots]
Pos=420,0
Size=780,800
Collapsed=0
DockId=0x00000002,0

[Docking][Data]
DockSpace ID=0x8B93E3BD Window=0xA787BDB4 Pos=0,0 Size=1200,800 Split=X
  DockNode ID=0x00000001 Parent=0x8B93E3BD SizeRef=420,800 Selected=0x155D1E03
  DockNode ID=0x00000002 Parent=0x8B93E3BD SizeRef=780,800 CentralNode=1
)ini";
	ImGui::LoadIniSettingsFromMemory(ini);
	GuiHelper::migrateWindowLayout();

	const auto* settings = ImGui::FindWindowSettings(ImHashStr("###Var Viewer"));
	ASSERT_NE(settings, nullptr);
	EXPECT_EQ(settings->DockId, 1u);
	const auto* dock = ImGui::DockBuilderGetNode(settings->DockId);
	ASSERT_NE(dock, nullptr);
	EXPECT_EQ(dock->SelectedTabId, ImHashStr("#TAB", 0, settings->ID));

	ImGuiWindow* viewer = nullptr;
	ASSERT_TRUE(GuiLanguage::chinese);
	for (bool useChinese : {true, false, true})
	{
		GuiLanguage::chinese = useChinese;
		ImGui::NewFrame();
		ImGui::DockSpaceOverViewport();
		const char* title = GuiLanguage::text("Var Viewer###Var Viewer", "变量查看器###Var Viewer");
		ImGui::Begin(title);
		auto* window = ImGui::GetCurrentWindow();
		EXPECT_EQ(window->DockId, 1u);
		if (!viewer)
			viewer = window;
		EXPECT_EQ(window, viewer);
		ImGui::End();
		ImGui::EndFrame();
	}
}

TEST_F(GuiLanguageTest, AlignsShortAndLongLabelsAtDifferentFontSizes)
{
	ImGui::NewFrame();
	ImGui::SetNextWindowSize(ImVec2(950, 600));
	ImGui::Begin("Settings");
	for (float scale : {1.0f, 1.6f, 2.0f})
	{
		ImGui::SetWindowFontScale(scale);
		GuiHelper::drawFieldLabel("ELF 文件更改时刷新变量：", 30);
		const float startX = ImGui::GetCursorScreenPos().x;
		EXPECT_GT(startX, ImGui::GetItemRectMax().x);
		ImGui::Dummy(ImVec2(10, 20));
		GuiHelper::drawFieldLabel("最大点数：", 30);
		EXPECT_FLOAT_EQ(ImGui::GetCursorScreenPos().x, startX);
		ImGui::Dummy(ImVec2(10, 20));
	}
	ImGui::End();
	ImGui::EndFrame();
}
