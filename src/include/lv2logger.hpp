#pragma once

#include <lv2/core/lv2.h>

/* GuitarMidi-LV2 Library
 * Copyright (C) 2022 Gerald Mwangi
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Converted from LGPL-2.0-or-later under LGPL v2 section 3.
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed WITHOUT ANY WARRANTY; see the GNU General
 * Public License for details. See LICENSE in the repository or
 * https://www.gnu.org/licenses/.
 */
#include <lv2/log/logger.h>
#include <guitarmidi/logging.hpp>


class LV2Logger: public LoggingAPI{
    private:
    LV2_Log_Logger m_logger;
    public: 
    LV2Logger(LV2_URID_Map *,LV2_Log_Log *);
        virtual void info(std::string info_message, va_list args);
    virtual void error(std::string error_message, va_list args);
    virtual void warn(std::string warn_message, va_list args);
};