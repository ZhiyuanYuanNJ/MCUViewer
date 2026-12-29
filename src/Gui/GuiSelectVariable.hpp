#include "GuiLanguage.hpp"
#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>

#include "../commons.hpp"
#include "GuiHelper.hpp"
#include "ImguiPlugins.hpp"
#include "Variable.hpp"
#include "VariableHandler.hpp"

class SelectVariableWindow
{
   public:
	SelectVariableWindow(VariableHandler* variableHandler, std::set<std::string>* selection, int id)
		: variableHandler(variableHandler), selection(selection), id(id)
	{
		popupName = std::string(GuiLanguage::text("Select Variables###Select Variables", "选择变量###Select Variables")) + std::to_string(id);	// Unique name
	}

	void draw()
	{
		popupName = std::string(GuiLanguage::text("Select Variables###Select Variables", "选择变量###Select Variables")) + std::to_string(id);
		if (show)
			ImGui::OpenPopup(popupName.c_str());

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		ImGui::SetNextWindowSize(ImVec2(500 * GuiHelper::contentScale, -1), ImGuiCond_Once);

		if (ImGui::BeginPopupModal(popupName.c_str(), &show, 0))
		{
			const char* searchLabel = GuiLanguage::text("search ", "搜索 ");
			ImGui::Dummy(ImVec2(-1, 5));
			static std::string search{};
			ImGui::Text("%s", searchLabel);
			ImGui::SameLine();

			static bool focusSet = false;
			if (!focusSet)
			{
				ImGui::SetKeyboardFocusHere();
				focusSet = true;
			}

			ImGui::SetNextItemWidth(-1);
			ImGui::InputText("##search", &search, 0, NULL, NULL);
			ImGui::Dummy(ImVec2(-1, 5));

			drawTable(search);

			std::string importBtnName{GuiLanguage::text("Select (", "选择 (")};
			importBtnName += std::to_string(selection->size()) + std::string(")");

			if (ImGui::Button(GuiLanguage::text("Done", "完成"), ImVec2(-1, 25 * GuiHelper::contentScale)))
			{
				show = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}

	void setShowState(bool state)
	{
		show = state;
	}

   private:
	void drawTable(const std::string& substring)
	{
		static ImGuiTableFlags flags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV | ImGuiTableFlags_Resizable;

		if (ImGui::BeginTable("table_scrolly", 2, flags, ImVec2(0.0f, 400 * GuiHelper::contentScale)))
		{
			ImGui::TableSetupScrollFreeze(0, 1);
			ImGui::TableSetupColumn(GuiLanguage::text("Name", "名称"), ImGuiTableColumnFlags_None);
			ImGui::TableSetupColumn(GuiLanguage::text("Address", "地址"), ImGuiTableColumnFlags_None);
			ImGui::TableHeadersRow();

			for (std::shared_ptr<Variable> var : *variableHandler)
			{
				std::string name = var->getName();
				if (toLower(name).find(toLower(substring)) == std::string::npos)
					continue;

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);

				const bool item_is_selected = selection->contains(name);

				ImGuiSelectableFlags selectable_flags = ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowItemOverlap | ImGuiSelectableFlags_AllowDoubleClick;
				if (ImGui::Selectable(name.c_str(), item_is_selected, selectable_flags, ImVec2(0, 12 * GuiHelper::contentScale)))
				{
					if (ImGui::GetIO().KeyCtrl)
					{
						if (item_is_selected)
							selection->erase(name);
						else
							selection->insert(name);
					}
					else
					{
						selection->clear();
						selection->insert(name);
					}

					if (ImGui::IsMouseDoubleClicked(0))
					{
						selection->clear();
						selection->insert(name);
						show = false;
						ImGui::CloseCurrentPopup();
					}
				}
				ImGui::TableSetColumnIndex(1);
				ImGui::Text("%s", ("0x" + std::string(GuiHelper::intToHexString(var->getAddress()))).c_str());
			}

			ImGui::EndTable();
		}
	}

   private:
	VariableHandler* variableHandler;
	std::set<std::string>* selection;
	std::string popupName;
	bool show = false;
	int id;
};