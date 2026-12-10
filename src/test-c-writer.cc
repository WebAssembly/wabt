/*
 * Copyright 2026 WebAssembly Community Group participants
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "gtest/gtest.h"

#include <clocale>
#include <string>
#include <vector>

#include "wabt/apply-names.h"
#include "wabt/binary-reader-ir.h"
#include "wabt/binary-reader.h"
#include "wabt/c-writer.h"
#include "wabt/error.h"
#include "wabt/generate-names.h"
#include "wabt/ir.h"
#include "wabt/stream.h"
#include "wabt/validator.h"

using namespace wabt;

namespace {

// (module
//   (global (export "g_f64") f64 (f64.const 1.5))
//   (global (export "g_f32") f32 (f32.const 0.5)))
const uint8_t s_float_globals[] = {
    0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00, 0x06, 0x15,
    0x02, 0x7c, 0x00, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xf8, 0x3f, 0x0b, 0x7d, 0x00, 0x43, 0x00, 0x00, 0x00, 0x3f,
    0x0b, 0x07, 0x11, 0x02, 0x05, 0x67, 0x5f, 0x66, 0x36, 0x34,
    0x03, 0x00, 0x05, 0x67, 0x5f, 0x66, 0x33, 0x32, 0x03, 0x01,
};

// (module
//   (func $f)
//   (export "0-" (func $f)))
const uint8_t s_export_dash[] = {
    0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00, 0x01, 0x04,
    0x01, 0x60, 0x00, 0x00, 0x03, 0x02, 0x01, 0x00, 0x07, 0x06,
    0x01, 0x02, 0x30, 0x2d, 0x00, 0x00, 0x0a, 0x04, 0x01, 0x02,
    0x00, 0x0b,
};

// (module
//   (func $f)
//   (export "00x2D" (func $f)))
const uint8_t s_export_spelled_out[] = {
    0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00, 0x01, 0x04,
    0x01, 0x60, 0x00, 0x00, 0x03, 0x02, 0x01, 0x00, 0x07, 0x09,
    0x01, 0x05, 0x30, 0x30, 0x78, 0x32, 0x44, 0x00, 0x00, 0x0a,
    0x04, 0x01, 0x02, 0x00, 0x0b,
};

std::string WriteCSource(const uint8_t* data, size_t size) {
  Errors errors;
  Module module;
  ReadBinaryOptions read_options;
  EXPECT_EQ(Result::Ok,
            ReadBinaryIr("test", data, size, read_options, &errors, &module));
  Features features;
  ValidateOptions validate_options(features);
  EXPECT_EQ(Result::Ok, ValidateModule(&module, &errors, validate_options));
  EXPECT_EQ(Result::Ok, GenerateNames(&module));
  EXPECT_EQ(Result::Ok, ApplyNames(&module));

  MemoryStream c_stream, h_stream, h_impl_stream;
  std::vector<Stream*> c_streams{&c_stream};
  WriteCOptions options;
  options.module_name = "test";
  options.features = features;
  EXPECT_EQ(Result::Ok, WriteC(std::move(c_streams), &h_stream, &h_impl_stream,
                               "test.h", "test-impl.h", &module, options));
  const OutputBuffer& buf = c_stream.output_buffer();
  return std::string(buf.data.begin(), buf.data.end());
}

}  // namespace

// The generated C source must use '.' as the radix for float constants.
// snprintf renders the radix according to the current LC_NUMERIC locale, so
// under a locale whose decimal point is ',' wasm2c used to emit "1,5" (invalid
// C, or silently a comma expression). Output must not depend on the host
// locale.
TEST(CWriter, FloatConstLocaleIndependent) {
  std::string saved = setlocale(LC_NUMERIC, nullptr);

  const char* comma_locales[] = {"de_DE.UTF-8", "de_DE.utf8", "de_DE",
                                 "fr_FR.UTF-8", "nl_NL.UTF-8"};
  bool have_comma_locale = false;
  for (const char* loc : comma_locales) {
    if (setlocale(LC_NUMERIC, loc) && *localeconv()->decimal_point == ',') {
      have_comma_locale = true;
      break;
    }
  }
  if (!have_comma_locale) {
    setlocale(LC_NUMERIC, saved.c_str());
    GTEST_SKIP() << "no comma-decimal locale installed";
  }

  std::string source = WriteCSource(s_float_globals, sizeof(s_float_globals));

  setlocale(LC_NUMERIC, saved.c_str());

  EXPECT_NE(source.find("1.5"), std::string::npos);
  EXPECT_NE(source.find("0.5"), std::string::npos);
  EXPECT_EQ(source.find("1,5"), std::string::npos);
  EXPECT_EQ(source.find("0,5"), std::string::npos);
}

// Distinct Wasm names must mangle to distinct C names. CWriter::Mangle keeps
// that true by escaping a hex digit that follows the sequence "0x", so an
// escape such as "0x2D" cannot also be spelled out literally. Its scanner
// used to drop a pending '0' when the next byte was another '0', so the
// export names "0-" and "00x2D" both mangled to 00x2D and claimed the same C
// symbol.
TEST(CWriter, DistinctNamesGetDistinctSymbols) {
  const std::string dash = WriteCSource(s_export_dash, sizeof(s_export_dash));
  const std::string spelled_out =
      WriteCSource(s_export_spelled_out, sizeof(s_export_spelled_out));

  // '-' is not alphanumeric, so "0-" mangles to 00x2D.
  EXPECT_NE(dash.find("w2c_test_00x2D("), std::string::npos);

  // "00x2D" must escape the '2' that follows "0x" and mangle elsewhere.
  EXPECT_EQ(spelled_out.find("w2c_test_00x2D("), std::string::npos);
  EXPECT_NE(spelled_out.find("w2c_test_00x0x32D("), std::string::npos);
}
