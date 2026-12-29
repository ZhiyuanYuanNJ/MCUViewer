#pragma once

#include <memory>
#include <string_view>

#include "IDebugProbe.hpp"

class Ch347DebugProbe : public IDebugProbe
{
   public:
	Ch347DebugProbe();
	~Ch347DebugProbe() override;
	bool startAcqusition(const DebugProbeSettings&, std::vector<std::pair<uint32_t, uint8_t>>&, uint32_t) override;
	bool stopAcqusition() override;
	bool isValid() const override { return isRunning; }
	std::string getTargetName() override { return {}; }
	std::optional<varEntryType> readSingleEntry() override { return std::nullopt; }
	bool readMemory(uint32_t address, uint8_t* buf, uint32_t size) override;
	bool writeMemory(uint32_t address, uint8_t* buf, uint32_t size) override;
	std::string getLastErrorMsg() const override;
	std::vector<std::string> getConnectedDevices() override { return {"OpenOCD (127.0.0.1:6666)"}; }

   private:
	struct Connection;
	std::unique_ptr<Connection> connection;
	std::optional<std::string> runCommand(std::string_view command, std::string_view operation);
};
