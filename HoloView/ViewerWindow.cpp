#include "ViewerWindow.h"

#include "WelcomeLayer.h"

#include <commdlg.h>
#include <Shlwapi.h> // for StrCmpLogicalW
#include <dwmapi.h> // for DwmSetWindowAttribute, DWM_SYSTEMBACKDROP_TYPE
#include <shellapi.h> // for DragQueryFileW, DragFinish

#include <algorithm> // for std::sort, std::lower_bound
#include <cstddef> // for std::size_t
#include <cstdint> // for std::uint8_t
#include <cwchar> // for _wcsicmp
#include <filesystem> // for std::filesystem::path, std::filesystem::directory_iterator
#include <string> // for std::wstring, std::to_wstring
#include <system_error> // for std::error_code
#include <utility> // for std::move
#include <vector> // for std::vector
#include <memory> // for std::unique_ptr, std::make_unique
#include <new> // for std::nothrow
#include <climits> // for UINT_MAX

namespace
{
	constexpr wchar_t WindowClassName[] = L"HoloViewWindow";
	constexpr wchar_t WindowTitle[] = L"HoloView";

	constexpr int InitialWidth = 1280;
	constexpr int InitialHeight = 800;

	bool FileLess(const std::filesystem::path& left, const std::filesystem::path& right)
	{
		return StrCmpLogicalW(left.c_str(), right.c_str()) < 0;
	}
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
	windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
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
	if (!AdjustWindowRectExForDpi(&rect, style, FALSE, extendedStyle, GetDpiForSystem()))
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

	if (FAILED(m_imageView.AddLayer(std::make_unique<WelcomeLayer>(m_hwnd))) ||
		FAILED(m_imageView.SetImageFileCallback(OnImageFileCompleted, this)))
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

void ViewerWindow::OpenImage(const std::filesystem::path& path)
{
	if (m_imageView.IsFileOperationRunning())
	{
		MessageBoxW(m_hwnd, L"이미 파일 작업이 진행 중입니다.", WindowTitle, MB_OK | MB_ICONINFORMATION);

		return;
	}

	std::error_code error;
	m_failedKey = 0;
	m_failed.clear();
	m_pending = std::filesystem::absolute(path, error);

	if (error || FAILED(m_imageView.OpenImage(m_pending.c_str())))
	{
		m_pending.clear();
		MessageBoxW(m_hwnd, L"이미지 경로를 확인해 주세요.", WindowTitle, MB_OK | MB_ICONERROR);
	}
}

bool ViewerWindow::HandleShortcut(const MSG& message)
{
	if (message.message != WM_KEYDOWN || (message.hwnd != m_hwnd && message.hwnd != m_imageView.GetWindow()))
	{
		return false;
	}

	const auto key = static_cast<UINT>(message.wParam);
	const bool repeat = (message.lParam & (1LL << 30)) != 0;

	if (GetKeyState(VK_CONTROL) < 0)
	{
		if (key != 'O' && key != 'V')
		{
			return false;
		}

		if (!repeat && !m_imageView.IsFileOperationRunning())
		{
			if (key == 'O')
			{
				ChooseImage();
			}
			else
			{
				PasteImage();
			}
		}

		return true;
	}

	if (key == VK_F11 || (key == VK_ESCAPE && m_fullscreen))
	{
		if (!repeat)
		{
			ToggleFullscreen();
		}

		return true;
	}

	if (key == VK_LEFT || key == VK_RIGHT || key == VK_HOME || key == VK_END)
	{
		if (!m_current.empty() && !m_imageView.IsFileOperationRunning())
		{
			Navigate(key);
		}

		return true;
	}

	return false;
}

void ViewerWindow::ApplyMica() const
{
	const DWM_SYSTEMBACKDROP_TYPE backdrop = DWMSBT_MAINWINDOW;

	// Mica를 지원하지 않는 환경에서는 기본 윈도우 모양을 유지한다.
	DwmSetWindowAttribute(m_hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
}

void ViewerWindow::ToggleFullscreen()
{
	constexpr UINT flags = SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED;
	const LONG_PTR style = GetWindowLongPtrW(m_hwnd, GWL_STYLE);

	if (m_fullscreen)
	{
		SetWindowLongPtrW(m_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
		SetWindowPlacement(m_hwnd, &m_placement);
		SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0, flags | SWP_NOMOVE | SWP_NOSIZE);
		m_fullscreen = false;

		return;
	}

	MONITORINFO monitor{};
	monitor.cbSize = sizeof(monitor);
	m_placement.length = sizeof(m_placement);

	if (!GetWindowPlacement(m_hwnd, &m_placement) ||
		!GetMonitorInfoW(MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST), &monitor))
	{
		return;
	}

	const RECT& area = monitor.rcMonitor;
	m_fullscreen = true;
	SetWindowLongPtrW(m_hwnd, GWL_STYLE, style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW));
	SetWindowPos(
		m_hwnd,
		HWND_TOP,
		area.left,
		area.top,
		area.right - area.left,
		area.bottom - area.top,
		SWP_FRAMECHANGED);
}

