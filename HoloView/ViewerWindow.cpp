#include "ViewerWindow.h"

#include <dwmapi.h> // for DwmSetWindowAttribute, DWM_SYSTEMBACKDROP_TYPE
#include <shellapi.h> // for DragQueryFileW, DragFinish

#include <memory> // for std::unique_ptr
#include <new> // for std::nothrow
#include <climits> // for UINT_MAX

namespace
{
	constexpr wchar_t WindowClassName[] = L"HoloViewWindow";
	constexpr wchar_t WindowTitle[] = L"HoloView";

	constexpr int InitialWidth = 1280;
	constexpr int InitialHeight = 800;
}

ViewerWindow::~ViewerWindow()
{
	if (m_hwnd != nullptr)
	{
		DestroyWindow(m_hwnd);
	}
}

bool ViewerWindow::Create(HINSTANCE instance)
{
	if (m_hwnd != nullptr)
	{
		return false;
	}

	WNDCLASSEXW windowClass{};

	windowClass.cbSize = sizeof(windowClass);
	windowClass.style = CS_HREDRAW | CS_VREDRAW;
	windowClass.lpfnWndProc = WindowProc;
	windowClass.hInstance = instance;
	windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
	windowClass.hIconSm = windowClass.hIcon;
	windowClass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
	windowClass.lpszClassName = WindowClassName;

	if (RegisterClassExW(&windowClass) == 0)
	{
		if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
		{
			return false;
		}
	}

	constexpr DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
	constexpr DWORD extendedStyle = WS_EX_ACCEPTFILES;

	RECT rect{ 0, 0, InitialWidth, InitialHeight };

	// 제목 표시줄과 테두리를 포함한 실제 윈도우 크기를 계산한다.
	if (!AdjustWindowRectEx(&rect, style, FALSE, extendedStyle))
	{
		return false;
	}

	const HWND hwnd = CreateWindowExW(
		extendedStyle,
		WindowClassName,
		WindowTitle,
		style,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		rect.right - rect.left,
		rect.bottom - rect.top,
		nullptr,
		nullptr,
		instance,
		this);

	if (hwnd == nullptr)
	{
		return false;
	}

	ApplyMica();

	RECT bounds{};

	if (!GetClientRect(m_hwnd, &bounds) || FAILED(m_imageView.Create(m_hwnd, bounds)))
	{
		DestroyWindow(m_hwnd);

		return false;
	}

	if (FAILED(m_imageView.SetImageFileCallback(OnImageFileCompleted, this)))
	{
		DestroyWindow(m_hwnd);

		return false;
	}

	return true;
}

void ViewerWindow::Show(int showCommand) const
{
	ShowWindow(m_hwnd, showCommand);
	UpdateWindow(m_hwnd);
}

void ViewerWindow::ApplyMica() const
{
	const DWM_SYSTEMBACKDROP_TYPE backdrop = DWMSBT_MAINWINDOW;

	// Mica를 지원하지 않는 환경에서는 기본 윈도우 모양을 유지한다.
	DwmSetWindowAttribute(m_hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
}

void ViewerWindow::OnDropFiles(HDROP drop)
{
	// 첫 번째 파일 경로에 필요한 문자 수를 조회한다.
	const UINT length = DragQueryFileW(drop, 0, nullptr, 0);

	if (length == 0 || length == UINT_MAX)
	{
		DragFinish(drop);

		return;
	}

	// 긴 경로도 처리할 수 있도록 필요한 크기만큼 할당한다.
	std::unique_ptr<wchar_t[]> path(new (std::nothrow) wchar_t[length + 1]);

	if (!path)
	{
		DragFinish(drop);

		MessageBoxW(m_hwnd, L"파일 경로 메모리를 할당하지 못했습니다.", WindowTitle, MB_OK | MB_ICONERROR);

		return;
	}

	const UINT copied = DragQueryFileW(drop, 0, path.get(), length + 1);

	// 파일 경로를 복사했으므로 Windows가 전달한 드롭 핸들을 반환한다.
	DragFinish(drop);

	if (copied != length)
	{
		return;
	}

	if (m_imageView.IsFileOperationRunning())
	{
		MessageBoxW(m_hwnd, L"이미 파일 작업이 진행 중입니다.", WindowTitle, MB_OK | MB_ICONINFORMATION);

		return;
	}

	const HRESULT result = m_imageView.OpenImage(path.get());

	if (FAILED(result))
	{
		MessageBoxW(m_hwnd, L"이미지 열기 요청에 실패했습니다.", WindowTitle, MB_OK | MB_ICONERROR);
	}
}

void ViewerWindow::OnImageFileCompleted(
	void* userData,
	D3D11ImageView::ImageFileOperation operation,
	HRESULT result) noexcept
{
	if (operation != D3D11ImageView::ImageFileOperation::Open || SUCCEEDED(result))
	{
		return;
	}

	const auto* window = static_cast<const ViewerWindow*>(userData);

	if (window != nullptr && window->m_hwnd != nullptr)
	{
		MessageBoxW(window->m_hwnd, L"이미지 파일을 불러오지 못했습니다.", WindowTitle, MB_OK | MB_ICONERROR);
	}
}

LRESULT CALLBACK ViewerWindow::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	ViewerWindow* window = nullptr;

	if (message == WM_NCCREATE)
	{
		const auto* createStruct = reinterpret_cast<const CREATESTRUCTW*>(lParam);

		window = static_cast<ViewerWindow*>(createStruct->lpCreateParams);

		if (window == nullptr)
		{
			return FALSE;
		}

		// 이전 사용자 데이터가 비어 있으면 성공해도 0을 반환한다.
		SetLastError(ERROR_SUCCESS);

		const LONG_PTR previous = SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));

		if (previous == 0 && GetLastError() != ERROR_SUCCESS)
		{
			return FALSE;
		}

		window->m_hwnd = hwnd;
	}
	else
	{
		window = reinterpret_cast<ViewerWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
	}

	if (window == nullptr)
	{
		return DefWindowProcW(hwnd, message, wParam, lParam);
	}

	const LRESULT result = window->HandleMessage(message, wParam, lParam);

	if (message == WM_NCDESTROY)
	{
		SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);

		window->m_hwnd = nullptr;
	}

	return result;
}

LRESULT ViewerWindow::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_SIZE:
	{
		// 부모 창을 생성하는 중에는 아직 자식 창이 없을 수 있다.
		if (wParam == SIZE_MINIMIZED || m_imageView.GetWindow() == nullptr)
		{
			return 0;
		}

		RECT bounds{};

		if (!GetClientRect(m_hwnd, &bounds) || FAILED(m_imageView.SetBounds(bounds)))
		{
			OutputDebugStringW(L"ImageView 크기 변경에 실패했습니다.\n");
		}

		return 0;
	}
	case WM_SETFOCUS:
	{
		const HWND imageWindow = m_imageView.GetWindow();

		if (imageWindow != nullptr)
		{
			SetFocus(imageWindow);
		}

		return 0;
	}
	case WM_DROPFILES:
	{
		OnDropFiles(reinterpret_cast<HDROP>(wParam));

		return 0;
	}
	case WM_DESTROY:
		m_imageView.Destroy();
		PostQuitMessage(0);
		return 0;
	}

	return DefWindowProcW(m_hwnd, message, wParam, lParam);
}
