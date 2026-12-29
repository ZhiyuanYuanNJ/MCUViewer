#include "GuiLanguage.hpp"
#pragma once

#include "GuiHelper.hpp"
#include "GuiStatisticsWindow.hpp"
#include "Plot.hpp"
#include "Statistics.hpp"

class StatisticsWindow
{
   public:
	void drawAnalog(std::shared_ptr<Plot> plt)
	{
		std::vector<std::string> serNames{"OFF"};
		for (auto& [name, ser] : plt->getSeriesMap())
			serNames.push_back(name);

		GuiHelper::drawFieldLabel(GuiLanguage::text("statistics", "统计"), 11);
		ImGui::Combo("##stats", &plt->statisticsSeries, serNames);

		if (plt->statisticsSeries != 0)
		{
			static bool selectRange = false;
			ImGui::Begin(GuiLanguage::text("Statistics###Statistics", "统计###Statistics"));

			auto ser = plt->getSeries(serNames[plt->statisticsSeries]);

			ImGui::ColorEdit4("##", &ser->var->getColor().r, ImGuiColorEditFlags_NoInputs);
			ImGui::SameLine();
			ImGui::Text("%s", ser->var->getName().c_str());

			ImGui::Text(GuiLanguage::text("select range: ", "选择范围："));
			ImGui::SameLine();
			ImGui::Checkbox("##selectrange", &selectRange);

			plt->stats.setState(selectRange);

			Statistics::AnalogResults results;
			Statistics::calculateResults(ser.get(), plt->getXAxisSeries(), plt->stats.getValueX0(), plt->stats.getValueX1(), results);

			GuiHelper::drawDescriptionWithNumber("t0:      ", plt->stats.getValueX0());
			GuiHelper::drawDescriptionWithNumber("t1:      ", plt->stats.getValueX1());
			GuiHelper::drawDescriptionWithNumber("t1-t0:   ", plt->stats.getValueX1() - plt->stats.getValueX0());
			GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("min:     ", "最小值：     "), results.min);
			GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("max:     ", "最大值：     "), results.max);
			GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("mean:    ", "平均值：    "), results.mean);
			GuiHelper::drawDescriptionWithNumber(GuiLanguage::text("stddev:  ", "标准差：  "), results.stddev);
			ImGui::End();
		}
		else
			plt->stats.setState(false);
	}

	void drawDigital(std::shared_ptr<Plot> plt)
	{
		std::vector<std::string> serNames{"OFF"};
		for (auto& [name, ser] : plt->getSeriesMap())
			serNames.push_back(name);

		GuiHelper::drawFieldLabel(GuiLanguage::text("statistics", "统计"), 11);
		ImGui::Combo("##stats", &plt->statisticsSeries, serNames);

		if (plt->statisticsSeries != 0)
		{
			static bool selectRange = false;
			ImGui::Begin(GuiLanguage::text("Statistics###Statistics", "统计###Statistics"));

			auto ser = plt->getSeries(serNames[plt->statisticsSeries]);

			ImGui::ColorEdit4("##", &ser->var->getColor().r, ImGuiColorEditFlags_NoInputs);
			ImGui::SameLine();
			ImGui::Text("%s", ser->var->getName().c_str());

			ImGui::Text(GuiLanguage::text("select range: ", "选择范围："));
			ImGui::SameLine();
			ImGui::Checkbox("##selectrange", &selectRange);

			plt->stats.setState(selectRange);

			Statistics::DigitalResults results;
			Statistics::calculateResults(ser.get(), plt->getXAxisSeries(), plt->stats.getValueX0(), plt->stats.getValueX1(), results);

			GuiHelper::drawDescriptionWithNumber("t0:      ", plt->stats.getValueX0());
			GuiHelper::drawDescriptionWithNumber("t1:      ", plt->stats.getValueX1());
			GuiHelper::drawDescriptionWithNumber("t1-t0:   ", plt->stats.getValueX1() - plt->stats.getValueX0());
			GuiHelper::drawDescriptionWithNumber("Lmin:    ", results.Lmin);
			GuiHelper::drawDescriptionWithNumber("Lmax:    ", results.Lmax);
			GuiHelper::drawDescriptionWithNumber("Hmin:    ", results.Hmin);
			GuiHelper::drawDescriptionWithNumber("Hmax:    ", results.Hmax);
			GuiHelper::drawDescriptionWithNumber("fmin:    ", results.fmin);
			GuiHelper::drawDescriptionWithNumber("fmax:    ", results.fmax);
			ImGui::End();
		}
		else
			plt->stats.setState(false);
	}
};