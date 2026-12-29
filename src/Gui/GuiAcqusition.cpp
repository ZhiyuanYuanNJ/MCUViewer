#include "GuiLanguage.hpp"
#include "Gui.hpp"

static constexpr size_t alignment = 30;

void Gui::acqusitionSettingsViewer()
{
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("General", "常规"));
	ImGui::Separator();

	GuiHelper::drawFieldLabel(GuiLanguage::text("*.elf file:", "*.elf 文件："), alignment);
	ImGui::InputText("##", &projectElfPath, 0, NULL, NULL);
	ImGui::SameLine();
	if (ImGui::Button("...", ImVec2(35 * GuiHelper::contentScale, 19 * GuiHelper::contentScale)))
		openElfFile();

	ViewerDataHandler::Settings settings = viewerDataHandler->getSettings();

	GuiHelper::drawFieldLabel(GuiLanguage::text("Refresh vars on *.elf change:", "ELF 文件更改时刷新变量："), alignment);
	ImGui::Checkbox("##refresh", &settings.refreshAddressesOnElfChange);

	GuiHelper::drawFieldLabel(GuiLanguage::text("Stop on *.elf change:", "ELF 文件更改时停止："), alignment);
	ImGui::Checkbox("##stop", &settings.stopAcqusitionOnElfChange);

	GuiHelper::drawFieldLabel(GuiLanguage::text("Sampling [Hz]:", "采样频率 [Hz]："), alignment);
	ImGui::InputScalar("##sample", ImGuiDataType_U32, &settings.sampleFrequencyHz, NULL, NULL, "%u");
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Maximum sampling frequency. Depending on the used debug probe it can be reached or not.", "最大采样频率；实际频率取决于调试探针。"));
	settings.sampleFrequencyHz = std::clamp(settings.sampleFrequencyHz, ViewerDataHandler::minSamplinFrequencyHz, ViewerDataHandler::maxSamplinFrequencyHz);

	const uint32_t minPoints = 100;
	const uint32_t maxPoints = 20000;
	GuiHelper::drawFieldLabel(GuiLanguage::text("Max points:", "最大点数："), alignment);
	ImGui::InputScalar("##maxPoints", ImGuiDataType_U32, &settings.maxPoints, NULL, NULL, "%u");
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Max points used for a single series after which the oldest points will be overwritten.", "单个数据序列的最大点数，超过后覆盖最旧的数据。"));
	settings.maxPoints = std::clamp(settings.maxPoints, minPoints, maxPoints);

	GuiHelper::drawFieldLabel(GuiLanguage::text("Max view points:", "最大显示点数："), alignment);
	ImGui::InputScalar("##maxViewportPoints", ImGuiDataType_U32, &settings.maxViewportPoints, NULL, NULL, "%u");
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Max points used for a single series that will be shown in the viewport without scroling.", "不滚动时视口中显示的单个数据序列的最大点数。"));
	settings.maxViewportPoints = std::clamp(settings.maxViewportPoints, minPoints, settings.maxPoints);

	drawDebugProbes();
	drawLoggingSettings(plotHandler, settings);
	drawGdbSettings(settings);
	viewerDataHandler->setSettings(settings);
}

