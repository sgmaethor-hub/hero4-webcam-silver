// SPDX-License-Identifier: GPL-2.0
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <cwctype>

namespace h4 {
inline bool matches(std::wstring path) {
    for (auto& ch : path) ch = static_cast<wchar_t>(std::towlower(ch));
    // Both DirectShow DevicePath and MF symbolic links contain this interface.
    return path.find(L"usb#vid_1d6b&pid_0104&mi_02#") != std::wstring::npos;
}

struct Stats {
    uint64_t samples = 0, bytes = 0, sps = 0, pps = 0, idr = 0, slices = 0;

    // Counts only. A start code may cross samples, so missing NAL markers
    // are not proof of invalid video. No sample is retained or written.
    void add(const uint8_t* p, size_t n) {
        if (!p || !n) return;
        ++samples;
        bytes += n;
        for (size_t i = 0; i + 3 < n; ++i) {
            if (p[i] || p[i+1] || p[i+2] != 1) continue;
            switch (p[i+3] & 31) {
            case 7: ++sps; break;
            case 8: ++pps; break;
            case 5: ++idr; break;
            case 1: ++slices; break;
            }
            i += 3;
        }
    }
};

inline bool selftest() {
    Stats s;
    const uint8_t a[] = {0,0,0,1,0x67,0,0,1,0x68,0,0,1,0x65};
    const uint8_t b[] = {0,0,1,0x41,0,0,1};
    s.add(a,sizeof a);
    s.add(b,sizeof b);
    s.add(nullptr,0);
    return s.samples == 2 && s.bytes == 20 && s.sps == 1 && s.pps == 1 &&
           s.idr == 1 && s.slices == 1 &&
           matches(L"\\\\?\\USB#VID_1D6B&PID_0104&MI_02#instance") &&
           !matches(L"usb#vid_1d6b&pid_0104&mi_04#instance") &&
           !matches(L"usb#vid_1d6b&pid_0104&mi_020#instance") &&
           !matches(L"usb#vid_1234&pid_0104&mi_02#instance");
}
}
