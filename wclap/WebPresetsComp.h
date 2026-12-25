/*
    The preset menu in a web page. The original's asks questions with dialogs that block, which pages don't have, and lets the
    user choose a folder for the presets, which pages can't keep. Here they are in a folder of the plugin's own (PresetManager),
    a preset from a file is copied into it, and the current one can be saved to a file.
*/

#pragma once

#include "presets/PresetManager.h"

class WebPresetsComp : public chowdsp::PresetsComp
{
public:
    explicit WebPresetsComp (chowdsp::PresetManager& presetManager)
        : PresetsComp (presetManager), presets (static_cast<::PresetManager&> (presetManager))
    {
        presetListUpdated(); // the base class has made its own menu
    }

protected:
    void saveUserPreset() override
    {
        PresetsComp::saveUserPreset(); // shows the text editor

        presetNameEditor.onReturnKey = [this]
        {
            const auto name = presetNameEditor.getText();
            presetNameEditor.setVisible (false);
            presets.saveUserPresetAs (name);
        };
    }

    int addSavePresetOptions (int optionID) override
    {
        auto* menu = presetBox.getRootMenu();
        menu->addSeparator();

        optionID = addPresetMenuItem (menu, optionID, "Reset", [this]
                                      {
                                          if (auto* current = manager.getCurrentPreset())
                                              manager.loadPreset (*current); });
        optionID = addPresetMenuItem (menu, optionID, "Save Preset As", [this]
                                      { saveUserPreset(); });

        const auto* current = manager.getCurrentPreset();
        if (current == nullptr || ! current->getPresetFile().existsAsFile())
            return optionID;

        if (current->getVendor() == manager.getUserPresetName())
            optionID = addPresetMenuItem (menu, optionID, "Resave Preset", [this]
                                          { presets.saveUserPresetAs (juce::String (manager.getCurrentPreset()->getName())); });

        return addPresetMenuItem (menu, optionID, "Delete Preset", [this]
                                  { askToDelete (manager.getCurrentPreset()->getPresetFile()); });
    }

    int addPresetFolderOptions (int optionID) override
    {
        auto* menu = presetBox.getRootMenu();
        menu->addSeparator();
        return addPresetMenuItem (menu, optionID, "Save Current Preset To File", [this]
                                  { download(); });
    }

    void loadPresetSafe (std::unique_ptr<chowdsp::Preset> preset) override
    {
        if (preset == nullptr || ! presets.canLoad (*preset))
            PresetsComp::loadPresetSafe (nullptr); // says so
        else if (const auto& file = preset->getPresetFile(); file.existsAsFile() && ! file.isAChildOf (manager.getUserPresetPath()))
            presets.importPreset (*preset);
        else
            PresetsComp::loadPresetSafe (std::move (preset));
    }

private:
    void askToDelete (const juce::File& file)
    {
        const auto options = juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::QuestionIcon,
                                                                           "Preset Deletion",
                                                                           "Are you sure you want to delete this preset? This operation cannot be undone.");
        juce::AlertWindow::showAsync (options, [safe = juce::Component::SafePointer<WebPresetsComp> (this), file] (int result)
                                      {
                                          if (result != 1 || safe == nullptr)
                                              return;

                                          file.deleteFile();
                                          safe->manager.loadDefaultPreset();
                                          safe->manager.loadUserPresetsFromFolder (safe->manager.getUserPresetPath()); });
    }

    void download()
    {
        const auto* current = manager.getCurrentPreset();
        if (current == nullptr)
            return;

        const auto name = juce::File::createLegalFileName (current->getName()).trimCharactersAtStart ("~. ");
        saver = std::make_unique<juce::FileChooser> ("Save Preset", juce::File ("/" + (name.isEmpty() ? juce::String ("Untitled") : name) + ".chowpreset"), "*.chowpreset");
        saver->launchAsync (juce::FileBrowserComponent::saveMode, [xml = std::shared_ptr<juce::XmlElement> (current->toXml())] (const juce::FileChooser& chooser)
                            {
                                if (xml != nullptr && chooser.getResult() != juce::File())
                                {
                                    xml->removeAttribute (chowdsp::Preset::fileTag);
                                    xml->writeTo (chooser.getResult());
                                } });
    }

    ::PresetManager& presets;
    std::unique_ptr<juce::FileChooser> saver;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WebPresetsComp)
};