void Gui::drawDebugProbes()
{
	static bool shouldListDevices = false;
	static int SNptr = 0;
	bool modified = false;

	ImGui::PushID("DebugProbes");
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Debug Probe", "调试探针"));
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Select the debug probe type and connection.", "选择调试探针类型和连接。"));
	ImGui::Separator();

	GuiHelper::drawFieldLabel(GuiLanguage::text("Debug probe:", "调试探针："), alignment);

	const char* debugProbes[] = {"STLINK", "JLINK", "CH347 (OpenOCD)"};
	IDebugProbe::DebugProbeSettings probeSettings = viewerDataHandler->getProbeSettings();
	int32_t debugProbe = probeSettings.debugProbe;

	if (ImGui::Combo("##debugProbe", &debugProbe, debugProbes, IM_ARRAYSIZE(debugProbes)))
	{
		probeSettings.debugProbe = debugProbe;
		modified = true;

		selectDebugProbe(probeSettings.debugProbe);
		shouldListDevices = true;
		SNptr = 0;
	}

	if (probeSettings.debugProbe == IDebugProbe::CH347)
	{
		devicesList = debugProbeDevice->getConnectedDevices();
		GuiHelper::drawFieldLabel(GuiLanguage::text("Connection:", "连接："), alignment);
		ImGui::TextUnformatted(devicesList.front().c_str());
		ImGui::SameLine();
		ImGui::HelpMarker(GuiLanguage::text("Start CH347 OpenOCD with the Tcl port enabled before acquisition. Set SWD speed in OpenOCD.", "采集前请启动 CH347 OpenOCD 并启用 Tcl 端口。在 OpenOCD 中设置 SWD 速度。"));
		probeSettings.mode = IDebugProbe::Mode::NORMAL;
		viewerDataHandler->setProbeSettings(probeSettings);
		ImGui::PopID();
		return;
	}

	GuiHelper::drawFieldLabel(GuiLanguage::text("Debug probe S/N:", "探针序列号："), alignment);

	if (ImGui::Combo("##debugProbeSN", &SNptr, devicesList))
	{
		probeSettings.serialNumber = devicesList[SNptr];
		modified = true;
	}

	ImGui::SameLine();

	if (ImGui::Button("@", ImVec2(35 * GuiHelper::contentScale, 19 * GuiHelper::contentScale)) || shouldListDevices || devicesList.empty())
	{
		devicesList = debugProbeDevice->getConnectedDevices();
		if (!devicesList.empty())
		{
			probeSettings.serialNumber = devicesList[0];
			modified = true;
		}
		shouldListDevices = false;
	}

	GuiHelper::drawFieldLabel(GuiLanguage::text("SWD speed [kHz]:", "SWD 速度 [kHz]："), alignment);

	if (ImGui::InputScalar("##speed", ImGuiDataType_U32, &probeSettings.speedkHz, NULL, NULL, "%u"))
		modified = true;

	if (probeSettings.debugProbe == 1)
	{
		GuiHelper::drawFieldLabel(GuiLanguage::text("Target name:", "目标名称："), alignment);

		if (ImGui::InputText("##device", &probeSettings.device, 0, NULL, NULL))
			modified = true;

		ImGui::SameLine();
		if (ImGui::Button("...", ImVec2(35 * GuiHelper::contentScale, 19 * GuiHelper::contentScale)))
		{
			probeSettings.device = debugProbeDevice->getTargetName();
			modified = true;
		}

		GuiHelper::drawFieldLabel(GuiLanguage::text("Mode:", "模式："), alignment);

		const char* probeModes[] = {"NORMAL", "HSS"};
		int32_t probeMode = probeSettings.mode;

		if (ImGui::Combo("##mode", &probeMode, probeModes, IM_ARRAYSIZE(probeModes)))
		{
			probeSettings.mode = static_cast<IDebugProbe::Mode>(probeMode);
			modified = true;
		}

		ImGui::SameLine();
		ImGui::HelpMarker(GuiLanguage::text("Select normal or high speed sampling (HSS) mode", "选择普通或高速采样（HSS）模式。"));
	}
	else
		probeSettings.mode = IDebugProbe::Mode::NORMAL;

	if (devicesList.empty())
		devicesList.push_back(noDevices);

	if (modified)
		viewerDataHandler->setProbeSettings(probeSettings);
	ImGui::PopID();
}

template <typename Settings>
void Gui::drawLoggingSettings(PlotHandler* handler, Settings& settings)
{
	ImGui::PushID("logging");
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Logging", "日志"));
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Log all registered variables values to a selected log directory. File is created automatically and overwritten on each start.", "将所有已注册变量的值记录到所选目录。文件自动创建，每次启动时覆盖。"));
	ImGui::Separator();

	/* CSV streamer */
	GuiHelper::drawFieldLabel(GuiLanguage::text("Log to file:", "记录到文件："), alignment);
	ImGui::Checkbox("##logging", &settings.shouldLog);

	ImGui::BeginDisabled(!settings.shouldLog);

	GuiHelper::drawFieldLabel(GuiLanguage::text("Logfile directory:", "日志目录："), alignment);
	ImGui::InputText("##", &settings.logFilePath, 0, NULL, NULL);
	ImGui::SameLine();
	if (ImGui::Button("...", ImVec2(35 * GuiHelper::contentScale, 19 * GuiHelper::contentScale)))
		openLogDirectory(settings.logFilePath);

	ImGui::EndDisabled();
	ImGui::PopID();
}

void Gui::drawGdbSettings(ViewerDataHandler::Settings& settings)
{
	ImGui::PushID("advanced");
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Advanced", "高级"));
	ImGui::Separator();

	GuiHelper::drawFieldLabel(GuiLanguage::text("GDB command:", "GDB 命令："), alignment);
	ImGui::InputText("##gdb", &settings.gdbCommand, 0, NULL, NULL);
	ImGui::PopID();
}

