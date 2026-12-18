#pragma once
#include <string>
namespace hengam {
struct InstallResult {
    bool success = false;
    std::wstring message;
};
InstallResult InstallHengam();
}  // namespace hengam
