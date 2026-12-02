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

#pragma once

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/subsystem/subsystem.hpp"
#include "azoth/rhi/device/api_tags.hpp"
#include "azoth/rhi/host/surface_source.hpp"

#include <cstdint>

struct SDL_Window;

namespace azo
{
	struct window_desc
	{
		const char * title	 = "";
		std::uint32_t width	 = 0;
		std::uint32_t height = 0;
		bool headless		 = false;
	};

	class AZO_WINDOW_API window_system : public subsystem, public rhi::surface_source
	{
	public:
		window_system() = default;
		~window_system() override;

		window_system(const window_system &) = delete;
		window_system & operator=(const window_system &) = delete;
		window_system(window_system &&) = delete;
		window_system & operator=(window_system &&) = delete;

		/**
		 * \brief Initializes SDL video and API-specific flags/loaders, creating the desc window unless headless and logging failures before returning false.
		 */
		[[nodiscard]] bool start_up(const window_desc & desc, rhi::graphics_api_id api);
		void shut_down();

		[[nodiscard]] const char * name() const override;

		[[nodiscard]] SDL_Window * window() const AZO_NOEXCEPT;

		// True when started without a window or surface.
		[[nodiscard]] bool is_headless() const AZO_NOEXCEPT;

		void pixel_size(int & width, int & height) const; // current drawable size in pixels (for the swapchain)
		[[nodiscard]] bool provide(const rhi::surface_request & request) override;

	private:
		SDL_Window * m_window = nullptr;
		void * m_metalView	  = nullptr;
		rhi::graphics_api_id m_api{};
		bool m_headless = false;
		int m_width		= 0; // offscreen size when headless (no window to query)
		int m_height	= 0;
		// Track acquired SDL/video-loader resources so shutdown after failed startup releases only what was acquired.
		bool m_sdlInitialized	   = false;
		bool m_vulkanLibraryLoaded = false;
	};
} // namespace azo
