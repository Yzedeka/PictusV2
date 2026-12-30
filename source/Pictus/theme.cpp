#include "theme.h"

#include <wx/window.h>
#include <wx/settings.h>
#include <wx/toplevel.h>
#include <wx/colour.h>

#include <algorithm>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef GetClassInfo
#undef GetClassInfo
#endif
#ifdef GetClassName
#undef GetClassName
#endif
#endif

namespace Win {
	namespace {
		bool g_darkMode = true;

		const wxColour DarkBackground(32, 32, 32);
		const wxColour DarkControlBackground(45, 45, 45);
		const wxColour DarkForeground(235, 235, 235);
		const wxColour DarkDisabledForeground(150, 150, 150);

		bool IsInputClass(const wxString& className) {
			return className == "wxTextCtrl"
				|| className == "wxListCtrl"
				|| className == "wxListView"
				|| className == "wxTreeCtrl"
				|| className == "wxChoice"
				|| className == "wxSpinCtrl";
		}

#ifdef _WIN32
		typedef int (WINAPI *SetPreferredAppModeFn)(int);
		typedef BOOL (WINAPI *AllowDarkModeForWindowFn)(HWND, BOOL);
		typedef void (WINAPI *FlushMenuThemesFn)();
		typedef HRESULT (WINAPI *DwmSetWindowAttributeFn)(HWND, DWORD, LPCVOID, DWORD);
		typedef HRESULT (WINAPI *SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);

		struct ThemeApi {
			SetPreferredAppModeFn SetPreferredAppMode = nullptr;
			AllowDarkModeForWindowFn AllowDarkModeForWindow = nullptr;
			FlushMenuThemesFn FlushMenuThemes = nullptr;
			DwmSetWindowAttributeFn DwmSetWindowAttribute = nullptr;
			SetWindowThemeFn SetWindowTheme = nullptr;
		};

		template <typename T>
		T LoadThemeProc(HMODULE module, const char* name, int ordinal) {
			if (module == nullptr) {
				return nullptr;
			}
			if (name != nullptr) {
				if (FARPROC proc = GetProcAddress(module, name)) {
					return reinterpret_cast<T>(proc);
				}
			}
			return reinterpret_cast<T>(GetProcAddress(module, MAKEINTRESOURCEA(ordinal)));
		}

		ThemeApi& Api() {
			static ThemeApi api;
			static bool loaded = false;
			if (!loaded) {
				loaded = true;
				HMODULE uxtheme = LoadLibraryW(L"uxtheme.dll");
				api.SetPreferredAppMode = LoadThemeProc<SetPreferredAppModeFn>(uxtheme, "SetPreferredAppMode", 135);
				api.AllowDarkModeForWindow = LoadThemeProc<AllowDarkModeForWindowFn>(uxtheme, "AllowDarkModeForWindow", 133);
				api.FlushMenuThemes = LoadThemeProc<FlushMenuThemesFn>(uxtheme, "FlushMenuThemes", 136);
				api.SetWindowTheme = LoadThemeProc<SetWindowThemeFn>(uxtheme, "SetWindowTheme", 0);
				HMODULE dwmapi = LoadLibraryW(L"dwmapi.dll");
				api.DwmSetWindowAttribute = LoadThemeProc<DwmSetWindowAttributeFn>(dwmapi, "DwmSetWindowAttribute", 0);
			}
			return api;
		}

