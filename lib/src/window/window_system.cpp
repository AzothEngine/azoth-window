// Copyright (c) 2026 Ian Pike.
// SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
//
// Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
// not use this file except in compliance with the License. You may obtain a copy
// of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
// file at the root of the repository or package that contains this file.
//
// Unless a Commercial License covers it, copying, modifying, distributing,
// deploying, installing, or running this file, or Training an AI System on it,
// with notice of the License accepts the License as its Section 8 provides. The
// License allows noncommercial use only, requires everything built from this
// file, including trained models and their weights, to be shared under the
// License with its source, and forbids Military Use and License Washing. Text
// and data mining of this file is reserved under Section 11.5 of the License.
//
// This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
// for the terms governing it.
//
// Commercial licensing: ianpike98cs@gmail.com.

#include "azoth/window/window_system.hpp"

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/discard.hpp"
#include "azoth/core/platform/executable_path.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/rhi/device/api_tags.hpp"
#include "azoth/rhi/native/surface_payloads.hpp"
#include "azoth/core/diagnostics/log.hpp"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_metal.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>

#include <azoth/rhi/host/surface_source.hpp>

#include <bit>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

#if AZOTH_OS_WINDOWS
	#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#include "azoth/core/platform/win32/windows.hpp"
#else
	#include <dlfcn.h>
#endif

namespace azo
{
	namespace
	{
		AZO_LOG_CATEGORY(WindowSys, eInfo);

		SDL_WindowFlags graphics_window_flag(rhi::graphics_api_id api)
		{
			if (rhi::is_metal_family(api))
			{
				return SDL_WINDOW_METAL;
			}

			if (api == rhi::vulkan_api::Id)
			{
				return SDL_WINDOW_VULKAN;
			}

			// D3D12 presents over the raw HWND and needs no graphics window flag.
			return 0;
		}

		// Pin the Vulkan loader because SDL teardown would invalidate process-global dispatch tables on a later engine run.
		void pin_vulkan_loader_image()
		{
			AZO_PROFILE_ZONE("WindowSystem pin_vulkan_loader_image");
			auto * const procAddr = rhi::native::function_address(SDL_Vulkan_GetVkGetInstanceProcAddr());
			if (procAddr == nullptr)
			{
				return;
			}
#if AZOTH_OS_WINDOWS
			// GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS reads lpModuleName as an address inside the module, not as a name.
			const auto * const insideLoader = static_cast<LPCWSTR>(procAddr);
			HMODULE pinned					= nullptr;
			AZO_DISCARD(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, insideLoader, &pinned));
#else
			if (const std::filesystem::path loader = loaded_image_path(procAddr); !loader.empty())
			{
				AZO_DISCARD(dlopen(loader.c_str(), RTLD_NOW | RTLD_LOCAL));
			}
#endif
		}

