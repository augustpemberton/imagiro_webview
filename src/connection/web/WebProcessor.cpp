#include "WebProcessor.h"
#include "WebUIPluginEditor.h"

#include "imagiro_webview/src/attachment/PluginInfoAttachment.h"
#include "imagiro_webview/src/attachment/UtilAttachment.h"
#include "imagiro_webview/src/attachment/WebUIAttachment.h"

namespace imagiro {
    WebProcessor::WebProcessor(AssetServer &server, const juce::String &parametersYAMLString,
                               const ParameterLoader &loader,
                               const juce::AudioProcessor::BusesProperties &layout)
        : ConnectedProcessor(std::make_unique<WebUIConnection>(server), parametersYAMLString, loader, layout),
          devicesAttachment(getWebUIConnection())
    //              backgroundTaskRunner()
    {
        webUIAttachment = std::make_unique<WebUIAttachment>(getWebUIConnection(), *this);
        addUIAttachment(*webUIAttachment);
        addUIAttachment(devicesAttachment);
    }

    WebProcessor::~WebProcessor() = default;

    void WebProcessor::wrapEditor(WebUIPluginEditor *e) {
#if JUCE_DEBUG
        e->getBrowser().getWebUIConnection().navigate("http://localhost:4342");
#endif

        auto defaultSize = getDefaultWindowSize();

#if JUCE_DEBUG
        // add space for standalone debug bar
        if (wrapperType == wrapperType_Standalone) defaultSize.y += 30;
#endif

        auto size = defaultSize;

        auto &configFile = resources->getConfigFile();
        if (configFile->containsKey("defaultWidth") && configFile->containsKey("defaultHeight")) {
            auto savedW = configFile->getIntValue("defaultWidth");
            auto savedH = configFile->getIntValue("defaultHeight");
            if (savedW >= 200 && savedH >= 150) {
                if (isResizable() != ResizeType::NonResizable) {
                    auto minSize = getResizeMin();
                    auto maxSize = getResizeMax();
                    savedW = juce::jlimit(minSize.x, maxSize.x, savedW);
                    savedH = juce::jlimit(minSize.y, maxSize.y, savedH);
                }
                size = { savedW, savedH };
            }
        }

        size *= e->getWindowsTextScaleFactor();

        e->setSize(size.x, size.y);
        if (isResizable() != ResizeType::NonResizable) {
            e->setResizable(true, false);
            e->setResizeLimits(getResizeMin().x, getResizeMin().y,
                               getResizeMax().x, getResizeMax().y);
            if (isResizable() == ResizeType::FixedAspect) {
                e->getConstrainer()->setFixedAspectRatio(defaultSize.x / (float) defaultSize.y);
            }
        }

        if (wrapperType == wrapperType_Standalone) {
            if (juce::TopLevelWindow::getNumTopLevelWindows() == 1) {
                juce::TopLevelWindow *w = juce::TopLevelWindow::getTopLevelWindow(0);
                w->setUsingNativeTitleBar(true);
            }
        }
    }

    juce::AudioProcessorEditor *WebProcessor::createEditor() {
        try {
            auto e = std::make_unique<WebUIPluginEditor>(*this);
            wrapEditor(e.get());
            return e.release();
        } catch (const std::exception& e) {
            juce::SharedResourcePointer<Resources> resources;
            resources->getErrorLogger().logMessage("web editor creation failed");
            resources->getErrorLogger().logMessage(e.what());
        } catch (...) {
            juce::SharedResourcePointer<Resources> resources;
            resources->getErrorLogger().logMessage("web editor creation failed");
        }

        return new juce::GenericAudioProcessorEditor(*this);
    }
}