void Gui::acqusitionSettingsTrace()
{
	TraceDataHandler::Settings settings = traceDataHandler->getSettings();

	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("General", "常规"));
	ImGui::Separator();

	GuiHelper::drawFieldLabel(GuiLanguage::text("Max points:", "最大点数："), alignment);
	ImGui::InputScalar("##maxPoints", ImGuiDataType_U32, &settings.maxPoints, NULL, NULL, "%u");
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Max points used for a single series after which the oldest points will be overwritten.", "单个数据序列的最大点数，超过后覆盖最旧的数据。"));
	settings.maxPoints = std::clamp(settings.maxPoints, static_cast<uint32_t>(100), static_cast<uint32_t>(20000));

	GuiHelper::drawFieldLabel(GuiLanguage::text("Viewport width [%]:", "视口宽度 [%]："), alignment);
	ImGui::InputScalar("##maxViewportPoints", ImGuiDataType_U32, &settings.maxViewportPointsPercent, NULL, NULL, "%u");
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("The percentage of trace time visible during collect. Expressed in percent since the sample period is not constant.", "采集时可见的跟踪时间百分比。由于采样周期不固定，使用百分比表示。"));
	settings.maxViewportPointsPercent = std::clamp(settings.maxViewportPointsPercent, static_cast<uint32_t>(1), static_cast<uint32_t>(100));

	GuiHelper::drawFieldLabel(GuiLanguage::text("Timeout [s]:", "超时 [秒]："), alignment);
	ImGui::InputScalar("##timeout", ImGuiDataType_U32, &settings.timeout, NULL, NULL, "%u");
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Timeout is the period after which trace will be stopped due to no trace data being received.", "在此时间内未收到跟踪数据时停止跟踪。"));
	settings.timeout = std::clamp(settings.timeout, static_cast<uint32_t>(1), static_cast<uint32_t>(999999));

	drawTraceProbes();
	drawLoggingSettings(tracePlotHandler, settings);
	traceDataHandler->setSettings(settings);
}

void Gui::drawTraceProbes()
{
	static bool shouldListDevices = false;
	static int SNptr = 0;
	bool modified = false;

	ImGui::PushID("DebugProbes");
	ImGui::Dummy(ImVec2(-1, 5));
	GuiHelper::drawCenteredText(GuiLanguage::text("Debug Probe", "调试探针"));
	ImGui::SameLine();
	ImGui::HelpMarker(GuiLanguage::text("Select the debug probe type and the serial number of the probe to unlock the START button.", "选择调试探针类型和序列号以启用开始按钮。"));
	ImGui::Separator();

	GuiHelper::drawFieldLabel(GuiLanguage::text("Debug probe:", "调试探针："), alignment);

	const char* debugProbes[] = {"STLINK", "JLINK"};
	ITraceProbe::TraceProbeSettings probeSettings = traceDataHandler->getProbeSettings();
	int32_t debugProbe = probeSettings.debugProbe;

	if (ImGui::Combo("##debugProbe", &debugProbe, debugProbes, IM_ARRAYSIZE(debugProbes)))
	{
		probeSettings.debugProbe = debugProbe;
		modified = true;

		if (probeSettings.debugProbe == 1)
		{
			traceProbeDevice = jlinkTraceProbe;
			shouldListDevices = true;
		}
		else
		{
			traceProbeDevice = stlinkTraceProbe;
			shouldListDevices = true;
		}
		SNptr = 0;
	}
	GuiHelper::drawFieldLabel(GuiLanguage::text("Debug probe S/N:", "探针序列号："), alignment);

	if (ImGui::Combo("##debugProbeSN", &SNptr, traceDevicesList))
	{
		probeSettings.serialNumber = traceDevicesList[SNptr];
		modified = true;
	}

	ImGui::SameLine();

	if (ImGui::Button("@", ImVec2(35 * GuiHelper::contentScale, 19 * GuiHelper::contentScale)) || shouldListDevices || traceDevicesList.empty())
	{
		traceDevicesList = traceProbeDevice->getConnectedDevices();
		if (!traceDevicesList.empty())
		{
			probeSettings.serialNumber = traceDevicesList[0];
			modified = true;
		}
		shouldListDevices = false;
	}

	GuiHelper::drawFieldLabel(GuiLanguage::text("SWD speed [kHz]:", "SWD 速度 [kHz]："), alignment);

	if (ImGui::InputScalar("##speed", ImGuiDataType_U32, &probeSettings.speedkHz, NULL, NULL, "%u"))
		modified = true;

	if (probeSettings.debugProbe == 1)
	{
		GuiHelper::drawFieldLabel(GuiLanguage::text("Target name:", "目标名称："), alignment);

		if (ImGui::InputText("##device", &probeSettings.device, 0, NULL, NULL))
			modified = true;

		ImGui::SameLine();
		if (ImGui::Button("...", ImVec2(35 * GuiHelper::contentScale, 19 * GuiHelper::contentScale)))
		{
			probeSettings.device = traceProbeDevice->getTargetName();
			modified = true;
		}
	}

	if (traceDevicesList.empty())
		traceDevicesList.push_back(noDevices);

	if (modified)
	{
		traceDataHandler->setProbeSettings(probeSettings);
		traceDataHandler->setDebugProbe(traceProbeDevice);
	}
	ImGui::PopID();
}
