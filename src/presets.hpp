#pragma once
#include <string_view>
#include <string>
namespace kt {
#if defined(__APPLE__) && !TARGET_OS_IPHONE
inline constexpr char setting[] = "font-mac";
inline constexpr std::string_view presets[] = {"SD Gothic", "SD Gothic Bold", "SD Gothic Light", "Apple Gothic", "Apple Myungjo", "Custom"};
#elif defined(__APPLE__)
inline constexpr char setting[] = "font-ios";
inline constexpr std::string_view presets[] = {"SD Gothic", "SD Gothic Bold", "SD Gothic Light", "SD Gothic Heavy", "Custom"};
#elif defined(_WIN32)
inline constexpr char setting[] = "font-win";
inline constexpr std::string_view presets[] = {"Malgun Gothic", "Malgun Bold", "Gulim", "Dotum", "Batang", "Custom"};
#elif defined(__ANDROID__)
inline constexpr char setting[] = "font-android";
inline constexpr std::string_view presets[] = {"Sans", "Sans Bold", "Serif", "Serif Bold", "Custom"};
#endif
}
