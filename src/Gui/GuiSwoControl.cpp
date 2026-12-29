#include "GuiLanguage.hpp"
#include "Gui.hpp"
#include "GuiStatisticsWindow.hpp"

void Gui::drawSettingsSwo()
{
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Settings", "设置"));
	ImGui::Separator();

	auto settings = traceDataHandler->getSettings();
	auto state = traceDataHandler->getState();

	if (state == DataHandlerBase::State::RUN)
		ImGui::BeginDisabled();

	GuiHelper::drawFieldLabel(GuiLanguage::text("core frequency [kHz]", "核心频率 [kHz]"), 23);

	GuiHelper::drawInputText("##frequency", settings.coreFrequency, [&](std::string str)
							 { settings.coreFrequency = std::stoi(str); });

	GuiHelper::drawFieldLabel(GuiLanguage::text("trace prescaler", "跟踪预分频"), 23);
	GuiHelper::drawInputText("##prescaler", settings.tracePrescaler, [&](std::string str)
							 { settings.tracePrescaler = std::stoi(str); });

	const char* triggers[] = {"OFF", "CH0", "CH1", "CH2", "CH3", "CH4", "CH5", "CH6", "CH7", "CH8", "CH9"};
	int32_t trigerCombo = settings.triggerChannel + 1;
	GuiHelper::drawFieldLabel(GuiLanguage::text("trigger channel", "触发通道"), 23);
	if (ImGui::Combo("##trigger", &trigerCombo, triggers, IM_ARRAYSIZE(triggers)))
		settings.triggerChannel = trigerCombo - 1;

	GuiHelper::drawFieldLabel(GuiLanguage::text("trigger level", "触发电平"), 23);

	for (auto plt : *tracePlotHandler)
		if (plt->trigger.getState())
			settings.triggerLevel = plt->trigger.getValue();

	GuiHelper::drawInputText("##level", settings.triggerLevel, [&](std::string str)
							 { settings.triggerLevel = std::stod(str); });

	static bool shouldReset = false;
	GuiHelper::drawFieldLabel(GuiLanguage::text("should reset", "复位"), 23);
	ImGui::Checkbox("##rst", &shouldReset);
	settings.shouldReset = shouldReset;

	if (state != DataHandlerBase::State::STOP)
		ImGui::EndDisabled();
	else
		traceDataHandler->setSettings(settings);
}
void Gui::drawIndicatorsSwo()
{
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Indicators", "指示器"));
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Indicators help to ascess the quality of trace waveforms. Look out for red indicators that tell you a frame might be misinterpreted. In such cases try to increase the trace prescaler or limit the number of active trace channels.", "指示器用于评估跟踪波形质量。红色表示帧可能被错误解析；此时可增大跟踪预分频值或减少启用的跟踪通道。"));
	ImGui::Separator();

	auto indicators = traceDataHandler->getTraceIndicators();

	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("frames total:           ", "帧总数：           "), indicators.framesTotal);
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("sleep cycles:           ", "休眠周期：           "), indicators.sleepCycles);
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("error frames total:     ", "错误帧总数：     "), indicators.errorFramesTotal);
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("error frames in view:   ", "视口错误帧：   "), indicators.errorFramesInView, "", 5, 0, {1, 0, 0, 1});
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("delayed timestamp 1:    ", "延迟时间戳 1：    "), indicators.delayedTimestamp1, "", 5, 0, {1, 1, 0, 1});
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("delayed timestamp 2:    ", "延迟时间戳 2：    "), indicators.delayedTimestamp2, "", 5, 0, {1, 1, 0, 1});
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("delayed timestamp 3:    ", "延迟时间戳 3：    "), indicators.delayedTimestamp3);
	GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("delayed timestamp 3 in view:    ", "视口延迟时间戳 3：    "), indicators.delayedTimestamp3InView, "", 5, 0, {1, 0, 0, 1});
}

