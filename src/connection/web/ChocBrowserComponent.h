//
// Created by August Pemberton on 11/05/2023.
//

#pragma once

#include "WebUIConnection.h"

#if JUCE_WINDOWS
#include "../../WinKeypressWorkaround.h"
#endif

namespace imagiro {

    class ChocBrowserComponent
            :
#if JUCE_MAC
              public juce::NSViewComponent
#elif JUCE_WINDOWS
        public juce::HWNDComponent
#endif
    {
    public:
        ChocBrowserComponent(WebUIPluginEditor& editor, WebUIConnection &w)
            : webViewManager(w),
              creationTime(juce::Time::getMillisecondCounter())
        {
            webView = webViewManager.getWebView(&editor);

            juce::Component::SafePointer<ChocBrowserComponent> safeThis(this);
            webView->bind( "juce_setUILoaded",
                           ([safeThis](const choc::value::ValueView &args) -> choc::value::Value {
                               auto* self = safeThis.getComponent();
                               if (self == nullptr || self->fading || self->getAlpha() > 0.02f) return {};
                               auto fade = args[0].getWithDefault(false);
                               if (fade) self->startFadeIn();
                               else {
                                   self->setAlpha(1.f);
                                   self->repaint();
                               }
                               return {};
                           }));
#if JUCE_MAC
            if (auto* handle = webView->getViewHandle())
                setView(handle);
#elif JUCE_WINDOWS
            if (auto* handle = webView->getViewHandle())
                setHWND(handle);
            wKW = std::make_unique<WinKeypressWorkaround>(*webView, *this);
#endif

            setOpaque(false);
            setAlpha(0.01f);
            webView->evaluateJavascript("if (window.ui && window.ui.onUIOpened) { window.ui.onUIOpened(); }");
        }

        ~ChocBrowserComponent() override {
#if JUCE_WINDOWS
            wKW.reset();
#endif
            if (webView) {
                webView->unbind("juce_setUILoaded");
                WebUIConnection::unbindEditorSpecificFunctions(*webView);
                webViewManager.removeWebView(webView.get());
            }
#if JUCE_MAC
            setView ({});
#elif JUCE_WINDOWS
            setHWND ({});
#endif
            webView.reset();
        }

        WebUIConnection &getWebUIConnection() { return webViewManager; }

        void startFadeIn() {
            fadeStartTime = juce::Time::getMillisecondCounter();
            fading = true;
        }

        void update() {
            if (fading) {
                auto timeIntoFade = (juce::Time::getMillisecondCounter() - fadeStartTime);
                auto fadePercent = timeIntoFade / (float) fadeMS;
                if (fadePercent >= 1.f) fading = false;
                setAlpha(juce::jlimit(0.f, 1.f, fadePercent));
                repaint();
            } else if (getAlpha() < 0.02f && (juce::Time::getMillisecondCounter() - creationTime) > fallbackRevealMS) {
                setAlpha(1.f);
                repaint();
            }
        }

    private:
        WebUIConnection &webViewManager;
        std::shared_ptr<choc::ui::WebView> webView;

        juce::VBlankAttachment vBlankAttachment { this, [&] { update(); } };

        juce::int64 creationTime{};
        juce::int64 fadeStartTime{};
        bool fading{};
        const int fadeMS = 120;
        const juce::int64 fallbackRevealMS = 1200;

#if JUCE_WINDOWS
        std::unique_ptr<WinKeypressWorkaround> wKW;
#endif
    };
}