		// SDL searches for a loader by file name only through rpaths and the working directory.
		bool load_vulkan_library()
		{
			const std::filesystem::path staged = rhi::native::staged_vulkan_loader();
			if (staged.empty() || SDL_GetHint(SDL_HINT_VULKAN_LIBRARY) != nullptr)
			{
				return SDL_Vulkan_LoadLibrary(nullptr);
			}

			const std::u8string utf8 = staged.u8string();
			const std::string path(utf8.begin(), utf8.end());

			return SDL_Vulkan_LoadLibrary(path.c_str());
		}
	} // namespace

	window_system::~window_system() = default;

	const char * window_system::name() const
	{
		return "WindowSystem";
	}

	SDL_Window * window_system::window() const AZO_NOEXCEPT
	{
		return m_window;
	}

	bool window_system::is_headless() const AZO_NOEXCEPT
	{
		return m_headless;
	}

	bool window_system::start_up(const window_desc & desc, rhi::graphics_api_id api)
	{
		AZO_PROFILE_ZONE("WindowSystem::start_up");
		m_api = api;

		bool sdlStarted = SDL_Init(SDL_INIT_VIDEO);
		// Retry headless startup with SDL's offscreen driver and restore the caller's video driver hint afterward.
		if (!sdlStarted && desc.headless)
		{
			std::optional<std::string> previous;
			if (const char * const callerHint = SDL_GetHint(SDL_HINT_VIDEO_DRIVER); callerHint != nullptr)
			{
				previous = callerHint;
			}

			if (SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen"))
			{
				AZO_LOG_INFO(WindowSys, "SDL_Init failed ({}), retrying with the offscreen video driver", SDL_GetError());
				sdlStarted = SDL_Init(SDL_INIT_VIDEO);

				if (previous.has_value())
				{
					SDL_SetHint(SDL_HINT_VIDEO_DRIVER, previous->c_str());
				}
				else
				{
					SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
				}
			}
		}

		if (!sdlStarted)
		{
			AZO_LOG_ERROR(WindowSys, "SDL_Init failed: {}", SDL_GetError());
			return false;
		}

		m_sdlInitialized = true;

		// Vulkan loads its loader through SDL. Metal and D3D12 link their API directly.
		if (api == rhi::vulkan_api::Id && !load_vulkan_library())
		{
			AZO_LOG_ERROR(WindowSys, "SDL_Vulkan_LoadLibrary failed: {}", SDL_GetError());
			SDL_Quit();
			m_sdlInitialized = false;
			return false;
		}

		m_vulkanLibraryLoaded = (api == rhi::vulkan_api::Id);
		if (m_vulkanLibraryLoaded)
		{
			pin_vulkan_loader_image();
		}

		const auto width  = static_cast<int>(desc.width);
		const auto height = static_cast<int>(desc.height);

		// Headless rendering uses the configured offscreen size and needs no window or surface.
		if (desc.headless)
		{
			m_headless = true;
			m_width	   = width;
			m_height   = height;
			return true;
		}

		const SDL_WindowFlags flags = graphics_window_flag(api) | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
		m_window					= SDL_CreateWindow(desc.title, width, height, flags);
		if (m_window == nullptr)
		{
			AZO_LOG_ERROR(WindowSys, "SDL_CreateWindow failed: {}", SDL_GetError());

			if (api == rhi::vulkan_api::Id)
			{
				SDL_Vulkan_UnloadLibrary();
				m_vulkanLibraryLoaded = false;
			}

			SDL_Quit();
			m_sdlInitialized = false;
			return false;
		}

		if (rhi::is_metal_family(api))
		{
			m_metalView = SDL_Metal_CreateView(m_window);
			if (m_metalView == nullptr)
			{
				AZO_LOG_ERROR(WindowSys, "SDL_Metal_CreateView failed: {}", SDL_GetError());
				SDL_DestroyWindow(m_window);
				m_window = nullptr;
				SDL_Quit();
				m_sdlInitialized = false;
				return false;
			}
		}

		return true;
	}

	void window_system::pixel_size(int & width, int & height) const
	{
		if (m_headless)
		{
			width  = m_width;
			height = m_height;
			return;
		}

		SDL_GetWindowSizeInPixels(m_window, &width, &height);
	}

	void window_system::shut_down()
	{
		AZO_PROFILE_ZONE("WindowSystem::shut_down");
		if (m_metalView != nullptr)
		{
			SDL_Metal_DestroyView(static_cast<SDL_MetalView>(m_metalView));
			m_metalView = nullptr;
		}

		if (m_window != nullptr)
		{
			SDL_DestroyWindow(m_window);
			m_window = nullptr;
		}

		// Release only resources start_up acquired (also after failed startup or repeated shutdown).
		if (m_vulkanLibraryLoaded)
		{
			SDL_Vulkan_UnloadLibrary();
			m_vulkanLibraryLoaded = false;
		}

		if (m_sdlInitialized)
		{
			SDL_Quit();
			m_sdlInitialized = false;
		}
	}

	bool window_system::provide(const rhi::surface_request & request)
	{
		AZO_PROFILE_ZONE("WindowSystem::provide");
		if (auto * loader = rhi::surface_payload_of<rhi::native::vulkan_loader_payload>(request); loader != nullptr)
		{
			loader->getInstanceProcAddr = rhi::native::function_address(SDL_Vulkan_GetVkGetInstanceProcAddr());
			return loader->getInstanceProcAddr != nullptr;
		}

		if (auto * vulkan = rhi::surface_payload_of<rhi::native::vulkan_surface_payload>(request); vulkan != nullptr)
		{
			static_assert(sizeof(VkSurfaceKHR) == sizeof(std::uint64_t));
			VkSurfaceKHR surface{};
			if (!SDL_Vulkan_CreateSurface(m_window, static_cast<VkInstance>(vulkan->instance), nullptr, &surface))
			{
				AZO_LOG_ERROR(WindowSys, "SDL_Vulkan_CreateSurface failed: {}", SDL_GetError());
				return false;
			}

			vulkan->surface = std::bit_cast<std::uint64_t>(surface);
			return true;
		}

		if (auto * metal = rhi::surface_payload_of<rhi::native::metal_surface_payload>(request); metal != nullptr)
		{
			metal->layer = m_metalView != nullptr ? SDL_Metal_GetLayer(static_cast<SDL_MetalView>(m_metalView)) : nullptr;
			return metal->layer != nullptr;
		}

#if AZOTH_OS_WINDOWS
		if (auto * win32 = rhi::surface_payload_of<rhi::native::win32_surface_payload>(request); win32 != nullptr)
		{
			win32->window = SDL_GetPointerProperty(SDL_GetWindowProperties(m_window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
			return win32->window != nullptr;
		}
#endif

		return false;
	}

} // namespace azo
