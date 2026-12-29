#include "GuiLanguage.hpp"
#include <future>
#include <string>
#include <unordered_map>
#include <utility>

#include "GdbParser.hpp"
#include "Gui.hpp"
#include "ImguiPlugins.hpp"
#include "Popup.hpp"
#include "VariableHandler.hpp"

class ImportVariablesWindow
{
   public:
	ImportVariablesWindow(GdbParser* parser, std::string* projectElfPath, std::string* projectConfigPath, VariableHandler* variableHandler) : parser(parser), projectElfPath(projectElfPath), projectConfigPath(projectConfigPath), variableHandler(variableHandler)
	{
	}

	void draw()
	{
		static std::unordered_map<std::string, uint32_t> selection;
		static std::future<bool> refreshThread{};
		static bool wasPreviouslyOpened = false;
		static bool shouldUpdateOnOpen = false;

		if (showImportVariablesWindow)
		{
			ImGui::OpenPopup(GuiLanguage::text("Import Variables###Import Variables", "导入变量###Import Variables"));

			if (!wasPreviouslyOpened)
			{
				selection.clear();
				shouldUpdateOnOpen = true;
			}
		}

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		ImGui::SetNextWindowSize(ImVec2(500 * GuiHelper::contentScale, 500 * GuiHelper::contentScale), ImGuiCond_Once);

		if (ImGui::BeginPopupModal(GuiLanguage::text("Import Variables###Import Variables", "导入变量###Import Variables"), &showImportVariablesWindow, 0))
		{
			char buttonText[30]{};

			if (refreshThread.valid() && refreshThread.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
				snprintf(buttonText, 30, GuiLanguage::text("Refresh %c", "刷新 %c"), "|/-\\"[(int)(ImGui::GetTime() / 0.05f) & 3]);
			else
			{
				if (refreshThread.valid() && !refreshThread.get())
					acqusitionErrorPopup.show(GuiLanguage::text("Error!", "错误！"), GuiLanguage::text("Update error. Please check the *.elf file path!", "更新失败，请检查 *.elf 文件路径！"), 2.0f);
				snprintf(buttonText, 30, GuiLanguage::text("Refresh", "刷新"));
			}

			if (ImGui::Button(buttonText, ImVec2(-1, 25 * GuiHelper::contentScale)) || shouldUpdateOnOpen)
			{
				refreshThread = std::async(std::launch::async, &GdbParser::parse, parser, GuiHelper::convertProjectPathToAbsolute(projectElfPath, projectConfigPath));
				shouldUpdateOnOpen = false;
			}

			static std::string search{};
			ImGui::Text(GuiLanguage::text("search ", "搜索 "));
			ImGui::SameLine();
			ImGui::InputText("##search", &search, 0, NULL, NULL);
			ImGui::SameLine();
			ImGui::HelpMarker(GuiLanguage::text("Import feature is still in Beta. If you're unable to find your variable on the list please open an issue on GitHub (remember to attach your *.elf file).", "导入功能仍处于测试阶段。若列表中找不到变量，请在 GitHub 上提交问题并附上 *.elf 文件。"));

			drawImportVariablesTable(parser->getParsedData(), selection, search);

			std::string importBtnName{GuiLanguage::text("Import (", "导入 (")};
			importBtnName += std::to_string(selection.size()) + std::string(")");

			if (ImGui::Button(importBtnName.c_str(), ImVec2(-1, 25 * GuiHelper::contentScale)))
			{
				std::vector<std::string> namesAlreadyImported;
				for (auto& [newName, newAddress] : selection)
				{
					if (!variableHandler->contains(newName))
					{
						variableHandler->addNewVariable(newName);
						variableHandler->getVariable(newName)->setAddress(newAddress);
					}
					else
						namesAlreadyImported.push_back(newName);
				}

				if (namesAlreadyImported.size() > 0)
				{
					std::string message = GuiLanguage::text("The following variables were already imported: \n", "以下变量已导入：\n");

					for (auto& name : namesAlreadyImported)
					{
						message += "-" + name;
						if (name != namesAlreadyImported.back())
							message += ", ";
						message += "\n";
					}

					importWarningPopup.show(GuiLanguage::text("Warning!", "警告！"), message.c_str(), 2.0f);
				}
				shouldUpdate = true;
			}

			if (ImGui::Button(GuiLanguage::text("Done", "完成"), ImVec2(-1, 25 * GuiHelper::contentScale)))
			{
				showImportVariablesWindow = false;
				ImGui::CloseCurrentPopup();
			}

			acqusitionErrorPopup.handle();
			importWarningPopup.handle();

			ImGui::EndPopup();
		}

		wasPreviouslyOpened = showImportVariablesWindow;
	}

	void setShowImportVariablesWindow(bool show)
	{
		showImportVariablesWindow = show;
	}

	bool shouldPerformVariableUpdate()
	{
		bool temp = shouldUpdate;
		shouldUpdate = false;
		return temp;
	}

   private:
	void drawImportVariablesTable(const std::map<std::string, GdbParser::VariableData>& importedVars, std::unordered_map<std::string, uint32_t>& selection, const std::string& substring)
	{
		static ImGuiTableFlags flags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV | ImGuiTableFlags_Resizable;

		if (ImGui::BeginTable("table_scrolly", 2, flags, ImVec2(0.0f, 350 * GuiHelper::contentScale)))
		{
			ImGui::TableSetupScrollFreeze(0, 1);
			ImGui::TableSetupColumn(GuiLanguage::text("Name", "名称"), 0);
			ImGui::TableSetupColumn(GuiLanguage::text("Address", "地址"), 0);
			ImGui::TableHeadersRow();

			for (auto& [name, varData] : importedVars)
			{
				if (toLower(name).find(toLower(substring)) == std::string::npos)
					continue;

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);

				const bool item_is_selected = selection.contains(name);

				ImGuiSelectableFlags selectable_flags = ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowItemOverlap;
				if (ImGui::Selectable(name.c_str(), item_is_selected, selectable_flags, ImVec2(0, 12 * GuiHelper::contentScale)))
				{
					if (ImGui::GetIO().KeyCtrl)
					{
						if (item_is_selected)
							selection.erase(name);
						else
							selection[name] = varData.address;
					}
					else
					{
						selection.clear();
						selection[name] = varData.address;
					}
				}
				ImGui::TableSetColumnIndex(1);
				ImGui::Text("%s", ("0x" + std::string(GuiHelper::intToHexString(varData.address))).c_str());
			}

			ImGui::EndTable();
		}
	}

   private:
	GdbParser* parser;
	std::string* projectElfPath;
	std::string* projectConfigPath;

	VariableHandler* variableHandler;

	Popup acqusitionErrorPopup;
	Popup importWarningPopup;

	bool showImportVariablesWindow = false;
	bool shouldUpdate = false;
};