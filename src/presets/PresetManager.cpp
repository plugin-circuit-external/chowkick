#include "PresetManager.h"
#include "ChowKick.h"

namespace
{
const String userPresetPath = "ChowdhuryDSP/ChowKick/UserPresets.txt";
}

PresetManager::PresetManager (AudioProcessorValueTreeState& vtState) : chowdsp::PresetManager (vtState)
{
    plugin = dynamic_cast<ChowKick*> (&vts.processor);

    setUserPresetConfigFile (userPresetPath);
    setDefaultPreset (chowdsp::Preset { BinaryData::Default_chowpreset, BinaryData::Default_chowpresetSize });

    std::vector<chowdsp::Preset> factoryPresets;
    factoryPresets.emplace_back (BinaryData::Bouncy_chowpreset, BinaryData::Bouncy_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Tight_chowpreset, BinaryData::Tight_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Tonal_chowpreset, BinaryData::Tonal_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Wonky_Synth_chowpreset, BinaryData::Wonky_Synth_chowpresetSize);
    addPresets (factoryPresets);

    loadDefaultPreset();

#if JUCE_IOS || (JUCE_WASM && ! CHOWKICK_HEADLESS)
    File appDataDir = File::getSpecialLocation (File::userApplicationDataDirectory);
    auto userPresetFolder = appDataDir.getChildFile (userPresetPath).getSiblingFile ("Presets");
    if (! userPresetFolder.isDirectory())
    {
        userPresetFolder.deleteFile();
        userPresetFolder.createDirectory();
    }

    setUserPresetPath (userPresetFolder);
#endif
}

chowdsp::Preset PresetManager::loadUserPresetFromFile (const File& file)
{
    chowdsp::Preset compatiblePreset { file };
    if (compatiblePreset.isValid())
        return std::move (compatiblePreset);

    auto xml = XmlDocument::parse (file);
    if (xml == nullptr)
        return compatiblePreset;

    if (xml->getTagName() != chowdsp::Preset::presetTag.toString())
        return compatiblePreset;

    auto name = xml->getStringAttribute (chowdsp::Preset::nameTag);
    if (name.isEmpty())
        return compatiblePreset;

    if (xml->getStringAttribute (chowdsp::Preset::pluginTag) != JucePlugin_Name)
        return compatiblePreset;

    auto vendor = xml->getStringAttribute (chowdsp::Preset::vendorTag);
    if (vendor.isEmpty())
    {
        vendor = name.upToFirstOccurrenceOf ("_", false, false);
        name = name.fromLastOccurrenceOf ("_", false, false);
    }

    auto category = xml->getStringAttribute (chowdsp::Preset::categoryTag);

    auto* xmlState = xml->getChildElement (0);
    if (xmlState == nullptr)
        return compatiblePreset;

    return { name, vendor, *xmlState, category };
}

void PresetManager::loadPresetState (const juce::XmlElement* xml)
{
    StringArray presetAgnosticParams { TriggerTags::useMTSTag.getParamID(), TriggerTags::enableVelocitySenseTag.getParamID() };

    auto newState = juce::ValueTree::fromXml (*xml);
    for (auto& param : presetAgnosticParams)
    {
        auto curParamTree = vts.state.getChildWithProperty ("id", param);
        jassert (curParamTree.isValid());

        auto presetParamTree = newState.getChildWithProperty ("id", param);
        if (presetParamTree.isValid())
            presetParamTree.copyPropertiesFrom (curParamTree, nullptr);
        else
            newState.appendChild (curParamTree.createCopy(), nullptr);
    }

    // A damaged file can have "nan", which the filters would never get rid of
    for (auto param : newState)
        if (const auto* parameter = vts.getParameter (param["id"].toString()); parameter != nullptr && ! std::isfinite ((float) param["value"]))
            param.setProperty ("value", parameter->convertFrom0to1 (parameter->getDefaultValue()), nullptr);

    vts.replaceState (newState);
}

