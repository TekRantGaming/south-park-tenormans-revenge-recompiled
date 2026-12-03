#pragma once

#include <filesystem>

namespace sptr {

// Copies each DLC pack the launcher installed to where ReXGlue lists
// marketplace content, and removes the ones no longer installed. See addons.cpp.
void MountInstalledDlc(const std::filesystem::path& game_data_root);


}  // namespace sptr
