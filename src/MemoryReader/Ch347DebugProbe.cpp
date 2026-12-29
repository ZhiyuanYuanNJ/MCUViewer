#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <charconv>
#include <sstream>

#include "Ch347DebugProbe.hpp"

namespace
{
constexpr char tclTerminator = '\x1a';
constexpr std::string_view successPrefix = "OK ";
constexpr uint16_t tclPort = 6666;

uint32_t accessSize(uint32_t address, uint32_t size)
{
	return address % size == 0 ? size : 1;
}
}  // namespace

struct Ch347DebugProbe::Connection
{
#ifdef _WIN32
	using Socket = SOCKET;
	static constexpr Socket invalidSocket = INVALID_SOCKET;
	WSADATA winsock{};
	bool winsockReady = WSAStartup(MAKEWORD(2, 2), &winsock) == 0;
#else
	using Socket = int;
	static constexpr Socket invalidSocket = -1;
#endif
	Socket socket = invalidSocket;

	~Connection()
	{
#ifdef _WIN32
		if (socket != invalidSocket)
			closesocket(socket);
		if (winsockReady)
			WSACleanup();
#else
		if (socket != invalidSocket)
			close(socket);
#endif
	}

	bool open()
	{
#ifdef _WIN32
		if (!winsockReady)
			return false;
		const DWORD timeout = 1000;
#else
		const timeval timeout{1, 0};
#endif
		socket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (socket == invalidSocket)
			return false;
		if (setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout)) != 0 ||
			setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout)) != 0)
			return false;
		const int enabled = 1;
		setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&enabled), sizeof(enabled));
#ifdef SO_NOSIGPIPE
		if (setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) != 0)
			return false;
#endif
		sockaddr_in endpoint{};
		endpoint.sin_family = AF_INET;
		endpoint.sin_port = htons(tclPort);
		endpoint.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		return connect(socket, reinterpret_cast<const sockaddr*>(&endpoint), sizeof(endpoint)) == 0;
	}

	std::optional<std::string> request(std::string_view command)
	{
		std::string frame = "if {[catch {" + std::string(command) + "} result]} {format {ERR %s} $result} else {format {OK %s} $result}";
		frame += tclTerminator;
#ifdef MSG_NOSIGNAL
		constexpr int sendFlags = MSG_NOSIGNAL;
#else
		constexpr int sendFlags = 0;
#endif
		size_t sent = 0;
		while (sent < frame.size())
		{
			const auto count = send(socket, frame.data() + sent, static_cast<int>(frame.size() - sent), sendFlags);
			if (count <= 0)
				return std::nullopt;
			sent += count;
		}

		std::string response;
		char buffer[256];
		while (response.size() < 4096)
		{
			const auto count = recv(socket, buffer, sizeof(buffer), 0);
			if (count <= 0)
				return std::nullopt;
			const std::string_view chunk(buffer, count);
			const auto end = chunk.find(tclTerminator);
			response.append(chunk.substr(0, end));
			if (end != std::string_view::npos)
				return response;
		}
		return std::nullopt;
	}
};

Ch347DebugProbe::Ch347DebugProbe() = default;
Ch347DebugProbe::~Ch347DebugProbe() = default;

bool Ch347DebugProbe::startAcqusition(const DebugProbeSettings&, std::vector<std::pair<uint32_t, uint8_t>>&, uint32_t)
{
	std::lock_guard lock(mtx);
	isRunning = false;
	lastErrorMsg.clear();
	connection = std::make_unique<Connection>();
	if (!connection->open())
	{
		lastErrorMsg = "Start CH347 OpenOCD on port 6666";
		connection.reset();
		return false;
	}
	isRunning = runCommand("target current", "target check").has_value();
	return isRunning;
}

bool Ch347DebugProbe::stopAcqusition()
{
	std::lock_guard lock(mtx);
	isRunning = false;
	connection.reset();
	return true;
}

std::optional<std::string> Ch347DebugProbe::runCommand(std::string_view command, std::string_view operation)
{
	auto response = connection->request(command);
	if (response && response->starts_with(successPrefix))
		return response->substr(successPrefix.size());

	lastErrorMsg = "OpenOCD " + std::string(operation) + " failed";
	isRunning = false;
	connection.reset();
	return std::nullopt;
}

bool Ch347DebugProbe::readMemory(uint32_t address, uint8_t* buf, uint32_t size)
{
	std::lock_guard lock(mtx);
	if (!isRunning || (size != 1 && size != 2 && size != 4))
		return false;

	const auto width = accessSize(address, size);
	std::ostringstream command;
	command << "read_memory 0x" << std::hex << address << std::dec << ' ' << width * 8 << ' ' << size / width;
	const auto response = runCommand(command.str(), "read");
	if (!response)
		return false;

	std::istringstream words(*response);
	for (uint32_t offset = 0; offset < size; offset += width)
	{
		std::string word;
		words >> word;
		uint32_t value = 0;
		if (word.starts_with("0x"))
		{
			const auto end = word.data() + word.size();
			const auto result = std::from_chars(word.data() + 2, end, value, 16);
			if (result.ec == std::errc{} && result.ptr == end)
			{
				for (uint32_t byte = 0; byte < width; ++byte)
					buf[offset + byte] = static_cast<uint8_t>(value >> (8 * byte));
				continue;
			}
		}
		lastErrorMsg = "Invalid OpenOCD memory response";
		return false;
	}
	return true;
}

bool Ch347DebugProbe::writeMemory(uint32_t address, uint8_t* buf, uint32_t size)
{
	std::lock_guard lock(mtx);
	if (!isRunning || (size != 1 && size != 2 && size != 4))
		return false;

	const auto width = accessSize(address, size);
	std::ostringstream command;
	command << "write_memory 0x" << std::hex << address << std::dec << ' ' << width * 8 << " {" << std::hex;
	for (uint32_t offset = 0; offset < size; offset += width)
	{
		uint32_t value = 0;
		for (uint32_t byte = 0; byte < width; ++byte)
			value |= static_cast<uint32_t>(buf[offset + byte]) << (8 * byte);
		command << "0x" << value << ' ';
	}
	command << '}';
	return runCommand(command.str(), "write").has_value();
}

std::string Ch347DebugProbe::getLastErrorMsg() const
{
	std::lock_guard lock(mtx);
	return lastErrorMsg;
}