void Gui::drawPlotsTreeSwo()
{
	static StatisticsWindow statisticsWindow{};
	const uint32_t windowHeight = 320;
	static std::string selected = tracePlotHandler->begin().operator*()->getName();

	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Channels", "通道"));
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Uncheck a channel to disable it and free some of the SWO pin bandwidth.", "取消勾选通道可禁用它并释放部分 SWO 引脚带宽。"));
	ImGui::Separator();

	ImGui::BeginChild("Plot Tree", ImVec2(-1, windowHeight));
	ImGui::BeginChild("left pane", ImVec2(150 * GuiHelper::contentScale, -1), true);

	auto state = traceDataHandler->getState();
	int32_t iter = 0;

	for (std::shared_ptr<Plot> plt : *tracePlotHandler)
	{
		std::string name = plt->getName();
		std::string alias = plt->getAlias();

		plt->trigger.setState(traceDataHandler->getSettings().triggerChannel == iter++);

		if (state == DataHandlerBase::State::RUN)
			ImGui::BeginDisabled();
		ImGui::Checkbox(std::string("##" + name).c_str(), &plt->getVisibilityVar());
		if (state == DataHandlerBase::State::RUN)
			ImGui::EndDisabled();

		ImGui::SameLine();
		if (ImGui::Selectable((name + " \"" + alias + "\"").c_str(), selected == name))
			selected = name;

		if (plt->isHovered() && ImGui::IsMouseClicked(0))
			selected = plt->getName();
	}

	ImGui::EndChild();
	ImGui::SameLine();

	std::shared_ptr<Plot> plt = tracePlotHandler->getPlot(selected);
	const char* plotDomains[] = {GuiLanguage::text("analog", "模拟"), GuiLanguage::text("digital", "数字")};
	int32_t domainCombo = (int32_t)plt->getDomain();
	int32_t traceVarTypeCombo = (int32_t)plt->getTraceVarType();
	std::string newAlias = plt->getAlias();
	ImGui::BeginGroup();
	GuiHelper::drawFieldLabel(GuiLanguage::text("alias", "别名"), 11);
	ImGui::PushID(plt->getAlias().c_str());
	ImGui::InputText("##input", &newAlias, ImGuiInputTextFlags_EnterReturnsTrue, NULL, NULL);
	GuiHelper::drawFieldLabel(GuiLanguage::text("domain", "域"), 11);
	ImGui::Combo("##combo", &domainCombo, plotDomains, IM_ARRAYSIZE(plotDomains));
	if (domainCombo == static_cast<int32_t>(Plot::Domain::ANALOG))
	{
		const char* traceVarTypes[] = {"uint8_t", "int8_t", "uint16_t", "int16_t", "uint32_t", "int32_t", "float"};
		GuiHelper::drawFieldLabel(GuiLanguage::text("type", "类型"), 11);
		ImGui::Combo("##combo2", &traceVarTypeCombo, traceVarTypes, IM_ARRAYSIZE(traceVarTypes));
		statisticsWindow.drawAnalog(plt);
	}
	else
		statisticsWindow.drawDigital(plt);

	bool mx0 = (traceDataHandler->getState() == DataHandlerBase::State::RUN) ? false : plt->markerX0.getState();
	GuiHelper::drawFieldLabel(GuiLanguage::text("markers", "标记"), 11);
	ImGui::Checkbox("##mx0", &mx0);
	plt->markerX0.setState(mx0);
	plt->markerX1.setState(mx0);
	ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetWindowSize().y - 25 * GuiHelper::contentScale / 2.0f - ImGui::GetFrameHeightWithSpacing()));
	// drawExportPlotToCSVButton(plt);
	ImGui::PopID();
	ImGui::EndGroup();
	ImGui::EndChild();

	if (domainCombo != (int32_t)plt->getDomain())
		plt->setDomain(static_cast<Plot::Domain>(domainCombo));

	if ((traceVarTypeCombo) != (int32_t)plt->getTraceVarType())
		plt->setTraceVarType(static_cast<Plot::TraceVarType>(traceVarTypeCombo));

	if ((ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter) || ImGui::IsMouseClicked(0)) && newAlias != plt->getAlias())
	{
		plt->setAlias(newAlias);
	}
}