		void ApplyNativeThemeToHwnd(HWND hwnd, bool dark, bool isTopLevel) {
			if (hwnd == nullptr) {
				return;
			}

			auto& api = Api();
			if (api.AllowDarkModeForWindow != nullptr) {
				api.AllowDarkModeForWindow(hwnd, dark ? TRUE : FALSE);
			}

			if (isTopLevel) {
				if (api.DwmSetWindowAttribute != nullptr) {
					BOOL useDark = dark ? TRUE : FALSE;
					// 20 is DWMWA_USE_IMMERSIVE_DARK_MODE on Windows 10 2004+; 19 on older builds.
					if (FAILED(api.DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark)))) {
						api.DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));
					}
					SetWindowPos(
						hwnd,
						nullptr,
						0,
						0,
						0,
						0,
						SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
				}
				return;
			}

			wchar_t className[128] = {};
			GetClassNameW(hwnd, className, 128);
			const wchar_t* themeName = dark ? L"DarkMode_Explorer" : L"Explorer";
			if (dark && wcscmp(className, L"SysHeader32") == 0) {
				themeName = L"DarkMode_ItemsView";
			}

			if (api.SetWindowTheme != nullptr) {
				api.SetWindowTheme(hwnd, themeName, nullptr);
			}
			SendMessageW(hwnd, WM_THEMECHANGED, 0, 0);
		}

		BOOL CALLBACK CollectChildWindows(HWND hwnd, LPARAM lParam) {
			auto* windows = reinterpret_cast<std::vector<HWND>*>(lParam);
			windows->push_back(hwnd);
			return TRUE;
		}

		void ApplyNativeThemeTree(wxWindow* root, bool dark) {
			if (root == nullptr) {
				return;
			}
			HWND rootHwnd = static_cast<HWND>(root->GetHandle());
			if (rootHwnd == nullptr) {
				return;
			}

			std::vector<HWND> windows;
			windows.push_back(rootHwnd);
			EnumChildWindows(rootHwnd, CollectChildWindows, reinterpret_cast<LPARAM>(&windows));
			for (HWND hwnd : windows) {
				ApplyNativeThemeToHwnd(hwnd, dark, hwnd == rootHwnd && root->IsTopLevel());
			}

			RedrawWindow(
				rootHwnd,
				nullptr,
				nullptr,
				RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
		}
#else
		void ApplyNativeThemeTree(wxWindow*, bool) {}
#endif

		void ApplyThemeRecursive(wxWindow* window, bool dark) {
			if (window == nullptr) {
				return;
			}

			if (window->GetName() != "ThemeSkip") {
				const wxString className = window->GetClassInfo() != nullptr
					? wxString(window->GetClassInfo()->GetClassName())
					: wxString();
				const bool isInput = IsInputClass(className);

				if (dark) {
					window->SetBackgroundColour(isInput ? DarkControlBackground : DarkBackground);
					window->SetForegroundColour(
						window->IsEnabled() ? DarkForeground : DarkDisabledForeground);
				}
				else {
					const wxColour background = isInput
						? wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)
						: wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE);
					window->SetBackgroundColour(background);
					window->SetForegroundColour(
						window->IsEnabled()
							? wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT)
							: wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
				}
			}

			for (wxWindow* child : window->GetChildren()) {
				ApplyThemeRecursive(child, dark);
			}
		}
	}

	void ApplyAppTheme(bool dark) {
		g_darkMode = dark;
#ifdef _WIN32
		auto& api = Api();
		if (api.SetPreferredAppMode != nullptr) {
			// 2 = ForceDark, 3 = ForceLight.
			api.SetPreferredAppMode(dark ? 2 : 3);
		}
		if (api.FlushMenuThemes != nullptr) {
			api.FlushMenuThemes();
		}
#endif

		std::vector<wxWindow*> topLevels;
		for (wxWindow* window : wxTopLevelWindows) {
			topLevels.push_back(window);
		}
		for (wxWindow* window : topLevels) {
			ApplyThemeRecursive(window, dark);
			ApplyNativeThemeTree(window, dark);
			window->Refresh(false);
			window->Update();
		}
	}

	bool IsDarkMode() {
		return g_darkMode;
	}

	void ApplyTheme(wxWindow* window) {
		if (window == nullptr) {
			return;
		}
		ApplyThemeRecursive(window, g_darkMode);
		ApplyNativeThemeTree(window, g_darkMode);
		window->Refresh(false);
		window->Update();
	}

	void TrimWorkingSet() {
#ifdef _WIN32
		SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
#endif
	}
}
