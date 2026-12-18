#pragma once
#include <windows.h>
namespace hengam {
template <typename T>
LRESULT WindowProcDispatch(HWND window, UINT message, WPARAM wParam, LPARAM lParam,
                           LRESULT (T::*handler)(HWND, UINT, WPARAM, LPARAM)) {
    T* self = nullptr;
    if (message == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = reinterpret_cast<T*>(cs->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<T*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    }
    if (self != nullptr) {
        return (self->*handler)(window, message, wParam, lParam);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}  // namespace hengam
