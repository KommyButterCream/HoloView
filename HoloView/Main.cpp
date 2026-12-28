#include "ViewerWindow.h"

#include <Windows.h> // for wWinMain, MSG, GetMessageW, TranslateMessage, DispatchMessageW

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	ViewerWindow window;

	if (!window.Create(instance))
	{
		MessageBoxW(nullptr, L"윈도우를 생성하지 못했습니다.", L"HoloView", MB_OK | MB_ICONERROR);

		return 1;
	}

	window.Show(showCommand);

	MSG message{};

	BOOL result = 0;

	while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0)
	{
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}

	if (result == -1)
	{
		return 1;
	}

	return static_cast<int>(message.wParam);
}
