/*
 * This file is part of the TinySensor distribution
 * (https://github.com/arcadien/TinySensor)
 *
 * Copyright (c) 2019-2023 Aurélien Labrosse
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
#if defined(NATIVE)

#include <cstdarg>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <sstream>
#include <stdio.h>
#include <string.h>
#include <unity.h>

#include <TestHal.h>
#include <x10rf.h>

typedef struct X10MeterTestData {
  uint8_t address;
  uint32_t value;
  uint8_t expectedMessage[6];
} X10MeterTestData;

// @req FUNC-X10-001
void Expect_x10_meter_right_encoding() {
  char buffer[256];

  // clang-format off
  X10MeterTestData testDatas[] = {
    {0xFA, 0x0,       {0xFA,0x0A,0x00,0x00,0x00,0x0C}}, // zero
    {0xFB, 0x0005DC,  {0xFB,0x0B,0x05,0xDC,0x00,0x0C}}, // two low bytes
    {0xFB, 0xFE0102,  {0xFB,0x0B,0x01,0x02,0xFE,0x0A}}, // high byte in byte 4
    {0xFC, 0xFFFFFF,  {0xFC,0x0C,0xFF,0xFF,0xFF,0x0E}}, // max, FFFFFF
    {0xFE, 0x1000000, {0xFE,0x0E,0x00,0x00,0x00,0x04}}, // overflow sends 0
  };
  // clang-format on

  uint8_t testCount = sizeof(testDatas) / sizeof(X10MeterTestData);
  for (uint8_t testIndex = 0; testIndex < testCount; testIndex++) {
    // Given
    x10rf x10Encoder(&TestHal, 1);
    X10MeterTestData testData = testDatas[testIndex];

    // When
    x10Encoder.RFXmeter(testData.address, testData.value);

    // Then
    uint8_t *actual = x10Encoder.getMessage();
    sprintf(buffer, "Checking X10 meter message test #%u", testIndex);
    TEST_ASSERT_EQUAL_HEX8_ARRAY_MESSAGE(testData.expectedMessage, actual, 6,
                                         buffer);
  }
}

void setUp(void) {
  TestHal.ClearOrders();
}
void tearDown(void) {}

int main(int, char **) {
  UnityBegin("x10LibTest.cpp");

  RUN_TEST(Expect_x10_meter_right_encoding);

  return UNITY_END();
}
#endif