#if JUCE_WASM
void PresetManager::loadUserPresetsFromFolder (const File& folder)
{
    const auto isUserPreset = [] (const chowdsp::Preset& preset)
    { return preset.getPresetFile() != File(); };

    // The current preset may be one of those that are replaced
    if (currentPreset != nullptr && currentPreset != keepAlivePreset.get() && isUserPreset (*currentPreset))
    {
        keepAlivePreset = std::make_unique<chowdsp::Preset> (currentPreset->toXml().get());
        currentPreset = keepAlivePreset.get();
    }

    // Also those of other vendors, or they would be there twice
    for (auto it = presetMap.begin(); it != presetMap.end();)
        it = isUserPreset (it->second) ? presetMap.erase (it) : std::next (it);

    auto files = folder.findChildFiles (File::findFiles, true, "*.chowpreset");
    files.sort();

    std::vector<chowdsp::Preset> presets;
    for (const auto& file : files)
    {
        auto preset = loadUserPresetFromFile (file);
        if (canLoad (preset))
            presets.push_back (std::move (preset));
    }
    addPresets (presets);

    // A state may name its preset before the preset's file is here
    if (currentPreset != nullptr)
    {
        for (const auto& [_, preset] : presetMap)
        {
            if (isUserPreset (preset) && preset == *currentPreset)
            {
                currentPreset = &preset;
                triggerPresetListUpdate();
                break;
            }
        }
    }
}

bool PresetManager::canLoad (const chowdsp::Preset& preset) const
{
    return preset.isValid() && preset.getState()->hasTagName (vts.state.getType().toString());
}

File PresetManager::getFileFor (const String& name, const String& vendor, bool mayReplace) const
{
    // The menu shows the name in the file, the file's own only has to be legal
    auto fileName = File::createLegalFileName (name).trimCharactersAtStart ("~. ").trimEnd();
    while (fileName.getNumBytesAsUTF8() > 200)
        fileName = fileName.dropLastCharacters (1);
    if (fileName.isEmpty())
        fileName = "Untitled";

    const auto folder = getUserPresetPath();
    for (int i = 1;; ++i)
    {
        const auto file = folder.getChildFile (fileName + (i > 1 ? " (" + String (i) + ")" : String()) + ".chowpreset");
        if (! file.exists())
            return file;

        if (! mayReplace)
            continue;

        const chowdsp::Preset other { file };
        if (other.getName() == name && other.getVendor() == vendor)
            return file;
    }
}

void PresetManager::storeAndLoad (std::unique_ptr<chowdsp::Preset> preset, bool mayReplace)
{
    preset->toFile (getFileFor (preset->getName(), preset->getVendor(), mayReplace));

    const auto previous = std::exchange (keepAlivePreset, std::move (preset)); // may be the current one until the next line
    loadPreset (*keepAlivePreset);
    loadUserPresetsFromFolder (getUserPresetPath());
}

void PresetManager::saveUserPresetAs (const String& name)
{
    const auto state = savePresetState();
    storeAndLoad (std::make_unique<chowdsp::Preset> (name.trim().isEmpty() ? String ("Untitled") : name.trim(), getUserPresetName(), *state), true);
}

void PresetManager::importPreset (const chowdsp::Preset& preset)
{
    loadUserPresetsFromFolder (getUserPresetPath());

    // "Kick", "Kick 2", "Kick 3", but "TR 808", "TR 808 2"
    auto baseName = preset.getName();
    int number = 1;
    if (const auto ending = baseName.fromLastOccurrenceOf (" ", false, false); ending.length() < 3 && ending == String (ending.getIntValue()) && ending.getIntValue() > 1)
    {
        number = ending.getIntValue();
        baseName = baseName.upToLastOccurrenceOf (" ", false, false);
    }

    auto name = preset.getName();
    for (;; name = baseName + " " + String (++number))
    {
        const auto existing = std::find_if (presetMap.begin(), presetMap.end(), [&] (const auto& entry)
                                            { return entry.second.getName() == name && entry.second.getVendor() == preset.getVendor(); });
        if (existing == presetMap.end())
            break;

        const auto& other = existing->second;
        if (other.getCategory() == preset.getCategory() && other.getState()->isEquivalentTo (preset.getState(), true) && other.extraInfo.isEquivalentTo (&preset.extraInfo, true))
        {
            loadPreset (other);
            return;
        }
    }

    const auto xml = preset.toXml();
    xml->setAttribute (chowdsp::Preset::nameTag, name);
    storeAndLoad (std::make_unique<chowdsp::Preset> (xml.get()), false);
}
#endif // JUCE_WASM