void ViewerWindow::ChooseImage()
{
	// ImageView의 완료 콜백에는 경로가 없으므로 호스트가 선택한 경로를 보관한다.
	std::vector<wchar_t> path(32768);
	OPENFILENAMEW dialog{};
	dialog.lStructSize = sizeof(dialog);
	dialog.hwndOwner = m_hwnd;
	dialog.lpstrFilter = L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.tif;*.tiff;*.gif\0All files\0*.*\0";
	dialog.lpstrFile = path.data();
	dialog.nMaxFile = static_cast<DWORD>(path.size());
	dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;

	if (GetOpenFileNameW(&dialog))
	{
		OpenImage(path.data());
	}
	else if (CommDlgExtendedError() != 0)
	{
		MessageBoxW(m_hwnd, L"파일 선택 창을 열 수 없습니다.", WindowTitle, MB_ICONERROR);
	}
}

void ViewerWindow::PasteImage()
{
	if (!OpenClipboard(m_hwnd))
	{
		MessageBoxW(m_hwnd, L"클립보드를 열 수 없습니다.", WindowTitle, MB_ICONWARNING);

		return;
	}

	// 클립보드 잠금을 짧게 유지하고 원본 비트맵의 수명과 분리한다.
	const HANDLE source = GetClipboardData(CF_BITMAP);
	const auto bitmap = source
		? static_cast<HBITMAP>(CopyImage(source, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION))
		: nullptr;
	CloseClipboard();

	DIBSECTION image{};
	HRESULT result = E_FAIL;

	if (bitmap && GetObjectW(bitmap, sizeof(image), &image) == sizeof(image))
	{
		const int width = image.dsBm.bmWidth;
		const int height = image.dsBm.bmHeight;
		BITMAPINFO info{};
		auto& header = info.bmiHeader;
		header.biSize = sizeof(header);
		header.biWidth = width;
		header.biHeight = -height;
		header.biPlanes = 1;
		header.biBitCount = 32;
		header.biCompression = BI_RGB;

		if (width > 0 && height > 0 && 4ULL * width * height <= 512ULL * 1024 * 1024)
		{
			const UINT stride = width * 4;
			const std::size_t bytes = static_cast<std::size_t>(stride) * height;
			std::unique_ptr<std::uint8_t[]> pixels(new (std::nothrow) std::uint8_t[bytes]);
			HDC dc = GetDC(m_hwnd);

			if (pixels && dc && GetDIBits(dc, bitmap, 0, height, pixels.get(), &info, DIB_RGB_COLORS) == height)
			{
				// CF_BITMAP의 상위 바이트는 알파로 보장되지 않는다.
				for (std::size_t i = 3; i < bytes; i += 4)
				{
					pixels[i] = 255;
				}

				result = m_imageView.SetImageBGRA8(width, height, stride, { pixels.get(), bytes });
			}

			if (dc)
			{
				ReleaseDC(m_hwnd, dc);
			}
		}
	}

	if (bitmap)
	{
		DeleteObject(bitmap);
	}

	if (FAILED(result))
	{
		MessageBoxW(m_hwnd, L"붙여넣을 수 있는 비트맵이 없습니다. 최대 크기는 512 MiB입니다.", WindowTitle, MB_ICONWARNING);

		return;
	}

	m_clipboard = true;
	m_current.clear();
	RefreshFiles();
	UpdateTitle();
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

	OpenImage(path.get());
}

