/*
 * This file is part of the TinySensor distribution
 * (https://github.com/arcadien/TinySensor)
 *
 * Copyright (c) 2019 Aurélien Labrosse
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined(SLEEP_TIME_IN_SECONDS)
#define SLEEP_TIME_IN_SECONDS 32
#endif

#if !defined(LOW_BATTERY_VOLTAGE)
#define LOW_BATTERY_VOLTAGE 2000
#endif

// FUNC-BATTERY-002: battery / PA1 voltage ratio (1 = no divider)
#if !defined(BATTERY_DIVIDER)
#define BATTERY_DIVIDER 1
#endif

// CONF-BUILD-016: per-board temperature correction in degrees C
#if !defined(TEMPERATURE_OFFSET)
#define TEMPERATURE_OFFSET 0
#endif

#if defined(OREGON_NO_PRESSURE) && !defined(USE_OREGON)
#error "CONF-BUILD-013: OREGON_NO_PRESSURE requires USE_OREGON"
#endif

// A BMP280 has no humidity: its THGR228N frame would carry a made-up 0 %.
#if defined(OREGON_NO_PRESSURE) && defined(USE_BMP280) && !defined(USE_BME280)
#error "CONF-BUILD-013: OREGON_NO_PRESSURE requires a BME280 (not a BMP280)"
#endif

#if defined(SLEEP_DRIFT_PPM) && !defined(SLEEP_TIME_MS)
#error "CONF-BUILD-018: SLEEP_DRIFT_PPM requires SLEEP_TIME_MS"
#endif

#if defined(SLEEP_DRIFT_PPM) && !defined(SLEEP_REFERENCE_TEMPERATURE)
#error "CONF-BUILD-018: SLEEP_DRIFT_PPM requires SLEEP_REFERENCE_TEMPERATURE"
#endif

#if !defined(USE_I2C) and \
    (defined(USE_BMP280) or defined(USE_BME280) or defined(USE_BH1750))
#define USE_I2C
#endif

#if (defined(USE_LACROSSE) || defined(USE_BH1750)) && !defined(LACROSSE_ID)
#error "CONF-BUILD-004: LACROSSE_ID is required with USE_LACROSSE or USE_BH1750"
#endif
