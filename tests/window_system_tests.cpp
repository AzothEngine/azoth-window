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

#include "azoth/rhi/device/api_tags.hpp"
#include "azoth/rhi/host/surface_source.hpp"
#include "azoth/rhi/native/surface_payloads.hpp"
#include "azoth/window/window_system.hpp"

#include <gtest/gtest.h>

#include <string_view>

namespace
{
	azo::window_desc headless_desc()
	{
		azo::window_desc desc;
		desc.title	  = "window_system_tests";
		desc.width	  = 320;
		desc.height	  = 200;
		desc.headless = true;

		return desc;
	}
} // namespace

TEST(WindowSystem, HeadlessStartUpReportsTheConfiguredSize)
{
	azo::window_system window;
	ASSERT_TRUE(window.start_up(headless_desc(), azo::rhi::metal_api::Id));

	EXPECT_TRUE(window.is_headless());
	EXPECT_EQ(window.window(), nullptr);
	int width  = 0;
	int height = 0;
	window.pixel_size(width, height);
	EXPECT_EQ(width, 320);
	EXPECT_EQ(height, 200);
	EXPECT_EQ(std::string_view(window.name()), "WindowSystem");

	window.shut_down();
}

TEST(WindowSystem, HeadlessProvidesNoSurface)
{
	azo::window_system window;
	ASSERT_TRUE(window.start_up(headless_desc(), azo::rhi::metal_api::Id));

	azo::rhi::native::metal_surface_payload metal;
	const azo::rhi::surface_request request{ azo::rhi::native::metal_surface_payload::Id, sizeof(metal), &metal };
	EXPECT_FALSE(window.provide(request));
	EXPECT_EQ(metal.layer, nullptr);

	azo::rhi::native::win32_surface_payload unknown;
	const azo::rhi::surface_request unmatched{ azo::rhi::native::win32_surface_payload::Id, 0, &unknown };
	EXPECT_FALSE(window.provide(unmatched));

	window.shut_down();
}

TEST(WindowSystem, ShutDownTwiceAndRestart)
{
	azo::window_system window;
	ASSERT_TRUE(window.start_up(headless_desc(), azo::rhi::d3d12_api::Id));
	window.shut_down();
	window.shut_down();

	ASSERT_TRUE(window.start_up(headless_desc(), azo::rhi::d3d12_api::Id));
	EXPECT_TRUE(window.is_headless());
	window.shut_down();
}
