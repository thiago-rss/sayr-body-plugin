#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
juce::String getMimeTypeForPath(const juce::String& path)
{
    if (path.endsWithIgnoreCase(".html")) return "text/html; charset=utf-8";
    if (path.endsWithIgnoreCase(".css"))  return "text/css; charset=utf-8";
    if (path.endsWithIgnoreCase(".js"))   return "application/javascript; charset=utf-8";
    if (path.endsWithIgnoreCase(".svg"))  return "image/svg+xml";
    if (path.endsWithIgnoreCase(".png"))  return "image/png";
    if (path.endsWithIgnoreCase(".json")) return "application/json";
    return "application/octet-stream";
}
} // namespace

SayrBodyAudioProcessorEditor::SayrBodyAudioProcessorEditor(SayrBodyAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withResourceProvider(
            [this](const juce::String& url) { return getResource(url); },
            juce::URL { "https://sayrbody.local/" }.getOrigin())
        .withNativeFunction(
            "getState",
            [this](const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                complete(processorRef.buildStateObject());
            })
        .withNativeFunction(
            "setParam",
            [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                if (args.size() >= 2)
                    processorRef.setParameterFromUI(args[0].toString(), static_cast<double>(args[1]));
                complete(true);
            })
        .withNativeFunction(
            "triggerExciter",
            [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                const int kind = args.size() >= 1 ? static_cast<int>(args[0]) : 0;
                processorRef.triggerExciter(kind);
                complete(true);
            })
        .withNativeFunction(
            "setLoop",
            [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                const bool on = args.size() >= 1 ? static_cast<bool>(args[0]) : false;
                processorRef.setLoopEnabled(on);
                complete(on);
            })
        .withNativeFunction(
            "applyPreset",
            [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                if (args.size() >= 1)
                    processorRef.applyFactoryPreset(static_cast<int>(args[0]));
                complete(processorRef.buildStateObject());
            })
        .withNativeFunction(
            "transmute",
            [this](const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                processorRef.transmuteRandom();
                complete(processorRef.buildStateObject());
            })
        .withNativeFunction(
            "exportIR",
            [this](const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                fileChooser = std::make_unique<juce::FileChooser>(
                    "Exportar Resposta ao Impulso (.wav 24-bit)",
                    juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("sayr-body-ir.wav"),
                    "*.wav");
                fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this](const juce::FileChooser& fc)
                    {
                        const auto file = fc.getResult();
                        if (file != juce::File{})
                        {
                            const auto msg = processorRef.exportIRWavToFile(file);
                            if (webView != nullptr)
                                webView->emitEventIfBrowserIsVisible("sayrNotice", juce::var(msg));
                        }
                    });
                complete("Selecione o destino do WAV");
            });

    webView = std::make_unique<juce::WebBrowserComponent>(options);
    addAndMakeVisible(*webView);
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable(true, true);
    setResizeLimits(940, 640, 2200, 1400);
    setSize(1200, 760);

    startTimerHz(30);
}

SayrBodyAudioProcessorEditor::~SayrBodyAudioProcessorEditor()
{
    stopTimer();
}

void SayrBodyAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(20, 17, 15));
}

void SayrBodyAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds(getLocalBounds());
}

void SayrBodyAudioProcessorEditor::pushStateToUI()
{
    if (webView != nullptr)
        webView->emitEventIfBrowserIsVisible("sayrState", processorRef.buildStateObject());
}

void SayrBodyAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr)
        return;

    const auto tel = processorRef.getTelemetry();
    auto* obj = new juce::DynamicObject();
    obj->setProperty("inPeak", static_cast<double>(tel.inPeak));
    obj->setProperty("outPeak", static_cast<double>(tel.outPeak));
    obj->setProperty("loopOn", tel.loopOn);

    juce::Array<juce::var> modesArr;
    for (float m : tel.modes)
        modesArr.add(static_cast<double>(m));
    obj->setProperty("modes", modesArr);

    webView->emitEventIfBrowserIsVisible("sayrTelemetry", juce::var(obj));
}

std::optional<juce::WebBrowserComponent::Resource> SayrBodyAudioProcessorEditor::getResource(const juce::String& url)
{
    juce::String path = url;
    if (path == "/" || path.isEmpty())
        path = "/index.html";
    if (path.startsWith("/"))
        path = path.substring(1);

    const char* data = nullptr;
    int size = 0;

    if (path == "index.html")
    {
        data = SayrBodyUI::index_html;
        size = SayrBodyUI::index_htmlSize;
    }
    else if (path == "styles.css")
    {
        data = SayrBodyUI::styles_css;
        size = SayrBodyUI::styles_cssSize;
    }
    else if (path == "sayr-body-canvas.js")
    {
        data = SayrBodyUI::sayrbodycanvas_js;
        size = SayrBodyUI::sayrbodycanvas_jsSize;
    }
    else if (path == "app.js")
    {
        data = SayrBodyUI::app_js;
        size = SayrBodyUI::app_jsSize;
    }

    if (data != nullptr && size > 0)
    {
        std::vector<std::byte> bytes(static_cast<size_t>(size));
        std::memcpy(bytes.data(), data, static_cast<size_t>(size));
        return juce::WebBrowserComponent::Resource { std::move(bytes), getMimeTypeForPath(path) };
    }

    return std::nullopt;
}
