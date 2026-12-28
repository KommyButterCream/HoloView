#include "ViewerWindow.h"

#include <Windows.h>
#include <shellapi.h> // for CommandLineToArgvW

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	ViewerWindow window;

	if (!window.Create(instance))
	{
		MessageBoxW(nullptr, L"윈도우를 생성하지 못했습니다.", L"HoloView", MB_OK | MB_ICONERROR);

		return 1;
	}

	window.Show(showCommand);

	int count = 0;
	auto** args = CommandLineToArgvW(GetCommandLineW(), &count);

	if (args != nullptr)
	{
		if (count > 1)
		{
			window.OpenImage(args[1]);
		}

		LocalFree(args);
	}

	MSG message{};
	BOOL result = 0;

	while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0)
	{
		if (!window.HandleShortcut(message))
		{
			TranslateMessage(&message);
			DispatchMessageW(&message);
		}
	}

	return result == -1 ? 1 : static_cast<int>(message.wParam);
}
