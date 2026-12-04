/*
   Copyright (C) 2005, 2006, 2007, 2008, 2009 Her Majesty the Queen in Right
   of Canada (Communications Research Center Canada)

   Includes modifications
   2012, Matthias P. Braendli, matthias.braendli@mpb.li
   */
/*
   This file is part of ODR-DabMux.

   ODR-DabMux is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as
   published by the Free Software Foundation, either version 3 of the
   License, or (at your option) any later version.

   ODR-DabMux is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with ODR-DabMux.  If not, see <http://www.gnu.org/licenses/>.
   */

#ifndef ETI_
#define ETI_

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <cstdint>
#include <ctime>
// AI-generated (Claude): PACKED is platform-dependent; on MSVC every struct is
// additionally enclosed in ODR_PACK_BEGIN/ODR_PACK_END (see PlatformCompat.h)
#include "PlatformCompat.h"
#define PACKED ODR_PACKED_ATTR

//definitions des structures des champs du ETI(NI, G703)

ODR_PACK_BEGIN
struct eti_SYNC {
    uint32_t ERR:8;
    uint32_t FSYNC:24;
} PACKED;
ODR_PACK_END


ODR_PACK_BEGIN
struct eti_FC {
    uint32_t FCT:8;
    uint32_t NST:7;
    uint32_t FICF:1;
    uint32_t FL_high:3;
    uint32_t MID:2;
    uint32_t FP:3;
    uint32_t FL_low:8;
    uint16_t getFrameLength();
    void setFrameLength(uint16_t length);
} PACKED;
ODR_PACK_END


ODR_PACK_BEGIN
struct eti_STC {
    uint32_t startAddress_high:2;
    uint32_t SCID:6;
    uint32_t startAddress_low:8;
    uint32_t STL_high:2;
    uint32_t TPL:6;
    uint32_t STL_low:8;
    void setSTL(uint16_t length);
    uint16_t getSTL();
    void setStartAddress(uint16_t address);
    uint16_t getStartAddress();
} PACKED;
ODR_PACK_END


ODR_PACK_BEGIN
struct eti_EOH {
    uint16_t MNSC;
    uint16_t CRC;
} PACKED;
ODR_PACK_END


ODR_PACK_BEGIN
struct eti_EOF {
    uint16_t CRC;
    uint16_t RFU;
} PACKED;
ODR_PACK_END


ODR_PACK_BEGIN
struct eti_TIST {
    uint32_t TIST;
} PACKED;
ODR_PACK_END


// AI-generated (Claude): The MNSC structs use uint16_t instead of uint32_t as
// bitfield type. They overlay the 16-bit field eti_EOH::MNSC; with uint32_t
// they would be 4 instead of 2 bytes on MSVC despite pack(1). The bit layout
// under GCC remains identical.
ODR_PACK_BEGIN
struct eti_MNSC_TIME_0 {
    uint16_t type:4;
    uint16_t identifier:4;
    uint16_t rfa:8;
} PACKED;
ODR_PACK_END

ODR_PACK_BEGIN
struct eti_MNSC_TIME_1 {
    uint16_t second_unit:4;
    uint16_t second_tens:3;
    uint16_t accuracy:1;
    
    uint16_t minute_unit:4;
    uint16_t minute_tens:3;
    uint16_t sync_to_frame:1;
    void setFromTime(struct tm *time_tm);
} PACKED;
ODR_PACK_END

ODR_PACK_BEGIN
struct eti_MNSC_TIME_2 {
    uint16_t hour_unit:4;
    uint16_t hour_tens:4;
    
    uint16_t day_unit:4;
    uint16_t day_tens:4;
    void setFromTime(struct tm *time_tm);
} PACKED;
ODR_PACK_END

ODR_PACK_BEGIN
struct eti_MNSC_TIME_3 {
    uint16_t month_unit:4;
    uint16_t month_tens:4;
    
    uint16_t year_unit:4;
    uint16_t year_tens:4;
    void setFromTime(struct tm *time_tm);
} PACKED;
ODR_PACK_END

// AI-generated (Claude): size check of the wire structs for all compilers
static_assert(sizeof(eti_SYNC) == 4, "eti_SYNC layout");
static_assert(sizeof(eti_FC) == 4, "eti_FC layout");
static_assert(sizeof(eti_STC) == 4, "eti_STC layout");
static_assert(sizeof(eti_EOH) == 4, "eti_EOH layout");
static_assert(sizeof(eti_EOF) == 4, "eti_EOF layout");
static_assert(sizeof(eti_TIST) == 4, "eti_TIST layout");
static_assert(sizeof(eti_MNSC_TIME_0) == 2, "eti_MNSC_TIME_0 layout");
static_assert(sizeof(eti_MNSC_TIME_1) == 2, "eti_MNSC_TIME_1 layout");
static_assert(sizeof(eti_MNSC_TIME_2) == 2, "eti_MNSC_TIME_2 layout");
static_assert(sizeof(eti_MNSC_TIME_3) == 2, "eti_MNSC_TIME_3 layout");

#endif // ETI_
