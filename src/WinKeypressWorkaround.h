//
// Created by pembe on 2/26/2024.
//

#pragma once

class WinKeypressWorkaround : choc::ui::WebView::KeyListener, juce::Timer {
public:
    WinKeypressWorkaround(choc::ui::WebView& w, juce::Component& c) : webView(w), component(c) {
        webView.addKeyListener(this);
    }

    ~WinKeypressWorkaround() override {
        stopTimer();
        webView.removeKeyListener(this);
    }

    void onKeyDown(std::string key) override {
        if (key.empty()) return;
        auto scanCode = getScanCode(key);
        if (scanCode == 0) return;
        auto event = createKeypress(scanCode, true);
        sendKeypress(event);
    }

    void onKeyUp(std::string key) override {
        if (key.empty()) return;
        auto scanCode = getScanCode(key);
        if (scanCode == 0) return;
        auto event = createKeypress(scanCode, false);
        sendKeypress(event);
    }

    static unsigned int getScanCode(const std::string& key) {
        if (key.empty()) return 0;

        // Ignore bare modifier keys (e.g. Shift fine-drag should never send 'S' to the DAW)
        if (key == "Shift" || key == "Control" || key == "Alt" || key == "Meta") {
            return 0;
        }

        UINT vk = 0;
        if (key == "Escape") {
            vk = VK_ESCAPE;
        } else if (key == "Enter") {
            vk = VK_RETURN;
        } else if (key == "Backspace") {
            vk = VK_BACK;
        } else if (key == "Tab") {
            vk = VK_TAB;
        } else if (key == "Space" || key == " ") {
            vk = VK_SPACE;
        } else if (key == "ArrowUp") {
            vk = VK_UP;
        } else if (key == "ArrowDown") {
            vk = VK_DOWN;
        } else if (key == "ArrowLeft") {
            vk = VK_LEFT;
        } else if (key == "ArrowRight") {
            vk = VK_RIGHT;
        } else if (key.size() == 1) {
            const auto ch = static_cast<unsigned char>(key[0]);
            if (ch < 0x20 || ch > 0x7E) return 0;
            SHORT vkCode = VkKeyScan(static_cast<char>(ch));
            if (vkCode == -1) return 0;
            vk = LOBYTE(vkCode);
        } else {
            return 0;
        }

        return MapVirtualKey(vk, MAPVK_VK_TO_VSC);
    }

    static INPUT createKeypress(unsigned int scanCode, bool down) {
        INPUT input = {};
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = 0;
        input.ki.wScan = scanCode;
        input.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP);
        input.ki.time = 0;
        input.ki.dwExtraInfo = GetMessageExtraInfo();

        return input;
    }

    void sendKeypress(INPUT event) {
        resetWindow = GetFocus();
        auto* topLevel = component.getTopLevelComponent();
        if (topLevel == nullptr) return;

        auto* peer = topLevel->getPeer();
        if (peer == nullptr) return;

        auto nativeWindow = (HWND) peer->getNativeHandle();
        if (nativeWindow == nullptr) return;

        SetFocus(nativeWindow);

        SendInput(1, &event, sizeof(INPUT));

        startTimer(30);
    }

    void timerCallback() override {
        if (auto* window = resetWindow.load(); window != nullptr && IsWindow(window))
            SetFocus(window);

        resetWindow = nullptr;
        stopTimer();
    }

private:
    choc::ui::WebView& webView;
    juce::Component& component;

    std::atomic<HWND> resetWindow { nullptr };

    moodycamel::ReaderWriterQueue<INPUT> eventsToSend;
};
