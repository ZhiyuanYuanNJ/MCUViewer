#include <winsock2.h>
#include <windows.h>
#include <string>

static int error(const wchar_t* text)
{
	MessageBoxW(nullptr, text, L"MCUViewer • CH347", MB_OK | MB_ICONERROR);
	return 1;
}

static HANDLE launch(std::wstring command)
{
	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION process{};
	if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
		return nullptr;
	CloseHandle(process.hThread);
	return process.hProcess;
}

static bool listening()
{
	SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (client == INVALID_SOCKET)
		return false;
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(6666);
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	u_long nonblocking = 1;
	ioctlsocket(client, FIONBIO, &nonblocking);
	bool ready = connect(client, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
	if (!ready && WSAGetLastError() == WSAEWOULDBLOCK)
	{
		fd_set writable, failed;
		FD_ZERO(&writable);
		FD_ZERO(&failed);
		FD_SET(client, &writable);
		FD_SET(client, &failed);
		timeval timeout{0, 150000};
		ready = select(0, nullptr, &writable, &failed, &timeout) > 0 && FD_ISSET(client, &writable);
	}
	closesocket(client);
	return ready;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int)
{
	wchar_t path[MAX_PATH]{};
	if (GetModuleFileNameW(nullptr, path, MAX_PATH) >= MAX_PATH || !SetCurrentDirectoryW(std::wstring(path).substr(0, std::wstring(path).find_last_of(L'\\')).c_str()))
		return error(L"请把压缩包完整解压到较短的路径。");
	bool flash = std::wstring(args) == L"--flash";
	if (flash && MessageBoxW(nullptr, L"仅用于匹配的 STM32F103ZE 开发板。写入示例将覆盖原程序并驱动 PB5、PE5。已备份并确认可以覆盖吗？",
					 L"烧录示例", MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
		return 0;

	WSADATA data{};
	if (WSAStartup(MAKEWORD(2, 2), &data))
		return error(L"无法初始化本机网络。");
	if (listening())
		return error(L"本机 6666 端口已被占用。请先关闭其他 OpenOCD 会话。");
	std::wstring cmd = LR"(.\OpenOCD\bin\openocd.exe -s OpenOCD/scripts -l openocd.log -c "bindto 127.0.0.1; gdb port disabled; telnet port disabled; tcl port 6666" -c "adapter driver ch347; ch347 vid_pid 0x1a86 0x55de; transport select swd; adapter speed 1000" -f target/stm32f1x.cfg)";
	if (flash)
	{
		HANDLE writer = launch(cmd + LR"( -c "program demo.hex verify reset exit")");
		if (!writer)
			return error(L"无法启动 OpenOCD。请完整解压。");
		WaitForSingleObject(writer, INFINITE);
		DWORD code = 1;
		GetExitCodeProcess(writer, &code);
		CloseHandle(writer);
		if (code)
			return error(L"烧录或校验失败。请查看 openocd.log。");
	}
	HANDLE server = launch(cmd);
	if (!server)
		return error(L"无法启动 OpenOCD。请完整解压。");
	bool ready = false;
	for (int i = 0; i < 60 && WaitForSingleObject(server, 150) == WAIT_TIMEOUT; ++i)
		if (listening() && WaitForSingleObject(server, 300) == WAIT_TIMEOUT)
		{
			ready = true;
			break;
		}
	WSACleanup();
	HANDLE viewer = ready ? launch(L".\\MCUViewer.exe -p demo.cfg") : nullptr;
	DWORD result = 1;
	if (viewer)
	{
		WaitForSingleObject(viewer, INFINITE);
		GetExitCodeProcess(viewer, &result);
		CloseHandle(viewer);
	}
	if (WaitForSingleObject(server, 0) == WAIT_TIMEOUT)
		TerminateProcess(server, 0);
	CloseHandle(server);
	if (!ready)
		return error(L"连接失败。请检查 CH347F 驱动、SWD 接线和开发板供电，详见 openocd.log。");
	return result ? error(L"MCUViewer 启动或运行失败，请检查解压目录和运行库。") : 0;
}
