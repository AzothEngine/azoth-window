# Copyright (c) 2026 Ian Pike.
# SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
#
# Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
# not use this file except in compliance with the License. You may obtain a copy
# of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
# file at the root of the repository or package that contains this file.
#
# Unless a Commercial License covers it, copying, modifying, distributing,
# deploying, installing, or running this file, or Training an AI System on it,
# with notice of the License accepts the License as its Section 8 provides. The
# License allows noncommercial use only, requires everything built from this
# file, including trained models and their weights, to be shared under the
# License with its source, and forbids Military Use and License Washing. Text
# and data mining of this file is reserved under Section 11.5 of the License.
#
# This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
# for the terms governing it.
#
# Commercial licensing: ianpike98cs@gmail.com.

# The one SDL3 pin. The engine ext and the window package read it.
set(AZOTH_SDL3_REPOSITORY https://github.com/libsdl-org/SDL.git)
set(AZOTH_SDL3_VERSION 3.4.10)
set(AZOTH_SDL3_TAG release-${AZOTH_SDL3_VERSION})
set(AZOTH_SDL3_MACOS_PREBUILT_URL
        https://github.com/libsdl-org/SDL/releases/download/${AZOTH_SDL3_TAG}/SDL3-${AZOTH_SDL3_VERSION}.dmg)
set(AZOTH_SDL3_MACOS_PREBUILT_HASH SHA256=36f78737dcd13a6e47ee066a6e460501a3de7fca678fe97fc3deab7d5ebc8b0f)