void ViewerWindow::Navigate(UINT key)
{
	RefreshFiles();

	if (m_files.empty())
	{
		return;
	}

	// 손상된 파일을 다시 시도하는 대신 같은 방향으로 한 장 더 이동할 수 있게 한다.
	const auto& anchor = m_failedKey == key && !m_failed.empty() ? m_failed : m_current;
	auto next = std::lower_bound(m_files.begin(), m_files.end(), anchor, FileLess);

	if (key == VK_HOME)
	{
		next = m_files.begin();
	}
	else if (key == VK_END)
	{
		next = m_files.end() - 1;
	}
	else if (key == VK_LEFT)
	{
		if (next == m_files.begin())
		{
			return;
		}

		--next;
	}
	else if (next != m_files.end() && !FileLess(anchor, *next))
	{
		++next;
	}

	if (next != m_files.end() && *next != m_current)
	{
		OpenImage(*next);
		m_failedKey = key;
	}
}

void ViewerWindow::RefreshFiles()
{
	if (m_current.empty())
	{
		m_files.clear();
		m_folder.clear();

		return;
	}

	const auto folder = m_current.parent_path();
	std::error_code error;
	const auto modified = std::filesystem::last_write_time(folder, error);

	if (!error && folder == m_folder && modified == m_modified)
	{
		return;
	}

	m_files.clear();
	m_folder.clear();
	std::filesystem::directory_iterator entry(folder, error);

	while (!error && entry != std::filesystem::directory_iterator{})
	{
		const auto& path = entry->path();
		const auto extension = path.extension().wstring();
		constexpr const wchar_t* formats[] = { L".bmp", L".png", L".jpg", L".jpeg", L".tif", L".tiff", L".gif" };

		for (const auto* format : formats)
		{
			if (_wcsicmp(extension.c_str(), format) == 0 && entry->is_regular_file(error))
			{
				m_files.push_back(path);
				break;
			}
		}

		entry.increment(error);
	}

	std::sort(m_files.begin(), m_files.end(), FileLess);

	if (!error)
	{
		m_folder = folder;
		m_modified = modified;
	}
}

void ViewerWindow::UpdateTitle()
{
	std::wstring title = m_clipboard ? L"Clipboard" : m_current.filename().wstring();

	if (!title.empty())
	{
		title += L"   —   ";
	}

	if (m_imageSize.cx > 0 && m_imageSize.cy > 0)
	{
		title += std::to_wstring(m_imageSize.cx) + L" × " + std::to_wstring(m_imageSize.cy) + L"   —   ";
	}

	const auto item = std::lower_bound(m_files.begin(), m_files.end(), m_current, FileLess);

	if (item != m_files.end() && !FileLess(m_current, *item))
	{
		title += L"[" + std::to_wstring(item - m_files.begin() + 1) + L"/" + std::to_wstring(m_files.size()) + L"]   ";
	}

	title += WindowTitle;
	SetWindowTextW(m_hwnd, title.c_str());
}

void ViewerWindow::OnImageFileCompleted(
	void* userData,
	D3D11ImageView::ImageFileOperation operation,
	HRESULT result) noexcept
{
	if (operation != D3D11ImageView::ImageFileOperation::Open)
	{
		return;
	}

	auto& window = *static_cast<ViewerWindow*>(userData);

	if (FAILED(result))
	{
		window.m_failed = std::move(window.m_pending);
		window.m_pending.clear();
		MessageBoxW(window.m_hwnd, L"이미지 파일을 불러오지 못했습니다.", WindowTitle, MB_OK | MB_ICONERROR);

		return;
	}

	// DLL 자체 메뉴로 열었을 때는 이전 파일의 경로를 남기지 않는다.
	window.m_clipboard = false;
	window.m_current.swap(window.m_pending);
	window.m_pending.clear();

	try
	{
		window.RefreshFiles();
		window.UpdateTitle();
	}
	catch (...)
	{
		window.m_files.clear();
		SetWindowTextW(window.m_hwnd, WindowTitle);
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
	case WelcomeLayer::ImageSizeChanged:
		m_imageSize = { static_cast<LONG>(wParam), static_cast<LONG>(lParam) };
		UpdateTitle();

		return 0;
	case WM_DPICHANGED:
	{
		const auto& area = *reinterpret_cast<const RECT*>(lParam);
		SetWindowPos(
			m_hwnd,
			nullptr,
			area.left,
			area.top,
			area.right - area.left,
			area.bottom - area.top,
			SWP_NOZORDER | SWP_NOACTIVATE);

		return 0;
	}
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
