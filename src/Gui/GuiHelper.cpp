#include "GuiHelper.hpp"

#include <algorithm>
#include <filesystem>

#include "GuiLanguage.hpp"

void GuiHelper::migrateWindowLayout()
{
	// Older English builds saved these windows without the language-independent ### IDs.
	for (const char* name : {"Var Viewer", "Plots", "Trace Viewer", "Trace Plots", "Statistics"})
	{
		const ImGuiID oldId = ImHashStr(name);
		auto* previous = ImGui::FindWindowSettings(oldId);
		if (!previous)
			continue;

		const std::string stableName = std::string("###") + name;
		const ImGuiID stableId = ImHashStr(stableName.c_str());
		auto* settings = ImGui::FindWindowSettings(stableId);
		const ImGuiWindowSettings saved = *previous;
		previous->DockId = 0;
		if (settings && (settings->DockId || !saved.DockId))
			continue;

		if (!settings)
			settings = ImGui::CreateNewWindowSettings(stableName.c_str());
		*settings = saved;
		settings->ID = stableId;

		if (auto* node = ImGui::DockBuilderGetNode(saved.DockId); node && node->SelectedTabId == ImHashStr("#TAB", 0, oldId))
			node->SelectedTabId = ImHashStr("#TAB", 0, stableId);
	}
}

std::string GuiHelper::intToHexString(uint32_t var)
{
	std::stringstream ss;
	ss << std::hex << var;
	return ss.str();
}

void GuiHelper::drawCenteredText(std::string&& text)
{
	ImGui::SetCursorPosX((ImGui::GetWindowSize().x - ImGui::CalcTextSize(text.c_str()).x) * 0.5f);
	ImGui::Text("%s", text.c_str());
}

void GuiHelper::drawFieldLabel(const char* text, float columnWidth)
{
	const auto* font = ImGui::GetFont();
	const float characterWidth = font->GetCharAdvance('M') * ImGui::GetFontSize() / font->FontSize;
	const float targetWidth = characterWidth * columnWidth;
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(text);
	ImGui::SameLine(0.0f, ImGui::GetStyle().ItemSpacing.x + std::max(0.0f, targetWidth - ImGui::GetItemRectSize().x));
}

uint32_t GuiHelper::hexStringToDecimal(const std::string& hexStr)
{
	std::string cleanHexStr = hexStr;

	if (hexStr.size() >= 2 && (hexStr[0] == '0' && (hexStr[1] == 'x' || hexStr[1] == 'X')))
		cleanHexStr = hexStr.substr(2);

	uint32_t decimalValue;
	std::stringstream ss;
	ss << std::hex << cleanHexStr;
	ss >> decimalValue;

	return decimalValue;
}

std::string GuiHelper::convertProjectPathToAbsolute(const std::string* relativePath, std::string* projectConfigPath)
{
	if (relativePath->empty())
		return "";

	try
	{
		// Convert relative path to absolute path based on project file location
		std::filesystem::path absPath = std::filesystem::absolute(std::filesystem::path(*projectConfigPath).parent_path() / (*relativePath));
		return absPath.string();
	}
	catch (std::filesystem::filesystem_error& e)
	{
		// logger->error("Failed to convert path to absolute: {}", e.what()); // TODO
		return "";
	}
}

std::optional<std::string> GuiHelper::showDeletePopup(const char* text, const std::string& name)
{
	ImGui::PushID(name.c_str());
	if (ImGui::BeginPopupContextItem(text))
	{
		if (ImGui::Button(text))
		{
			ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
			ImGui::PopID();
			return name;
		}
		ImGui::EndPopup();
	}
	ImGui::PopID();
	return std::nullopt;
}

void GuiHelper::showQuestionBox(const char* id, const char* question, std::function<void()> onYes, std::function<void()> onNo, std::function<void()> onCancel)
{
	float buttonWidth = 120.0f * GuiHelper::contentScale;
	ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	if (ImGui::BeginPopupModal(id, NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::Text("%s", question);
		ImGui::Separator();
		if (ImGui::Button(GuiLanguage::text("Yes", "是"), ImVec2(buttonWidth, 0)))
		{
			onYes();
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button(GuiLanguage::text("No", "否"), ImVec2(buttonWidth, 0)))
		{
			onNo();
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button(GuiLanguage::text("Cancel", "取消"), ImVec2(buttonWidth, 0)))
		{
			onCancel();
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
}
